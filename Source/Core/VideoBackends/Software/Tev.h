// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>

#include "Common/EnumMap.h"
#include "Common/Intrinsics.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/PerfQueryBase.h"
#include "VideoCommon/VideoCommon.h"

struct BatchState;

class Tev
{
  struct TevColor
  {
    constexpr TevColor() = default;
    constexpr explicit TevColor(s16 a_, s16 b_, s16 g_, s16 r_) : a(a_), b(b_), g(g_), r(r_) {}

    s16 a = 0;
    s16 b = 0;
    s16 g = 0;
    s16 r = 0;

    constexpr static TevColor All(s16 value) { return TevColor(value, value, value, value); }

    constexpr s16& operator[](int index)
    {
      switch (index)
      {
      case ALP_C:
        return a;
      case BLU_C:
        return b;
      case GRN_C:
        return g;
      case RED_C:
        return r;
      default:
        // invalid
        return a;
      }
    }
  };

  struct TevColorRef
  {
    constexpr explicit TevColorRef(const s16& r_, const s16& g_, const s16& b_)
        : r(r_), g(g_), b(b_)
    {
    }

    const s16& r;
    const s16& g;
    const s16& b;

    constexpr static TevColorRef Color(const TevColor& color)
    {
      return TevColorRef(color.r, color.g, color.b);
    }
    constexpr static TevColorRef All(const s16& value) { return TevColorRef(value, value, value); }
    constexpr static TevColorRef Alpha(const TevColor& color) { return All(color.a); }
  };

  struct TevAlphaRef
  {
    constexpr explicit TevAlphaRef(const TevColor& color) : a(color.a) {}
    constexpr explicit TevAlphaRef(const s16& a_) : a(a_) {}

    const s16& a;
  };

  struct TevKonstRef
  {
    constexpr explicit TevKonstRef(const s16& a_, const s16& r_, const s16& g_, const s16& b_)
        : a(a_), r(r_), g(g_), b(b_)
    {
    }

    const s16& a;
    const s16& r;
    const s16& g;
    const s16& b;

    constexpr static TevKonstRef Value(const s16& value)
    {
      return TevKonstRef(value, value, value, value);
    }
    constexpr static TevKonstRef Konst(const s16& alpha, const TevColor& color)
    {
      return TevKonstRef(alpha, color.r, color.g, color.b);
    }
  };

  struct InputRegType
  {
    unsigned a : 8;
    unsigned b : 8;
    unsigned c : 8;
    signed d : 11;
  };

  struct TextureCoordinateType
  {
    signed s : 24;
    signed t : 24;
  };

  // color order: ABGR
  Common::EnumMap<TevColor, TevOutput::Color2> Reg;
  std::array<TevColor, 4> KonstantColors;
  // The initial values of the registers for every pixel of the batch.
  std::array<TevColor, 4> m_initial_regs;
  // TevAlphaTest's result for each alpha value, for the alpha test settings in m_alpha_test_key
  // (bits 0-23 of the register, or ~0 before the first batch).
  std::array<bool, 256> m_alpha_pass{};
  u32 m_alpha_test_key = ~0u;
  // Fog parameters of the batch.
  float m_fog_a = 0;
  float m_fog_c = 0;
  // The range fog adjustment factor for each x, which only depends on x and the inputs in
  // FogAdjustInputs, computed when first needed. An entry is valid when its epoch is m_fog_epoch,
  // which changes when those inputs do.
  struct FogAdjustInputs
  {
    FogRangeParams range;
    float viewport_wd;
    u64 float_control;
  };
  FogAdjustInputs m_fog_adjust_inputs{};
  struct FogAdjust
  {
    u32 epoch;
    float factor;
  };
  std::array<FogAdjust, EFB_WIDTH> m_fog_adjust{};
  u32 m_fog_epoch = 0;
  float CalculateFogAdjust(s32 x) const;
  TevColor RawTexColor;
  TevColor TexColor;
  TevColor RasColor;
  TevColor StageKonst;

  // Fixed constants, corresponding to KonstSel
  static constexpr s16 V0 = 0;
  static constexpr s16 V1_8 = 32;
  static constexpr s16 V1_4 = 64;
  static constexpr s16 V3_8 = 96;
  static constexpr s16 V1_2 = 128;
  static constexpr s16 V5_8 = 159;
  static constexpr s16 V3_4 = 191;
  static constexpr s16 V7_8 = 223;
  static constexpr s16 V1 = 255;

  u8 AlphaBump = 0;
  u8 IndirectTex[4][4]{};
  TextureCoordinateType TexCoord{};

