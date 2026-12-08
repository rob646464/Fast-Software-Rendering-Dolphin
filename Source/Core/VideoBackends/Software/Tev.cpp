// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/Tev.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

#include "Common/Assert.h"
#include "Common/CPUDetect.h"
#include "Common/CommonTypes.h"
#include "Common/Inline.h"
#include "Common/Intrinsics.h"

#include "Core/System.h"

#include "VideoBackends/Software/BatchState.h"
#include "VideoBackends/Software/SWBoundingBox.h"
#include "VideoBackends/Software/SWEfbInterface.h"
#include "VideoBackends/Software/TextureSampler.h"

#include "VideoCommon/PixelShaderManager.h"
#include "VideoCommon/Statistics.h"
#include "VideoCommon/VideoCommon.h"
#include "VideoCommon/XFMemory.h"

static inline s16 Clamp255(s16 in)
{
  return std::clamp<s16>(in, 0, 255);
}

static inline s16 Clamp1024(s16 in)
{
  return std::clamp<s16>(in, -1024, 1023);
}

// Same as the InputRegType bitfields + combiner formula in Tev::Draw, without the bitfields.
// Color and alpha round the same way: d - ((lerp + 127) >> 8) when subtracting, as on hardware
// (gxtest; PixelShaderGen and the ubershaders do the same for both).
static inline s16 CombineChannel(s32 a_in, s32 b_in, s32 c_in, s32 d_in, bool sub, u8 lshift,
                                 u8 rshift, s16 bias, s32 round)
{
  const s32 a = a_in & 0xff;
  const s32 b = b_in & 0xff;
  const s32 c8 = c_in & 0xff;
  const s32 d = static_cast<s32>(static_cast<u32>(d_in) << 21) >> 21;

  const s32 c = c8 + (c8 >> 7);
  s32 temp = a * (256 - c) + (b * c);
  temp <<= lshift;
  temp += round;
  temp >>= 8;
  temp = sub ? -temp : temp;

  s32 result = ((d + bias) << lshift) + temp;
  result = result >> rshift;
  return static_cast<s16>(result);
}

// Writes all four channels of a TevColor with a single store, so that loading the whole TevColor
// afterwards (see the SIMD combiner in Draw) can be forwarded from that store.
template <typename Color>
static inline void StoreColor(Color& dst, u64 a, u64 b, u64 g, u64 r)
{
  const u64 value = (a & 0xffff) | ((b & 0xffff) << 16) | ((g & 0xffff) << 32) | (r << 48);
  std::memcpy(&dst, &value, sizeof(value));
}

void Tev::SetRasColor(const BPMemory& bp, RasColorChan colorChan, u32 swaptable)
{
  switch (colorChan)
  {
  case RasColorChan::Color0:
  {
    const u8* color = Color[0];
    const auto& swap = bp.tevksel.GetSwapTable(swaptable);
    RasColor.r = color[u32(swap[ColorChannel::Red])];
    RasColor.g = color[u32(swap[ColorChannel::Green])];
    RasColor.b = color[u32(swap[ColorChannel::Blue])];
    RasColor.a = color[u32(swap[ColorChannel::Alpha])];
  }
  break;
  case RasColorChan::Color1:
  {
    const u8* color = Color[1];
    const auto& swap = bp.tevksel.GetSwapTable(swaptable);
    RasColor.r = color[u32(swap[ColorChannel::Red])];
    RasColor.g = color[u32(swap[ColorChannel::Green])];
    RasColor.b = color[u32(swap[ColorChannel::Blue])];
    RasColor.a = color[u32(swap[ColorChannel::Alpha])];
  }
  break;
  case RasColorChan::AlphaBump:
  {
    RasColor = TevColor::All(AlphaBump);
  }
  break;
  case RasColorChan::NormalizedAlphaBump:
  {
    const u8 normalized = AlphaBump | AlphaBump >> 5;
    RasColor = TevColor::All(normalized);
  }
  break;
  default:
  {
    if (colorChan != RasColorChan::Zero)
      PanicAlertFmt("Invalid ras color channel: {}", colorChan);

    RasColor = TevColor::All(0);
  }
  break;
  }
}

void Tev::DrawColorCompare(const TevStageCombiner::ColorCombiner& cc, const InputRegType inputs[4])
{
  for (int i = BLU_C; i <= RED_C; i++)
  {
    u32 a, b;
    switch (cc.compare_mode)
    {
    case TevCompareMode::R8:
      a = inputs[RED_C].a;
      b = inputs[RED_C].b;
      break;

    case TevCompareMode::GR16:
      a = (inputs[GRN_C].a << 8) | inputs[RED_C].a;
      b = (inputs[GRN_C].b << 8) | inputs[RED_C].b;
      break;

    case TevCompareMode::BGR24:
      a = (inputs[BLU_C].a << 16) | (inputs[GRN_C].a << 8) | inputs[RED_C].a;
      b = (inputs[BLU_C].b << 16) | (inputs[GRN_C].b << 8) | inputs[RED_C].b;
      break;

    case TevCompareMode::RGB8:
      a = inputs[i].a;
      b = inputs[i].b;
      break;

    default:
      PanicAlertFmt("Invalid compare mode {}", cc.compare_mode);
      continue;
    }

    if (cc.comparison == TevComparison::GT)
      Reg[cc.dest][i] = inputs[i].d + ((a > b) ? inputs[i].c : 0);
    else
      Reg[cc.dest][i] = inputs[i].d + ((a == b) ? inputs[i].c : 0);
  }
}

void Tev::DrawAlphaCompare(const TevStageCombiner::AlphaCombiner& ac, const InputRegType inputs[4])
{
  u32 a, b;
  switch (ac.compare_mode)
  {
  case TevCompareMode::R8:
    a = inputs[RED_C].a;
    b = inputs[RED_C].b;
    break;

  case TevCompareMode::GR16:
    a = (inputs[GRN_C].a << 8) | inputs[RED_C].a;
    b = (inputs[GRN_C].b << 8) | inputs[RED_C].b;
    break;

  case TevCompareMode::BGR24:
    a = (inputs[BLU_C].a << 16) | (inputs[GRN_C].a << 8) | inputs[RED_C].a;
    b = (inputs[BLU_C].b << 16) | (inputs[GRN_C].b << 8) | inputs[RED_C].b;
    break;

  case TevCompareMode::A8:
    a = inputs[ALP_C].a;
    b = inputs[ALP_C].b;
    break;

  default:
    PanicAlertFmt("Invalid compare mode {}", ac.compare_mode);
    return;
  }

  if (ac.comparison == TevComparison::GT)
    Reg[ac.dest].a = inputs[ALP_C].d + ((a > b) ? inputs[ALP_C].c : 0);
  else
    Reg[ac.dest].a = inputs[ALP_C].d + ((a == b) ? inputs[ALP_C].c : 0);
}

static bool AlphaCompare(int alpha, int ref, CompareMode comp)
{
  switch (comp)
  {
  case CompareMode::Always:
    return true;
  case CompareMode::Never:
    return false;
  case CompareMode::LEqual:
    return alpha <= ref;
  case CompareMode::Less:
    return alpha < ref;
  case CompareMode::GEqual:
    return alpha >= ref;
  case CompareMode::Greater:
    return alpha > ref;
  case CompareMode::Equal:
    return alpha == ref;
  case CompareMode::NEqual:
    return alpha != ref;
  default:
    PanicAlertFmt("Invalid compare mode {}", comp);
    return true;
  }
}

static bool TevAlphaTest(const BPMemory& bp, int alpha)
{
  const bool comp0 = AlphaCompare(alpha, bp.alpha_test.ref0, bp.alpha_test.comp0);
  const bool comp1 = AlphaCompare(alpha, bp.alpha_test.ref1, bp.alpha_test.comp1);

  switch (bp.alpha_test.logic)
  {
  case AlphaTestOp::And:
    return comp0 && comp1;
  case AlphaTestOp::Or:
    return comp0 || comp1;
  case AlphaTestOp::Xor:
    return comp0 ^ comp1;
  case AlphaTestOp::Xnor:
    return !(comp0 ^ comp1);
  default:
    PanicAlertFmt("Invalid AlphaTestOp {}", bp.alpha_test.logic);
    return true;
  }
}

static inline s32 WrapIndirectCoord(s32 coord, IndTexWrap wrapMode)
{
  switch (wrapMode)
  {
  case IndTexWrap::ITW_OFF:
    return coord;
  case IndTexWrap::ITW_256:
    return (coord & ((256 << 7) - 1));
  case IndTexWrap::ITW_128:
    return (coord & ((128 << 7) - 1));
  case IndTexWrap::ITW_64:
    return (coord & ((64 << 7) - 1));
  case IndTexWrap::ITW_32:
    return (coord & ((32 << 7) - 1));
  case IndTexWrap::ITW_16:
    return (coord & ((16 << 7) - 1));
  case IndTexWrap::ITW_0:
    return 0;
  default:
    PanicAlertFmt("Invalid indirect wrap mode {}", wrapMode);
    return 0;
  }
}

