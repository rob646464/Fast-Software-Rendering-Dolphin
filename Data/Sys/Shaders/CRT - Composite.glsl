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
DefaultValue = 0.25

[OptionRangeFloat]
GUIName = Color (the TV's saturation control)
OptionName = COLOR
MinValue = 0
MaxValue = 1.5
StepAmount = 0.01
DefaultValue = 0.92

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

// CRT - Composite: the CRT filter of Luigi's Mansion Recompiled / Animal Crossing City Folk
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

#define CRT_SIGNAL 2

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
  vec4(-0.000673009001, 0.0057068404, 0.00352545365, -0.000660863496),
  vec4(0.00396896927, 0.0100101573, 0.00711703254, 0.00267582762),
  vec4(0.00410055324, 0.001363826, 0.00171121776, 0.015011021),
  vec4(-0.0189823143, -0.0346227236, -0.0213678341, 0.010436904),
  vec4(-0.0146685988, -0.0346830823, -0.02218388, -0.0224225104),
  vec4(0.0311193505, 0.0266426702, 0.0154182554, -0.0331750242),
  vec4(0.0355979738, 0.062912797, 0.0382790598, 0.000387544941),
  vec4(-0.0209001178, 0.0304773783, 0.0191736914, 0.0330774697),
  vec4(-0.0626273037, -0.0272552628, -0.0160100935, 0.0370210273),
  vec4(-0.0383394264, -0.0756299259, -0.0462304496, 0.0101443248),
  vec4(0.0868247042, -0.0620473635, -0.0384274581, -0.0422041464),
  vec4(0.292548599, 0.0414178566, 0.0250992928, -0.0601097839),
  vec4(0.403969169, 0.111413665, 0.0682090168, -7.08267559e-18),
  vec4(0.292548599, 0.0414178566, 0.0250992928, 0.0601097839),
  vec4(0.0868247042, -0.0620473635, -0.0384274581, 0.0422041464),
  vec4(-0.0383394264, -0.0756299259, -0.0462304496, -0.0101443248),
  vec4(-0.0626273037, -0.0272552628, -0.0160100935, -0.0370210273),
  vec4(-0.0209001178, 0.0304773783, 0.0191736914, -0.0330774697),
  vec4(0.0355979738, 0.062912797, 0.0382790598, -0.000387544941),
  vec4(0.0311193505, 0.0266426702, 0.0154182554, 0.0331750242),
  vec4(-0.0146685988, -0.0346830823, -0.02218388, 0.0224225104),
  vec4(-0.0189823143, -0.0346227236, -0.0213678341, -0.010436904),
  vec4(0.00410055324, 0.001363826, 0.00171121776, -0.015011021),
  vec4(0.00396896927, 0.0100101573, 0.00711703254, -0.00267582762),
  vec4(-0.000673009001, 0.0057068404, 0.00352545365, 0.000660863496),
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
  vec4(0.00107217617, 8.42810087e-07, -9.76302941e-07, 0.000852204182),
  vec4(-2.91591774e-06, 0.0023534772, -0.00208600329, -2.81655036e-06),
  vec4(0.00657330183, 7.33383787e-06, -8.49544588e-06, 0.00681070218),
  vec4(-1.10861377e-05, -0.0114197771, 0.0113322834, -1.07083491e-05),
  vec4(-0.014542889, 1.90302658e-05, -2.20444733e-05, -0.0143642805),
  vec4(-2.28924476e-05, 0.0133068529, -0.0138244486, -2.21123287e-05),
  vec4(0.00690611915, 3.36154728e-05, -3.89398341e-05, 0.00606428031),
  vec4(-3.5996463e-05, 0.00854649437, -0.00748170042, -3.47697911e-05),
  vec4(0.0291797214, 4.82006799e-05, -5.5835195e-05, 0.0303008067),
  vec4(-4.78027729e-05, -0.0574225122, 0.0564664286, -4.61737707e-05),
  vec4(-0.0858532087, 5.98971078e-05, -6.93842224e-05, -0.0864251645),
  vec4(-5.59729929e-05, 0.112611698, -0.112548033, -5.40655695e-05),
  vec4(0.13193581, 6.63881356e-05, -7.69033653e-05, 0.131497109),
  vec4(-5.88889106e-05, -0.139981739, 0.140825052, -5.68821198e-05),
  vec4(-0.137751805, 6.63881356e-05, -7.69033653e-05, -0.136669208),
  vec4(-5.59729929e-05, 0.122140858, -0.123239366, -5.40655695e-05),
  vec4(0.100128801, 5.98971078e-05, -6.93842224e-05, 0.0992262588),
  vec4(-4.78027729e-05, -0.0722560596, 0.0728476013, -4.61737707e-05),
  vec4(-0.0458400694, 4.82006799e-05, -5.5835195e-05, -0.0455711303),
  vec4(-3.5996463e-05, 0.0226144246, -0.0226091939, -3.47697911e-05),
  vec4(0.005473528, 3.36154728e-05, -3.89398341e-05, 0.00566306448),
  vec4(-2.28924476e-05, 0.0045051279, -0.00475883463, -2.21123287e-05),
  vec4(0.00890724276, 1.90302658e-05, -2.20444733e-05, 0.00868734096),
  vec4(-1.10861377e-05, -0.00862863792, 0.00876675853, -1.07083491e-05),
  vec4(-0.00628596023, 7.33383787e-06, -8.49544588e-06, -0.00623534145),
  vec4(-2.91591774e-06, 0.00315917482, -0.00314538548, -2.81655036e-06),
  vec4(0.000509473824, 8.42810087e-07, -9.76302941e-07, 0.000561532573),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC1_notch_0[35] = vec4[35](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0028531069, -2.35342072e-05, 0.00287488367, 2.13016086e-06),
  vec4(-1.26303448e-05, 5.37474417e-05, -3.50315983e-06, 2.84451723e-05),
  vec4(0.00538056632, 1.0708097e-05, 0.00535879891, 1.85359129e-05),
  vec4(-3.16745015e-05, -0.0145668221, -1.33187956e-05, -0.0145591782),
  vec4(-0.0228124863, 6.34290088e-05, -0.0228190815, 4.80980566e-05),
  vec4(-2.14684824e-05, 0.025863205, -2.75028001e-05, 0.0258752779),
  vec4(0.0191249062, 8.92408656e-05, 0.0191355951, 8.49614468e-05),
  vec4(-3.32413712e-05, 0.00696830144, -4.32458575e-05, 0.00696534448),
  vec4(0.0462842397, 0.000115234174, 0.0462898233, 0.000121824837),
  vec4(-5.78242565e-05, -0.105831223, -5.74298621e-05, -0.105841313),
  vec4(-0.168440478, 0.000146703773, -0.168449893, 0.000151386981),
  vec4(-7.46767058e-05, 0.229718526, -6.72454978e-05, 0.229721632),
  vec4(0.274561024, 0.00017267476, 0.274559016, 0.000167792733),
  vec4(-7.1737866e-05, -0.292524078, -7.07486576e-05, -0.292522568),
  vec4(-0.286275871, 0.000175101622, -0.286277302, 0.000167792733),
  vec4(-5.82889307e-05, 0.248833566, -6.72454978e-05, 0.248840454),
  vec4(0.197670701, 0.000149017151, 0.197682647, 0.000151386981),
  vec4(-5.20986046e-05, -0.136008275, -5.74298621e-05, -0.136019677),
  vec4(-0.0802632762, 0.000111172465, -0.0802682812, 0.000121824837),
  vec4(-5.4535976e-05, 0.0356944702, -4.32458575e-05, 0.0356869101),
  vec4(0.00566718561, 8.61022471e-05, 0.00565089444, 8.49614468e-05),
  vec4(-3.93138468e-05, 0.00858133917, -2.75028001e-05, 0.00859410175),
  vec4(0.0126461001, 6.77189496e-05, 0.0126491279, 4.80980566e-05),
  vec4(5.87159258e-06, -0.0101298757, -1.33187956e-05, -0.0101191449),
  vec4(-0.00578662943, 1.18695321e-05, -0.00576612793, 1.85359129e-05),
  vec4(2.53121657e-06, 0.00217353414, -3.50315983e-06, 0.00215578566),
  vec4(-6.61355064e-05, -6.3224591e-06, -8.09942882e-05, 2.13016086e-06),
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
  vec4(-0.000673009001, 0.0057068404, 0.00352545365, -0.000660863496),
  vec4(0.00396896927, 0.0100101573, 0.00711703254, 0.00267582762),
  vec4(0.00410055324, 0.001363826, 0.00171121776, 0.015011021),
  vec4(-0.0189823143, -0.0346227236, -0.0213678341, 0.010436904),
  vec4(-0.0146685988, -0.0346830823, -0.02218388, -0.0224225104),
  vec4(0.0311193505, 0.0266426702, 0.0154182554, -0.0331750242),
  vec4(0.0355979738, 0.062912797, 0.0382790598, 0.000387544941),
  vec4(-0.0209001178, 0.0304773783, 0.0191736914, 0.0330774697),
  vec4(-0.0626273037, -0.0272552628, -0.0160100935, 0.0370210273),
  vec4(-0.0383394264, -0.0756299259, -0.0462304496, 0.0101443248),
  vec4(0.0868247042, -0.0620473635, -0.0384274581, -0.0422041464),
  vec4(0.292548599, 0.0414178566, 0.0250992928, -0.0601097839),
  vec4(0.403969169, 0.111413665, 0.0682090168, -7.08267559e-18),
  vec4(0.292548599, 0.0414178566, 0.0250992928, 0.0601097839),
  vec4(0.0868247042, -0.0620473635, -0.0384274581, 0.0422041464),
  vec4(-0.0383394264, -0.0756299259, -0.0462304496, -0.0101443248),
  vec4(-0.0626273037, -0.0272552628, -0.0160100935, -0.0370210273),
  vec4(-0.0209001178, 0.0304773783, 0.0191736914, -0.0330774697),
  vec4(0.0355979738, 0.062912797, 0.0382790598, -0.000387544941),
  vec4(0.0311193505, 0.0266426702, 0.0154182554, 0.0331750242),
  vec4(-0.0146685988, -0.0346830823, -0.02218388, 0.0224225104),
  vec4(-0.0189823143, -0.0346227236, -0.0213678341, -0.010436904),
  vec4(0.00410055324, 0.001363826, 0.00171121776, -0.015011021),
  vec4(0.00396896927, 0.0100101573, 0.00711703254, -0.00267582762),
  vec4(-0.000673009001, 0.0057068404, 0.00352545365, 0.000660863496),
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
  vec4(0.00107217617, 8.42810087e-07, -9.76302941e-07, 0.000852204182),
  vec4(-2.91591774e-06, 0.0023534772, -0.00208600329, -2.81655036e-06),
  vec4(0.00657330183, 7.33383787e-06, -8.49544588e-06, 0.00681070218),
  vec4(-1.10861377e-05, -0.0114197771, 0.0113322834, -1.07083491e-05),
  vec4(-0.014542889, 1.90302658e-05, -2.20444733e-05, -0.0143642805),
  vec4(-2.28924476e-05, 0.0133068529, -0.0138244486, -2.21123287e-05),
  vec4(0.00690611915, 3.36154728e-05, -3.89398341e-05, 0.00606428031),
  vec4(-3.5996463e-05, 0.00854649437, -0.00748170042, -3.47697911e-05),
  vec4(0.0291797214, 4.82006799e-05, -5.5835195e-05, 0.0303008067),
  vec4(-4.78027729e-05, -0.0574225122, 0.0564664286, -4.61737707e-05),
  vec4(-0.0858532087, 5.98971078e-05, -6.93842224e-05, -0.0864251645),
  vec4(-5.59729929e-05, 0.112611698, -0.112548033, -5.40655695e-05),
  vec4(0.13193581, 6.63881356e-05, -7.69033653e-05, 0.131497109),
  vec4(-5.88889106e-05, -0.139981739, 0.140825052, -5.68821198e-05),
  vec4(-0.137751805, 6.63881356e-05, -7.69033653e-05, -0.136669208),
  vec4(-5.59729929e-05, 0.122140858, -0.123239366, -5.40655695e-05),
  vec4(0.100128801, 5.98971078e-05, -6.93842224e-05, 0.0992262588),
  vec4(-4.78027729e-05, -0.0722560596, 0.0728476013, -4.61737707e-05),
  vec4(-0.0458400694, 4.82006799e-05, -5.5835195e-05, -0.0455711303),
  vec4(-3.5996463e-05, 0.0226144246, -0.0226091939, -3.47697911e-05),
  vec4(0.005473528, 3.36154728e-05, -3.89398341e-05, 0.00566306448),
  vec4(-2.28924476e-05, 0.0045051279, -0.00475883463, -2.21123287e-05),
  vec4(0.00890724276, 1.90302658e-05, -2.20444733e-05, 0.00868734096),
  vec4(-1.10861377e-05, -0.00862863792, 0.00876675853, -1.07083491e-05),
  vec4(-0.00628596023, 7.33383787e-06, -8.49544588e-06, -0.00623534145),
  vec4(-2.91591774e-06, 0.00315917482, -0.00314538548, -2.81655036e-06),
  vec4(0.000509473824, 8.42810087e-07, -9.76302941e-07, 0.000561532573),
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
  vec4(0.0028531069, -2.35342072e-05, 0.00287488367, 2.13016086e-06),
  vec4(-1.26303448e-05, 5.37474417e-05, -3.50315983e-06, 2.84451723e-05),
  vec4(0.00538056632, 1.0708097e-05, 0.00535879891, 1.85359129e-05),
  vec4(-3.16745015e-05, -0.0145668221, -1.33187956e-05, -0.0145591782),
  vec4(-0.0228124863, 6.34290088e-05, -0.0228190815, 4.80980566e-05),
  vec4(-2.14684824e-05, 0.025863205, -2.75028001e-05, 0.0258752779),
  vec4(0.0191249062, 8.92408656e-05, 0.0191355951, 8.49614468e-05),
  vec4(-3.32413712e-05, 0.00696830144, -4.32458575e-05, 0.00696534448),
  vec4(0.0462842397, 0.000115234174, 0.0462898233, 0.000121824837),
  vec4(-5.78242565e-05, -0.105831223, -5.74298621e-05, -0.105841313),
  vec4(-0.168440478, 0.000146703773, -0.168449893, 0.000151386981),
  vec4(-7.46767058e-05, 0.229718526, -6.72454978e-05, 0.229721632),
  vec4(0.274561024, 0.00017267476, 0.274559016, 0.000167792733),
  vec4(-7.1737866e-05, -0.292524078, -7.07486576e-05, -0.292522568),
  vec4(-0.286275871, 0.000175101622, -0.286277302, 0.000167792733),
  vec4(-5.82889307e-05, 0.248833566, -6.72454978e-05, 0.248840454),
  vec4(0.197670701, 0.000149017151, 0.197682647, 0.000151386981),
  vec4(-5.20986046e-05, -0.136008275, -5.74298621e-05, -0.136019677),
  vec4(-0.0802632762, 0.000111172465, -0.0802682812, 0.000121824837),
  vec4(-5.4535976e-05, 0.0356944702, -4.32458575e-05, 0.0356869101),
  vec4(0.00566718561, 8.61022471e-05, 0.00565089444, 8.49614468e-05),
  vec4(-3.93138468e-05, 0.00858133917, -2.75028001e-05, 0.00859410175),
  vec4(0.0126461001, 6.77189496e-05, 0.0126491279, 4.80980566e-05),
  vec4(5.87159258e-06, -0.0101298757, -1.33187956e-05, -0.0101191449),
  vec4(-0.00578662943, 1.18695321e-05, -0.00576612793, 1.85359129e-05),
  vec4(2.53121657e-06, 0.00217353414, -3.50315983e-06, 0.00215578566),
  vec4(-6.61355064e-05, -6.3224591e-06, -8.09942882e-05, 2.13016086e-06),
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
  vec4(-0.000660003397, 0.00460587417, 0.00271775886, -0.00440450177),
  vec4(0.00789971281, 0.0131478817, 0.00909234442, 0.00390278675),
  vec4(-0.0047184373, -0.00711565028, -0.00351510281, 0.0140729683),
  vec4(-0.0124234182, -0.0269479151, -0.0165645377, -0.00119533141),
  vec4(0.0177588756, -0.00149469926, -0.00142973199, -0.0131153914),
  vec4(0.00941519205, 0.00460718766, 0.00163775853, -0.000470919883),
  vec4(-0.0384085544, -0.0121032566, -0.00865993992, -0.0168961118),
  vec4(0.0104372008, 0.0612506201, 0.038416634, -0.0292278334),
  vec4(0.0611172642, 0.0970347334, 0.0617233689, 0.0564612055),
  vec4(-0.0674020312, -0.103513609, -0.0636470919, 0.102267333),
  vec4(-0.0798877631, -0.228065593, -0.142182202, -0.0551201587),
  vec4(0.303695369, 0.0521705311, 0.031824498, -0.171110114),
  vec4(0.586353187, 0.292847791, 0.18159012, -1.08885449e-18),
  vec4(0.303695369, 0.0521705311, 0.031824498, 0.171110114),
  vec4(-0.0798877631, -0.228065593, -0.142182202, 0.0551201587),
  vec4(-0.0674020312, -0.103513609, -0.0636470919, -0.102267333),
  vec4(0.0611172642, 0.0970347334, 0.0617233689, -0.0564612055),
  vec4(0.0104372008, 0.0612506201, 0.038416634, 0.0292278334),
  vec4(-0.0384085544, -0.0121032566, -0.00865993992, 0.0168961118),
  vec4(0.00941519205, 0.00460718766, 0.00163775853, 0.000470919883),
  vec4(0.0177588756, -0.00149469926, -0.00142973199, 0.0131153914),
  vec4(-0.0124234182, -0.0269479151, -0.0165645377, 0.00119533141),
  vec4(-0.0047184373, -0.00711565028, -0.00351510281, -0.0140729683),
  vec4(0.00789971281, 0.0131478817, 0.00909234442, -0.00390278675),
  vec4(-0.000660003397, 0.00460587417, 0.00271775886, 0.00440450177),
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
  vec4(0.000848932932, -0.00788767577, -0.00455769494, 0.00626054719),
  vec4(-0.00197290113, -0.018121319, -0.0119466905, -0.00409206488),
  vec4(0.016212886, 0.00387191851, 0.00163768228, -0.0165575672),
  vec4(0.023080449, 0.0281577677, 0.0172873654, -0.00216806925),
  vec4(-0.0187062795, 0.00722571392, 0.00474900806, 0.0112497453),
  vec4(-0.0307557593, 0.00207970315, 0.00223822525, 0.00173165946),
  vec4(-0.00032233052, 0.0152055674, 0.010425763, 0.0206311272),
  vec4(-0.0460677074, -0.0637600602, -0.0399416034, 0.0329483978),
  vec4(-0.0603139524, -0.10342114, -0.0654867203, -0.0552797451),
  vec4(0.136990949, 0.0977455155, 0.060274724, -0.104625217),
  vec4(0.232794579, 0.227448782, 0.141873878, 0.0505860647),
  vec4(-0.0821094705, -0.046426166, -0.0283484948, 0.167526506),
  vec4(-0.338128701, -0.284237215, -0.176410371, -5.05921165e-18),
  vec4(-0.0821094705, -0.046426166, -0.0283484948, -0.167526506),
  vec4(0.232794579, 0.227448782, 0.141873878, -0.0505860647),
  vec4(0.136990949, 0.0977455155, 0.060274724, 0.104625217),
  vec4(-0.0603139524, -0.10342114, -0.0654867203, 0.0552797451),
  vec4(-0.0460677074, -0.0637600602, -0.0399416034, -0.0329483978),
  vec4(-0.00032233052, 0.0152055674, 0.010425763, -0.0206311272),
  vec4(-0.0307557593, 0.00207970315, 0.00223822525, -0.00173165946),
  vec4(-0.0187062795, 0.00722571392, 0.00474900806, -0.0112497453),
  vec4(0.023080449, 0.0281577677, 0.0172873654, 0.00216806925),
  vec4(0.016212886, 0.00387191851, 0.00163768228, 0.0165575672),
  vec4(-0.00197290113, -0.018121319, -0.0119466905, 0.00409206488),
  vec4(0.000848932932, -0.00788767577, -0.00455769494, -0.00626054719),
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
  vec4(0.00456060914, 3.95071283e-06, -3.98540726e-06, 0.00448987994),
  vec4(-1.14878854e-06, -0.00426917809, 0.00454596343, -1.4057038e-06),
  vec4(-0.00196484837, 3.43777179e-05, -3.46796166e-05, -0.00151426449),
  vec4(-4.3676225e-06, -0.00387898629, 0.00340893136, -5.34439833e-06),
  vec4(-0.010459838, 8.92052864e-05, -8.99886708e-05, -0.0107060498),
  vec4(-9.01897233e-06, 0.01592305, -0.016149299, -1.10359768e-05),
  vec4(0.0160910773, 0.000157574146, -0.000158957933, 0.0152549232),
  vec4(-1.41815812e-05, -0.00519644563, 0.00657911555, -1.73531524e-05),
  vec4(0.0140544739, 0.000225943006, -0.000227927196, 0.015712212),
  vec4(-1.8832931e-05, -0.0466786438, 0.0451561912, -2.30447308e-05),
  vec4(-0.0827511717, 0.000280770574, -0.00028323625, -0.0837094259),
  vec4(-2.2051765e-05, 0.119268225, -0.119161818, -2.69834254e-05),
  vec4(0.145937004, 0.000311197579, -0.000313930459, 0.145169027),
  vec4(-2.32005535e-05, -0.156165904, 0.157565446, -2.83891292e-05),
  vec4(-0.152122427, 0.000311197579, -0.000313930459, -0.150488889),
  vec4(-2.2051765e-05, 0.129291014, -0.130743144, -2.69834254e-05),
  vec4(0.0983833265, 0.000280770574, -0.00028323625, 0.0974227295),
  vec4(-1.8832931e-05, -0.0626895678, 0.0630498625, -2.30447308e-05),
  vec4(-0.0320561724, 0.000225943006, -0.000227927196, -0.0321903731),
  vec4(-1.41815812e-05, 0.00980671964, -0.0094073045, -1.73531524e-05),
  vec4(-0.00367708475, 0.000157574146, -0.000158957933, -0.00324799546),
  vec4(-9.01897233e-06, 0.00772956048, -0.00802607241, -1.10359768e-05),
  vec4(0.00649122592, 8.92052864e-05, -8.99886708e-05, 0.00638632627),
  vec4(-4.3676225e-06, -0.0027625456, 0.00270846857, -5.34439833e-06),
  vec4(0.000729413088, 3.43777179e-05, -3.46796166e-05, 0.000604952505),
  vec4(-1.14878854e-06, -0.00258332816, 0.00269907026, -1.4057038e-06),
  vec4(-0.00305326235, 3.95071283e-06, -3.98540726e-06, -0.00298432959),
  vec4(0.0),
  vec4(0.0));