  const Common::EnumMap<TevColorRef, TevColorArg::Zero> m_ColorInputLUT{
      TevColorRef::Color(Reg[TevOutput::Prev]),    // prev.rgb
      TevColorRef::Alpha(Reg[TevOutput::Prev]),    // prev.aaa
      TevColorRef::Color(Reg[TevOutput::Color0]),  // c0.rgb
      TevColorRef::Alpha(Reg[TevOutput::Color0]),  // c0.aaa
      TevColorRef::Color(Reg[TevOutput::Color1]),  // c1.rgb
      TevColorRef::Alpha(Reg[TevOutput::Color1]),  // c1.aaa
      TevColorRef::Color(Reg[TevOutput::Color2]),  // c2.rgb
      TevColorRef::Alpha(Reg[TevOutput::Color2]),  // c2.aaa
      TevColorRef::Color(TexColor),                // tex.rgb
      TevColorRef::Alpha(TexColor),                // tex.aaa
      TevColorRef::Color(RasColor),                // ras.rgb
      TevColorRef::Alpha(RasColor),                // ras.aaa
      TevColorRef::All(V1),                        // one
      TevColorRef::All(V1_2),                      // half
      TevColorRef::Color(StageKonst),              // konst
      TevColorRef::All(V0),                        // zero
  };
  const Common::EnumMap<TevAlphaRef, TevAlphaArg::Zero> m_AlphaInputLUT{
      TevAlphaRef(Reg[TevOutput::Prev]),    // prev
      TevAlphaRef(Reg[TevOutput::Color0]),  // c0
      TevAlphaRef(Reg[TevOutput::Color1]),  // c1
      TevAlphaRef(Reg[TevOutput::Color2]),  // c2
      TevAlphaRef(TexColor),                // tex
      TevAlphaRef(RasColor),                // ras
      TevAlphaRef(StageKonst),              // konst
      TevAlphaRef(V0),                      // zero
  };
  const Common::EnumMap<TevKonstRef, KonstSel::K3_A> m_KonstLUT{
      TevKonstRef::Value(V1),    // 1
      TevKonstRef::Value(V7_8),  // 7/8
      TevKonstRef::Value(V3_4),  // 3/4
      TevKonstRef::Value(V5_8),  // 5/8
      TevKonstRef::Value(V1_2),  // 1/2
      TevKonstRef::Value(V3_8),  // 3/8
      TevKonstRef::Value(V1_4),  // 1/4
      TevKonstRef::Value(V1_8),  // 1/8

      // These are "invalid" values, not meant to be used. On hardware,
      // they all output zero.
      TevKonstRef::Value(V0),
      TevKonstRef::Value(V0),
      TevKonstRef::Value(V0),
      TevKonstRef::Value(V0),

      // These values are valid for RGB only; they're invalid for alpha
      TevKonstRef::Konst(V0, KonstantColors[0]),  // Konst 0 RGB
      TevKonstRef::Konst(V0, KonstantColors[1]),  // Konst 1 RGB
      TevKonstRef::Konst(V0, KonstantColors[2]),  // Konst 2 RGB
      TevKonstRef::Konst(V0, KonstantColors[3]),  // Konst 3 RGB

      TevKonstRef::Value(KonstantColors[0].r),  // Konst 0 Red
      TevKonstRef::Value(KonstantColors[1].r),  // Konst 1 Red
      TevKonstRef::Value(KonstantColors[2].r),  // Konst 2 Red
      TevKonstRef::Value(KonstantColors[3].r),  // Konst 3 Red
      TevKonstRef::Value(KonstantColors[0].g),  // Konst 0 Green
      TevKonstRef::Value(KonstantColors[1].g),  // Konst 1 Green
      TevKonstRef::Value(KonstantColors[2].g),  // Konst 2 Green
      TevKonstRef::Value(KonstantColors[3].g),  // Konst 3 Green
      TevKonstRef::Value(KonstantColors[0].b),  // Konst 0 Blue
      TevKonstRef::Value(KonstantColors[1].b),  // Konst 1 Blue
      TevKonstRef::Value(KonstantColors[2].b),  // Konst 2 Blue
      TevKonstRef::Value(KonstantColors[3].b),  // Konst 3 Blue
      TevKonstRef::Value(KonstantColors[0].a),  // Konst 0 Alpha
      TevKonstRef::Value(KonstantColors[1].a),  // Konst 1 Alpha
      TevKonstRef::Value(KonstantColors[2].a),  // Konst 2 Alpha
      TevKonstRef::Value(KonstantColors[3].a),  // Konst 3 Alpha
  };
  static constexpr Common::EnumMap<s16, TevBias::Compare> s_BiasLUT{0, 128, -128, 0};
  static constexpr Common::EnumMap<u8, TevScale::Divide2> s_ScaleLShiftLUT{0, 1, 2, 0};
  static constexpr Common::EnumMap<u8, TevScale::Divide2> s_ScaleRShiftLUT{0, 0, 0, 1};

