/*
[configuration]

[OptionRangeInteger]
GUIName = Tube: 0 aperture grille, 1 slot mask, 2 shadow mask, 3 consumer TV
OptionName = TUBE
MinValue = 0
MaxValue = 3
StepAmount = 1
DefaultValue = 0

[OptionRangeInteger]
GUIName = Scanlines: 0 = 480 progressive, 1 = 240 double strike, 2 = 480i fields
OptionName = SCANLINES
MinValue = 0
MaxValue = 2
StepAmount = 1
DefaultValue = 0

[OptionRangeInteger]
GUIName = Picture lines (480 for NTSC / 60 Hz games, 574-576 for PAL)
OptionName = PICTURE_LINES
MinValue = 400
MaxValue = 600
StepAmount = 1
DefaultValue = 480

[OptionBool]
GUIName = Real-time fields (480i alternation, dot crawl, RF noise at 59.94 Hz)
OptionName = FIELD_CLOCK
DefaultValue = true

[OptionRangeInteger]
GUIName = Glow quality (smoothness of the haze): 0 low, 1 medium, 2 high
OptionName = GLOW_QUALITY
MinValue = 0
MaxValue = 2
StepAmount = 1
DefaultValue = 1

[OptionRangeFloat]
GUIName = Sharpening (the TV's peaking)
OptionName = SHARPENING
MinValue = 0
MaxValue = 1
StepAmount = 0.01
DefaultValue = 0.3

[OptionRangeFloat]
GUIName = Color (the TV's saturation control)
OptionName = COLOR
MinValue = 0
MaxValue = 1.5
StepAmount = 0.01
DefaultValue = 0.85

[OptionRangeInteger]
GUIName = Y/C separation: 0 notch filter (cheap TV), 1 two-line comb, 2 three-line comb
OptionName = SEPARATION
MinValue = 0
MaxValue = 2
StepAmount = 1
DefaultValue = 0

[OptionRangeFloat]
GUIName = Artifact strength (dot crawl, rainbows)
OptionName = ARTIFACTS
MinValue = 0
MaxValue = 1
StepAmount = 0.01
DefaultValue = 1

[OptionRangeFloat]
GUIName = Noise (snow)
OptionName = NOISE
MinValue = 0
MaxValue = 1
StepAmount = 0.01
DefaultValue = 0.2

[OptionRangeFloat]
GUIName = Ghost (reflected copy, to the right)
OptionName = GHOST
MinValue = 0
MaxValue = 0.5
StepAmount = 0.01
DefaultValue = 0.08

[OptionRangeFloat]
GUIName = Ghost delay (microseconds; 1 us = 13 game pixels)
OptionName = GHOST_DELAY
MinValue = 0.2
MaxValue = 4
StepAmount = 0.05
DefaultValue = 1.2

[OptionRangeFloat]
GUIName = Jitter (line instability, game pixels)
OptionName = JITTER
MinValue = 0
MaxValue = 2
StepAmount = 0.01
DefaultValue = 0.2

[OptionRangeFloat]
GUIName = Hum bar (rolling dark band)
OptionName = HUM
MinValue = 0
MaxValue = 1
StepAmount = 0.01
DefaultValue = 0.25

[OptionRangeFloat]
GUIName = Interference (moving diagonal bars)
OptionName = INTERFERENCE
MinValue = 0
MaxValue = 1
StepAmount = 0.01
DefaultValue = 0

[OptionBool]
GUIName = Custom tube (use the values below instead of the Tube preset)
OptionName = CUSTOM_TUBE
DefaultValue = false

[OptionRangeFloat]
GUIName = Min beam width (dark lines, fraction of the line spacing)
OptionName = BEAM_MIN
DependentOption = CUSTOM_TUBE
MinValue = 0.05
MaxValue = 0.6
StepAmount = 0.01
DefaultValue = 0.2

[OptionRangeFloat]
GUIName = Max beam width (bright lines bloom wider)
OptionName = BEAM_MAX
DependentOption = CUSTOM_TUBE
MinValue = 0.05
MaxValue = 0.8
StepAmount = 0.01
DefaultValue = 0.36

[OptionRangeFloat]
GUIName = Beam width response
OptionName = BEAM_POW
DependentOption = CUSTOM_TUBE
MinValue = 0.1
MaxValue = 4
StepAmount = 0.05
DefaultValue = 0.6

[OptionRangeFloat]
GUIName = Min beam shape (2 gaussian, higher flatter)
OptionName = SHAPE_MIN
DependentOption = CUSTOM_TUBE
MinValue = 2
MaxValue = 8
StepAmount = 0.1
DefaultValue = 2

[OptionRangeFloat]
GUIName = Max beam shape (full brightness)
OptionName = SHAPE_MAX
DependentOption = CUSTOM_TUBE
MinValue = 2
MaxValue = 8
StepAmount = 0.1
DefaultValue = 3

[OptionRangeFloat]
GUIName = Beam shape response
OptionName = SHAPE_POW
DependentOption = CUSTOM_TUBE
MinValue = 0.1
MaxValue = 4
StepAmount = 0.05
DefaultValue = 0.5

[OptionRangeFloat]
GUIName = Horizontal softness (game pixels)
OptionName = HSOFT
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 1.2
StepAmount = 0.05
DefaultValue = 0.45

[OptionRangeInteger]
GUIName = Mask type: 0 aperture grille, 1 slot mask, 2 shadow mask, 3 none
OptionName = MASK_TYPE
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 3
StepAmount = 1
DefaultValue = 0

[OptionRangeFloat]
GUIName = Mask size (screen pixels per RGB triad)
OptionName = MASK_SIZE
DependentOption = CUSTOM_TUBE
MinValue = 1
MaxValue = 12
StepAmount = 0.5
DefaultValue = 3

[OptionRangeFloat]
GUIName = Mask strength
OptionName = MASK_STRENGTH
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 1
StepAmount = 0.01
DefaultValue = 0.75

[OptionRangeFloat]
GUIName = Halation (glow inside the glass)
OptionName = HALATION
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 0.5
StepAmount = 0.005
DefaultValue = 0.04

[OptionRangeFloat]
GUIName = Diffusion (wide haze)
OptionName = DIFFUSION
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 0.5
StepAmount = 0.005
DefaultValue = 0.06

[OptionRangeFloat]
GUIName = Bloom (glow around bright parts)
OptionName = BLOOM
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 1
StepAmount = 0.01
DefaultValue = 0.15

[OptionRangeFloat]
GUIName = Brightness boost
OptionName = BRIGHTNESS
DependentOption = CUSTOM_TUBE
MinValue = 0.5
MaxValue = 3
StepAmount = 0.01
DefaultValue = 1.2

[OptionRangeFloat]
GUIName = Red beam offset x (game pixels)
OptionName = CONV_RED_X
DependentOption = CUSTOM_TUBE
MinValue = -2
MaxValue = 2
StepAmount = 0.05
DefaultValue = 0

[OptionRangeFloat]
GUIName = Red beam offset y (lines)
OptionName = CONV_RED_Y
DependentOption = CUSTOM_TUBE
MinValue = -2
MaxValue = 2
StepAmount = 0.05
DefaultValue = 0

[OptionRangeFloat]
GUIName = Green beam offset x (game pixels)
OptionName = CONV_GREEN_X
DependentOption = CUSTOM_TUBE
MinValue = -2
MaxValue = 2
StepAmount = 0.05
DefaultValue = 0

[OptionRangeFloat]
GUIName = Green beam offset y (lines)
OptionName = CONV_GREEN_Y
DependentOption = CUSTOM_TUBE
MinValue = -2
MaxValue = 2
StepAmount = 0.05
DefaultValue = 0

[OptionRangeFloat]
GUIName = Blue beam offset x (game pixels)
OptionName = CONV_BLUE_X
DependentOption = CUSTOM_TUBE
MinValue = -2
MaxValue = 2
StepAmount = 0.05
DefaultValue = 0

[OptionRangeFloat]
GUIName = Blue beam offset y (lines)
OptionName = CONV_BLUE_Y
DependentOption = CUSTOM_TUBE
MinValue = -2
MaxValue = 2
StepAmount = 0.05
DefaultValue = 0

[OptionRangeFloat]
GUIName = CRT gamma (the tube)
OptionName = GAMMA_IN
DependentOption = CUSTOM_TUBE
MinValue = 1.8
MaxValue = 3
StepAmount = 0.05
DefaultValue = 2.4

[OptionRangeFloat]
GUIName = Display gamma (your monitor)
OptionName = GAMMA_OUT
DependentOption = CUSTOM_TUBE
MinValue = 1.8
MaxValue = 3
StepAmount = 0.05
DefaultValue = 2.2

[OptionRangeFloat]
GUIName = Curvature (0 flat)
OptionName = CURVATURE
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 0.3
StepAmount = 0.005
DefaultValue = 0

[OptionRangeFloat]
GUIName = Corner radius
OptionName = CORNER
DependentOption = CUSTOM_TUBE
MinValue = 0
MaxValue = 0.2
StepAmount = 0.005
DefaultValue = 0.02

[/configuration]
*/

// CRT - RF: the CRT filter of Luigi's Mansion Recompiled / Animal Crossing City Folk
// Recompiled (src/recomp/crt.cpp) as a Dolphin post-processing shader. Our own implementation of the
// usual CRT model, no code from other CRT shaders: the picture is resampled to the scanline grid of
// a 480-line NTSC set (optionally sent through an S-Video / composite / RF signal path at 4 x the
// colour subcarrier), each line drawn as an electron beam whose width and profile depend on its
// brightness, seen through a phosphor mask in screen pixels, with halation / diffusion glow and
// screen curvature.
//
// Dolphin runs one pass, so each output pixel computes the lines it needs: the NTSC chain (encoder
// band limits, RF tuner, notch / comb Y/C separation, demodulation, TV luma / chroma filters) is
// linear, and with the chroma of every input sample rotated by its carrier phase it collapses into
// fixed kernels (generated from LM's filter design by make_shaders.py; the constants below). The
// column / horizontal-spot stage reproduces LM's crt_linearize + crt_hsoft passes exactly.
// Generated file: edit generator/make_shaders.py and generator/template.py instead.

#define CRT_SIGNAL 3

// Kernel tables: const arrays on OpenGL (constant memory). Direct3D and Vulkan compile through
// SPIR-V, where a dynamically indexed const array is copied for every access (minutes of shader
// compilation): plain global arrays there.
#if defined(API_D3D) || defined(API_VULKAN)
#define CRT_ARR
#else
#define CRT_ARR const
#endif
#define CRT_RMAX 2

// ---------------------------------------------------------------------------------------------
// Parameters (LM's tube presets, crt.cpp applyPreset; derived values per pixel)
// ---------------------------------------------------------------------------------------------
float g_bmin, g_bmax, g_bpow, g_smin, g_smax, g_spow, g_hsoft;
int g_mtype;
float g_msize, g_mstr, g_halation, g_diffusion, g_bloom, g_bright;
vec2 g_cr, g_cg, g_cb;
float g_gin, g_gout, g_curv, g_corner;

int g_lines;        // rows of the scanline grid (480, or 240 with double strike)
bool g_half;        // 240-line mode (double strike timing, half the columns)
float g_wc;         // columns across the picture (game pixels; LM's line texture width)
float g_ws;         // 4fsc samples across the picture (679 per 4:3 width)
int g_wsi;
int g_comb_step;    // comb filter: previous line of the same field
int g_field;        // 59.94 Hz field counter (real time)
vec2 g_src_px;      // source texels across the picture
float g_hs_w[CRT_RMAX + 1];  // horizontal spot (LM crt_hsoft) weights, normalized
float g_sig_gain, g_sig_black;
float g_noise, g_interf, g_interf_phase, g_hum, g_hum_phase, g_ghost;
int g_ghost_d;
bool g_e_two;       // encoder input: two taps per sample
vec2 g_e_off;

