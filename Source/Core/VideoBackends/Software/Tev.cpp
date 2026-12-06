// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/Tev.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

#include "Common/Assert.h"
#include "Common/CommonTypes.h"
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
template <bool is_alpha>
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
  if constexpr (is_alpha)
  {
    temp = sub ? (-temp >> 8) : (temp >> 8);
  }
  else
  {
    temp >>= 8;
    temp = sub ? -temp : temp;
  }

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
  const float offset =
      (x - (static_cast<s32>(bp.fogRange.Base.Center.Value()) - 342)) /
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
        __m128i weights = _mm_or_si128(_mm_sub_epi32(_mm_set1_epi32(256), c), _mm_slli_epi32(c, 16));
        weights = _mm_mullo_epi16(weights, load(lanes.lmul));
        __m128i temp = _mm_madd_epi16(ab, weights);
        temp = _mm_add_epi32(temp, load(lanes.round));

        // color: sub ? -(temp >> 8) : temp >> 8; alpha: sub ? (-temp >> 8) : temp >> 8
        const __m128i t1 = _mm_srai_epi32(temp, 8);
        const __m128i t2 = _mm_srai_epi32(_mm_sub_epi32(zero, temp), 8);
        const __m128i color_sub = load(lanes.color_sub);
        const __m128i alpha_sub = load(lanes.alpha_sub);
        const __m128i t =
            _mm_or_si128(_mm_andnot_si128(_mm_or_si128(color_sub, alpha_sub), t1),
                         _mm_or_si128(_mm_and_si128(color_sub, _mm_sub_epi32(zero, t1)),
                                      _mm_and_si128(alpha_sub, t2)));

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
      const s16 b = CombineChannel<false>(in_b[0], in_b[1], in_b[2], in_b[3], cp.sub, cp.lshift,
                                          cp.rshift, cp.bias, cp.round);
      const s16 g = CombineChannel<false>(in_g[0], in_g[1], in_g[2], in_g[3], cp.sub, cp.lshift,
                                          cp.rshift, cp.bias, cp.round);
      const s16 r = CombineChannel<false>(in_r[0], in_r[1], in_r[2], in_r[3], cp.sub, cp.lshift,
                                          cp.rshift, cp.bias, cp.round);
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
      const s16 a = CombineChannel<true>(in_a[0], in_a[1], in_a[2], in_a[3], ap.sub, ap.lshift,
                                         ap.rshift, ap.bias, ap.round);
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
      temp = ap.sub ? (-temp >> 8) : (temp >> 8);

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

  if (!m_alpha_pass[output[ALP_C]])
    return;

  // z texture
  if (bp.ztex2.op != ZTexOp::Disabled)
  {
    u32 ztex = bp.ztex1.bias;
    switch (bp.ztex2.type)
    {
    case ZTexFormat::U8:
      ztex += RawTexColor[ALP_C];
      break;
    case ZTexFormat::U16:
      ztex += RawTexColor[ALP_C] << 8 | RawTexColor[RED_C];
      break;
    case ZTexFormat::U24:
      ztex += RawTexColor[RED_C] << 16 | RawTexColor[GRN_C] << 8 | RawTexColor[BLU_C];
      break;
    default:
      PanicAlertFmt("Invalid ztex format {}", bp.ztex2.type);
    }

    if (bp.ztex2.op == ZTexOp::Add)
      ztex += Position[2];

    Position[2] = ztex & 0x00ffffff;
  }

  // fog
  if (bp.fog.c_proj_fsel.fsel != FogType::Off)
  {
    float ze;

    if (bp.fog.c_proj_fsel.proj == FogProjection::Perspective)
    {
      // perspective
      // ze = A/(B - (Zs >> B_SHF))
      const s32 denom = bp.fog.b_magnitude - (Position[2] >> bp.fog.b_shift);
      // in addition downscale magnitude and zs to 0.24 bits
      ze = (m_fog_a * 16777215.0f) / static_cast<float>(denom);
    }
    else
    {
      // orthographic
      // ze = a*Zs
      // in addition downscale zs to 0.24 bits
      ze = m_fog_a * (static_cast<float>(Position[2]) / 16777215.0f);
    }

    if (bp.fogRange.Base.Enabled)
    {
      // The adjustment only depends on x within a batch.
      FogAdjust& adjust = m_fog_adjust[Position[0]];
      if (adjust.epoch != m_fog_epoch)
      {
        adjust.factor = CalculateFogAdjust(Position[0]);
        adjust.epoch = m_fog_epoch;
      }
      ze *= adjust.factor;  // NOTE: This is basically dividing by a cosine (hidden behind
                            // GXInitFogAdjTable): 1/cos = c/b = sqrt(a^2+b^2)/b
    }

    ze -= m_fog_c;

    // clamp 0 to 1
    float fog = std::clamp(ze, 0.f, 1.f);

    switch (bp.fog.c_proj_fsel.fsel)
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

    // lerp from output to fog color
    const u32 fogInt = (u32)(fog * 256);
    const u32 invFog = 256 - fogInt;

    output[RED_C] = (output[RED_C] * invFog + fogInt * bp.fog.color.r) >> 8;
    output[GRN_C] = (output[GRN_C] * invFog + fogInt * bp.fog.color.g) >> 8;
    output[BLU_C] = (output[BLU_C] * invFog + fogInt * bp.fog.color.b) >> 8;
  }

  if (bp.GetEmulatedZ() == EmulatedZ::Late)
  {
    // TODO: Check against hw if these values get incremented even if depth testing is disabled
    IncPerfCounterQuadCount(PQ_ZCOMP_INPUT);

    if (!EfbInterface::ZCompare(bp, Position[0], Position[1], Position[2]))
      return;

    IncPerfCounterQuadCount(PQ_ZCOMP_OUTPUT);
  }

  // The GC/Wii GPU rasterizes in 2x2 pixel groups, so bounding box values will be rounded to the
  // extents of these groups, rather than the exact pixel.
  counters.bbox_updated = true;
  counters.bbox_left = std::min(counters.bbox_left, static_cast<u16>(Position[0] & ~1));
  counters.bbox_right = std::max(counters.bbox_right, static_cast<u16>(Position[0] | 1));
  counters.bbox_top = std::min(counters.bbox_top, static_cast<u16>(Position[1] & ~1));
  counters.bbox_bottom = std::max(counters.bbox_bottom, static_cast<u16>(Position[1] | 1));

  counters.tev_pixels_out++;
  IncPerfCounterQuadCount(PQ_BLEND_INPUT);

  EfbInterface::BlendTev(bp, Position[0], Position[1], output);
}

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
  std::memcpy(IndirectLod, other.IndirectLod, sizeof(IndirectLod));
  std::memcpy(IndirectLinear, other.IndirectLinear, sizeof(IndirectLinear));
  std::memcpy(TextureLod, other.TextureLod, sizeof(TextureLod));
  std::memcpy(TextureLinear, other.TextureLinear, sizeof(TextureLinear));
}

void Tev::SetBatchState(const BatchState& state)
{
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
  if (m_fog_epoch == 0 ||
      std::memcmp(&fog_inputs, &m_fog_adjust_inputs, sizeof(fog_inputs)) != 0)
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
    stage.alpha_in = {&m_AlphaInputLUT[ac.a].a, &m_AlphaInputLUT[ac.b].a,
                      &m_AlphaInputLUT[ac.c].a, &m_AlphaInputLUT[ac.d].a};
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
        lanes.color_sub[lane] = (!is_alpha && p.sub) ? -1 : 0;
        lanes.alpha_sub[lane] = (is_alpha && p.sub) ? -1 : 0;
        lanes.rshift[lane] = p.rshift ? -1 : 0;
        lanes.lo[lane] = p.clamp ? 0 : -1024;
        lanes.hi[lane] = p.clamp ? 255 : 1023;
      }
    }
  }
}