void Tev::Indirect(const BPMemory& bp, unsigned int stageNum, s32 s, s32 t)
{
  const TevStageIndirect& indirect = bp.tevind[stageNum];
  const u8* indmap = IndirectTex[indirect.bt];

  s32 indcoord[3];

  // alpha bump select
  switch (indirect.bs)
  {
  case IndTexBumpAlpha::Off:
    AlphaBump = 0;
    break;
  case IndTexBumpAlpha::S:
    AlphaBump = indmap[TextureSampler::ALP_SMP];
    break;
  case IndTexBumpAlpha::T:
    AlphaBump = indmap[TextureSampler::BLU_SMP];
    break;
  case IndTexBumpAlpha::U:
    AlphaBump = indmap[TextureSampler::GRN_SMP];
    break;
  default:
    PanicAlertFmt("Invalid alpha bump {}", indirect.bs);
    return;
  }

  // bias select
  const s16 biasValue = indirect.fmt == IndTexFormat::ITF_8 ? -128 : 1;
  s16 bias[3];
  bias[0] = indirect.bias_s ? biasValue : 0;
  bias[1] = indirect.bias_t ? biasValue : 0;
  bias[2] = indirect.bias_u ? biasValue : 0;

  // format
  switch (indirect.fmt)
  {
  case IndTexFormat::ITF_8:
    indcoord[0] = indmap[TextureSampler::ALP_SMP] + bias[0];
    indcoord[1] = indmap[TextureSampler::BLU_SMP] + bias[1];
    indcoord[2] = indmap[TextureSampler::GRN_SMP] + bias[2];
    AlphaBump = AlphaBump & 0xf8;
    break;
  case IndTexFormat::ITF_5:
    indcoord[0] = (indmap[TextureSampler::ALP_SMP] >> 3) + bias[0];
    indcoord[1] = (indmap[TextureSampler::BLU_SMP] >> 3) + bias[1];
    indcoord[2] = (indmap[TextureSampler::GRN_SMP] >> 3) + bias[2];
    AlphaBump = AlphaBump << 5;
    break;
  case IndTexFormat::ITF_4:
    indcoord[0] = (indmap[TextureSampler::ALP_SMP] >> 4) + bias[0];
    indcoord[1] = (indmap[TextureSampler::BLU_SMP] >> 4) + bias[1];
    indcoord[2] = (indmap[TextureSampler::GRN_SMP] >> 4) + bias[2];
    AlphaBump = AlphaBump << 4;
    break;
  case IndTexFormat::ITF_3:
    indcoord[0] = (indmap[TextureSampler::ALP_SMP] >> 5) + bias[0];
    indcoord[1] = (indmap[TextureSampler::BLU_SMP] >> 5) + bias[1];
    indcoord[2] = (indmap[TextureSampler::GRN_SMP] >> 5) + bias[2];
    AlphaBump = AlphaBump << 3;
    break;
  default:
    PanicAlertFmt("Invalid indirect format {}", indirect.fmt);
    return;
  }

  s32 indtevtrans[2] = {0, 0};

  // matrix multiply - results might overflow, but we don't care since we only use the lower 24 bits
  // of the result.
  if (indirect.matrix_index != IndMtxIndex::Off)
  {
    const IND_MTX& indmtx = bp.indmtx[static_cast<u32>(indirect.matrix_index.Value()) - 1];

    const int shift = 17 - indmtx.GetScale();

    switch (indirect.matrix_id)
    {
    case IndMtxId::Indirect:
      // matrix values are S0.10, output format is S17.7, so divide by 8
      indtevtrans[0] = (indmtx.col0.ma * indcoord[0] + indmtx.col1.mc * indcoord[1] +
                        indmtx.col2.me * indcoord[2]) >>
                       3;
      indtevtrans[1] = (indmtx.col0.mb * indcoord[0] + indmtx.col1.md * indcoord[1] +
                        indmtx.col2.mf * indcoord[2]) >>
                       3;
      break;
    case IndMtxId::S:
      // s is S17.7, matrix elements are divided by 256, output is S17.7, so divide by 256. - TODO:
      // Maybe, since s is actually stored as S24, we should divide by 256*64?
      indtevtrans[0] = s * indcoord[0] / 256;
      indtevtrans[1] = t * indcoord[0] / 256;
      break;
    case IndMtxId::T:
      indtevtrans[0] = s * indcoord[1] / 256;
      indtevtrans[1] = t * indcoord[1] / 256;
      break;
    default:
      PanicAlertFmt("Invalid indirect matrix ID {}", indirect.matrix_id);
      return;
    }

    indtevtrans[0] = shift >= 0 ? indtevtrans[0] >> shift : indtevtrans[0] << -shift;
    indtevtrans[1] = shift >= 0 ? indtevtrans[1] >> shift : indtevtrans[1] << -shift;
  }
  else
  {
    // If matrix_index is Off (0), matrix_id should be Indirect (0)
    ASSERT(indirect.matrix_id == IndMtxId::Indirect);
  }

  if (indirect.fb_addprev)
  {
    TexCoord.s += (int)(WrapIndirectCoord(s, indirect.sw) + indtevtrans[0]);
    TexCoord.t += (int)(WrapIndirectCoord(t, indirect.tw) + indtevtrans[1]);
  }
  else
  {
    TexCoord.s = (int)(WrapIndirectCoord(s, indirect.sw) + indtevtrans[0]);
    TexCoord.t = (int)(WrapIndirectCoord(t, indirect.tw) + indtevtrans[1]);
  }
}

// The range fog adjustment factor for pixels in column x.
float Tev::CalculateFogAdjust(s32 x) const
{
  const BatchState& state = *m_state;
  const BPMemory& bp = state.bp;

  // TODO: This is untested and should definitely be checked against real hw.
  // - No idea if offset is really normalized against the viewport width or against the
  // projection matrix or yet something else
  // - scaling of the "k" coefficient isn't clear either.

  // First, calculate the offset from the viewport center (normalized to 0..1)
  const float offset = (x - (static_cast<s32>(bp.fogRange.Base.Center.Value()) - 342)) /
                       static_cast<float>(state.viewport_wd);

  // Based on that, choose the index such that points which are far away from the z-axis use the
  // 10th "k" value and such that central points use the first value.
  float floatindex = 9.f - std::abs(offset) * 9.f;
  floatindex = std::clamp(floatindex, 0.f, 9.f);  // TODO: This shouldn't be necessary!

  // Get the two closest integer indices, look up the corresponding samples
  const int indexlower = (int)floatindex;
  const int indexupper = indexlower + 1;
  // Look up coefficient... Seems like multiplying by 4 makes Fortune Street work properly (fog
  // is too strong without the factor)
  const float klower = bp.fogRange.K[indexlower / 2].GetValue(indexlower % 2) * 4.f;
  const float kupper = bp.fogRange.K[indexupper / 2].GetValue(indexupper % 2) * 4.f;

  // linearly interpolate the samples and multiple ze by the resulting adjustment factor
  const float factor = indexupper - floatindex;
  const float k = klower * factor + kupper * (1.f - factor);
  return sqrt(offset * offset + k * k) / k;
}