void crt_params()
{
  g_bmin = 0.20; g_bmax = 0.36; g_bpow = 0.6;
  g_smin = 2.0; g_smax = 3.0; g_spow = 0.5;
  g_hsoft = 0.45;
  g_mtype = 0; g_msize = 3.0; g_mstr = 0.75;
  g_halation = 0.04; g_diffusion = 0.06; g_bloom = 0.15; g_bright = 1.2;
  g_cr = vec2(0.0); g_cg = vec2(0.0); g_cb = vec2(0.0);
  g_gin = 2.4; g_gout = 2.2; g_curv = 0.0; g_corner = 0.02;
  int tube = GetOption(TUBE);
  if (OptionEnabled(CUSTOM_TUBE))
  {
    g_bmin = GetOption(BEAM_MIN); g_bmax = GetOption(BEAM_MAX); g_bpow = GetOption(BEAM_POW);
    g_smin = GetOption(SHAPE_MIN); g_smax = GetOption(SHAPE_MAX); g_spow = GetOption(SHAPE_POW);
    g_hsoft = GetOption(HSOFT);
    g_mtype = GetOption(MASK_TYPE); g_msize = GetOption(MASK_SIZE); g_mstr = GetOption(MASK_STRENGTH);
    g_halation = GetOption(HALATION); g_diffusion = GetOption(DIFFUSION); g_bloom = GetOption(BLOOM);
    g_bright = GetOption(BRIGHTNESS);
    g_cr = vec2(GetOption(CONV_RED_X), GetOption(CONV_RED_Y));
    g_cg = vec2(GetOption(CONV_GREEN_X), GetOption(CONV_GREEN_Y));
    g_cb = vec2(GetOption(CONV_BLUE_X), GetOption(CONV_BLUE_Y));
    g_gin = GetOption(GAMMA_IN); g_gout = GetOption(GAMMA_OUT);
    g_curv = GetOption(CURVATURE); g_corner = GetOption(CORNER);
  }
  else if (tube == 1)  // slot mask
  {
    g_bmin = 0.22; g_bmax = 0.40; g_smax = 3.5;
    g_mtype = 1; g_msize = 4.0; g_mstr = 0.7;
    g_halation = 0.05; g_diffusion = 0.07;
    g_curv = 0.03; g_corner = 0.03; g_bright = 1.3;
  }
  else if (tube == 2)  // shadow mask
  {
    g_bmin = 0.26; g_bmax = 0.44; g_smax = 2.6; g_hsoft = 0.6;
    g_mtype = 2; g_msize = 4.0; g_mstr = 0.6;
    g_halation = 0.06; g_diffusion = 0.08; g_bloom = 0.2;
    g_curv = 0.04; g_corner = 0.04; g_bright = 1.3;
  }
  else if (tube == 3)  // consumer TV
  {
    g_bmin = 0.30; g_bmax = 0.48; g_smin = 2.0; g_smax = 2.4; g_hsoft = 0.9;
    g_mtype = 2; g_msize = 5.0; g_mstr = 0.45;
    g_halation = 0.10; g_diffusion = 0.12; g_bloom = 0.25;
    g_cr = vec2(0.35, 0.10); g_cb = vec2(-0.35, -0.05);
    g_curv = 0.08; g_corner = 0.06; g_bright = 1.25;
  }
  g_bmax = max(g_bmax, g_bmin);
  g_smax = max(g_smax, g_smin);
  if (g_mtype == 3)
    g_mstr = 0.0;

  // Horizontal spot (LM crt_hsoft): gaussian over columns, radius ceil(2.5 sigma) (kept <= RMAX).
  int r = int(clamp(ceil(g_hsoft * 2.5), 1.0, float(CRT_RMAX)));
  float sum = 0.0;
  for (int k = 0; k <= CRT_RMAX; k++)
  {
    float w = 0.0;
    if (g_hsoft < 0.05)
      w = k == 0 ? 1.0 : 0.0;
    else if (k <= r)
      w = exp(-0.5 * float(k * k) / (g_hsoft * g_hsoft));
    g_hs_w[k] = w;
    sum += k == 0 ? w : 2.0 * w;
  }
  for (int k = 0; k <= CRT_RMAX; k++)
    g_hs_w[k] /= sum;
}

// ---------------------------------------------------------------------------------------------
// Source picture (Dolphin's source rectangle). Values are gamma encoded, as the console sends them.
// ---------------------------------------------------------------------------------------------
vec3 crt_src(vec2 uv)
{
  vec2 h = 0.5 / g_src_px;
  uv = clamp(uv, h, vec2(1.0) - h);
  // textureLod: no implicit derivatives, so the loops stay loops on every backend.
  return textureLod(samp0, vec3(src_rect.xy + src_rect.zw * uv, GetLayer()), 0.0).rgb;
}

vec3 crt_lin(vec3 c)
{
  return pow(max(c, vec3(1e-6)), vec3(g_gin));
}

uint crt_hash3(uint a, uint b, uint c)
{
  uint h = (a * 0x8da6b343u) ^ (b * 0xd8163841u) ^ (c * 0xcb1ab31fu);
  h ^= h >> 16u;
  h *= 0x7feb352du;
  h ^= h >> 15u;
  h *= 0x846ca68bu;
  h ^= h >> 16u;
  return h;
}
float crt_rnd(uint h) { return float(h >> 8u) / 16777216.0; }

// Picks among the three hsoft columns cA, cA + 1, cA + 2 the pair around each gun's position and
// interpolates (LM: bilinear read of the crt_hsoft texture).
vec3 crt_bilerp_guns(vec3 X, int cA, vec3 H0, vec3 H1, vec3 H2)
{
  vec3 r;
  for (int g = 0; g < 3; g++)
  {
    float x = X[g] - 0.5;
    float c0 = floor(x);
    float fr = x - c0;
    bool second = int(c0) > cA;
    float a = second ? H1[g] : H0[g];
    float b = second ? H2[g] : H1[g];
    r[g] = mix(a, b, fr);
  }
  return r;
}

#if CRT_SIGNAL == 0
// ---------------------------------------------------------------------------------------------
// RGB: LM crt_linearize: the picture averaged over each column x line cell, in linear light.
// ---------------------------------------------------------------------------------------------
vec3 crt_column(int c, int row)
{
  c = clamp(c, 0, int(g_wc) - 1);
  vec2 cell = vec2(g_wc, float(g_lines));
  vec2 band = g_src_px / cell;
  ivec2 n = ivec2(clamp(ceil(band * 0.5), vec2(1.0), vec2(2.0)));
  vec3 acc = vec3(0.0);
  for (int j = 0; j < 2; j++)
  {
    for (int i = 0; i < 2; i++)
    {
      if (i < n.x && j < n.y)
      {
        vec2 o = (vec2(float(i), float(j)) + 0.5) / vec2(n);
        acc += crt_lin(crt_src((vec2(float(c), float(row)) + o) / cell));
      }
    }
  }
  return acc / float(n.x * n.y);
}
#else
// ---------------------------------------------------------------------------------------------
// Signal path (S-Video / composite / RF), see the header. Samples at 4fsc, one row per scanline.
// ---------------------------------------------------------------------------------------------
vec3 crt_rgb_to_yiq(vec3 c)
{
  return vec3(dot(c, vec3(0.299, 0.587, 0.114)), dot(c, vec3(0.5959, -0.2746, -0.3213)),
              dot(c, vec3(0.2115, -0.5227, 0.3112)));
}

// Decoded Y'IQ -> R'G'B', clamped (LM ntsc_decode output).
vec3 crt_decode(float y, vec2 iq)
{
  return clamp(vec3(y + 0.9563 * iq.x + 0.6210 * iq.y, y - 0.2721 * iq.x - 0.6474 * iq.y,
                    y - 1.1070 * iq.x + 1.7046 * iq.y), vec3(0.0), vec3(1.0));
}

// Subcarrier phase of a row in quarter cycles (LM row_quarter). 480 rows: 480i timing, the rows of
// one field alternate by 180 degrees, the fields are a quarter cycle apart and move every field (dot
// crawl, repeating after 4 fields). 240 rows: 263-line double strike, +180 degrees per line and field.
int crt_row_quarter(int row)
{
  int k = g_field & 3;
  if (!g_half)
  {
    int f = ((k & 1) == (row & 1)) ? k : k - 1;
    return (f + 2 * (row >> 1)) & 3;
  }
  return (2 * row + 2 * k) & 3;
}

// Past the line ends, the nearest sample with the same carrier phase (LM fold4). Branch free.
int crt_fold4(int x)
{
  int lo = x + (((3 - x) >> 2) << 2);
  int hi = x - (((x - g_wsi + 4) >> 2) << 2);
  return x < 0 ? lo : (x >= g_wsi ? hi : x);
}

// (cos, sin) of p quarter turns
vec2 crt_cs(int p)
{
  p &= 3;
  return vec2(p == 0 ? 1.0 : (p == 2 ? -1.0 : 0.0), p == 1 ? 1.0 : (p == 3 ? -1.0 : 0.0));
}
// z * (-i)^p  and  z * i^p  (rotation by p quarter turns, z = (re, im))
vec2 crt_rot(vec2 z, int p)
{
  vec2 cs = crt_cs(p);
  return vec2(cs.x * z.x + cs.y * z.y, cs.x * z.y - cs.y * z.x);
}
vec2 crt_unrot(vec2 z, int p)
{
  vec2 cs = crt_cs(p);
  return vec2(cs.x * z.x - cs.y * z.y, cs.x * z.y + cs.y * z.x);
}

// The console's encoder input (LM ntsc_encode): Y'IQ of the picture averaged over the sample's cell.
// One bilinear tap at the cell centre; where a cell spans more than two source texels (high internal
// resolutions) two taps a quarter cell apart (diagonally), so the average still covers the cell.
vec3 crt_yiq_at(int m, int row)
{
  vec2 cell = vec2(g_ws, float(g_lines));
  vec2 pc = (vec2(float(m), float(row)) + 0.5) / cell;
  vec3 c = crt_src(pc - g_e_off);
  if (g_e_two)
    c = 0.5 * (c + crt_src(pc + g_e_off));
  return crt_rgb_to_yiq(clamp(c, vec3(0.0), vec3(1.0)));
}

// Input sample m of `row` for the kernels: (Y, chroma rotated by the carrier phase of the line
// being decoded, q). RF: plus the multipath ghost, an echo of the signal delayed by g_ghost_d samples
// (its chroma arrives at another carrier phase; with each sample rotated at its own position that is
// just the same rotation at the earlier sample).
vec4 crt_E(int m, int row, int q)
{
  int mf = crt_fold4(m);
  vec3 s = crt_yiq_at(mf, row);
  vec2 z = crt_rot(s.yz, m + q);
#if CRT_SIGNAL == 3
  if (g_ghost > 0.0)
  {
    int mg = m - g_ghost_d;
    vec3 t = crt_yiq_at(crt_fold4(mg), row);
    s.x += g_ghost * t.x;
    z += g_ghost * crt_rot(t.yz, mg + q);
  }
#endif
  return vec4(s.x, z, 0.0);
}

// Mains hum (LM ntsc_filter): 60 Hz ripple on the gain beating against the 59.94 Hz fields.
float crt_hum(int row)
{
#if CRT_SIGNAL == 3
  return 1.0 - g_hum * (0.5 + 0.5 * sin(6.2831853 * (float(row) / float(g_lines) + g_hum_phase)));
#else
  return 1.0;
#endif
}

#if CRT_SIGNAL == 3
// White noise (new every field) and the interfering carrier (LM ntsc_filter). LM adds them after the
// encoder / tuner filters; here they join the luma input of the kernels (one kernel set less). The
// TV's luma filter (3.4 MHz on RF) is narrower than the tuner, so the snow looks the same; its
// colour part is a little weaker.
float crt_added(int m, int row)
{
  int mf = crt_fold4(m);
  float v = 0.0;
  if (g_interf > 0.0)
    v += g_interf * sin(6.2831853 * (float(mf) * 0.113 + float(row) * 0.31 + g_interf_phase));
  if (g_noise > 0.0)
  {
    // two 16-bit uniform numbers from one hash: triangular noise of unit variance (LM: two hashes)
    uint h = crt_hash3(uint(mf), uint(row), uint(g_field & 0xFFFF));
    float a = float(h & 0xFFFFu) / 65536.0;
    float b = float(h >> 16u) / 65536.0;
    v += g_noise * (a + b - 1.0) * 2.449;
  }
  return v;
}
#endif

#endif