  enum BufferBase
  {
    DIRECT = 0,
    DIRECT_TFETCH = 16,
    INDIRECT = 32
  };

  void SetRasColor(const BPMemory& bp, RasColorChan colorChan, u32 swaptable);

  void DrawColorCompare(const TevStageCombiner::ColorCombiner& cc, const InputRegType inputs[4]);
  void DrawAlphaCompare(const TevStageCombiner::AlphaCombiner& ac, const InputRegType inputs[4]);

  void Indirect(const BPMemory& bp, unsigned int stageNum, s32 s, s32 t);

  const BatchState* m_state = nullptr;

  // Per-stage values derived from the batch state, so that the per-pixel loop doesn't need to
  // decode BP registers. Rebuilt by SetBatchState.
  struct CombinerProgram
  {
    bool compare;
    bool sub;
    bool clamp;
    u8 lshift;
    u8 rshift;
    s16 bias;
    s32 round;
    TevOutput dest;
  };
  struct StageProgram
  {
    u8 texcoord;
    u8 texmap;
    bool tex_enable;
    bool indirect_trivial;
    std::array<u8, 4> tex_swap;
    std::array<u8, 4> ras_swap;
    RasColorChan ras_chan;
    const TevKonstRef* konst_color;
    const s16* konst_alpha;
    std::array<const TevColorRef*, 4> color_in;
    std::array<const s16*, 4> alpha_in;
    // For each color input: the TevColor it reads from (laid out as a, b, g, r), or the single
    // value it reads into every channel when the input's bit in color_broadcast is set.
    std::array<const s16*, 4> color_src;
    u8 color_broadcast;
    // The konst color and alpha of this stage, which only change between batches.
    TevColor konst;
    CombinerProgram color;
    CombinerProgram alpha;
    // Both combiners as one 4-lane program (lanes: alpha, blue, green, red), for stages where
    // neither uses compare mode. See CombineStageSIMD.
    struct alignas(16) Lanes
    {
      std::array<u16, 8> lmul;     // 1 << lshift in both 16-bit halves of each 32-bit lane
      std::array<u16, 8> lmul_lo;  // 1 << lshift in the low 16-bit half
      std::array<s32, 4> round;
      std::array<s32, 4> bias;
      std::array<s32, 4> sub;     // all ones in the lanes whose combiner subtracts
      std::array<s32, 4> rshift;  // all ones in lanes that shift right by 1
      std::array<s16, 8> lo;      // clamp range (first 4)
      std::array<s16, 8> hi;
    } lanes;
    // The stage for DrawBlock, which keeps every register channel of the 4 pixels of a block in
    // one vector of a register file (see BlockFile): the file entries of the color inputs (red,
    // green, blue of a, b, c, d) and alpha inputs, and the values of the constant inputs.
    std::array<u8, 12> block_color_in;
    std::array<u8, 4> block_alpha_in;
    std::array<s16, 16> block_consts;
    u8 num_block_consts;
    // The combiner constants for DrawBlock, each in all 4 lanes.
    struct alignas(16) BlockCombiner
    {
      std::array<s32, 4> round;
      std::array<s32, 4> bias;
      std::array<s32, 4> lo;  // clamp range
      std::array<s32, 4> hi;
      u8 lshift;
      bool rshift;
      bool sub;
      // Compare mode (the bias field says Compare): the combiner is d + (a > b ? c : 0) or
      // d + (a == b ? c : 0) instead, and only the clamp range above applies.
      bool compare;
      bool compare_gt;
      // What is compared (TevCompareMode).
      u8 compare_mode;
    };
    BlockCombiner block_color;
    BlockCombiner block_alpha;
    // block_consts, each in all 4 lanes
    alignas(16) std::array<std::array<s32, 4>, 16> block_const_lanes;
  };
  std::array<StageProgram, 16> m_stages{};
  // Whether DrawBlock can be used for the batch.
  bool m_blocks_ok = false;

  // The entries of the DrawBlock register file: channels a, b, g, r of each.
  enum BlockFile : u8
  {
    BLOCK_REG = 0,     // 4 TEV registers
    BLOCK_TEX = 16,    // TexColor
    BLOCK_RAS = 20,    // RasColor
    BLOCK_KONST = 24,  // StageKonst
    BLOCK_CONST = 28,  // the constant inputs of the stage (block_consts)
    BLOCK_FILE_SIZE = 44,
  };