void Tev::Draw()
{
  ASSERT(Position[0] >= 0 && Position[0] < s32(EFB_WIDTH));
  ASSERT(Position[1] >= 0 && Position[1] < s32(EFB_HEIGHT));

#if defined(_M_X86_64)
  // (A batch is drawn either with Draw or with DrawBlock, and SetBatchState writes the state.)
  DEBUG_ASSERT(!m_block_pixels);
#endif
  counters.tev_pixels_in++;

  const BatchState& state = *m_state;
  const BPMemory& bp = state.bp;

  // initial color values
  static_assert(sizeof(Reg) == sizeof(m_initial_regs));
  std::memcpy(Reg.data(), m_initial_regs.data(), sizeof(m_initial_regs));

  for (unsigned int stageNum = 0; stageNum < bp.genMode.numindstages; stageNum++)
  {
    const int stageNum2 = stageNum >> 1;
    const int stageOdd = stageNum & 1;

    u32 texcoordSel = bp.tevindref.getTexCoord(stageNum);
    const u32 texmap = bp.tevindref.getTexMap(stageNum);

    // Quirk: when the tex coord is not less than the number of tex gens (i.e. the tex coord does
    // not exist), then tex coord 0 is used (though sometimes glitchy effects happen on console).
    // This affects the Mario portrait in Luigi's Mansion, where the developers forgot to set
    // the number of tex gens to 2 (bug 11462).
    if (texcoordSel >= bp.genMode.numtexgens)
      texcoordSel = 0;

    const TEXSCALE& texscale = bp.texscale[stageNum2];
    const s32 scaleS = stageOdd ? texscale.ss1 : texscale.ss0;
    const s32 scaleT = stageOdd ? texscale.ts1 : texscale.ts0;

    TextureSampler::Sample(state, Uv[texcoordSel].s >> scaleS, Uv[texcoordSel].t >> scaleT,
                           IndirectLod[stageNum], IndirectLinear[stageNum], texmap,
                           IndirectTex[stageNum]);
  }

  const unsigned int num_tev_stages = bp.genMode.numtevstages;
  const bool has_texgens = bp.genMode.numtexgens > 0;
  for (unsigned int stageNum = 0; stageNum <= num_tev_stages; stageNum++)
  {
    const StageProgram& stage = m_stages[stageNum];
    const TextureCoordinateType& uv = Uv[stage.texcoord];

    if (stage.indirect_trivial)
    {
      // Same result as Indirect() for an all-zero indirect stage configuration.
      AlphaBump = 0;
      TexCoord.s = uv.s;
      TexCoord.t = uv.t;
    }
    else
    {
      Indirect(bp, stageNum, uv.s, uv.t);
    }

    // sample texture
    if (stage.tex_enable)
    {
      // RGBA
      u8 texel[4];

      if (has_texgens)
      {
        TextureSampler::Sample(state, TexCoord.s, TexCoord.t, TextureLod[stageNum],
                               TextureLinear[stageNum], stage.texmap, texel);
      }
      else
      {
        // It seems like the result is always black when no tex coords are enabled, but further
        // hardware testing is needed.
        std::memset(texel, 0, 4);
      }

      RawTexColor.r = texel[u32(ColorChannel::Red)];
      RawTexColor.g = texel[u32(ColorChannel::Green)];
      RawTexColor.b = texel[u32(ColorChannel::Blue)];
      RawTexColor.a = texel[u32(ColorChannel::Alpha)];

      StoreColor(TexColor, texel[stage.tex_swap[3]], texel[stage.tex_swap[2]],
                 texel[stage.tex_swap[1]], texel[stage.tex_swap[0]]);
    }

    // set konst for this stage
    std::memcpy(&StageKonst, &stage.konst, sizeof(StageKonst));

    // set color
    switch (stage.ras_chan)
    {
    case RasColorChan::Color0:
    case RasColorChan::Color1:
    {
      const u8* color = Color[stage.ras_chan == RasColorChan::Color0 ? 0 : 1];
      StoreColor(RasColor, color[stage.ras_swap[3]], color[stage.ras_swap[2]],
                 color[stage.ras_swap[1]], color[stage.ras_swap[0]]);
      break;
    }
    default:
      SetRasColor(bp, stage.ras_chan, 0);
      break;
    }

    if (!stage.color.compare && !stage.alpha.compare)
    {
      // Read every input before writing any register (inputs may alias the destinations).
#if defined(_M_X86_64)
      {
        // CombineChannel for all 4 channels at once, with the same integer results. 32-bit
        // lanes: alpha, blue, green, red.
        const StageProgram::Lanes& lanes = stage.lanes;
        const auto load = [](const auto& array) {
          return _mm_load_si128(reinterpret_cast<const __m128i*>(array.data()));
        };
        const __m128i zero = _mm_setzero_si128();
        // Input i as 16-bit alpha, blue, green, red values.
        const auto load_input = [&stage](int i) {
          const s16* src = stage.color_src[i];
          const __m128i rgb = ((stage.color_broadcast >> i) & 1) ?
                                  _mm_set1_epi16(*src) :
                                  _mm_loadl_epi64(reinterpret_cast<const __m128i*>(src));
          return _mm_insert_epi16(rgb, *stage.alpha_in[i], 0);
        };
        const __m128i in_a = load_input(0);
        const __m128i in_b = load_input(1);
        const __m128i in_c = load_input(2);
        const __m128i in_d = load_input(3);
        // a and b (low 8 bits) interleaved as 16-bit values
        const __m128i ab = _mm_and_si128(_mm_unpacklo_epi16(in_a, in_b), _mm_set1_epi16(0xff));
        // c in the low and d in the high 16 bits of each lane
        const __m128i c_d = _mm_unpacklo_epi16(in_c, in_d);
        __m128i c = _mm_and_si128(c_d, _mm_set1_epi32(0xff));
        // low 11 bits of d, sign-extended
        const __m128i d = _mm_srai_epi32(_mm_slli_epi32(c_d, 5), 21);

        c = _mm_add_epi32(c, _mm_srli_epi32(c, 7));
        // a * ((256 - c) << lshift) + b * (c << lshift): every value fits in 16 bits
        __m128i weights =
            _mm_or_si128(_mm_sub_epi32(_mm_set1_epi32(256), c), _mm_slli_epi32(c, 16));
        weights = _mm_mullo_epi16(weights, load(lanes.lmul));
        __m128i temp = _mm_madd_epi16(ab, weights);
        temp = _mm_add_epi32(temp, load(lanes.round));

        // sub ? -(temp >> 8) : temp >> 8, as (t ^ sub) - sub with sub = 0 or -1
        const __m128i sub = load(lanes.sub);
        const __m128i t = _mm_sub_epi32(_mm_xor_si128(_mm_srai_epi32(temp, 8), sub), sub);

        // (d + bias) << lshift, which fits in 16 bits
        __m128i db = _mm_add_epi32(d, load(lanes.bias));
        db = _mm_mullo_epi16(db, load(lanes.lmul_lo));
        db = _mm_srai_epi32(_mm_slli_epi32(db, 16), 16);

        __m128i result = _mm_add_epi32(db, t);
        const __m128i rshift = load(lanes.rshift);
        result = _mm_or_si128(_mm_andnot_si128(rshift, result),
                              _mm_and_si128(rshift, _mm_srai_epi32(result, 1)));
        // truncate to s16, then clamp
        result = _mm_srai_epi32(_mm_slli_epi32(result, 16), 16);
        __m128i result16 = _mm_packs_epi32(result, result);
        result16 = _mm_max_epi16(_mm_min_epi16(result16, load(lanes.hi)), load(lanes.lo));
        if (stage.color.dest == stage.alpha.dest)
        {
          // Lanes 0-3 are alpha, blue, green, red, just like TevColor.
          _mm_storel_epi64(reinterpret_cast<__m128i*>(&Reg[stage.color.dest]), result16);
          continue;
        }
        alignas(16) s16 out[8];
        _mm_store_si128(reinterpret_cast<__m128i*>(out), result16);

        TevColor& cdest = Reg[stage.color.dest];
        cdest.b = out[1];
        cdest.g = out[2];
        cdest.r = out[3];
        Reg[stage.alpha.dest].a = out[0];
        continue;
      }
#else
      const TevColorRef& ca = *stage.color_in[0];
      const TevColorRef& cb = *stage.color_in[1];
      const TevColorRef& cc_ = *stage.color_in[2];
      const TevColorRef& cd = *stage.color_in[3];
      const s32 in_r[4] = {ca.r, cb.r, cc_.r, cd.r};
      const s32 in_g[4] = {ca.g, cb.g, cc_.g, cd.g};
      const s32 in_b[4] = {ca.b, cb.b, cc_.b, cd.b};
      const s32 in_a[4] = {*stage.alpha_in[0], *stage.alpha_in[1], *stage.alpha_in[2],
                           *stage.alpha_in[3]};

      const CombinerProgram& cp = stage.color;
      const s16 b = CombineChannel(in_b[0], in_b[1], in_b[2], in_b[3], cp.sub, cp.lshift, cp.rshift,
                                   cp.bias, cp.round);
      const s16 g = CombineChannel(in_g[0], in_g[1], in_g[2], in_g[3], cp.sub, cp.lshift, cp.rshift,
                                   cp.bias, cp.round);
      const s16 r = CombineChannel(in_r[0], in_r[1], in_r[2], in_r[3], cp.sub, cp.lshift, cp.rshift,
                                   cp.bias, cp.round);
      TevColor& cdest = Reg[cp.dest];
      if (cp.clamp)
      {
        cdest.b = Clamp255(b);
        cdest.g = Clamp255(g);
        cdest.r = Clamp255(r);
      }
      else
      {
        cdest.b = Clamp1024(b);
        cdest.g = Clamp1024(g);
        cdest.r = Clamp1024(r);
      }

      const CombinerProgram& ap = stage.alpha;
      const s16 a = CombineChannel(in_a[0], in_a[1], in_a[2], in_a[3], ap.sub, ap.lshift, ap.rshift,
                                   ap.bias, ap.round);
      Reg[ap.dest].a = ap.clamp ? Clamp255(a) : Clamp1024(a);
      continue;
#endif
    }

    // combine inputs
    InputRegType inputs[4];
    {
      const TevColorRef& ca = *stage.color_in[0];
      const TevColorRef& cb = *stage.color_in[1];
      const TevColorRef& cc_ = *stage.color_in[2];
      const TevColorRef& cd = *stage.color_in[3];
      inputs[BLU_C].a = ca.b;
      inputs[BLU_C].b = cb.b;
      inputs[BLU_C].c = cc_.b;
      inputs[BLU_C].d = cd.b;
      inputs[GRN_C].a = ca.g;
      inputs[GRN_C].b = cb.g;
      inputs[GRN_C].c = cc_.g;
      inputs[GRN_C].d = cd.g;
      inputs[RED_C].a = ca.r;
      inputs[RED_C].b = cb.r;
      inputs[RED_C].c = cc_.r;
      inputs[RED_C].d = cd.r;
      inputs[ALP_C].a = *stage.alpha_in[0];
      inputs[ALP_C].b = *stage.alpha_in[1];
      inputs[ALP_C].c = *stage.alpha_in[2];
      inputs[ALP_C].d = *stage.alpha_in[3];
    }

    const CombinerProgram& cp = stage.color;
    if (!cp.compare)
    {
      TevColor& dest = Reg[cp.dest];
      for (int i = BLU_C; i <= RED_C; i++)
      {
        const InputRegType& InputReg = inputs[i];

        const u16 c = InputReg.c + (InputReg.c >> 7);

        s32 temp = InputReg.a * (256 - c) + (InputReg.b * c);
        temp <<= cp.lshift;
        temp += cp.round;
        temp >>= 8;
        temp = cp.sub ? -temp : temp;

        s32 result = ((InputReg.d + cp.bias) << cp.lshift) + temp;
        result = result >> cp.rshift;

        dest[i] = result;
      }
    }
    else
    {
      DrawColorCompare(bp.combiners[stageNum].colorC, inputs);
    }

    {
      TevColor& dest = Reg[cp.dest];
      if (cp.clamp)
      {
        dest.r = Clamp255(dest.r);
        dest.g = Clamp255(dest.g);
        dest.b = Clamp255(dest.b);
      }
      else
      {
        dest.r = Clamp1024(dest.r);
        dest.g = Clamp1024(dest.g);
        dest.b = Clamp1024(dest.b);
      }
    }

    const CombinerProgram& ap = stage.alpha;
    if (!ap.compare)
    {
      const InputRegType& InputReg = inputs[ALP_C];

      const u16 c = InputReg.c + (InputReg.c >> 7);

      s32 temp = InputReg.a * (256 - c) + (InputReg.b * c);
      temp <<= ap.lshift;
      temp += ap.round;
      temp >>= 8;
      temp = ap.sub ? -temp : temp;

      s32 result = ((InputReg.d + ap.bias) << ap.lshift) + temp;
      result = result >> ap.rshift;

      Reg[ap.dest].a = result;
    }
    else
    {
      DrawAlphaCompare(bp.combiners[stageNum].alphaC, inputs);
    }

    if (ap.clamp)
      Reg[ap.dest].a = Clamp255(Reg[ap.dest].a);
    else
      Reg[ap.dest].a = Clamp1024(Reg[ap.dest].a);
  }

  // convert to 8 bits per component
  // the results of the last tev stage are put onto the screen,
  // regardless of the used destination register - TODO: Verify!
  const auto& color_index = bp.combiners[bp.genMode.numtevstages].colorC.dest;
  const auto& alpha_index = bp.combiners[bp.genMode.numtevstages].alphaC.dest;
  u8 output[4] = {(u8)Reg[alpha_index].a, (u8)Reg[color_index].b, (u8)Reg[color_index].g,
                  (u8)Reg[color_index].r};

  DrawOutput(bp, output, Position, RawTexColor);
}