CRT_ARR vec4 KYh_notch_0[41] = vec4[41](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.00578394423, 0.00337829491, 0.0083614279, -0.00244933336),
  vec4(0.00704604052, -0.000434496385, 0.00859878045, 0.00903329875),
  vec4(-0.00493963, -0.0155002764, -0.00539489899, 0.0161789608),
  vec4(-0.0173708546, -0.0239311791, -0.0219937747, 0.00395162389),
  vec4(-0.00710035509, -0.000224426968, -0.0177501668, -0.0217804162),
  vec4(0.0232809875, 0.0487012657, 0.0126774826, -0.0315861213),
  vec4(0.0329233344, 0.0703866922, 0.0397644685, -0.00474584602),
  vec4(-0.0104798377, 0.0181061906, 0.0267043029, 0.0375746468),
  vec4(-0.0691077128, -0.079558292, -0.0225189616, 0.0467365982),
  vec4(-0.0485871505, -0.12512897, -0.0566433297, 0.00343831558),
  vec4(0.0993544947, -0.0532379554, -0.0324640139, -0.0506065138),
  vec4(0.295611863, 0.0822276724, 0.0295154567, -0.0544253605),
  vec4(0.38703661, 0.15043096, 0.0624385867, 5.64352366e-18),
  vec4(0.295611863, 0.0822276724, 0.0295154567, 0.0544253605),
  vec4(0.0993544947, -0.0532379554, -0.0324640139, 0.0506065138),
  vec4(-0.0485871505, -0.12512897, -0.0566433297, -0.00343831558),
  vec4(-0.0691077128, -0.079558292, -0.0225189616, -0.0467365982),
  vec4(-0.0104798377, 0.0181061906, 0.0267043029, -0.0375746468),
  vec4(0.0329233344, 0.0703866922, 0.0397644685, 0.00474584602),
  vec4(0.0232809875, 0.0487012657, 0.0126774826, 0.0315861213),
  vec4(-0.00710035509, -0.000224426968, -0.0177501668, 0.0217804162),
  vec4(-0.0173708546, -0.0239311791, -0.0219937747, -0.00395162389),
  vec4(-0.00493963, -0.0155002764, -0.00539489899, -0.0161789608),
  vec4(0.00704604052, -0.000434496385, 0.00859878045, -0.00903329875),
  vec4(0.00578394423, 0.00337829491, 0.0083614279, 0.00244933336),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC0_notch_0[35] = vec4[35](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(-0.000618284189, 0.00505892663, -0.0050160121, -0.000576265354),
  vec4(0.00614177465, 0.00142988168, -0.00143374211, 0.00621127038),
  vec4(0.00196870359, -0.00626051914, 0.00610368579, 0.00203332722),
  vec4(-0.00434749091, -0.00165504418, 0.00149273997, -0.00453344327),
  vec4(0.0010459161, 0.000773529737, -0.000581039147, 0.000772564865),
  vec4(-0.00481297722, -0.006222135, 0.00658783358, -0.00467170765),
  vec4(-0.0155790024, 0.0110604285, -0.0111080216, -0.0151653115),
  vec4(0.0173736544, 0.0277422272, -0.0281394255, 0.0174411122),
  vec4(0.0438919023, -0.022325876, 0.0221426198, 0.0435803553),
  vec4(-0.0238208131, -0.0610868252, 0.0612482621, -0.0240870914),
  vec4(-0.0777496803, 0.0221200842, -0.0218308224, -0.0777736066),
  vec4(0.0166236037, 0.0915346557, -0.0913348162, 0.0168695022),
  vec4(0.100484218, -0.00892199753, 0.00876637171, 0.100815998),
  vec4(0.000806813602, -0.104052861, 0.10364905, 0.000764894629),
  vec4(-0.100029633, -0.0101820903, 0.0101096344, -0.100436984),
  vec4(-0.0170885188, 0.0909817719, -0.0906370823, -0.0172477994),
  vec4(0.0774667482, 0.0211621019, -0.0209693353, 0.0777095391),
  vec4(0.0217962046, -0.0623500262, 0.0622127693, 0.0219727729),
  vec4(-0.0465278087, -0.0197491475, 0.0196184799, -0.0465779921),
  vec4(-0.0150254304, 0.032357581, -0.0323682362, -0.0150916809),
  vec4(0.0210655126, 0.0094718453, -0.00946126898, 0.021024616),
  vec4(0.00429088813, -0.0127240922, 0.0127641001, 0.00425121753),
  vec4(-0.00711892342, -8.72377624e-05, 0.000139782795, -0.00709117162),
  vec4(0.00267079992, 0.00373534503, -0.00374529062, 0.00272030557),
  vec4(0.0020259963, -0.00403317918, 0.00398921557, 0.00202445059),
  vec4(-0.00408989725, -0.00122348911, 0.0012209946, -0.0040924976),
  vec4(-0.00084427531, 0.00344614557, -0.0034204473, -0.000846374773),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC1_notch_0[35] = vec4[35](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.000192086024, 0.00751999027, 0.000912121138, 1.38867105e-06),
  vec4(0.0106174659, 1.27262884e-05, -4.65340002e-06, 0.00271689316),
  vec4(0.000458287712, -0.0124679422, 0.00954343538, 1.20837286e-05),
  vec4(-0.010692889, -0.000108671239, -1.76919371e-05, -0.0168971969),
  vec4(0.00351892569, 0.00529046412, -0.0214254757, 3.13555564e-05),
  vec4(-0.0055942008, -0.01140198, -3.65331692e-05, 0.0196687072),
  vec4(-0.0278916397, 0.0190965705, 0.00341995931, 5.53871326e-05),
  vec4(0.033962574, 0.0508754046, -5.74453591e-05, 0.0250318778),
  vec4(0.0834255754, -0.046439859, 0.0710104398, 7.94187088e-05),
  vec4(-0.0516554349, -0.119337831, -7.62865911e-05, -0.124706523),
  vec4(-0.155660009, 0.0494059064, -0.181835202, 9.86905366e-05),
  vec4(0.0371974541, 0.186320545, -8.93251282e-05, 0.231051015),
  vec4(0.205696463, -0.0192904388, 0.261372057, 0.000109385594),
  vec4(0.00287453255, -0.21282222, -9.39785283e-05, -0.271644415),
  vec4(-0.203248555, -0.0238708304, -0.255211316, 0.000109385594),
  vec4(-0.0387623392, 0.182743986, -8.93251282e-05, 0.221295681),
  vec4(0.152874659, 0.0466036581, 0.172850706, 9.86905366e-05),
  vec4(0.0456955243, -0.120524885, -7.62865911e-05, -0.122147772),
  vec4(-0.0887862967, -0.0389276601, -0.0762420557, 7.94187088e-05),
  vec4(-0.0275994596, 0.06160191, -5.74453591e-05, 0.0398106857),
  vec4(0.040899331, 0.01551161, 0.0158877369, 5.53871326e-05),
  vec4(0.00540682328, -0.0262360054, -3.65331692e-05, -0.00251310082),
  vec4(-0.0164859694, 0.00184526471, 0.00258945185, 3.13555564e-05),
  vec4(0.00569917637, 0.0103101715, -1.76919371e-05, -0.00320149918),
  vec4(0.00639136301, -0.00697579918, -0.00213059958, 1.20837286e-05),
  vec4(-0.00643619912, -0.00381449462, -4.65340002e-06, 0.00078470369),
  vec4(-0.00208781302, 0.00510488588, -7.39728296e-05, 1.38867105e-06),
  vec4(0.0),
  vec4(0.0));

vec3 crt_row_notch_0(int row, vec3 X, int q)
{
  float cmin = min(X.r, min(X.g, X.b));
  int cA = int(floor(cmin - 0.5));
  float o = float(cA - 2) * 1.06060606;
  float ob = floor(o);
  float phi = o - ob;
  int n0 = int(ob) + (0);  // sample of decoded output 0
  float ax = ARTIFACTS;
  float hum0 = crt_hum(row);
  float ya0 = 0.0, yb0 = 0.0;
  float ya1 = 0.0, yb1 = 0.0;
  float ya2 = 0.0, yb2 = 0.0;
  float ya3 = 0.0, yb3 = 0.0;
  float ya4 = 0.0, yb4 = 0.0;
  float ya5 = 0.0, yb5 = 0.0;
  float ya6 = 0.0, yb6 = 0.0;
  float ya7 = 0.0, yb7 = 0.0;
  float ya8 = 0.0, yb8 = 0.0;
  vec2 z0 = vec2(0.0), z1 = vec2(0.0);
  for (int i = 0; i < 33; i++)
  {
    int m = n0 + (-12) + i;
    vec4 e = crt_E(m, row, q) * hum0;  // Y, Zr.re, Zr.im, added composite
    e.x += crt_added(m, row);  // RF snow / interference (see crt_added)
    int p = 32 - i;
    vec2 el = ax * e.yz;
    { vec4 k = KYh_notch_0[p + 0]; ya0 += k.x * e.x + k.z * el.x + k.w * el.y; yb0 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 1]; ya1 += k.x * e.x + k.z * el.x + k.w * el.y; yb1 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 2]; ya2 += k.x * e.x + k.z * el.x + k.w * el.y; yb2 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 3]; ya3 += k.x * e.x + k.z * el.x + k.w * el.y; yb3 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 4]; ya4 += k.x * e.x + k.z * el.x + k.w * el.y; yb4 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 5]; ya5 += k.x * e.x + k.z * el.x + k.w * el.y; yb5 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 6]; ya6 += k.x * e.x + k.z * el.x + k.w * el.y; yb6 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 7]; ya7 += k.x * e.x + k.z * el.x + k.w * el.y; yb7 += k.y * e.x; }
    { vec4 k = KYh_notch_0[p + 8]; ya8 += k.x * e.x + k.z * el.x + k.w * el.y; yb8 += k.y * e.x; }
    int pc = 30 - i;
    z0 += KC0_notch_0[pc + 2].xy * e.y + KC0_notch_0[pc + 2].zw * e.z + ax * (KC1_notch_0[pc + 2].xy * e.x);
    z1 += KC0_notch_0[pc + 4].xy * e.y + KC0_notch_0[pc + 4].zw * e.z + ax * (KC1_notch_0[pc + 4].xy * e.x);
  }
  float sh = SHARPENING;
  float gain = g_sig_gain;
  vec2 c0 = crt_unrot(z0, n0 + 2 + q) * (gain * COLOR);
  vec2 c1 = crt_unrot(z1, n0 + 4 + q) * (gain * COLOR);
  vec3 d0 = crt_decode(g_sig_black + gain * (ya0 + sh * yb0), mix(c0, c1, -0.5));
  vec3 d1 = crt_decode(g_sig_black + gain * (ya1 + sh * yb1), mix(c0, c1, -0.5));
  vec3 d2 = crt_decode(g_sig_black + gain * (ya2 + sh * yb2), mix(c0, c1, 0.0));
  vec3 d3 = crt_decode(g_sig_black + gain * (ya3 + sh * yb3), mix(c0, c1, 0.5));
  vec3 d4 = crt_decode(g_sig_black + gain * (ya4 + sh * yb4), mix(c0, c1, 1.0));
  vec3 d5 = crt_decode(g_sig_black + gain * (ya5 + sh * yb5), mix(c0, c1, 1.5));
  vec3 d6 = crt_decode(g_sig_black + gain * (ya6 + sh * yb6), mix(c0, c1, 1.5));
  vec3 d7 = crt_decode(g_sig_black + gain * (ya7 + sh * yb7), mix(c0, c1, 1.5));
  vec3 d8 = crt_decode(g_sig_black + gain * (ya8 + sh * yb8), mix(c0, c1, 1.5));
  vec3 l0_0;
  { float s = 0.0303030303 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l0_0 = crt_lin(mix(hi ? d1 : d0, hi ? d2 : d1, fr)); }
  vec3 L0 = (l0_0) * 1.0;
  vec3 l1_0;
  { float s = 0.0909090909 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l1_0 = crt_lin(mix(hi ? d2 : d1, hi ? d3 : d2, fr)); }
  vec3 L1 = (l1_0) * 1.0;
  vec3 l2_0;
  { float s = 0.151515152 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l2_0 = crt_lin(mix(hi ? d3 : d2, hi ? d4 : d3, fr)); }
  vec3 L2 = (l2_0) * 1.0;
  vec3 l3_0;
  { float s = 0.212121212 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l3_0 = crt_lin(mix(hi ? d4 : d3, hi ? d5 : d4, fr)); }
  vec3 L3 = (l3_0) * 1.0;
  vec3 l4_0;
  { float s = 0.272727273 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l4_0 = crt_lin(mix(hi ? d5 : d4, hi ? d6 : d5, fr)); }
  vec3 L4 = (l4_0) * 1.0;
  vec3 l5_0;
  { float s = 0.333333333 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l5_0 = crt_lin(mix(hi ? d6 : d5, hi ? d7 : d6, fr)); }
  vec3 L5 = (l5_0) * 1.0;
  vec3 l6_0;
  { float s = 0.393939394 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l6_0 = crt_lin(mix(hi ? d7 : d6, hi ? d8 : d7, fr)); }
  vec3 L6 = (l6_0) * 1.0;
  vec3 H0 = vec3(0.0), H1 = vec3(0.0), H2 = vec3(0.0);
  { float w = g_hs_w[2];
    H0 += w * L0; H1 += w * L1; H2 += w * L2; }
  { float w = g_hs_w[1];
    H0 += w * L1; H1 += w * L2; H2 += w * L3; }
  { float w = g_hs_w[0];
    H0 += w * L2; H1 += w * L3; H2 += w * L4; }
  { float w = g_hs_w[1];
    H0 += w * L3; H1 += w * L4; H2 += w * L5; }
  { float w = g_hs_w[2];
    H0 += w * L4; H1 += w * L5; H2 += w * L6; }
  return crt_bilerp_guns(X, cA, H0, H1, H2);
}