  void BuildStagePrograms();
  // Everything after the TEV stages: alpha test, z texture, fog, late depth test, blending.
  // position may be modified (z texture).
  // fog_int: the fog factor (0-256) if already computed, or -1.
  void DrawOutput(const BPMemory& bp, u8* output, s32* position, TevColor raw_tex_color,
                  s32 fog_int = -1);
  // The fog factor (0-256) of the pixel at position.
  s32 ScalarFogInt(const BPMemory& bp, const s32* position);

public:
  s32 Position[3]{};
  u8 Color[2][4]{};  // must be RGBA for correct swap table ordering
  TextureCoordinateType Uv[8]{};
  // The LODs of the current 2x2 block, owned by the rasterizer (RasterBlock), which sets them for
  // every stage that a pixel samples before calling Draw.
  const s32* IndirectLod = nullptr;
  const bool* IndirectLinear = nullptr;
  const s32* TextureLod = nullptr;
  const bool* TextureLinear = nullptr;

  enum
  {
    ALP_C,
    BLU_C,
    GRN_C,
    RED_C
  };

  // Side effects of drawing that touch global state are accumulated here instead, so that
  // several Tev instances can be used concurrently from different threads. They are folded into
  // the global state by the rasterizer (see Rasterizer::MergeThreadCounters) in a way that gives
  // exactly the same results as updating the globals directly.
  struct Counters
  {
    std::array<u32, PQ_NUM_MEMBERS> perf_quad_calls{};
    u32 rasterized_pixels = 0;
    u32 tev_pixels_in = 0;
    u32 tev_pixels_out = 0;
    bool bbox_updated = false;
    u16 bbox_left = 0xffff;
    u16 bbox_right = 0;
    u16 bbox_top = 0xffff;
    u16 bbox_bottom = 0;
  };
  Counters counters;

  void IncPerfCounterQuadCount(PerfQueryType type) { counters.perf_quad_calls[type]++; }

#if defined(_M_X86_64)
  // The inputs of the pixels of a 2x2 block for DrawBlock, one 32-bit lane per pixel in the order
  // (0, 0), (1, 0), (0, 1), (1, 1).
  struct BlockPixels
  {
    // The pixels to draw (that are covered and pass the early depth test): bit i for lane i.
    u32 mask;
    s32 x;
    s32 y;
    s32 z[4];
    // Color[channel][component] (0-255); the channels the batch doesn't have hold the values
    // of Color.
    __m128i color[2][4];
    // Uv (sign-extended 24-bit values); if the batch has no texture coordinates, s[0] and t[0]
    // hold the values of Uv[0].
    __m128i s[8];
    __m128i t[8];
  };
  // Whether the batch can be drawn with DrawBlock.
  bool CanDrawBlocks() const { return m_blocks_ok; }
  // Draws the pixels of a block as Draw would for each (in lane order), running the TEV stages
  // for all of them at once. The LODs are read from TextureLod/TextureLinear as for Draw.
  void DrawBlock(const BlockPixels& pixels);

  // Whether the per-pixel state equals other's (neither may have a block pending). For checking
  // DrawBlock against Draw (see Rasterizer).
  bool SameCarryState(const Tev& other) const;
#endif

  // Copies all per-pixel state (everything except the counters and the konst colors). Values
  // that a pixel reads without having set them itself come from the previously drawn pixel; this
  // lets the rasterizer hand that state over between threads.
  void CopyCarryStateFrom(const Tev& other);

  // Must be called before drawing pixels of a batch with different state.
  void SetBatchState(const BatchState& state);
  const BatchState* GetBatchState() const { return m_state; }
  void Draw();

private:
#if defined(_M_X86_64)
  // DrawBlock leaves the per-pixel state that the last pixel of the block would have left to be
  // written when needed (by SetBatchState and CopyCarryStateFrom), since the next block of the
  // batch sets all of the state it reads itself: the register file of the block, and the
  // pixels and lane of that pixel (m_block_pixels is null when nothing is pending).
  alignas(16) __m128i m_block_file[BLOCK_FILE_SIZE];
  // The register file entries of the TEV registers at the start of each pixel (m_initial_regs).
  alignas(16) __m128i m_block_initial[16];
  __m128i m_block_raw_tex;
  const BlockPixels* m_block_pixels = nullptr;
  int m_block_lane = 0;
  bool m_block_any_tex = false;
  u8 m_block_texcoord = 0;
  u8 m_block_colchans = 0;
  u8 m_block_texgens = 0;
  TevColor m_block_konst;
  alignas(16) s32 m_block_fog[4]{};
  // Writes the state left by the pending block of src into this Tev.
  void ApplyBlockState(const Tev& src);
  // Computes the fog factor of the pixels of the block (DrawOutput's fog_int), if it can.
  bool BlockFog(const BlockPixels& px, s32* fog_int);
#endif
};