// The fog factor for the exponential fog modes, as the original per-pixel code computed it with pow.
// fog is the clamped fog value (0 to 1, or NaN).
static s32 ExpFogIntReference(FogType fsel, float fog)
{
  switch (fsel)
  {
  case FogType::Exp:
    fog = 1.0f - pow(2.0f, -8.0f * fog);
    break;
  case FogType::ExpSq:
    fog = 1.0f - pow(2.0f, -8.0f * fog * fog);
    break;
  case FogType::BackwardsExp:
    fog = 1.0f - fog;
    fog = pow(2.0f, -8.0f * fog);
    break;
  case FogType::BackwardsExpSq:
    fog = 1.0f - fog;
    fog = pow(2.0f, -8.0f * fog * fog);
    break;
  default:
    break;
  }
  return static_cast<s32>((u32)(fog * 256));
}

namespace
{
// ExpFogIntReference has only 257 possible results and is monotonic in fog over [+0, 1], so for each
// exponential mode it is stored as the runs of fog values (as float bits, which order like the
// floats here) that give the same result: a lookup instead of pow per pixel. The runs are found
// with the same pow at startup (on x86-64 Windows, the lookup was checked against pow for every
// float in the range). To find the run quickly, the bits are split into buckets of 2^17 values,
// each of which knows the run its first value is in: the runs after it that start in the bucket
// are then few.
constexpr u32 FOG_ONE_BITS = 0x3f800000;  // 1.0f
constexpr u32 FOG_BUCKET_SHIFT = 17;

struct ExpFogCurve
{
  u32 count = 0;
  // The first bits of each run, then ~0 (so that a run is always followed by a larger start).
  std::array<u32, 258> start{};
  std::array<s32, 258> value{};
  std::array<u16, (FOG_ONE_BITS >> FOG_BUCKET_SHIFT) + 1> bucket_run{};
};

ExpFogCurve BuildExpFogCurve(FogType fsel)
{
  ExpFogCurve curve;
  const auto at = [fsel](u32 bits) { return ExpFogIntReference(fsel, std::bit_cast<float>(bits)); };
  u32 lo = 0;
  while (true)
  {
    const s32 v = at(lo);
    // The last bits in [lo, 1.0f] that still give v.
    u32 good = lo, bad = FOG_ONE_BITS + 1;
    while (bad - good > 1)
    {
      const u32 mid = good + (bad - good) / 2;
      (at(mid) == v ? good : bad) = mid;
    }
    if (curve.count == curve.start.size())  // more runs than results: not monotonic, use pow
      return ExpFogCurve{};
    curve.start[curve.count] = lo;
    curve.value[curve.count] = v;
    curve.count++;
    if (good == FOG_ONE_BITS)
      break;
    lo = good + 1;
  }
  return curve;
}

ExpFogCurve BuildExpFogCurveWithBuckets(FogType fsel)
{
  ExpFogCurve curve = BuildExpFogCurve(fsel);
  if (curve.count == 0 || curve.count == curve.start.size())
    return ExpFogCurve{};
  curve.start[curve.count] = ~u32(0);
  u32 run = 0;
  for (u32 bucket = 0; bucket < curve.bucket_run.size(); bucket++)
  {
    while (curve.start[run + 1] <= bucket << FOG_BUCKET_SHIFT)
      run++;
    curve.bucket_run[bucket] = static_cast<u16>(run);
  }
  return curve;
}

const std::array<ExpFogCurve, 4> s_exp_fog_curves = {
    BuildExpFogCurveWithBuckets(FogType::Exp), BuildExpFogCurveWithBuckets(FogType::ExpSq),
    BuildExpFogCurveWithBuckets(FogType::BackwardsExp),
    BuildExpFogCurveWithBuckets(FogType::BackwardsExpSq)};
}  // namespace

// The fog factor (0 to 256) for a clamped fog value, as ScalarFogInt computes it.
static inline s32 FogInt(FogType fsel, float fog)
{
  const u32 mode = static_cast<u32>(fsel);
  const u32 bits = std::bit_cast<u32>(fog);
  if (mode < 4 || mode > 7)
    return static_cast<s32>((u32)(fog * 256));
  const ExpFogCurve& curve = s_exp_fog_curves[mode - 4];
  if (bits > FOG_ONE_BITS || curve.count == 0)  // -0, NaN, or no table
    return ExpFogIntReference(fsel, fog);
  u32 run = curve.bucket_run[bits >> FOG_BUCKET_SHIFT];
  while (curve.start[run + 1] <= bits)
    run++;
  return curve.value[run];
}

DOLPHIN_FORCE_INLINE s32 Tev::ScalarFogInt(const BPMemory& bp, const s32* position)
{
  float ze;

  if (bp.fog.c_proj_fsel.proj == FogProjection::Perspective)
  {
    // perspective
    // ze = A/(B - (Zs >> B_SHF))
    const s32 denom = bp.fog.b_magnitude - (position[2] >> bp.fog.b_shift);
    // in addition downscale magnitude and zs to 0.24 bits
    ze = (m_fog_a * 16777215.0f) / static_cast<float>(denom);
  }
  else
  {
    // orthographic
    // ze = a*Zs
    // in addition downscale zs to 0.24 bits
    ze = m_fog_a * (static_cast<float>(position[2]) / 16777215.0f);
  }

  if (bp.fogRange.Base.Enabled)
  {
    // The adjustment only depends on x within a batch.
    FogAdjust& adjust = m_fog_adjust[position[0]];
    if (adjust.epoch != m_fog_epoch)
    {
      adjust.factor = CalculateFogAdjust(position[0]);
      adjust.epoch = m_fog_epoch;
    }
    ze *= adjust.factor;  // NOTE: This is basically dividing by a cosine (hidden behind
                          // GXInitFogAdjTable): 1/cos = c/b = sqrt(a^2+b^2)/b
  }

  ze -= m_fog_c;

  // clamp 0 to 1
  const float fog = std::clamp(ze, 0.f, 1.f);
  return FogInt(bp.fog.c_proj_fsel.fsel, fog);
}