CRT_ARR vec4 KYh_notch_1[55] = vec4[55](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.00578394423, 0.00337829491, 0.0083614279, -0.00244933336),
  vec4(0.00704604052, -0.000434496385, 0.00859878045, 0.00903329875),
  vec4(-0.00493963, -0.0155002764, -0.00539489899, 0.0161789608),
  vec4(-0.0173708546, -0.0239311791, -0.0219937747, 0.00395162389),
  vec4(-0.00710035509, -0.000224426968, -0.0177501668, -0.0217804162),
  vec4(0.0232809875, 0.0487012657, 0.0126774826, -0.0315861213),
  vec4(0.0329233344, 0.0703866922, 0.0397644685, -0.00474584602),
  vec4(-0.0104798377, 0.0181061906, 0.0267043029, 0.0375746468),
  vec4(-0.0691077128, -0.079558292, -0.0225189616, 0.0467365982),
  vec4(-0.0485871505, -0.12512897, -0.0566433297, 0.00343831558),
  vec4(0.0993544947, -0.0532379554, -0.0324640139, -0.0506065138),
  vec4(0.295611863, 0.0822276724, 0.0295154567, -0.0544253605),
  vec4(0.38703661, 0.15043096, 0.0624385867, 5.64352366e-18),
  vec4(0.295611863, 0.0822276724, 0.0295154567, 0.0544253605),
  vec4(0.0993544947, -0.0532379554, -0.0324640139, 0.0506065138),
  vec4(-0.0485871505, -0.12512897, -0.0566433297, -0.00343831558),
  vec4(-0.0691077128, -0.079558292, -0.0225189616, -0.0467365982),
  vec4(-0.0104798377, 0.0181061906, 0.0267043029, -0.0375746468),
  vec4(0.0329233344, 0.0703866922, 0.0397644685, 0.00474584602),
  vec4(0.0232809875, 0.0487012657, 0.0126774826, 0.0315861213),
  vec4(-0.00710035509, -0.000224426968, -0.0177501668, 0.0217804162),
  vec4(-0.0173708546, -0.0239311791, -0.0219937747, -0.00395162389),
  vec4(-0.00493963, -0.0155002764, -0.00539489899, -0.0161789608),
  vec4(0.00704604052, -0.000434496385, 0.00859878045, -0.00903329875),
  vec4(0.00578394423, 0.00337829491, 0.0083614279, 0.00244933336),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC0_notch_1[42] = vec4[42](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(-0.000618284189, 0.00505892663, -0.0050160121, -0.000576265354),
  vec4(0.00614177465, 0.00142988168, -0.00143374211, 0.00621127038),
  vec4(0.00196870359, -0.00626051914, 0.00610368579, 0.00203332722),
  vec4(-0.00434749091, -0.00165504418, 0.00149273997, -0.00453344327),
  vec4(0.0010459161, 0.000773529737, -0.000581039147, 0.000772564865),
  vec4(-0.00481297722, -0.006222135, 0.00658783358, -0.00467170765),
  vec4(-0.0155790024, 0.0110604285, -0.0111080216, -0.0151653115),
  vec4(0.0173736544, 0.0277422272, -0.0281394255, 0.0174411122),
  vec4(0.0438919023, -0.022325876, 0.0221426198, 0.0435803553),
  vec4(-0.0238208131, -0.0610868252, 0.0612482621, -0.0240870914),
  vec4(-0.0777496803, 0.0221200842, -0.0218308224, -0.0777736066),
  vec4(0.0166236037, 0.0915346557, -0.0913348162, 0.0168695022),
  vec4(0.100484218, -0.00892199753, 0.00876637171, 0.100815998),
  vec4(0.000806813602, -0.104052861, 0.10364905, 0.000764894629),
  vec4(-0.100029633, -0.0101820903, 0.0101096344, -0.100436984),
  vec4(-0.0170885188, 0.0909817719, -0.0906370823, -0.0172477994),
  vec4(0.0774667482, 0.0211621019, -0.0209693353, 0.0777095391),
  vec4(0.0217962046, -0.0623500262, 0.0622127693, 0.0219727729),
  vec4(-0.0465278087, -0.0197491475, 0.0196184799, -0.0465779921),
  vec4(-0.0150254304, 0.032357581, -0.0323682362, -0.0150916809),
  vec4(0.0210655126, 0.0094718453, -0.00946126898, 0.021024616),
  vec4(0.00429088813, -0.0127240922, 0.0127641001, 0.00425121753),
  vec4(-0.00711892342, -8.72377624e-05, 0.000139782795, -0.00709117162),
  vec4(0.00267079992, 0.00373534503, -0.00374529062, 0.00272030557),
  vec4(0.0020259963, -0.00403317918, 0.00398921557, 0.00202445059),
  vec4(-0.00408989725, -0.00122348911, 0.0012209946, -0.0040924976),
  vec4(-0.00084427531, 0.00344614557, -0.0034204473, -0.000846374773),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC1_notch_1[42] = vec4[42](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.000192086024, 0.00751999027, 0.000912121138, 1.38867105e-06),
  vec4(0.0106174659, 1.27262884e-05, -4.65340002e-06, 0.00271689316),
  vec4(0.000458287712, -0.0124679422, 0.00954343538, 1.20837286e-05),
  vec4(-0.010692889, -0.000108671239, -1.76919371e-05, -0.0168971969),
  vec4(0.00351892569, 0.00529046412, -0.0214254757, 3.13555564e-05),
  vec4(-0.0055942008, -0.01140198, -3.65331692e-05, 0.0196687072),
  vec4(-0.0278916397, 0.0190965705, 0.00341995931, 5.53871326e-05),
  vec4(0.033962574, 0.0508754046, -5.74453591e-05, 0.0250318778),
  vec4(0.0834255754, -0.046439859, 0.0710104398, 7.94187088e-05),
  vec4(-0.0516554349, -0.119337831, -7.62865911e-05, -0.124706523),
  vec4(-0.155660009, 0.0494059064, -0.181835202, 9.86905366e-05),
  vec4(0.0371974541, 0.186320545, -8.93251282e-05, 0.231051015),
  vec4(0.205696463, -0.0192904388, 0.261372057, 0.000109385594),
  vec4(0.00287453255, -0.21282222, -9.39785283e-05, -0.271644415),
  vec4(-0.203248555, -0.0238708304, -0.255211316, 0.000109385594),
  vec4(-0.0387623392, 0.182743986, -8.93251282e-05, 0.221295681),
  vec4(0.152874659, 0.0466036581, 0.172850706, 9.86905366e-05),
  vec4(0.0456955243, -0.120524885, -7.62865911e-05, -0.122147772),
  vec4(-0.0887862967, -0.0389276601, -0.0762420557, 7.94187088e-05),
  vec4(-0.0275994596, 0.06160191, -5.74453591e-05, 0.0398106857),
  vec4(0.040899331, 0.01551161, 0.0158877369, 5.53871326e-05),
  vec4(0.00540682328, -0.0262360054, -3.65331692e-05, -0.00251310082),
  vec4(-0.0164859694, 0.00184526471, 0.00258945185, 3.13555564e-05),
  vec4(0.00569917637, 0.0103101715, -1.76919371e-05, -0.00320149918),
  vec4(0.00639136301, -0.00697579918, -0.00213059958, 1.20837286e-05),
  vec4(-0.00643619912, -0.00381449462, -4.65340002e-06, 0.00078470369),
  vec4(-0.00208781302, 0.00510488588, -7.39728296e-05, 1.38867105e-06),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));

vec3 crt_row_notch_1(int row, vec3 X, int q)
{
  float cmin = min(X.r, min(X.g, X.b));
  int cA = int(floor(cmin - 0.5));
  float o = float(cA - 2) * 2.12121212;
  float ob = floor(o);
  float phi = o - ob;
  int n0 = int(ob) + (0);  // sample of decoded output 0
  float ax = ARTIFACTS;
  float hum0 = crt_hum(row);
  float ya0 = 0.0, yb0 = 0.0;
  float ya1 = 0.0, yb1 = 0.0;
  float ya2 = 0.0, yb2 = 0.0;
  float ya3 = 0.0, yb3 = 0.0;
  float ya4 = 0.0, yb4 = 0.0;
  float ya5 = 0.0, yb5 = 0.0;
  float ya6 = 0.0, yb6 = 0.0;
  float ya7 = 0.0, yb7 = 0.0;
  float ya8 = 0.0, yb8 = 0.0;
  float ya9 = 0.0, yb9 = 0.0;
  float ya10 = 0.0, yb10 = 0.0;
  float ya11 = 0.0, yb11 = 0.0;
  float ya12 = 0.0, yb12 = 0.0;
  float ya13 = 0.0, yb13 = 0.0;
  float ya14 = 0.0, yb14 = 0.0;
  float ya15 = 0.0, yb15 = 0.0;
  vec2 z0 = vec2(0.0), z1 = vec2(0.0);
  for (int i = 0; i < 40; i++)
  {
    int m = n0 + (-12) + i;
    vec4 e = crt_E(m, row, q) * hum0;  // Y, Zr.re, Zr.im, added composite
    e.x += crt_added(m, row);  // RF snow / interference (see crt_added)
    int p = 39 - i;
    vec2 el = ax * e.yz;
    { vec4 k = KYh_notch_1[p + 0]; ya0 += k.x * e.x + k.z * el.x + k.w * el.y; yb0 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 1]; ya1 += k.x * e.x + k.z * el.x + k.w * el.y; yb1 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 2]; ya2 += k.x * e.x + k.z * el.x + k.w * el.y; yb2 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 3]; ya3 += k.x * e.x + k.z * el.x + k.w * el.y; yb3 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 4]; ya4 += k.x * e.x + k.z * el.x + k.w * el.y; yb4 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 5]; ya5 += k.x * e.x + k.z * el.x + k.w * el.y; yb5 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 6]; ya6 += k.x * e.x + k.z * el.x + k.w * el.y; yb6 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 7]; ya7 += k.x * e.x + k.z * el.x + k.w * el.y; yb7 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 8]; ya8 += k.x * e.x + k.z * el.x + k.w * el.y; yb8 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 9]; ya9 += k.x * e.x + k.z * el.x + k.w * el.y; yb9 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 10]; ya10 += k.x * e.x + k.z * el.x + k.w * el.y; yb10 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 11]; ya11 += k.x * e.x + k.z * el.x + k.w * el.y; yb11 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 12]; ya12 += k.x * e.x + k.z * el.x + k.w * el.y; yb12 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 13]; ya13 += k.x * e.x + k.z * el.x + k.w * el.y; yb13 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 14]; ya14 += k.x * e.x + k.z * el.x + k.w * el.y; yb14 += k.y * e.x; }
    { vec4 k = KYh_notch_1[p + 15]; ya15 += k.x * e.x + k.z * el.x + k.w * el.y; yb15 += k.y * e.x; }
    int pc = 34 - i;
    z0 += KC0_notch_1[pc + 5].xy * e.y + KC0_notch_1[pc + 5].zw * e.z + ax * (KC1_notch_1[pc + 5].xy * e.x);
    z1 += KC0_notch_1[pc + 7].xy * e.y + KC0_notch_1[pc + 7].zw * e.z + ax * (KC1_notch_1[pc + 7].xy * e.x);
  }
  float sh = SHARPENING;
  float gain = g_sig_gain;
  vec2 c0 = crt_unrot(z0, n0 + 5 + q) * (gain * COLOR);
  vec2 c1 = crt_unrot(z1, n0 + 7 + q) * (gain * COLOR);
  vec3 d0 = crt_decode(g_sig_black + gain * (ya0 + sh * yb0), mix(c0, c1, -0.5));
  vec3 d1 = crt_decode(g_sig_black + gain * (ya1 + sh * yb1), mix(c0, c1, -0.5));
  vec3 d2 = crt_decode(g_sig_black + gain * (ya2 + sh * yb2), mix(c0, c1, -0.5));
  vec3 d3 = crt_decode(g_sig_black + gain * (ya3 + sh * yb3), mix(c0, c1, -0.5));
  vec3 d4 = crt_decode(g_sig_black + gain * (ya4 + sh * yb4), mix(c0, c1, -0.5));
  vec3 d5 = crt_decode(g_sig_black + gain * (ya5 + sh * yb5), mix(c0, c1, 0.0));
  vec3 d6 = crt_decode(g_sig_black + gain * (ya6 + sh * yb6), mix(c0, c1, 0.5));
  vec3 d7 = crt_decode(g_sig_black + gain * (ya7 + sh * yb7), mix(c0, c1, 1.0));
  vec3 d8 = crt_decode(g_sig_black + gain * (ya8 + sh * yb8), mix(c0, c1, 1.5));
  vec3 d9 = crt_decode(g_sig_black + gain * (ya9 + sh * yb9), mix(c0, c1, 1.5));
  vec3 d10 = crt_decode(g_sig_black + gain * (ya10 + sh * yb10), mix(c0, c1, 1.5));
  vec3 d11 = crt_decode(g_sig_black + gain * (ya11 + sh * yb11), mix(c0, c1, 1.5));
  vec3 d12 = crt_decode(g_sig_black + gain * (ya12 + sh * yb12), mix(c0, c1, 1.5));
  vec3 d13 = crt_decode(g_sig_black + gain * (ya13 + sh * yb13), mix(c0, c1, 1.5));
  vec3 d14 = crt_decode(g_sig_black + gain * (ya14 + sh * yb14), mix(c0, c1, 1.5));
  vec3 d15 = crt_decode(g_sig_black + gain * (ya15 + sh * yb15), mix(c0, c1, 1.5));
  vec3 l0_0;
  { float s = 0.0303030303 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l0_0 = crt_lin(mix(hi ? d1 : d0, hi ? d2 : d1, fr)); }
  vec3 l0_1;
  { float s = 0.0909090909 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l0_1 = crt_lin(mix(hi ? d2 : d1, hi ? d3 : d2, fr)); }
  vec3 L0 = (l0_0 + l0_1) * 0.5;
  vec3 l1_0;
  { float s = 0.151515152 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l1_0 = crt_lin(mix(hi ? d3 : d2, hi ? d4 : d3, fr)); }
  vec3 l1_1;
  { float s = 0.212121212 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l1_1 = crt_lin(mix(hi ? d4 : d3, hi ? d5 : d4, fr)); }
  vec3 L1 = (l1_0 + l1_1) * 0.5;
  vec3 l2_0;
  { float s = 0.272727273 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l2_0 = crt_lin(mix(hi ? d5 : d4, hi ? d6 : d5, fr)); }
  vec3 l2_1;
  { float s = 0.333333333 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l2_1 = crt_lin(mix(hi ? d6 : d5, hi ? d7 : d6, fr)); }
  vec3 L2 = (l2_0 + l2_1) * 0.5;
  vec3 l3_0;
  { float s = 0.393939394 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l3_0 = crt_lin(mix(hi ? d7 : d6, hi ? d8 : d7, fr)); }
  vec3 l3_1;
  { float s = 0.454545455 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l3_1 = crt_lin(mix(hi ? d8 : d7, hi ? d9 : d8, fr)); }
  vec3 L3 = (l3_0 + l3_1) * 0.5;
  vec3 l4_0;
  { float s = 0.515151515 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l4_0 = crt_lin(mix(hi ? d9 : d8, hi ? d10 : d9, fr)); }
  vec3 l4_1;
  { float s = 0.575757576 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l4_1 = crt_lin(mix(hi ? d10 : d9, hi ? d11 : d10, fr)); }
  vec3 L4 = (l4_0 + l4_1) * 0.5;
  vec3 l5_0;
  { float s = 0.636363636 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l5_0 = crt_lin(mix(hi ? d11 : d10, hi ? d12 : d11, fr)); }
  vec3 l5_1;
  { float s = 0.696969697 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l5_1 = crt_lin(mix(hi ? d12 : d11, hi ? d13 : d12, fr)); }
  vec3 L5 = (l5_0 + l5_1) * 0.5;
  vec3 l6_0;
  { float s = 0.757575758 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l6_0 = crt_lin(mix(hi ? d13 : d12, hi ? d14 : d13, fr)); }
  vec3 l6_1;
  { float s = 0.818181818 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l6_1 = crt_lin(mix(hi ? d14 : d13, hi ? d15 : d14, fr)); }
  vec3 L6 = (l6_0 + l6_1) * 0.5;
  vec3 H0 = vec3(0.0), H1 = vec3(0.0), H2 = vec3(0.0);
  { float w = g_hs_w[2];
    H0 += w * L0; H1 += w * L1; H2 += w * L2; }
  { float w = g_hs_w[1];
    H0 += w * L1; H1 += w * L2; H2 += w * L3; }
  { float w = g_hs_w[0];
    H0 += w * L2; H1 += w * L3; H2 += w * L4; }
  { float w = g_hs_w[1];
    H0 += w * L3; H1 += w * L4; H2 += w * L5; }
  { float w = g_hs_w[2];
    H0 += w * L4; H1 += w * L5; H2 += w * L6; }
  return crt_bilerp_guns(X, cA, H0, H1, H2);
}