CRT_ARR vec4 KC1_comb_0[35] = vec4[35](
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(0.0),
  vec4(-0.000467978501, 0.000310831545, -0.000150176392, -5.05531799e-07),
  vec4(0.000472179296, -0.00484596098, 4.08242664e-06, -0.00475911059),
  vec4(-0.00974363568, -0.000181875831, -0.00931060803, -4.39896047e-06),
  vec4(0.000235698214, 0.0101120003, 1.55211319e-05, 0.00974999615),
  vec4(0.00409583463, -0.00042838143, 0.00401762763, -1.14146765e-05),
  vec4(-0.000320675116, 0.0137289377, 3.20505399e-05, 0.0134497624),
  vec4(0.0298936015, -8.1695465e-05, 0.0294182026, -2.01631313e-05),
  vec4(-0.000369650185, -0.031149776, 5.03967987e-05, -0.030927678),
  vec4(-0.00867292301, 0.0003387519, -0.00885400567, -2.89115861e-05),
  vec4(0.000181956919, -0.0597100054, 6.69262067e-05, -0.0592864144),
  vec4(-0.147082419, 0.000207506399, -0.146700269, -3.59273022e-05),
  vec4(0.000557316946, 0.248425069, 7.83649119e-05, 0.248466621),
  vec4(0.327144009, -0.000302627202, 0.327552429, -3.98207308e-05),
  vec4(0.000223156312, -0.353737379, 8.24473386e-05, -0.354119075),
  vec4(-0.335094886, -0.000458579451, -0.33525479, -3.98207308e-05),
  vec4(-0.000330674629, 0.262771848, 7.83649119e-05, 0.262564306),
  vec4(0.176251548, -3.5218937e-05, 0.175778031, -3.59273022e-05),
  vec4(-0.000306658804, -0.0936577334, 6.69262067e-05, -0.0933734352),
  vec4(-0.0331692481, 0.000359459611, -0.0332717433, -2.89115861e-05),
  vec4(0.000242936271, 0.00465603396, 5.03967987e-05, 0.00505003961),
  vec4(-0.00335298052, 0.00017077517, -0.00292942853, -2.01631313e-05),
  vec4(0.000503831349, -0.000234734501, 3.20505399e-05, -0.000282285693),
  vec4(-0.00584281705, -0.000309284429, -0.00550481476, -1.14146765e-05),
  vec4(7.74849989e-05, 0.00715019252, 1.55211319e-05, 0.00674847653),
  vec4(0.0056106205, -0.000359339748, 0.00537758754, -4.39896047e-06),
  vec4(-0.000424560697, -0.0028320337, 4.08242664e-06, -0.00297990726),
  vec4(-0.000497659785, 0.00011223192, -0.000931766129, -5.05531799e-07),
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
    vec4 eu = crt_E(m, up, q) * hum_u;
    vec4 c = vec4(0.5 * e.x - w_u * eu.x, 0.5 * e.yz + w_u * eu.yz, 0.0);
    if (w_d > 0.0)
    {
      vec4 ed = crt_E(m, dn, q) * hum_d;
      c.xyz += vec3(-w_d * ed.x, w_d * ed.yz);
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
  vec4(-0.000660003397, 0.00460587417, 0.00271775886, -0.00440450177),
  vec4(0.00789971281, 0.0131478817, 0.00909234442, 0.00390278675),
  vec4(-0.0047184373, -0.00711565028, -0.00351510281, 0.0140729683),
  vec4(-0.0124234182, -0.0269479151, -0.0165645377, -0.00119533141),
  vec4(0.0177588756, -0.00149469926, -0.00142973199, -0.0131153914),
  vec4(0.00941519205, 0.00460718766, 0.00163775853, -0.000470919883),
  vec4(-0.0384085544, -0.0121032566, -0.00865993992, -0.0168961118),
  vec4(0.0104372008, 0.0612506201, 0.038416634, -0.0292278334),
  vec4(0.0611172642, 0.0970347334, 0.0617233689, 0.0564612055),
  vec4(-0.0674020312, -0.103513609, -0.0636470919, 0.102267333),
  vec4(-0.0798877631, -0.228065593, -0.142182202, -0.0551201587),
  vec4(0.303695369, 0.0521705311, 0.031824498, -0.171110114),
  vec4(0.586353187, 0.292847791, 0.18159012, -1.08885449e-18),
  vec4(0.303695369, 0.0521705311, 0.031824498, 0.171110114),
  vec4(-0.0798877631, -0.228065593, -0.142182202, 0.0551201587),
  vec4(-0.0674020312, -0.103513609, -0.0636470919, -0.102267333),
  vec4(0.0611172642, 0.0970347334, 0.0617233689, -0.0564612055),
  vec4(0.0104372008, 0.0612506201, 0.038416634, 0.0292278334),
  vec4(-0.0384085544, -0.0121032566, -0.00865993992, 0.0168961118),
  vec4(0.00941519205, 0.00460718766, 0.00163775853, 0.000470919883),
  vec4(0.0177588756, -0.00149469926, -0.00142973199, 0.0131153914),
  vec4(-0.0124234182, -0.0269479151, -0.0165645377, 0.00119533141),
  vec4(-0.0047184373, -0.00711565028, -0.00351510281, -0.0140729683),
  vec4(0.00789971281, 0.0131478817, 0.00909234442, -0.00390278675),
  vec4(-0.000660003397, 0.00460587417, 0.00271775886, 0.00440450177),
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
  vec4(0.000848932932, -0.00788767577, -0.00455769494, 0.00626054719),
  vec4(-0.00197290113, -0.018121319, -0.0119466905, -0.00409206488),
  vec4(0.016212886, 0.00387191851, 0.00163768228, -0.0165575672),
  vec4(0.023080449, 0.0281577677, 0.0172873654, -0.00216806925),
  vec4(-0.0187062795, 0.00722571392, 0.00474900806, 0.0112497453),
  vec4(-0.0307557593, 0.00207970315, 0.00223822525, 0.00173165946),
  vec4(-0.00032233052, 0.0152055674, 0.010425763, 0.0206311272),
  vec4(-0.0460677074, -0.0637600602, -0.0399416034, 0.0329483978),
  vec4(-0.0603139524, -0.10342114, -0.0654867203, -0.0552797451),
  vec4(0.136990949, 0.0977455155, 0.060274724, -0.104625217),
  vec4(0.232794579, 0.227448782, 0.141873878, 0.0505860647),
  vec4(-0.0821094705, -0.046426166, -0.0283484948, 0.167526506),
  vec4(-0.338128701, -0.284237215, -0.176410371, -5.05921165e-18),
  vec4(-0.0821094705, -0.046426166, -0.0283484948, -0.167526506),
  vec4(0.232794579, 0.227448782, 0.141873878, -0.0505860647),
  vec4(0.136990949, 0.0977455155, 0.060274724, 0.104625217),
  vec4(-0.0603139524, -0.10342114, -0.0654867203, 0.0552797451),
  vec4(-0.0460677074, -0.0637600602, -0.0399416034, -0.0329483978),
  vec4(-0.00032233052, 0.0152055674, 0.010425763, -0.0206311272),
  vec4(-0.0307557593, 0.00207970315, 0.00223822525, -0.00173165946),
  vec4(-0.0187062795, 0.00722571392, 0.00474900806, -0.0112497453),
  vec4(0.023080449, 0.0281577677, 0.0172873654, 0.00216806925),
  vec4(0.016212886, 0.00387191851, 0.00163768228, 0.0165575672),
  vec4(-0.00197290113, -0.018121319, -0.0119466905, 0.00409206488),
  vec4(0.000848932932, -0.00788767577, -0.00455769494, -0.00626054719),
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
  vec4(0.00456060914, 3.95071283e-06, -3.98540726e-06, 0.00448987994),
  vec4(-1.14878854e-06, -0.00426917809, 0.00454596343, -1.4057038e-06),
  vec4(-0.00196484837, 3.43777179e-05, -3.46796166e-05, -0.00151426449),
  vec4(-4.3676225e-06, -0.00387898629, 0.00340893136, -5.34439833e-06),
  vec4(-0.010459838, 8.92052864e-05, -8.99886708e-05, -0.0107060498),
  vec4(-9.01897233e-06, 0.01592305, -0.016149299, -1.10359768e-05),
  vec4(0.0160910773, 0.000157574146, -0.000158957933, 0.0152549232),
  vec4(-1.41815812e-05, -0.00519644563, 0.00657911555, -1.73531524e-05),
  vec4(0.0140544739, 0.000225943006, -0.000227927196, 0.015712212),
  vec4(-1.8832931e-05, -0.0466786438, 0.0451561912, -2.30447308e-05),
  vec4(-0.0827511717, 0.000280770574, -0.00028323625, -0.0837094259),
  vec4(-2.2051765e-05, 0.119268225, -0.119161818, -2.69834254e-05),
  vec4(0.145937004, 0.000311197579, -0.000313930459, 0.145169027),
  vec4(-2.32005535e-05, -0.156165904, 0.157565446, -2.83891292e-05),
  vec4(-0.152122427, 0.000311197579, -0.000313930459, -0.150488889),
  vec4(-2.2051765e-05, 0.129291014, -0.130743144, -2.69834254e-05),
  vec4(0.0983833265, 0.000280770574, -0.00028323625, 0.0974227295),
  vec4(-1.8832931e-05, -0.0626895678, 0.0630498625, -2.30447308e-05),
  vec4(-0.0320561724, 0.000225943006, -0.000227927196, -0.0321903731),
  vec4(-1.41815812e-05, 0.00980671964, -0.0094073045, -1.73531524e-05),
  vec4(-0.00367708475, 0.000157574146, -0.000158957933, -0.00324799546),
  vec4(-9.01897233e-06, 0.00772956048, -0.00802607241, -1.10359768e-05),
  vec4(0.00649122592, 8.92052864e-05, -8.99886708e-05, 0.00638632627),
  vec4(-4.3676225e-06, -0.0027625456, 0.00270846857, -5.34439833e-06),
  vec4(0.000729413088, 3.43777179e-05, -3.46796166e-05, 0.000604952505),
  vec4(-1.14878854e-06, -0.00258332816, 0.00269907026, -1.4057038e-06),
  vec4(-0.00305326235, 3.95071283e-06, -3.98540726e-06, -0.00298432959),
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
  vec4(-0.000467978501, 0.000310831545, -0.000150176392, -5.05531799e-07),
  vec4(0.000472179296, -0.00484596098, 4.08242664e-06, -0.00475911059),
  vec4(-0.00974363568, -0.000181875831, -0.00931060803, -4.39896047e-06),
  vec4(0.000235698214, 0.0101120003, 1.55211319e-05, 0.00974999615),
  vec4(0.00409583463, -0.00042838143, 0.00401762763, -1.14146765e-05),
  vec4(-0.000320675116, 0.0137289377, 3.20505399e-05, 0.0134497624),
  vec4(0.0298936015, -8.1695465e-05, 0.0294182026, -2.01631313e-05),
  vec4(-0.000369650185, -0.031149776, 5.03967987e-05, -0.030927678),
  vec4(-0.00867292301, 0.0003387519, -0.00885400567, -2.89115861e-05),
  vec4(0.000181956919, -0.0597100054, 6.69262067e-05, -0.0592864144),
  vec4(-0.147082419, 0.000207506399, -0.146700269, -3.59273022e-05),
  vec4(0.000557316946, 0.248425069, 7.83649119e-05, 0.248466621),
  vec4(0.327144009, -0.000302627202, 0.327552429, -3.98207308e-05),
  vec4(0.000223156312, -0.353737379, 8.24473386e-05, -0.354119075),
  vec4(-0.335094886, -0.000458579451, -0.33525479, -3.98207308e-05),
  vec4(-0.000330674629, 0.262771848, 7.83649119e-05, 0.262564306),
  vec4(0.176251548, -3.5218937e-05, 0.175778031, -3.59273022e-05),
  vec4(-0.000306658804, -0.0936577334, 6.69262067e-05, -0.0933734352),
  vec4(-0.0331692481, 0.000359459611, -0.0332717433, -2.89115861e-05),
  vec4(0.000242936271, 0.00465603396, 5.03967987e-05, 0.00505003961),
  vec4(-0.00335298052, 0.00017077517, -0.00292942853, -2.01631313e-05),
  vec4(0.000503831349, -0.000234734501, 3.20505399e-05, -0.000282285693),
  vec4(-0.00584281705, -0.000309284429, -0.00550481476, -1.14146765e-05),
  vec4(7.74849989e-05, 0.00715019252, 1.55211319e-05, 0.00674847653),
  vec4(0.0056106205, -0.000359339748, 0.00537758754, -4.39896047e-06),
  vec4(-0.000424560697, -0.0028320337, 4.08242664e-06, -0.00297990726),
  vec4(-0.000497659785, 0.00011223192, -0.000931766129, -5.05531799e-07),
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
    vec4 eu = crt_E(m, up, q) * hum_u;
    vec4 c = vec4(0.5 * e.x - w_u * eu.x, 0.5 * e.yz + w_u * eu.yz, 0.0);
    if (w_d > 0.0)
    {
      vec4 ed = crt_E(m, dn, q) * hum_d;
      c.xyz += vec3(-w_d * ed.x, w_d * ed.yz);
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