DOLPHIN_FORCE_INLINE void Tev::DrawOutput(const BPMemory& bp, u8* output, s32* position,
                                          TevColor raw_tex_color, s32 fog_int)
{
  if (!m_alpha_pass[output[ALP_C]])
    return;

  // z texture
  if (bp.ztex2.op != ZTexOp::Disabled)
  {
    u32 ztex = bp.ztex1.bias;
    switch (bp.ztex2.type)
    {
    case ZTexFormat::U8:
      ztex += raw_tex_color[ALP_C];
      break;
    case ZTexFormat::U16:
      ztex += raw_tex_color[ALP_C] << 8 | raw_tex_color[RED_C];
      break;
    case ZTexFormat::U24:
      ztex += raw_tex_color[RED_C] << 16 | raw_tex_color[GRN_C] << 8 | raw_tex_color[BLU_C];
      break;
    default:
      PanicAlertFmt("Invalid ztex format {}", bp.ztex2.type);
    }

    if (bp.ztex2.op == ZTexOp::Add)
      ztex += position[2];

    position[2] = ztex & 0x00ffffff;
  }

  // fog
  if (bp.fog.c_proj_fsel.fsel != FogType::Off)
  {
    if (fog_int < 0)
      fog_int = ScalarFogInt(bp, position);

    // lerp from output to fog color
    const u32 fogInt = static_cast<u32>(fog_int);
    const u32 invFog = 256 - fogInt;

    output[RED_C] = (output[RED_C] * invFog + fogInt * bp.fog.color.r) >> 8;
    output[GRN_C] = (output[GRN_C] * invFog + fogInt * bp.fog.color.g) >> 8;
    output[BLU_C] = (output[BLU_C] * invFog + fogInt * bp.fog.color.b) >> 8;
  }

  if (bp.GetEmulatedZ() == EmulatedZ::Late)
  {
    // TODO: Check against hw if these values get incremented even if depth testing is disabled
    IncPerfCounterQuadCount(PQ_ZCOMP_INPUT);

    if (!EfbInterface::ZCompare(bp, position[0], position[1], position[2]))
      return;

    IncPerfCounterQuadCount(PQ_ZCOMP_OUTPUT);
  }

  // The GC/Wii GPU rasterizes in 2x2 pixel groups, so bounding box values will be rounded to the
  // extents of these groups, rather than the exact pixel.
  counters.bbox_updated = true;
  counters.bbox_left = std::min(counters.bbox_left, static_cast<u16>(position[0] & ~1));
  counters.bbox_right = std::max(counters.bbox_right, static_cast<u16>(position[0] | 1));
  counters.bbox_top = std::min(counters.bbox_top, static_cast<u16>(position[1] & ~1));
  counters.bbox_bottom = std::max(counters.bbox_bottom, static_cast<u16>(position[1] | 1));

  counters.tev_pixels_out++;
  IncPerfCounterQuadCount(PQ_BLEND_INPUT);

  EfbInterface::BlendTev(bp, position[0], position[1], output);
}

#if defined(_M_X86_64)
void Tev::DrawBlock(const BlockPixels& px)
{
  const BatchState& state = *m_state;
  const BPMemory& bp = state.bp;
  const u32 mask = px.mask;
  counters.tev_pixels_in += static_cast<u32>(std::popcount(mask));

  const __m128i zero = _mm_setzero_si128();
  const __m128i byte_mask = _mm_set1_epi32(0xff);

  // The register file (see BlockFile), one pixel per 32-bit lane.
  __m128i* const file = m_block_file;
  for (int i = 0; i < 16; i++)
    file[BLOCK_REG + i] = m_block_initial[i];

  // Byte i of each lane.
  const auto channel = [&byte_mask](__m128i texels, u32 i) {
    return _mm_and_si128(_mm_srl_epi32(texels, _mm_cvtsi32_si128(static_cast<int>(8 * i))),
                         byte_mask);
  };

  const auto lanes = [](const std::array<s32, 4>& values) {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(values.data()));
  };
  // CombineChannel and the clamp, for 4 pixels: the same integer operations. (The s16 truncation
  // before the clamp never changes the value here: d is at most 11 bits, so the result has at most
  // 14 bits.)
  const auto combine = [&](__m128i a_in, __m128i b_in, __m128i c_in, __m128i d_in,
                           const StageProgram::BlockCombiner& p) {
    const __m128i a = _mm_and_si128(a_in, byte_mask);
    const __m128i b = _mm_and_si128(b_in, byte_mask);
    const __m128i c8 = _mm_and_si128(c_in, byte_mask);
    __m128i d = _mm_srai_epi32(_mm_slli_epi32(d_in, 21), 21);
    const __m128i c = _mm_add_epi32(c8, _mm_srli_epi32(c8, 7));

    // a * (256 - c) + b * c, with every factor in 16 bits
    const __m128i ab = _mm_or_si128(a, _mm_slli_epi32(b, 16));
    const __m128i weights =
        _mm_or_si128(_mm_sub_epi32(_mm_set1_epi32(256), c), _mm_slli_epi32(c, 16));
    __m128i temp = _mm_madd_epi16(ab, weights);
    d = _mm_add_epi32(d, lanes(p.bias));
    if (p.lshift != 0)
    {
      const __m128i lshift = _mm_cvtsi32_si128(p.lshift);
      temp = _mm_sll_epi32(temp, lshift);
      d = _mm_sll_epi32(d, lshift);
    }
    temp = _mm_srai_epi32(_mm_add_epi32(temp, lanes(p.round)), 8);
    __m128i result = p.sub ? _mm_sub_epi32(d, temp) : _mm_add_epi32(d, temp);
    if (p.rshift)
      result = _mm_srai_epi32(result, 1);
    return _mm_min_epi32(_mm_max_epi32(result, lanes(p.lo)), lanes(p.hi));
  };

  const unsigned int num_tev_stages = bp.genMode.numtevstages;
  const bool has_texgens = bp.genMode.numtexgens > 0;
  bool any_tex = false;
  __m128i raw_tex = zero;
  for (unsigned int stageNum = 0; stageNum <= num_tev_stages; stageNum++)
  {
    const StageProgram& stage = m_stages[stageNum];

    if (stage.tex_enable)
    {
      // It seems like the result is always black when no tex coords are enabled (see Draw).
      const __m128i texels =
          has_texgens ?
              TextureSampler::Sample4(state, px.s[stage.texcoord], px.t[stage.texcoord],
                                      TextureLod[stageNum], TextureLinear[stageNum], stage.texmap) :
              zero;
      any_tex = true;
      raw_tex = texels;
      file[BLOCK_TEX + 0] = channel(texels, stage.tex_swap[3]);
      file[BLOCK_TEX + 1] = channel(texels, stage.tex_swap[2]);
      file[BLOCK_TEX + 2] = channel(texels, stage.tex_swap[1]);
      file[BLOCK_TEX + 3] = channel(texels, stage.tex_swap[0]);
    }

    if (stage.ras_chan == RasColorChan::Zero)
    {
      file[BLOCK_RAS + 0] = zero;
      file[BLOCK_RAS + 1] = zero;
      file[BLOCK_RAS + 2] = zero;
      file[BLOCK_RAS + 3] = zero;
    }
    else
    {
      const __m128i* color = px.color[stage.ras_chan == RasColorChan::Color0 ? 0 : 1];
      file[BLOCK_RAS + 0] = color[stage.ras_swap[3]];
      file[BLOCK_RAS + 1] = color[stage.ras_swap[2]];
      file[BLOCK_RAS + 2] = color[stage.ras_swap[1]];
      file[BLOCK_RAS + 3] = color[stage.ras_swap[0]];
    }

    for (u32 i = 0; i < stage.num_block_consts; i++)
      file[BLOCK_CONST + i] = lanes(stage.block_const_lanes[i]);

    // Read every input before writing any register (inputs may alias the destinations).
    const auto& ci = stage.block_color_in;
    const auto& ai = stage.block_alpha_in;
    const StageProgram::BlockCombiner& color_program = stage.block_color;
    const StageProgram::BlockCombiner& alpha_program = stage.block_alpha;
    __m128i alpha, blue, green, red;
    if (!color_program.compare && !alpha_program.compare) [[likely]]
    {
      alpha = combine(file[ai[0]], file[ai[1]], file[ai[2]], file[ai[3]], alpha_program);
      blue = combine(file[ci[0]], file[ci[3]], file[ci[6]], file[ci[9]], color_program);
      green = combine(file[ci[1]], file[ci[4]], file[ci[7]], file[ci[10]], color_program);
      red = combine(file[ci[2]], file[ci[5]], file[ci[8]], file[ci[11]], color_program);
    }
    else
    {
      // DrawColorCompare and DrawAlphaCompare, and the clamp that follows them, for 4 pixels:
      // d + (a > b ? c : 0) or d + (a == b ? c : 0), with 8 bits of a, b and c and 11 bits of d
      // (InputRegType), where a and b are a single channel, or the red, green and blue channels
      // of the color inputs as one number of 16 or 24 bits (at most 24 bits, so that comparing
      // them as signed numbers gives the same).
      const auto low8 = [&](u8 entry) { return _mm_and_si128(file[entry], byte_mask); };
      // What the modes R8, GR16 and BGR24 compare, for color input a (0) or b (1).
      const auto color_key = [&](u32 input, u8 mode) {
        __m128i key = low8(ci[3 * input + 2]);
        if (mode != static_cast<u8>(TevCompareMode::R8))
          key = _mm_or_si128(key, _mm_slli_epi32(low8(ci[3 * input + 1]), 8));
        if (mode == static_cast<u8>(TevCompareMode::BGR24))
          key = _mm_or_si128(key, _mm_slli_epi32(low8(ci[3 * input]), 16));
        return key;
      };
      const auto compare = [&](__m128i a, __m128i b, u8 c_entry, u8 d_entry,
                               const StageProgram::BlockCombiner& p) {
        const __m128i passes = p.compare_gt ? _mm_cmpgt_epi32(a, b) : _mm_cmpeq_epi32(a, b);
        const __m128i d = _mm_srai_epi32(_mm_slli_epi32(file[d_entry], 21), 21);
        const __m128i result = _mm_add_epi32(d, _mm_and_si128(passes, low8(c_entry)));
        return _mm_min_epi32(_mm_max_epi32(result, lanes(p.lo)), lanes(p.hi));
      };

      if (!alpha_program.compare)
      {
        alpha = combine(file[ai[0]], file[ai[1]], file[ai[2]], file[ai[3]], alpha_program);
      }
      else if (alpha_program.compare_mode == static_cast<u8>(TevCompareMode::A8))
      {
        alpha = compare(low8(ai[0]), low8(ai[1]), ai[2], ai[3], alpha_program);
      }
      else
      {
        alpha = compare(color_key(0, alpha_program.compare_mode),
                        color_key(1, alpha_program.compare_mode), ai[2], ai[3], alpha_program);
      }

      if (!color_program.compare)
      {
        blue = combine(file[ci[0]], file[ci[3]], file[ci[6]], file[ci[9]], color_program);
        green = combine(file[ci[1]], file[ci[4]], file[ci[7]], file[ci[10]], color_program);
        red = combine(file[ci[2]], file[ci[5]], file[ci[8]], file[ci[11]], color_program);
      }
      else if (color_program.compare_mode == static_cast<u8>(TevCompareMode::RGB8))
      {
        blue = compare(low8(ci[0]), low8(ci[3]), ci[6], ci[9], color_program);
        green = compare(low8(ci[1]), low8(ci[4]), ci[7], ci[10], color_program);
        red = compare(low8(ci[2]), low8(ci[5]), ci[8], ci[11], color_program);
      }
      else
      {
        const __m128i a = color_key(0, color_program.compare_mode);
        const __m128i b = color_key(1, color_program.compare_mode);
        blue = compare(a, b, ci[6], ci[9], color_program);
        green = compare(a, b, ci[7], ci[10], color_program);
        red = compare(a, b, ci[8], ci[11], color_program);
      }
    }
    const u32 cdest = BLOCK_REG + 4 * static_cast<u32>(stage.color.dest);
    file[cdest + 1] = blue;
    file[cdest + 2] = green;
    file[cdest + 3] = red;
    file[BLOCK_REG + 4 * static_cast<u32>(stage.alpha.dest)] = alpha;
  }

  const StageProgram& last = m_stages[num_tev_stages];
  const u32 cdest = BLOCK_REG + 4 * static_cast<u32>(last.color.dest);
  const u32 adest = BLOCK_REG + 4 * static_cast<u32>(last.alpha.dest);
  const s32* out_a = reinterpret_cast<const s32*>(&file[adest]);
  m_block_raw_tex = raw_tex;

  // The rest of the state that drawing the last pixel with Draw would leave is written when
  // needed (Position is set below).
  m_block_pixels = &px;
  m_block_lane = 31 - std::countl_zero(mask);
  m_block_any_tex = any_tex;
  m_block_texcoord = last.texcoord;
  m_block_colchans = static_cast<u8>(bp.genMode.numcolchans);
  m_block_texgens = static_cast<u8>(bp.genMode.numtexgens);
  m_block_konst = last.konst;

  // What DrawOutput does for each pixel, for all of them at once where the pixels don't depend
  // on each other (each pixel only touches its own place in the EFB). There's no z texture.
  const int last_lane = 31 - std::countl_zero(mask);
  Position[0] = px.x + (last_lane & 1);
  Position[1] = px.y + (last_lane >> 1);
  Position[2] = px.z[last_lane];

  // alpha test
  u32 pass = 0;
  for (u32 m = mask; m != 0; m &= m - 1)
  {
    const int i = std::countr_zero(m);
    if (m_alpha_pass[static_cast<u8>(out_a[i])])
      pass |= 1u << i;
  }
  if (pass == 0)
    return;

  // fog
  alignas(16) u8 output[4][4];
  {
    __m128i a = _mm_and_si128(file[adest], byte_mask);
    __m128i b = _mm_and_si128(file[cdest + 1], byte_mask);
    __m128i g = _mm_and_si128(file[cdest + 2], byte_mask);
    __m128i r = _mm_and_si128(file[cdest + 3], byte_mask);
    if (bp.fog.c_proj_fsel.fsel != FogType::Off)
    {
      s32* const fog_int = m_block_fog;
      if (!BlockFog(px, fog_int))
      {
        for (int i = 0; i < 4; i++)
        {
          const s32 position[3] = {px.x + (i & 1), px.y + (i >> 1), px.z[i]};
          fog_int[i] = ScalarFogInt(bp, position);
        }
      }
      // (output * (256 - fog) + fog * fog color) >> 8, all of it in 32 bits (every factor fits in
      // 16 bits: fog is 0 to 256)
      const __m128i fog = _mm_load_si128(reinterpret_cast<const __m128i*>(fog_int));
      const __m128i weights =
          _mm_or_si128(_mm_sub_epi32(_mm_set1_epi32(256), fog), _mm_slli_epi32(fog, 16));
      // (ScalarFogInt gives values outside that range only for NaN: then do it in 32 bits.)
      const bool fog_in_range =
          _mm_movemask_epi8(
              _mm_cmpgt_epi32(_mm_min_epu32(fog, _mm_set1_epi32(257)), _mm_set1_epi32(256))) == 0;
      const auto lerp = [&](__m128i value, u32 fog_color) {
        __m128i sum;
        if (fog_in_range) [[likely]]
        {
          sum = _mm_madd_epi16(
              _mm_or_si128(value, _mm_set1_epi32(static_cast<s32>(fog_color << 16))), weights);
        }
        else
        {
          sum = _mm_add_epi32(_mm_mullo_epi32(value, _mm_sub_epi32(_mm_set1_epi32(256), fog)),
                              _mm_mullo_epi32(fog, _mm_set1_epi32(static_cast<s32>(fog_color))));
        }
        return _mm_and_si128(_mm_srli_epi32(sum, 8), byte_mask);
      };
      r = lerp(r, bp.fog.color.r);
      g = lerp(g, bp.fog.color.g);
      b = lerp(b, bp.fog.color.b);
    }
    // bytes a, b, g, r of each pixel
    const __m128i packed = _mm_or_si128(_mm_or_si128(a, _mm_slli_epi32(b, 8)),
                                        _mm_or_si128(_mm_slli_epi32(g, 16), _mm_slli_epi32(r, 24)));
    _mm_store_si128(reinterpret_cast<__m128i*>(output), packed);
  }

  if (bp.GetEmulatedZ() == EmulatedZ::Late)
  {
    // TODO: Check against hw if these values get incremented even if depth testing is disabled
    counters.perf_quad_calls[PQ_ZCOMP_INPUT] += static_cast<u32>(std::popcount(pass));
    pass =
        EfbInterface::ZCompareBlock(bp, static_cast<u16>(px.x), static_cast<u16>(px.y), px.z, pass);
    if (pass == 0)
      return;
    counters.perf_quad_calls[PQ_ZCOMP_OUTPUT] += static_cast<u32>(std::popcount(pass));
  }

  // The GC/Wii GPU rasterizes in 2x2 pixel groups, so bounding box values will be rounded to the
  // extents of these groups, rather than the exact pixel (which for a block at even x and y are
  // the same for all of its pixels).
  counters.bbox_updated = true;
  counters.bbox_left = std::min(counters.bbox_left, static_cast<u16>(px.x & ~1));
  counters.bbox_right = std::max(counters.bbox_right, static_cast<u16>(px.x | 1));
  counters.bbox_top = std::min(counters.bbox_top, static_cast<u16>(px.y & ~1));
  counters.bbox_bottom = std::max(counters.bbox_bottom, static_cast<u16>(px.y | 1));

  const u32 passed = static_cast<u32>(std::popcount(pass));
  counters.tev_pixels_out += passed;
  counters.perf_quad_calls[PQ_BLEND_INPUT] += passed;

  EfbInterface::BlendTevBlock(bp, static_cast<u16>(px.x), static_cast<u16>(px.y), output, pass);
}