CRT_ARR vec4 KYh_comb_0[41] = vec4[41](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(-0.0044919286, -0.00687026328, 0.00100959123, 0.00228053449),
  vec4(-0.00563128529, -0.0131185263, -0.000110959491, 0.000339917765),
  vec4(0.00853646359, -0.00206302153, 0.00359456839, 0.00220017436),
  vec4(0.0126475414, 0.00605676953, -0.00181093582, 0.0112989011),
  vec4(-0.0129720116, -0.00609693028, -0.021150608, 0.00445298844),
  vec4(-0.0247199152, 0.000721734822, -0.0187472079, -0.0291556242),
  vec4(0.0180836792, 0.0555693089, 0.0295443721, -0.0403531846),
  vec4(0.0476140479, 0.0762030159, 0.0641739859, 0.017197346),
  vec4(-0.0214440096, -0.0319137209, 0.00878783763, 0.0819806329),
  vec4(-0.0950935701, -0.171659962, -0.086216089, 0.0439968882),
  vec4(0.0249794137, -0.127624708, -0.0804291973, -0.0727283253),
  vec4(0.315042172, 0.10166365, 0.0419285796, -0.10840428),
  vec4(0.47485773, 0.238265308, 0.119004273, 7.44163221e-18),
  vec4(0.315042172, 0.10166365, 0.0419285796, 0.10840428),
  vec4(0.0249794137, -0.127624708, -0.0804291973, 0.0727283253),
  vec4(-0.0950935701, -0.171659962, -0.086216089, -0.0439968882),
  vec4(-0.0214440096, -0.0319137209, 0.00878783763, -0.0819806329),
  vec4(0.0476140479, 0.0762030159, 0.0641739859, -0.017197346),
  vec4(0.0180836792, 0.0555693089, 0.0295443721, 0.0403531846),
  vec4(-0.0247199152, 0.000721734822, -0.0187472079, 0.0291556242),
  vec4(-0.0129720116, -0.00609693028, -0.021150608, -0.00445298844),
  vec4(0.0126475414, 0.00605676953, -0.00181093582, -0.0112989011),
  vec4(0.00853646359, -0.00206302153, 0.00359456839, -0.00220017436),
  vec4(-0.00563128529, -0.0131185263, -0.000110959491, -0.000339917765),
  vec4(-0.0044919286, -0.00687026328, 0.00100959123, -0.00228053449),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KYc_comb_0[41] = vec4[41](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.00475214392, -0.00284776359, -0.00305129229, -0.000162291824),
  vec4(0.0114954328, 0.00669110775, -0.0031406388, -0.000532051766),
  vec4(0.00291556892, 0.00520268821, -0.00572468207, -0.00504970489),
  vec4(-0.00188603749, 0.00803071992, 0.00267398857, -0.0150898069),
  vec4(0.0119878834, 0.0249624599, 0.0248647051, -0.006501118),
  vec4(0.00332671993, 0.011740963, 0.0230563254, 0.0305433727),
  vec4(-0.0567194795, -0.0589230752, -0.027519629, 0.0445311797),
  vec4(-0.0832125899, -0.0962750122, -0.0658940735, -0.0129406052),
  vec4(0.0221546767, 0.00470773921, -0.0131224047, -0.0806460849),
  vec4(0.164671582, 0.152607092, 0.0823969849, -0.0467331111),
  vec4(0.128007064, 0.128542146, 0.080137589, 0.0676239671),
  vec4(-0.093490926, -0.0802886912, -0.0380405101, 0.104445596),
  vec4(-0.22677404, -0.208300748, -0.113272538, -9.00442734e-18),
  vec4(-0.093490926, -0.0802886912, -0.0380405101, -0.104445596),
  vec4(0.128007064, 0.128542146, 0.080137589, -0.0676239671),
  vec4(0.164671582, 0.152607092, 0.0823969849, 0.0467331111),
  vec4(0.0221546767, 0.00470773921, -0.0131224047, 0.0806460849),
  vec4(-0.0832125899, -0.0962750122, -0.0658940735, 0.0129406052),
  vec4(-0.0567194795, -0.0589230752, -0.027519629, -0.0445311797),
  vec4(0.00332671993, 0.011740963, 0.0230563254, -0.0305433727),
  vec4(0.0119878834, 0.0249624599, 0.0248647051, 0.006501118),
  vec4(-0.00188603749, 0.00803071992, 0.00267398857, 0.0150898069),
  vec4(0.00291556892, 0.00520268821, -0.00572468207, 0.00504970489),
  vec4(0.0114954328, 0.00669110775, -0.0031406388, 0.000532051766),
  vec4(0.00475214392, -0.00284776359, -0.00305129229, 0.000162291824),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC0_comb_0[35] = vec4[35](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.00190851361, 0.00308907051, -0.00314527777, 0.00197052039),
  vec4(0.00548825679, -0.00202981112, 0.00194487026, 0.00548544317),
  vec4(-0.00144601186, -0.00744027834, 0.0073090475, -0.00150200397),
  vec4(-0.00756713824, 0.000782175127, -0.000825264641, -0.00781102299),
  vec4(0.00105553559, 0.00553129339, -0.00521143618, 0.000849585654),
  vec4(-0.000259562966, -0.00329022011, 0.00368173299, 3.45160703e-05),
  vec4(-0.0103401897, 0.00811069063, -0.00827822723, -0.0098080868),
  vec4(0.0172151934, 0.0213598662, -0.0219273444, 0.017251919),
  vec4(0.0382203623, -0.0252177548, 0.024967294, 0.0377478541),
  vec4(-0.0293127232, -0.0576193027, 0.0578753782, -0.0297280396),
  vec4(-0.0782386248, 0.0288484351, -0.02838015, -0.0782751621),
  vec4(0.0216782293, 0.0959538142, -0.095632869, 0.0220608468),
  vec4(0.106740423, -0.0108373322, 0.0106449097, 0.107249042),
  vec4(0.00218484968, -0.110369967, 0.109808627, 0.00220992448),
  vec4(-0.104629787, -0.0143946551, 0.0141904047, -0.105124001),
  vec4(-0.022934067, 0.0926547519, -0.0923107423, -0.0232381022),
  vec4(0.075414905, 0.0269545915, -0.0266510093, 0.0755766145),
  vec4(0.0251939171, -0.0573520317, 0.0573401141, 0.0254083896),
  vec4(-0.0408790241, -0.0201017964, 0.0200156571, -0.0408150045),
  vec4(-0.0130615398, 0.0274672706, -0.0275396779, -0.0130431804),
  vec4(0.0178823296, 0.00598637559, -0.00606758308, 0.0178391884),
  vec4(0.000461826413, -0.0117149088, 0.0117182273, 0.000362587683),
  vec4(-0.00813084097, 0.00301425802, -0.00294284143, -0.00815837972),
  vec4(0.00422140441, 0.00602533809, -0.00598736979, 0.0042597543),
  vec4(0.00451785266, -0.00403753554, 0.00403685685, 0.00454052336),
  vec4(-0.00309854169, -0.00333971143, 0.0033337588, -0.00306988666),
  vec4(-0.00228555377, 0.00196735809, -0.00196708504, -0.00227384009),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC1_comb_0[35] = vec4[35](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0015754574, 0.00174929363, 0.0025955908, 7.86506066e-07),
  vec4(0.00476192099, -0.00482690142, 3.42141118e-06, -0.00643390976),
  vec4(-0.00825163519, -0.009021824, -0.00799842343, 6.84390002e-06),
  vec4(-0.0139070011, 0.0107582016, 1.30079923e-05, 0.00546523338),
  vec4(0.0107301493, 0.0163395062, -0.00588234099, 1.77589468e-05),
  vec4(0.0101823345, -0.0107299448, 2.68610033e-05, 0.0193333511),
  vec4(-0.016332134, 0.00364664187, 0.0248181886, 3.13697874e-05),
  vec4(0.0274436526, 0.0303700634, 4.22366856e-05, -0.0147924694),
  vec4(0.0622988715, -0.0524917421, 0.0296430721, 4.49806281e-05),
  vec4(-0.0692253749, -0.104573048, 5.60896967e-05, -0.0961542764),
  vec4(-0.155115242, 0.0735956029, -0.181152138, 5.58956749e-05),
  vec4(0.0563087023, 0.201306848, 6.56762777e-05, 0.260362804),
  vec4(0.228740684, -0.0260216299, 0.306649938, 6.19530688e-05),
  vec4(0.0106432272, -0.235500249, 6.90976889e-05, -0.316789934),
  vec4(-0.215883355, -0.0426674253, -0.280274777, 6.19530688e-05),
  vec4(-0.0592383403, 0.181924287, 6.56762777e-05, 0.219079709),
  vec4(0.141014479, 0.0619634272, 0.149155157, 5.58956749e-05),
  vec4(0.0507280198, -0.102487756, 5.60896967e-05, -0.0871809821),
  vec4(-0.0729170461, -0.0333172419, -0.045928866, 4.49806281e-05),
  vec4(-0.0167614599, 0.0525481724, 4.22366856e-05, 0.023002372),
  vec4(0.0389904371, 0.0043497628, 0.0135842008, 3.13697874e-05),
  vec4(-0.00231957955, -0.0296252564, 2.68610033e-05, -0.0109995939),
  vec4(-0.0218317248, 0.00495532135, -0.00934922937, 1.77589468e-05),
  vec4(0.00524792078, 0.015312199, 1.30079923e-05, 0.00736159018),
  vec4(0.00996382444, -0.00451864732, 0.00498009975, 6.84390002e-06),
  vec4(-0.00360837184, -0.00590350485, 3.42141118e-06, -0.00279718589),
  vec4(-0.00327855368, 0.00276173294, -0.00136429528, 7.86506066e-07),
  vec4(0.0),
  vec4(0.0));

vec3 crt_row_comb_0(int row, vec3 X, int q)
{
  float cmin = min(X.r, min(X.g, X.b));
  int cA = int(floor(cmin - 0.5));
  float o = float(cA - 2) * 1.06060606;
  float ob = floor(o);
  float phi = o - ob;
  int n0 = int(ob) + (0);  // sample of decoded output 0
  float ax = ARTIFACTS;
  float hum0 = crt_hum(row);
  int up = row - g_comb_step;
  int dn = row + g_comb_step;
  if (up < 0) up = dn;
  if (dn >= g_lines) dn = up;
  float hum_u = crt_hum(up);
  float hum_d = crt_hum(dn);
  float w_u = SEPARATION == 1 ? 0.5 : 0.25;
  float w_d = SEPARATION == 1 ? 0.0 : 0.25;
  float ya0 = 0.0, yb0 = 0.0;
  float ya1 = 0.0, yb1 = 0.0;
  float ya2 = 0.0, yb2 = 0.0;
  float ya3 = 0.0, yb3 = 0.0;
  float ya4 = 0.0, yb4 = 0.0;
  float ya5 = 0.0, yb5 = 0.0;
  float ya6 = 0.0, yb6 = 0.0;
  float ya7 = 0.0, yb7 = 0.0;
  float ya8 = 0.0, yb8 = 0.0;
  vec2 z0 = vec2(0.0), z1 = vec2(0.0);
  for (int i = 0; i < 33; i++)
  {
    int m = n0 + (-12) + i;
    vec4 e = crt_E(m, row, q) * hum0;  // Y, Zr.re, Zr.im, added composite
    e.x += crt_added(m, row);  // RF snow / interference (see crt_added)
    vec4 eu = crt_E(m, up, q) * hum_u;
    vec4 c = vec4(0.5 * e.x - w_u * eu.x, 0.5 * e.yz + w_u * eu.yz, 0.0);
    c.x -= w_u * crt_added(m, up);
    if (w_d > 0.0)
    {
      vec4 ed = crt_E(m, dn, q) * hum_d;
      c.xyz += vec3(-w_d * ed.x, w_d * ed.yz);
      c.x -= w_d * crt_added(m, dn);
    }
    int p = 32 - i;
    vec2 el = ax * e.yz;
    vec2 cl = ax * c.yz;
    { vec4 k = KYh_comb_0[p + 0]; ya0 += k.x * e.x + k.z * el.x + k.w * el.y; yb0 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 0]; ya0 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb0 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 1]; ya1 += k.x * e.x + k.z * el.x + k.w * el.y; yb1 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 1]; ya1 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb1 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 2]; ya2 += k.x * e.x + k.z * el.x + k.w * el.y; yb2 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 2]; ya2 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb2 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 3]; ya3 += k.x * e.x + k.z * el.x + k.w * el.y; yb3 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 3]; ya3 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb3 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 4]; ya4 += k.x * e.x + k.z * el.x + k.w * el.y; yb4 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 4]; ya4 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb4 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 5]; ya5 += k.x * e.x + k.z * el.x + k.w * el.y; yb5 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 5]; ya5 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb5 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 6]; ya6 += k.x * e.x + k.z * el.x + k.w * el.y; yb6 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 6]; ya6 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb6 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 7]; ya7 += k.x * e.x + k.z * el.x + k.w * el.y; yb7 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 7]; ya7 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb7 += k.y * c.x; }
    { vec4 k = KYh_comb_0[p + 8]; ya8 += k.x * e.x + k.z * el.x + k.w * el.y; yb8 += k.y * e.x; }
    { vec4 k = KYc_comb_0[p + 8]; ya8 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb8 += k.y * c.x; }
    int pc = 30 - i;
    z0 += KC0_comb_0[pc + 2].xy * c.y + KC0_comb_0[pc + 2].zw * c.z + ax * (KC1_comb_0[pc + 2].xy * c.x);
    z1 += KC0_comb_0[pc + 4].xy * c.y + KC0_comb_0[pc + 4].zw * c.z + ax * (KC1_comb_0[pc + 4].xy * c.x);
  }
  float sh = SHARPENING;
  float gain = g_sig_gain;
  vec2 c0 = crt_unrot(z0, n0 + 2 + q) * (gain * COLOR);
  vec2 c1 = crt_unrot(z1, n0 + 4 + q) * (gain * COLOR);
  vec3 d0 = crt_decode(g_sig_black + gain * (ya0 + sh * yb0), mix(c0, c1, -0.5));
  vec3 d1 = crt_decode(g_sig_black + gain * (ya1 + sh * yb1), mix(c0, c1, -0.5));
  vec3 d2 = crt_decode(g_sig_black + gain * (ya2 + sh * yb2), mix(c0, c1, 0.0));
  vec3 d3 = crt_decode(g_sig_black + gain * (ya3 + sh * yb3), mix(c0, c1, 0.5));
  vec3 d4 = crt_decode(g_sig_black + gain * (ya4 + sh * yb4), mix(c0, c1, 1.0));
  vec3 d5 = crt_decode(g_sig_black + gain * (ya5 + sh * yb5), mix(c0, c1, 1.5));
  vec3 d6 = crt_decode(g_sig_black + gain * (ya6 + sh * yb6), mix(c0, c1, 1.5));
  vec3 d7 = crt_decode(g_sig_black + gain * (ya7 + sh * yb7), mix(c0, c1, 1.5));
  vec3 d8 = crt_decode(g_sig_black + gain * (ya8 + sh * yb8), mix(c0, c1, 1.5));
  vec3 l0_0;
  { float s = 0.0303030303 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l0_0 = crt_lin(mix(hi ? d1 : d0, hi ? d2 : d1, fr)); }
  vec3 L0 = (l0_0) * 1.0;
  vec3 l1_0;
  { float s = 0.0909090909 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l1_0 = crt_lin(mix(hi ? d2 : d1, hi ? d3 : d2, fr)); }
  vec3 L1 = (l1_0) * 1.0;
  vec3 l2_0;
  { float s = 0.151515152 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l2_0 = crt_lin(mix(hi ? d3 : d2, hi ? d4 : d3, fr)); }
  vec3 L2 = (l2_0) * 1.0;
  vec3 l3_0;
  { float s = 0.212121212 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l3_0 = crt_lin(mix(hi ? d4 : d3, hi ? d5 : d4, fr)); }
  vec3 L3 = (l3_0) * 1.0;
  vec3 l4_0;
  { float s = 0.272727273 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l4_0 = crt_lin(mix(hi ? d5 : d4, hi ? d6 : d5, fr)); }
  vec3 L4 = (l4_0) * 1.0;
  vec3 l5_0;
  { float s = 0.333333333 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l5_0 = crt_lin(mix(hi ? d6 : d5, hi ? d7 : d6, fr)); }
  vec3 L5 = (l5_0) * 1.0;
  vec3 l6_0;
  { float s = 0.393939394 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l6_0 = crt_lin(mix(hi ? d7 : d6, hi ? d8 : d7, fr)); }
  vec3 L6 = (l6_0) * 1.0;
  vec3 H0 = vec3(0.0), H1 = vec3(0.0), H2 = vec3(0.0);
  { float w = g_hs_w[2];
    H0 += w * L0; H1 += w * L1; H2 += w * L2; }
  { float w = g_hs_w[1];
    H0 += w * L1; H1 += w * L2; H2 += w * L3; }
  { float w = g_hs_w[0];
    H0 += w * L2; H1 += w * L3; H2 += w * L4; }
  { float w = g_hs_w[1];
    H0 += w * L3; H1 += w * L4; H2 += w * L5; }
  { float w = g_hs_w[2];
    H0 += w * L4; H1 += w * L5; H2 += w * L6; }
  return crt_bilerp_guns(X, cA, H0, H1, H2);
}

CRT_ARR vec4 KYh_comb_1[55] = vec4[55](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(-0.0044919286, -0.00687026328, 0.00100959123, 0.00228053449),
  vec4(-0.00563128529, -0.0131185263, -0.000110959491, 0.000339917765),
  vec4(0.00853646359, -0.00206302153, 0.00359456839, 0.00220017436),
  vec4(0.0126475414, 0.00605676953, -0.00181093582, 0.0112989011),
  vec4(-0.0129720116, -0.00609693028, -0.021150608, 0.00445298844),
  vec4(-0.0247199152, 0.000721734822, -0.0187472079, -0.0291556242),
  vec4(0.0180836792, 0.0555693089, 0.0295443721, -0.0403531846),
  vec4(0.0476140479, 0.0762030159, 0.0641739859, 0.017197346),
  vec4(-0.0214440096, -0.0319137209, 0.00878783763, 0.0819806329),
  vec4(-0.0950935701, -0.171659962, -0.086216089, 0.0439968882),
  vec4(0.0249794137, -0.127624708, -0.0804291973, -0.0727283253),
  vec4(0.315042172, 0.10166365, 0.0419285796, -0.10840428),
  vec4(0.47485773, 0.238265308, 0.119004273, 7.44163221e-18),
  vec4(0.315042172, 0.10166365, 0.0419285796, 0.10840428),
  vec4(0.0249794137, -0.127624708, -0.0804291973, 0.0727283253),
  vec4(-0.0950935701, -0.171659962, -0.086216089, -0.0439968882),
  vec4(-0.0214440096, -0.0319137209, 0.00878783763, -0.0819806329),
  vec4(0.0476140479, 0.0762030159, 0.0641739859, -0.017197346),
  vec4(0.0180836792, 0.0555693089, 0.0295443721, 0.0403531846),
  vec4(-0.0247199152, 0.000721734822, -0.0187472079, 0.0291556242),
  vec4(-0.0129720116, -0.00609693028, -0.021150608, -0.00445298844),
  vec4(0.0126475414, 0.00605676953, -0.00181093582, -0.0112989011),
  vec4(0.00853646359, -0.00206302153, 0.00359456839, -0.00220017436),
  vec4(-0.00563128529, -0.0131185263, -0.000110959491, -0.000339917765),
  vec4(-0.0044919286, -0.00687026328, 0.00100959123, -0.00228053449),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KYc_comb_1[55] = vec4[55](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.00475214392, -0.00284776359, -0.00305129229, -0.000162291824),
  vec4(0.0114954328, 0.00669110775, -0.0031406388, -0.000532051766),
  vec4(0.00291556892, 0.00520268821, -0.00572468207, -0.00504970489),
  vec4(-0.00188603749, 0.00803071992, 0.00267398857, -0.0150898069),
  vec4(0.0119878834, 0.0249624599, 0.0248647051, -0.006501118),
  vec4(0.00332671993, 0.011740963, 0.0230563254, 0.0305433727),
  vec4(-0.0567194795, -0.0589230752, -0.027519629, 0.0445311797),
  vec4(-0.0832125899, -0.0962750122, -0.0658940735, -0.0129406052),
  vec4(0.0221546767, 0.00470773921, -0.0131224047, -0.0806460849),
  vec4(0.164671582, 0.152607092, 0.0823969849, -0.0467331111),
  vec4(0.128007064, 0.128542146, 0.080137589, 0.0676239671),
  vec4(-0.093490926, -0.0802886912, -0.0380405101, 0.104445596),
  vec4(-0.22677404, -0.208300748, -0.113272538, -9.00442734e-18),
  vec4(-0.093490926, -0.0802886912, -0.0380405101, -0.104445596),
  vec4(0.128007064, 0.128542146, 0.080137589, -0.0676239671),
  vec4(0.164671582, 0.152607092, 0.0823969849, 0.0467331111),
  vec4(0.0221546767, 0.00470773921, -0.0131224047, 0.0806460849),
  vec4(-0.0832125899, -0.0962750122, -0.0658940735, 0.0129406052),
  vec4(-0.0567194795, -0.0589230752, -0.027519629, -0.0445311797),
  vec4(0.00332671993, 0.011740963, 0.0230563254, -0.0305433727),
  vec4(0.0119878834, 0.0249624599, 0.0248647051, 0.006501118),
  vec4(-0.00188603749, 0.00803071992, 0.00267398857, 0.0150898069),
  vec4(0.00291556892, 0.00520268821, -0.00572468207, 0.00504970489),
  vec4(0.0114954328, 0.00669110775, -0.0031406388, 0.000532051766),
  vec4(0.00475214392, -0.00284776359, -0.00305129229, 0.000162291824),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC0_comb_1[42] = vec4[42](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.00190851361, 0.00308907051, -0.00314527777, 0.00197052039),
  vec4(0.00548825679, -0.00202981112, 0.00194487026, 0.00548544317),
  vec4(-0.00144601186, -0.00744027834, 0.0073090475, -0.00150200397),
  vec4(-0.00756713824, 0.000782175127, -0.000825264641, -0.00781102299),
  vec4(0.00105553559, 0.00553129339, -0.00521143618, 0.000849585654),
  vec4(-0.000259562966, -0.00329022011, 0.00368173299, 3.45160703e-05),
  vec4(-0.0103401897, 0.00811069063, -0.00827822723, -0.0098080868),
  vec4(0.0172151934, 0.0213598662, -0.0219273444, 0.017251919),
  vec4(0.0382203623, -0.0252177548, 0.024967294, 0.0377478541),
  vec4(-0.0293127232, -0.0576193027, 0.0578753782, -0.0297280396),
  vec4(-0.0782386248, 0.0288484351, -0.02838015, -0.0782751621),
  vec4(0.0216782293, 0.0959538142, -0.095632869, 0.0220608468),
  vec4(0.106740423, -0.0108373322, 0.0106449097, 0.107249042),
  vec4(0.00218484968, -0.110369967, 0.109808627, 0.00220992448),
  vec4(-0.104629787, -0.0143946551, 0.0141904047, -0.105124001),
  vec4(-0.022934067, 0.0926547519, -0.0923107423, -0.0232381022),
  vec4(0.075414905, 0.0269545915, -0.0266510093, 0.0755766145),
  vec4(0.0251939171, -0.0573520317, 0.0573401141, 0.0254083896),
  vec4(-0.0408790241, -0.0201017964, 0.0200156571, -0.0408150045),
  vec4(-0.0130615398, 0.0274672706, -0.0275396779, -0.0130431804),
  vec4(0.0178823296, 0.00598637559, -0.00606758308, 0.0178391884),
  vec4(0.000461826413, -0.0117149088, 0.0117182273, 0.000362587683),
  vec4(-0.00813084097, 0.00301425802, -0.00294284143, -0.00815837972),
  vec4(0.00422140441, 0.00602533809, -0.00598736979, 0.0042597543),
  vec4(0.00451785266, -0.00403753554, 0.00403685685, 0.00454052336),
  vec4(-0.00309854169, -0.00333971143, 0.0033337588, -0.00306988666),
  vec4(-0.00228555377, 0.00196735809, -0.00196708504, -0.00227384009),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC1_comb_1[42] = vec4[42](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0015754574, 0.00174929363, 0.0025955908, 7.86506066e-07),
  vec4(0.00476192099, -0.00482690142, 3.42141118e-06, -0.00643390976),
  vec4(-0.00825163519, -0.009021824, -0.00799842343, 6.84390002e-06),
  vec4(-0.0139070011, 0.0107582016, 1.30079923e-05, 0.00546523338),
  vec4(0.0107301493, 0.0163395062, -0.00588234099, 1.77589468e-05),
  vec4(0.0101823345, -0.0107299448, 2.68610033e-05, 0.0193333511),
  vec4(-0.016332134, 0.00364664187, 0.0248181886, 3.13697874e-05),
  vec4(0.0274436526, 0.0303700634, 4.22366856e-05, -0.0147924694),
  vec4(0.0622988715, -0.0524917421, 0.0296430721, 4.49806281e-05),
  vec4(-0.0692253749, -0.104573048, 5.60896967e-05, -0.0961542764),
  vec4(-0.155115242, 0.0735956029, -0.181152138, 5.58956749e-05),
  vec4(0.0563087023, 0.201306848, 6.56762777e-05, 0.260362804),
  vec4(0.228740684, -0.0260216299, 0.306649938, 6.19530688e-05),
  vec4(0.0106432272, -0.235500249, 6.90976889e-05, -0.316789934),
  vec4(-0.215883355, -0.0426674253, -0.280274777, 6.19530688e-05),
  vec4(-0.0592383403, 0.181924287, 6.56762777e-05, 0.219079709),
  vec4(0.141014479, 0.0619634272, 0.149155157, 5.58956749e-05),
  vec4(0.0507280198, -0.102487756, 5.60896967e-05, -0.0871809821),
  vec4(-0.0729170461, -0.0333172419, -0.045928866, 4.49806281e-05),
  vec4(-0.0167614599, 0.0525481724, 4.22366856e-05, 0.023002372),
  vec4(0.0389904371, 0.0043497628, 0.0135842008, 3.13697874e-05),
  vec4(-0.00231957955, -0.0296252564, 2.68610033e-05, -0.0109995939),
  vec4(-0.0218317248, 0.00495532135, -0.00934922937, 1.77589468e-05),
  vec4(0.00524792078, 0.015312199, 1.30079923e-05, 0.00736159018),
  vec4(0.00996382444, -0.00451864732, 0.00498009975, 6.84390002e-06),
  vec4(-0.00360837184, -0.00590350485, 3.42141118e-06, -0.00279718589),
  vec4(-0.00327855368, 0.00276173294, -0.00136429528, 7.86506066e-07),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0));