bool Tev::SameCarryState(const Tev& other) const
{
  const auto same = [](const auto& a, const auto& b) {
    static_assert(sizeof(a) == sizeof(b));
    return std::memcmp(&a, &b, sizeof(a)) == 0;
  };
  return same(Reg, other.Reg) && same(RawTexColor, other.RawTexColor) &&
         same(TexColor, other.TexColor) && same(RasColor, other.RasColor) &&
         same(StageKonst, other.StageKonst) && AlphaBump == other.AlphaBump &&
         TexCoord.s == other.TexCoord.s && TexCoord.t == other.TexCoord.t &&
         same(Position, other.Position) && same(Color, other.Color) &&
         std::equal(std::begin(Uv), std::end(Uv), std::begin(other.Uv),
                    [](const TextureCoordinateType& a, const TextureCoordinateType& b) {
                      return a.s == b.s && a.t == b.t;
                    });
}

bool Tev::BlockFog(const BlockPixels& px, s32* fog_int)
{
  const BPMemory& bp = m_state->bp;
  const FogType fsel = bp.fog.c_proj_fsel.fsel;

  const __m128i z = _mm_loadu_si128(reinterpret_cast<const __m128i*>(px.z));
  __m128 ze;
  if (bp.fog.c_proj_fsel.proj == FogProjection::Perspective)
  {
    // Same operations as DrawOutput: denom = b_magnitude - (z >> b_shift), with the u32
    // subtraction wrapping as it does there.
    if (bp.fog.b_shift >= 32)
      return false;
    const __m128i denom = _mm_sub_epi32(_mm_set1_epi32(static_cast<s32>(bp.fog.b_magnitude)),
                                        _mm_sra_epi32(z, _mm_cvtsi32_si128(bp.fog.b_shift)));
    ze = _mm_div_ps(_mm_set1_ps(m_fog_a * 16777215.0f), _mm_cvtepi32_ps(denom));
  }
  else
  {
    ze = _mm_mul_ps(_mm_set1_ps(m_fog_a), _mm_div_ps(_mm_cvtepi32_ps(z), _mm_set1_ps(16777215.0f)));
  }

  if (bp.fogRange.Base.Enabled)
  {
    float factor[2];
    for (int i = 0; i < 2; i++)
    {
      FogAdjust& adjust = m_fog_adjust[px.x + i];
      if (adjust.epoch != m_fog_epoch)
      {
        adjust.factor = CalculateFogAdjust(px.x + i);
        adjust.epoch = m_fog_epoch;
      }
      factor[i] = adjust.factor;
    }
    ze = _mm_mul_ps(ze, _mm_setr_ps(factor[0], factor[1], factor[0], factor[1]));
  }

  ze = _mm_sub_ps(ze, _mm_set1_ps(m_fog_c));
  // NaN would go through std::clamp; leave that to DrawOutput.
  if (_mm_movemask_ps(_mm_cmpunord_ps(ze, ze)) != 0)
    return false;
  const __m128 fog = _mm_min_ps(_mm_max_ps(ze, _mm_setzero_ps()), _mm_set1_ps(1.0f));
  if (static_cast<u32>(fsel) < 4)  // linear fog (and the invalid modes, which act like it)
  {
    _mm_store_si128(reinterpret_cast<__m128i*>(fog_int),
                    _mm_cvttps_epi32(_mm_mul_ps(fog, _mm_set1_ps(256.0f))));
    return true;
  }
  alignas(16) float fog_value[4];
  _mm_store_ps(fog_value, fog);
  for (int i = 0; i < 4; i++)
    fog_int[i] = FogInt(fsel, fog_value[i]);
  return true;
}

void Tev::ApplyBlockState(const Tev& src)
{
  const int lane = src.m_block_lane;
  const BlockPixels& px = *src.m_block_pixels;
  const auto value = [lane](const __m128i& v) { return reinterpret_cast<const s32*>(&v)[lane]; };
  const auto file_color = [&](u32 entry) {
    return TevColor(static_cast<s16>(value(src.m_block_file[entry])),
                    static_cast<s16>(value(src.m_block_file[entry + 1])),
                    static_cast<s16>(value(src.m_block_file[entry + 2])),
                    static_cast<s16>(value(src.m_block_file[entry + 3])));
  };
  for (u32 i = 0; i < 4; i++)
    Reg.data()[i] = file_color(BLOCK_REG + 4 * i);
  if (src.m_block_any_tex)
  {
    const u32 texel = static_cast<u32>(value(src.m_block_raw_tex));
    RawTexColor = TevColor(static_cast<s16>(texel >> 24), static_cast<s16>((texel >> 16) & 0xff),
                           static_cast<s16>((texel >> 8) & 0xff), static_cast<s16>(texel & 0xff));
    TexColor = file_color(BLOCK_TEX);
  }
  RasColor = file_color(BLOCK_RAS);
  StageKonst = src.m_block_konst;
  AlphaBump = 0;
  TexCoord.s = value(px.s[src.m_block_texcoord]);
  TexCoord.t = value(px.t[src.m_block_texcoord]);
  for (u32 i = 0; i < src.m_block_colchans; i++)
  {
    for (int comp = 0; comp < 4; comp++)
      Color[i][comp] = static_cast<u8>(value(px.color[i][comp]));
  }
  for (u32 i = 0; i < src.m_block_texgens; i++)
  {
    Uv[i].s = value(px.s[i]);
    Uv[i].t = value(px.t[i]);
  }
}
#endif

void Tev::CopyCarryStateFrom(const Tev& other)
{
  Reg = other.Reg;
  RawTexColor = other.RawTexColor;
  TexColor = other.TexColor;
  RasColor = other.RasColor;
  StageKonst = other.StageKonst;
  AlphaBump = other.AlphaBump;
  std::memcpy(IndirectTex, other.IndirectTex, sizeof(IndirectTex));
  TexCoord = other.TexCoord;
  std::memcpy(Position, other.Position, sizeof(Position));
  std::memcpy(Color, other.Color, sizeof(Color));
  std::memcpy(Uv, other.Uv, sizeof(Uv));
#if defined(_M_X86_64)
  // The state that other's last block left (see DrawBlock), over the state copied above.
  m_block_pixels = nullptr;
  if (other.m_block_pixels)
    ApplyBlockState(other);
#endif
}

void Tev::SetBatchState(const BatchState& state)
{
#if defined(_M_X86_64)
  if (m_block_pixels)
  {
    ApplyBlockState(*this);
    m_block_pixels = nullptr;
  }
#endif
  m_state = &state;
  for (int i = 0; i < 4; i++)
  {
    KonstantColors[i].r = state.kcolors[i][0];
    KonstantColors[i].g = state.kcolors[i][1];
    KonstantColors[i].b = state.kcolors[i][2];
    KonstantColors[i].a = state.kcolors[i][3];
    m_initial_regs[i].r = state.colors[i][0];
    m_initial_regs[i].g = state.colors[i][1];
    m_initial_regs[i].b = state.colors[i][2];
    m_initial_regs[i].a = state.colors[i][3];
#if defined(_M_X86_64)
    m_block_initial[4 * i + 0] = _mm_set1_epi32(m_initial_regs[i].a);
    m_block_initial[4 * i + 1] = _mm_set1_epi32(m_initial_regs[i].b);
    m_block_initial[4 * i + 2] = _mm_set1_epi32(m_initial_regs[i].g);
    m_block_initial[4 * i + 3] = _mm_set1_epi32(m_initial_regs[i].r);
#endif
  }
  const u32 alpha_test_key = state.bp.alpha_test.hex & 0x00ffffff;
  if (alpha_test_key != m_alpha_test_key)
  {
    m_alpha_test_key = alpha_test_key;
    for (int alpha = 0; alpha < 256; alpha++)
      m_alpha_pass[alpha] = TevAlphaTest(state.bp, alpha);
  }
  m_fog_a = state.bp.fog.GetA();
  m_fog_c = state.bp.fog.GetC();
  // Compared and copied as bytes, padding included (zeroed here).
  FogAdjustInputs fog_inputs;
  std::memset(&fog_inputs, 0, sizeof(fog_inputs));
  std::memcpy(&fog_inputs.range, &state.bp.fogRange, sizeof(fog_inputs.range));
  fog_inputs.viewport_wd = state.viewport_wd;
  fog_inputs.float_control = state.float_control;
  if (m_fog_epoch == 0 || std::memcmp(&fog_inputs, &m_fog_adjust_inputs, sizeof(fog_inputs)) != 0)
  {
    std::memcpy(&m_fog_adjust_inputs, &fog_inputs, sizeof(fog_inputs));
    if (++m_fog_epoch == 0)
    {
      // Start over, so that no entry looks valid by accident.
      m_fog_adjust = {};
      m_fog_epoch = 1;
    }
  }
  BuildStagePrograms();
}