vec3 crt_row_comb_1(int row, vec3 X, int q)
{
  float cmin = min(X.r, min(X.g, X.b));
  int cA = int(floor(cmin - 0.5));
  float o = float(cA - 2) * 2.12121212;
  float ob = floor(o);
  float phi = o - ob;
  int n0 = int(ob) + (0);  // sample of decoded output 0
  float ax = ARTIFACTS;
  float hum0 = crt_hum(row);
  int up = row - g_comb_step;
  int dn = row + g_comb_step;
  if (up < 0) up = dn;
  if (dn >= g_lines) dn = up;
  float hum_u = crt_hum(up);
  float hum_d = crt_hum(dn);
  float w_u = SEPARATION == 1 ? 0.5 : 0.25;
  float w_d = SEPARATION == 1 ? 0.0 : 0.25;
  float ya0 = 0.0, yb0 = 0.0;
  float ya1 = 0.0, yb1 = 0.0;
  float ya2 = 0.0, yb2 = 0.0;
  float ya3 = 0.0, yb3 = 0.0;
  float ya4 = 0.0, yb4 = 0.0;
  float ya5 = 0.0, yb5 = 0.0;
  float ya6 = 0.0, yb6 = 0.0;
  float ya7 = 0.0, yb7 = 0.0;
  float ya8 = 0.0, yb8 = 0.0;
  float ya9 = 0.0, yb9 = 0.0;
  float ya10 = 0.0, yb10 = 0.0;
  float ya11 = 0.0, yb11 = 0.0;
  float ya12 = 0.0, yb12 = 0.0;
  float ya13 = 0.0, yb13 = 0.0;
  float ya14 = 0.0, yb14 = 0.0;
  float ya15 = 0.0, yb15 = 0.0;
  vec2 z0 = vec2(0.0), z1 = vec2(0.0);
  for (int i = 0; i < 40; i++)
  {
    int m = n0 + (-12) + i;
    vec4 e = crt_E(m, row, q) * hum0;  // Y, Zr.re, Zr.im, added composite
    e.x += crt_added(m, row);  // RF snow / interference (see crt_added)
    vec4 eu = crt_E(m, up, q) * hum_u;
    vec4 c = vec4(0.5 * e.x - w_u * eu.x, 0.5 * e.yz + w_u * eu.yz, 0.0);
    c.x -= w_u * crt_added(m, up);
    if (w_d > 0.0)
    {
      vec4 ed = crt_E(m, dn, q) * hum_d;
      c.xyz += vec3(-w_d * ed.x, w_d * ed.yz);
      c.x -= w_d * crt_added(m, dn);
    }
    int p = 39 - i;
    vec2 el = ax * e.yz;
    vec2 cl = ax * c.yz;
    { vec4 k = KYh_comb_1[p + 0]; ya0 += k.x * e.x + k.z * el.x + k.w * el.y; yb0 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 0]; ya0 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb0 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 1]; ya1 += k.x * e.x + k.z * el.x + k.w * el.y; yb1 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 1]; ya1 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb1 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 2]; ya2 += k.x * e.x + k.z * el.x + k.w * el.y; yb2 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 2]; ya2 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb2 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 3]; ya3 += k.x * e.x + k.z * el.x + k.w * el.y; yb3 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 3]; ya3 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb3 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 4]; ya4 += k.x * e.x + k.z * el.x + k.w * el.y; yb4 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 4]; ya4 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb4 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 5]; ya5 += k.x * e.x + k.z * el.x + k.w * el.y; yb5 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 5]; ya5 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb5 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 6]; ya6 += k.x * e.x + k.z * el.x + k.w * el.y; yb6 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 6]; ya6 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb6 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 7]; ya7 += k.x * e.x + k.z * el.x + k.w * el.y; yb7 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 7]; ya7 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb7 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 8]; ya8 += k.x * e.x + k.z * el.x + k.w * el.y; yb8 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 8]; ya8 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb8 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 9]; ya9 += k.x * e.x + k.z * el.x + k.w * el.y; yb9 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 9]; ya9 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb9 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 10]; ya10 += k.x * e.x + k.z * el.x + k.w * el.y; yb10 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 10]; ya10 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb10 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 11]; ya11 += k.x * e.x + k.z * el.x + k.w * el.y; yb11 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 11]; ya11 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb11 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 12]; ya12 += k.x * e.x + k.z * el.x + k.w * el.y; yb12 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 12]; ya12 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb12 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 13]; ya13 += k.x * e.x + k.z * el.x + k.w * el.y; yb13 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 13]; ya13 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb13 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 14]; ya14 += k.x * e.x + k.z * el.x + k.w * el.y; yb14 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 14]; ya14 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb14 += k.y * c.x; }
    { vec4 k = KYh_comb_1[p + 15]; ya15 += k.x * e.x + k.z * el.x + k.w * el.y; yb15 += k.y * e.x; }
    { vec4 k = KYc_comb_1[p + 15]; ya15 += k.x * c.x + k.z * cl.x + k.w * cl.y; yb15 += k.y * c.x; }
    int pc = 34 - i;
    z0 += KC0_comb_1[pc + 5].xy * c.y + KC0_comb_1[pc + 5].zw * c.z + ax * (KC1_comb_1[pc + 5].xy * c.x);
    z1 += KC0_comb_1[pc + 7].xy * c.y + KC0_comb_1[pc + 7].zw * c.z + ax * (KC1_comb_1[pc + 7].xy * c.x);
  }
  float sh = SHARPENING;
  float gain = g_sig_gain;
  vec2 c0 = crt_unrot(z0, n0 + 5 + q) * (gain * COLOR);
  vec2 c1 = crt_unrot(z1, n0 + 7 + q) * (gain * COLOR);
  vec3 d0 = crt_decode(g_sig_black + gain * (ya0 + sh * yb0), mix(c0, c1, -0.5));
  vec3 d1 = crt_decode(g_sig_black + gain * (ya1 + sh * yb1), mix(c0, c1, -0.5));
  vec3 d2 = crt_decode(g_sig_black + gain * (ya2 + sh * yb2), mix(c0, c1, -0.5));
  vec3 d3 = crt_decode(g_sig_black + gain * (ya3 + sh * yb3), mix(c0, c1, -0.5));
  vec3 d4 = crt_decode(g_sig_black + gain * (ya4 + sh * yb4), mix(c0, c1, -0.5));
  vec3 d5 = crt_decode(g_sig_black + gain * (ya5 + sh * yb5), mix(c0, c1, 0.0));
  vec3 d6 = crt_decode(g_sig_black + gain * (ya6 + sh * yb6), mix(c0, c1, 0.5));
  vec3 d7 = crt_decode(g_sig_black + gain * (ya7 + sh * yb7), mix(c0, c1, 1.0));
  vec3 d8 = crt_decode(g_sig_black + gain * (ya8 + sh * yb8), mix(c0, c1, 1.5));
  vec3 d9 = crt_decode(g_sig_black + gain * (ya9 + sh * yb9), mix(c0, c1, 1.5));
  vec3 d10 = crt_decode(g_sig_black + gain * (ya10 + sh * yb10), mix(c0, c1, 1.5));
  vec3 d11 = crt_decode(g_sig_black + gain * (ya11 + sh * yb11), mix(c0, c1, 1.5));
  vec3 d12 = crt_decode(g_sig_black + gain * (ya12 + sh * yb12), mix(c0, c1, 1.5));
  vec3 d13 = crt_decode(g_sig_black + gain * (ya13 + sh * yb13), mix(c0, c1, 1.5));
  vec3 d14 = crt_decode(g_sig_black + gain * (ya14 + sh * yb14), mix(c0, c1, 1.5));
  vec3 d15 = crt_decode(g_sig_black + gain * (ya15 + sh * yb15), mix(c0, c1, 1.5));
  vec3 l0_0;
  { float s = 0.0303030303 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l0_0 = crt_lin(mix(hi ? d1 : d0, hi ? d2 : d1, fr)); }
  vec3 l0_1;
  { float s = 0.0909090909 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l0_1 = crt_lin(mix(hi ? d2 : d1, hi ? d3 : d2, fr)); }
  vec3 L0 = (l0_0 + l0_1) * 0.5;
  vec3 l1_0;
  { float s = 0.151515152 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l1_0 = crt_lin(mix(hi ? d3 : d2, hi ? d4 : d3, fr)); }
  vec3 l1_1;
  { float s = 0.212121212 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l1_1 = crt_lin(mix(hi ? d4 : d3, hi ? d5 : d4, fr)); }
  vec3 L1 = (l1_0 + l1_1) * 0.5;
  vec3 l2_0;
  { float s = 0.272727273 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l2_0 = crt_lin(mix(hi ? d5 : d4, hi ? d6 : d5, fr)); }
  vec3 l2_1;
  { float s = 0.333333333 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l2_1 = crt_lin(mix(hi ? d6 : d5, hi ? d7 : d6, fr)); }
  vec3 L2 = (l2_0 + l2_1) * 0.5;
  vec3 l3_0;
  { float s = 0.393939394 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l3_0 = crt_lin(mix(hi ? d7 : d6, hi ? d8 : d7, fr)); }
  vec3 l3_1;
  { float s = 0.454545455 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l3_1 = crt_lin(mix(hi ? d8 : d7, hi ? d9 : d8, fr)); }
  vec3 L3 = (l3_0 + l3_1) * 0.5;
  vec3 l4_0;
  { float s = 0.515151515 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l4_0 = crt_lin(mix(hi ? d9 : d8, hi ? d10 : d9, fr)); }
  vec3 l4_1;
  { float s = 0.575757576 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l4_1 = crt_lin(mix(hi ? d10 : d9, hi ? d11 : d10, fr)); }
  vec3 L4 = (l4_0 + l4_1) * 0.5;
  vec3 l5_0;
  { float s = 0.636363636 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l5_0 = crt_lin(mix(hi ? d11 : d10, hi ? d12 : d11, fr)); }
  vec3 l5_1;
  { float s = 0.696969697 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l5_1 = crt_lin(mix(hi ? d12 : d11, hi ? d13 : d12, fr)); }
  vec3 L5 = (l5_0 + l5_1) * 0.5;
  vec3 l6_0;
  { float s = 0.757575758 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l6_0 = crt_lin(mix(hi ? d13 : d12, hi ? d14 : d13, fr)); }
  vec3 l6_1;
  { float s = 0.818181818 + phi; bool hi = s >= 1.0; float fr = s - (hi ? 1.0 : 0.0);
    l6_1 = crt_lin(mix(hi ? d14 : d13, hi ? d15 : d14, fr)); }
  vec3 L6 = (l6_0 + l6_1) * 0.5;
  vec3 H0 = vec3(0.0), H1 = vec3(0.0), H2 = vec3(0.0);
  { float w = g_hs_w[2];
    H0 += w * L0; H1 += w * L1; H2 += w * L2; }
  { float w = g_hs_w[1];
    H0 += w * L1; H1 += w * L2; H2 += w * L3; }
  { float w = g_hs_w[0];
    H0 += w * L2; H1 += w * L3; H2 += w * L4; }
  { float w = g_hs_w[1];
    H0 += w * L3; H1 += w * L4; H2 += w * L5; }
  { float w = g_hs_w[2];
    H0 += w * L4; H1 += w * L5; H2 += w * L6; }
  return crt_bilerp_guns(X, cA, H0, H1, H2);
}

// One scanline at the guns' column positions X: linear light per gun.
vec3 crt_row(int row, vec3 X)
{
#if CRT_SIGNAL == 0
  int q = 0;
#else
  int q = crt_row_quarter(row);
#endif
  if (SEPARATION > 0)
    return g_half ? crt_row_comb_1(row, X, q) : crt_row_comb_0(row, X, q);
  return g_half ? crt_row_notch_1(row, X, q) : crt_row_notch_0(row, X, q);
}

// ---------------------------------------------------------------------------------------------
// Electron beam (LM crt_final)
// ---------------------------------------------------------------------------------------------
// Gamma(1 + x) for 0 <= x <= 1 (Abramowitz & Stegun 6.1.36).
float crt_gamma1p(float x)
{
  return 1.0 + x * (-0.577191652 + x * (0.988205891 + x * (-0.897056937 + x * (0.918206857 +
         x * (-0.756704078 + x * (0.482199394 + x * (-0.193527818 + x * 0.035868343)))))));
}

// Beam intensity at distance d (line spacings) from a line of colour c: exp(-0.5 |d/s|^p), width s
// and shape p growing with brightness, unit area; box = output pixel height^2 / 12 (anti-aliasing).
float crt_beam(float d, float c, float box)
{
  float lc = log2(clamp(c, 1e-5, 1.0));
  float s = mix(g_bmin, g_bmax, exp2(lc * g_bpow));
  float p = mix(g_smin, g_smax, exp2(lc * g_spow));
  float s2 = s * s + box;
  float se = sqrt(s2);
  float pe = mix(p, 2.0, box / s2);
  float inv = 1.0 / pe;
  float norm = 2.0 * se * exp2(inv) * crt_gamma1p(inv);
  return exp(-0.5 * exp2(pe * log2(max(abs(d) / se, 1e-6)))) / norm;
}

// ---------------------------------------------------------------------------------------------
// Phosphor mask in screen pixels (LM phosphor_mask)
// ---------------------------------------------------------------------------------------------
float crt_coverage(float t0, float t1, float a, float b)
{
  float f1 = floor(t1) * (b - a) + clamp(fract(t1) - a, 0.0, b - a);
  float f0 = floor(t0) * (b - a) + clamp(fract(t0) - a, 0.0, b - a);
  return (f1 - f0) / (t1 - t0);
}

vec3 crt_stripes(float x, float t)
{
  float t0 = (x - 0.5) / t;
  float t1 = (x + 0.5) / t;
  float g = 0.03;
  float third = 1.0 / 3.0;
  return vec3(crt_coverage(t0, t1, g, third - g), crt_coverage(t0, t1, third + g, 2.0 * third - g),
              crt_coverage(t0, t1, 2.0 * third + g, 1.0 - g)) / (third - 2.0 * g);
}

float crt_mask_rows(float y, float h, float gap)
{
  return crt_coverage((y - 0.5) / h, (y + 0.5) / h, gap * 0.5, 1.0 - gap * 0.5) / (1.0 - gap);
}

vec3 crt_mask(vec2 px)
{
  float t = max(g_msize, 1.0);
  if (g_mtype == 0)
    return crt_stripes(px.x, t);
  if (g_mtype == 1)
  {
    float column = floor(px.x / t);
    float y = px.y + (fract(column * 0.5) > 0.25 ? 0.5 * t : 0.0);
    return crt_stripes(px.x, t) * crt_mask_rows(y, t, 0.3);
  }
  if (g_mtype == 2)
  {
    float h = 0.6 * t;
    float row = floor(px.y / h);
    float x = px.x + (fract(row * 0.5) > 0.25 ? 0.5 * t : 0.0);
    return crt_stripes(x, t) * crt_mask_rows(px.y, h, 0.35);
  }
  return vec3(1.0);
}

float crt_mask_peak()
{
  float stripe = 1.0 / (1.0 / 3.0 - 2.0 * 0.03);
  if (g_mtype == 0)
    return stripe;
  if (g_mtype == 1)
    return stripe / 0.7;
  if (g_mtype == 2)
    return stripe / 0.65;
  return 2.0;
}

// ---------------------------------------------------------------------------------------------
// Halation / diffusion (LM: blur pyramid of the line texture at 1/2 .. 1/8 resolution). One pass
// cannot share a blurred copy between pixels, so each pixel sums the picture at the points of a
// regular lattice fixed in the picture (cell size 0.6-1 sigma), with gaussian weights of its distance
// to each point. Neighbouring pixels use the same points with weights that change smoothly: a smooth
// haze, no grain and no copies of the picture.
// Units: line-texture columns x lines (LM's), sigma ~3.7 for halation, ~16.5 for diffusion.
// ---------------------------------------------------------------------------------------------
vec3 crt_glow(vec2 uv, float sigma, float cell)
{
  vec2 grid = vec2(g_wc, float(g_lines));
  vec2 p = uv * grid;
  float R = 2.2 * sigma;
  float inv2 = 0.5 / (sigma * sigma);
  float wcut = exp(-R * R * inv2);
  ivec2 c0 = ivec2(floor((p - R) / cell));
  ivec2 c1 = ivec2(floor((p + R) / cell));
  vec3 acc = vec3(0.0);
  float wsum = 0.0;
  for (int cy = c0.y; cy <= c1.y; cy++)
  {
    for (int cx = c0.x; cx <= c1.x; cx++)
    {
      vec2 s = (vec2(float(cx), float(cy)) + 0.5) * cell;
      vec2 d = s - p;
      float w = exp(-dot(d, d) * inv2) - wcut;
      if (w > 0.0)
      {
        // linear light with gamma 2.5 (x^2 sqrt x: half the cost of pow; the haze differs from
        // gamma 2.4 by a few percent in mid tones only)
        vec3 c = crt_src(clamp(s / grid, vec2(0.0), vec2(1.0)));
        acc += w * (c * c * sqrt(c));
        wsum += w;
      }
    }
  }
  return acc / max(wsum, 1e-6);
}

const mat3 CRT_CS_M = mat3(0.939542064, 0.0177722231, -0.00162159994, 0.0501813569, 0.965792862, -0.00436974966, 0.0102765794, 0.0164349144, 1.00599135);
const mat3 CRT_CS_J = mat3(0.831013968, 0.0114876787, -0.00611288848, 0.134417412, 0.960562683, -0.0246402419, 0.0345686207, 0.0279496387, 1.03075313);
const mat3 CRT_CS_P = mat3(1.04404321, -5.63604937e-17, 2.92849806e-18, -0.0440432088, 1.0, 0.0117933783, -6.39732005e-17, 1.54293482e-17, 0.988206622);

vec3 crt_colour_space(vec3 c)
{
  if (!OptionEnabled(correct_color_space))
    return c;
  if (game_color_space == 1)
    return max(CRT_CS_J * c, vec3(0.0));
  if (game_color_space == 2)
    return max(CRT_CS_P * c, vec3(0.0));
  return max(CRT_CS_M * c, vec3(0.0));
}

// ---------------------------------------------------------------------------------------------
void main()
{
  // The picture: Dolphin's source rectangle in uv (0..1), its size in screen pixels from
  // window_resolution (this Dolphin: the presented picture rectangle), cross-checked against the
  // screen-space derivatives in case another Dolphin version means something else by it.
  vec2 uv0 = (GetCoordinates() - src_rect.xy) / src_rect.zw;
  vec2 dvp = 1.0 / max(abs(vec2(dFdx(uv0.x), dFdy(uv0.y))), vec2(1e-7));
  vec2 vp = window_resolution.xy;
  if (abs(vp.x - dvp.x) > 0.03 * dvp.x || abs(vp.y - dvp.y) > 0.03 * dvp.y)
    vp = floor(dvp + 0.5);

  crt_params();
  g_src_px = src_rect.zw * GetResolution();
  float asrc = g_src_px.x / g_src_px.y;
  int pic_lines = GetOption(PICTURE_LINES);
  int scan = GetOption(SCANLINES);
  g_half = scan == 1;
  g_lines = g_half ? pic_lines / 2 : pic_lines;
  bool interlaced = scan == 2;
  g_wc = float(g_lines) * asrc;
  g_ws = float(pic_lines) * asrc * 1.06060606;  // 4fsc / 13.5 MHz pixel clock: 679 per 4:3 width
  g_wsi = int(g_ws);
  g_comb_step = g_half ? 1 : 2;
  {
    vec2 band = g_src_px / vec2(g_ws, float(g_lines));
    g_e_two = band.x > 2.0 || band.y > 2.0;
    g_e_off = vec2(band.x > 2.0 ? 0.25 : 0.0, band.y > 2.0 ? 0.25 : 0.0) / vec2(g_ws, float(g_lines));
  }

  // 59.94 Hz field clock in real time (1001 ms = 60 fields), whatever the presented frame rate.
  uint ms = GetTime();
  g_field = OptionEnabled(FIELD_CLOCK) ? int((ms / 1001u) * 60u + ((ms % 1001u) * 60u) / 1001u) : 0;

#if CRT_SIGNAL > 0
  g_sig_black = 0.0;
  g_sig_gain = 1.0;
#endif
#if CRT_SIGNAL == 3
  // RF: the demodulated picture comes out a little flat (AGC, black level lifted).
  g_sig_black = 0.035;
  g_sig_gain = 0.93;
  g_noise = 0.08 * GetOption(NOISE);
  g_ghost = GetOption(GHOST);
  g_ghost_d = int(floor(GetOption(GHOST_DELAY) * 14.31818 + 0.5));
  g_hum = 0.08 * GetOption(HUM);
  // 60 Hz mains against 59.94 Hz fields: one turn every 1001 / 60 s.
  uint hum_ms = OptionEnabled(FIELD_CLOCK) ? ms % 1001000u : 0u;
  g_hum_phase = float((hum_ms * 60u) % 1001000u) / 1001000.0;
  g_interf = 0.04 * GetOption(INTERFERENCE);
  g_interf_phase = fract(float(g_field & 0xFFFF) * 0.137);
#endif

  // Geometry: barrel distortion, nearer edge just touching the screen; rounded corners in pixels.
  float aspect = vp.x / vp.y;
  vec2 p = uv0 * 2.0 - 1.0;
  float k = g_curv;
  vec2 pa = p * vec2(aspect, 1.0);
  float r2 = dot(pa, pa) / (aspect * aspect + 1.0);
  float edge = min(aspect * aspect, 1.0) / (aspect * aspect + 1.0);
  p = p * (1.0 + k * r2) / (1.0 + k * edge);
  vec2 uv = p * 0.5 + 0.5;
  vec2 half_size = 0.5 * vp;
  float radius = g_corner * vp.y;
  vec2 qd = abs(p) * half_size - (half_size - vec2(radius));
  float dist = length(max(qd, vec2(0.0))) + min(max(qd.x, qd.y), 0.0) - radius;
  float inside = clamp(0.5 - dist, 0.0, 1.0);
  if (inside <= 0.0)
  {
    SetOutput(vec4(0.0, 0.0, 0.0, 1.0));
    return;
  }

  // Scanline grid (LM scan_setup / scan1).
  float lines = float(g_lines);
  float spacing = interlaced ? 2.0 : 1.0;
  float field_off = interlaced ? float(g_field & 1) : 0.0;
  float yf = (uv.y * lines - 0.5 - field_off) / spacing;
  float l0 = floor(yf);
  float d0 = yf - l0;
  // Output pixel height in line spacings (curvature magnifies towards the edges).
  float fp = lines / (vp.y * spacing) * (1.0 + 3.0 * k * r2) / (1.0 + k * edge);
  float box = fp * fp / 12.0;
  int first = g_bmax > 0.5 ? -1 : 0;
  int last = g_bmax > 0.5 ? 2 : 1;
  vec3 offy = vec3(g_cr.y, g_cg.y, g_cb.y) / spacing;
  if (max(abs(offy.r), max(abs(offy.g), abs(offy.b))) > 0.25)
  {
    first -= 1;
    last += 1;
  }
  vec3 X = uv.x * g_wc + vec3(g_cr.x, g_cg.x, g_cb.x);  // LM: offsets in line-texture columns

  vec3 col = vec3(0.0);
  for (int kr = first; kr <= last; kr++)
  {
    float rowf = (l0 + float(kr)) * spacing + field_off;
    if (rowf < 0.0 || rowf >= lines)
      continue;
    int row = int(rowf);
    vec3 Xr = X;
#if CRT_SIGNAL == 3
    float jitter = GetOption(JITTER);
    if (jitter > 0.0)
    {
      // The TV's horizontal sync locks a little differently on every line of every field.
      float h = crt_rnd(crt_hash3(uint(row), uint(g_field & 0xFFFF), 0x68e31da4u)) - 0.5;
      float wobble = sin(float(row) * 0.045 + float(g_field & 0xFFFF) * 0.37);
      Xr += jitter * (1.2 * h + 0.3 * wobble) * (g_wc / (480.0 * asrc));
    }
#endif
    vec3 c = crt_row(row, Xr);
    vec3 d = vec3(d0 - float(kr)) + offy;
    col += c * vec3(crt_beam(d.r, c.r, box), crt_beam(d.g, c.g, box), crt_beam(d.b, c.b, box));
  }
  col = crt_colour_space(col);

  // Glow lattice: cell size in sigmas per quality level.
  int gq = GetOption(GLOW_QUALITY);
  float cell = gq == 0 ? 1.0 : (gq == 1 ? 0.75 : 0.6);

  // Halation: light scattered inside the glass, before the mask (LM: 1/2-res blur, sigma ~3.7).
  if (g_halation > 0.0)
  {
    vec3 halo = crt_colour_space(crt_glow(uv, 3.7, 3.7 * cell));
    col = mix(col, halo, g_halation);
  }
  col *= g_bright;

  // Phosphor mask, brightness compensated; it fades in highlights (the brightest phosphor is never
  // driven past 1), a third of its strength always kept (LM crt_final).
  float peak = crt_mask_peak();
  vec3 limit = clamp((1.0 / max(col, vec3(1e-4)) - 1.0) / (peak - 1.0), vec3(0.0), vec3(1.0));
  vec3 strength = max(min(vec3(g_mstr), limit), vec3(g_mstr * 0.35));
  vec3 x = col * mix(vec3(1.0), crt_mask(gl_FragCoord.xy), strength);

  // Diffusion across the faceplate and bloom around bright areas (LM: 1/8-res blur, sigma ~16.5).
  if (g_diffusion > 0.0 || g_bloom > 0.0)
  {
    vec3 wide = crt_colour_space(crt_glow(uv, 16.5, 16.5 * cell)) * g_bright;
    x = mix(x, wide, g_diffusion) + g_bloom * wide * wide;
  }

  x = clamp(x, vec3(0.0), vec3(1.0)) * inside;
  vec3 outc;
  if (OptionEnabled(linear_space_output))
  {
    // HDR / linear swapchain: linear light, SDR white at Dolphin's paper white.
    outc = x * (OptionEnabled(hdr_output) ? hdr_paper_white_nits / hdr_sdr_white_nits : 1.0);
  }
  else
  {
    outc = pow(x, vec3(1.0 / g_gout));
  }
  SetOutput(vec4(outc, 1.0));
}