void Tev::BuildStagePrograms()
{
  const BPMemory& bp = m_state->bp;

  // DrawBlock handles batches without indirect stages, bump alpha and z textures, where no stage
  // reads the texture color before a stage has sampled a texture.
  bool blocks_ok = false;
#if defined(_M_X86_64)
  // DOLPHIN_SW_BLOCKS=0 turns DrawBlock off (for comparisons).
  static const bool s_blocks_enabled = [] {
    const char* env = std::getenv("DOLPHIN_SW_BLOCKS");
    return !(env && env[0] == '0');
  }();
  blocks_ok = s_blocks_enabled && cpu_info.bSSE4_1 && bp.genMode.numindstages == 0 &&
              bp.ztex2.op == ZTexOp::Disabled;
#endif
  bool tex_sampled = false;

  for (unsigned int stageNum = 0; stageNum <= bp.genMode.numtevstages; stageNum++)
  {
    StageProgram& stage = m_stages[stageNum];

    const int stageNum2 = stageNum >> 1;
    const int stageOdd = stageNum & 1;
    const TwoTevStageOrders& order = bp.tevorders[stageNum2];
    const TevStageCombiner::ColorCombiner& cc = bp.combiners[stageNum].colorC;
    const TevStageCombiner::AlphaCombiner& ac = bp.combiners[stageNum].alphaC;

    u32 texcoordSel = order.getTexCoord(stageOdd);
    // Quirk: when the tex coord is not less than the number of tex gens (i.e. the tex coord does
    // not exist), then tex coord 0 is used (though sometimes glitchy effects happen on console).
    if (texcoordSel >= bp.genMode.numtexgens)
      texcoordSel = 0;
    stage.texcoord = static_cast<u8>(texcoordSel);
    stage.texmap = static_cast<u8>(order.getTexMap(stageOdd));
    stage.tex_enable = order.getEnable(stageOdd);

    // lb_utclod (bit 19) only affects LOD calculation, not Indirect().
    stage.indirect_trivial = (bp.tevind[stageNum].hex & ~(1u << 19)) == 0;

    const auto& tex_swap = bp.tevksel.GetSwapTable(ac.tswap);
    stage.tex_swap = {u8(tex_swap[ColorChannel::Red]), u8(tex_swap[ColorChannel::Green]),
                      u8(tex_swap[ColorChannel::Blue]), u8(tex_swap[ColorChannel::Alpha])};
    const auto& ras_swap = bp.tevksel.GetSwapTable(ac.rswap);
    stage.ras_swap = {u8(ras_swap[ColorChannel::Red]), u8(ras_swap[ColorChannel::Green]),
                      u8(ras_swap[ColorChannel::Blue]), u8(ras_swap[ColorChannel::Alpha])};
    stage.ras_chan = order.getColorChan(stageOdd);

    stage.konst_color = &m_KonstLUT[bp.tevksel.GetKonstColor(stageNum)];
    stage.konst_alpha = &m_KonstLUT[bp.tevksel.GetKonstAlpha(stageNum)].a;

    stage.color_in = {&m_ColorInputLUT[cc.a], &m_ColorInputLUT[cc.b], &m_ColorInputLUT[cc.c],
                      &m_ColorInputLUT[cc.d]};
    stage.alpha_in = {&m_AlphaInputLUT[ac.a].a, &m_AlphaInputLUT[ac.b].a, &m_AlphaInputLUT[ac.c].a,
                      &m_AlphaInputLUT[ac.d].a};
    stage.konst = TevColor(*stage.konst_alpha, stage.konst_color->b, stage.konst_color->g,
                           stage.konst_color->r);

    static_assert(offsetof(TevColor, a) == 0 && offsetof(TevColor, b) == 2 &&
                  offsetof(TevColor, g) == 4 && offsetof(TevColor, r) == 6 &&
                  sizeof(TevColor) == 8);
    stage.color_broadcast = 0;
    for (int i = 0; i < 4; i++)
    {
      const TevColorRef& ref = *stage.color_in[i];
      if (&ref.r == &ref.g)
      {
        stage.color_src[i] = &ref.r;
        stage.color_broadcast |= 1 << i;
      }
      else
      {
        // The channels of a TevColor, starting with alpha.
        const s16* color = reinterpret_cast<const s16*>(reinterpret_cast<const char*>(&ref.r) -
                                                        offsetof(TevColor, r));
        ASSERT(&ref.b == color + 1 && &ref.g == color + 2 && &ref.r == color + 3);
        stage.color_src[i] = color;
      }
    }

    stage.color.compare = cc.bias == TevBias::Compare;
    stage.color.sub = cc.op == TevOp::Sub;
    stage.color.clamp = cc.clamp;
    stage.color.dest = cc.dest;
    if (!stage.color.compare)
    {
      stage.color.lshift = s_ScaleLShiftLUT[cc.scale];
      stage.color.rshift = s_ScaleRShiftLUT[cc.scale];
      stage.color.bias = s_BiasLUT[cc.bias];
      stage.color.round = (cc.scale == TevScale::Divide2) ? 0 : (cc.op == TevOp::Sub) ? 127 : 128;
    }

    stage.alpha.compare = ac.bias == TevBias::Compare;
    stage.alpha.sub = ac.op == TevOp::Sub;
    stage.alpha.clamp = ac.clamp;
    stage.alpha.dest = ac.dest;
    if (!stage.alpha.compare)
    {
      stage.alpha.lshift = s_ScaleLShiftLUT[ac.scale];
      stage.alpha.rshift = s_ScaleRShiftLUT[ac.scale];
      stage.alpha.bias = s_BiasLUT[ac.bias];
      stage.alpha.round = (ac.scale == TevScale::Divide2) ? 0 : (ac.op == TevOp::Sub) ? 127 : 128;
    }

    if (!stage.color.compare && !stage.alpha.compare)
    {
      StageProgram::Lanes& lanes = stage.lanes;
      lanes = {};
      for (int lane = 0; lane < 4; lane++)
      {
        const bool is_alpha = lane == 0;
        const CombinerProgram& p = is_alpha ? stage.alpha : stage.color;
        const u16 lmul = static_cast<u16>(1 << p.lshift);
        lanes.lmul[2 * lane] = lmul;
        lanes.lmul[2 * lane + 1] = lmul;
        lanes.lmul_lo[2 * lane] = lmul;
        lanes.round[lane] = p.round;
        lanes.bias[lane] = p.bias;
        lanes.sub[lane] = p.sub ? -1 : 0;
        lanes.rshift[lane] = p.rshift ? -1 : 0;
        lanes.lo[lane] = p.clamp ? 0 : -1024;
        lanes.hi[lane] = p.clamp ? 255 : 1023;
      }
    }

    // The DrawBlock program.
    stage.num_block_consts = 0;
    const auto block_const = [&stage](s16 value) -> u8 {
      for (u32 i = 0; i < stage.num_block_consts; i++)
      {
        if (stage.block_consts[i] == value)
          return static_cast<u8>(BLOCK_CONST + i);
      }
      stage.block_consts[stage.num_block_consts] = value;
      return static_cast<u8>(BLOCK_CONST + stage.num_block_consts++);
    };
    bool reads_tex = false;
    const std::array<TevColorArg, 4> color_args{cc.a, cc.b, cc.c, cc.d};
    for (int i = 0; i < 4; i++)
    {
      const TevColorArg arg = color_args[i];
      const u32 value = static_cast<u32>(arg);
      // channels blue, green, red (file entries a, b, g, r)
      for (u32 ch = 0; ch < 3; ch++)
      {
        u8 entry;
        if (value < 8)
          entry = static_cast<u8>(BLOCK_REG + 4 * (value >> 1) + ((value & 1) ? 0 : ch + 1));
        else if (arg == TevColorArg::TexColor)
          entry = static_cast<u8>(BLOCK_TEX + ch + 1);
        else if (arg == TevColorArg::TexAlpha)
          entry = BLOCK_TEX;
        else if (arg == TevColorArg::RasColor)
          entry = static_cast<u8>(BLOCK_RAS + ch + 1);
        else if (arg == TevColorArg::RasAlpha)
          entry = BLOCK_RAS;
        else if (arg == TevColorArg::One)
          entry = block_const(V1);
        else if (arg == TevColorArg::Half)
          entry = block_const(V1_2);
        else if (arg == TevColorArg::Konst)
          entry = block_const(ch == 0 ? stage.konst.b : ch == 1 ? stage.konst.g : stage.konst.r);
        else
          entry = block_const(V0);
        stage.block_color_in[3 * i + ch] = entry;
      }
      reads_tex |= arg == TevColorArg::TexColor || arg == TevColorArg::TexAlpha;
    }
    const std::array<TevAlphaArg, 4> alpha_args{ac.a, ac.b, ac.c, ac.d};
    for (int i = 0; i < 4; i++)
    {
      const TevAlphaArg arg = alpha_args[i];
      const u32 value = static_cast<u32>(arg);
      u8 entry;
      if (value < 4)
        entry = static_cast<u8>(BLOCK_REG + 4 * value);
      else if (arg == TevAlphaArg::TexAlpha)
        entry = BLOCK_TEX;
      else if (arg == TevAlphaArg::RasAlpha)
        entry = BLOCK_RAS;
      else if (arg == TevAlphaArg::Konst)
        entry = block_const(stage.konst.a);
      else
        entry = block_const(V0);
      stage.block_alpha_in[i] = entry;
      reads_tex |= arg == TevAlphaArg::TexAlpha;
    }
    for (u32 i = 0; i < stage.num_block_consts; i++)
      stage.block_const_lanes[i].fill(stage.block_consts[i]);
    // (In compare mode the scale and op fields mean something else, and p's bias, shifts and
    // rounding are left over from an earlier batch: see above.)
    const auto block_combiner = [](const CombinerProgram& p, bool compare_gt, u32 compare_mode,
                                   StageProgram::BlockCombiner* out) {
      out->round.fill(p.compare ? 0 : p.round);
      out->bias.fill(p.compare ? 0 : p.bias);
      out->lo.fill(p.clamp ? 0 : -1024);
      out->hi.fill(p.clamp ? 255 : 1023);
      out->lshift = p.compare ? 0 : p.lshift;
      out->rshift = !p.compare && p.rshift != 0;
      out->sub = !p.compare && p.sub;
      out->compare = p.compare;
      out->compare_gt = p.compare && compare_gt;
      out->compare_mode = p.compare ? static_cast<u8>(compare_mode) : 0;
    };
    block_combiner(stage.color, cc.comparison == TevComparison::GT,
                   static_cast<u32>(cc.compare_mode.Value()), &stage.block_color);
    block_combiner(stage.alpha, ac.comparison == TevComparison::GT,
                   static_cast<u32>(ac.compare_mode.Value()), &stage.block_alpha);

    if (stage.tex_enable)
    {
      tex_sampled = true;
      const TexMode0& tm0 = bp.tex.GetUnit(stage.texmap).texMode0;
      if (static_cast<u32>(tm0.wrap_s.Value()) > static_cast<u32>(WrapMode::Mirror) ||
          static_cast<u32>(tm0.wrap_t.Value()) > static_cast<u32>(WrapMode::Mirror))
      {
        blocks_ok = false;
      }
    }
    if (!stage.indirect_trivial || (reads_tex && !tex_sampled) ||
        (stage.ras_chan != RasColorChan::Color0 && stage.ras_chan != RasColorChan::Color1 &&
         stage.ras_chan != RasColorChan::Zero))
    {
      blocks_ok = false;
    }
  }
  m_blocks_ok = blocks_ok;
}
