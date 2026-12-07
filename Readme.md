<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="Data/branding/shark-emulator-logo-dark.png">
    <img src="Data/branding/shark-emulator-logo.png" alt="Shark Emulator" width="560">
  </picture>
</p>

# Shark Emulator

Shark Emulator is a GameCube and Wii emulator built on [Dolphin](https://github.com/dolphin-emu/dolphin), focused on accuracy. It renders everything with Dolphin's **software renderer**, which draws every pixel on the CPU the way the console's GPU does, instead of approximating the GPU with shaders on your graphics card.

Dolphin's original software renderer is the reference for how the GameCube/Wii GPU should look, but it's far too slow to play games with. Shark Emulator rebuilds that renderer so it runs at full speed in real games, while giving the same output pixel for pixel, apart from a few fixes that make it match the real hardware more closely.

## What's different from Dolphin

- **Software renderer only.** The hardware backends (Direct3D, Vulkan, OpenGL rendering, Metal) are removed. OpenGL is still used to put the finished frames on screen, so post-processing shaders (CRT filters and so on) keep working.
- **Single-core only.** Dual-core mode trades accuracy for speed, so it's gone, along with the options that only apply to the hardware backends.
- **Much faster software rendering**, through host-side optimizations that don't change any emulated behavior:
  - multithreaded rasterization that stays bit-exact with single-threaded output
  - a 4-pixel SIMD pixel pipeline (depth, texturing, TEV, fog, blending), in the spirit of PCSX2's software renderer
  - texture decoding and caching, chunked texture hashing on helper threads
  - vertex transform, clipping and triangle setup on their own thread
  - SIMD EFB/XFB copies and many smaller improvements
- **More accurate than the original software renderer** where it was wrong:
  - TEV alpha subtraction rounds the same way as color subtraction (it was off by one)
  - intensity (I4/I8) EFB copies round instead of truncating
  - EFB peeks in RGB565_Z16 mode return the quantized color and the compressed 16-bit depth

### How accuracy is checked

Every change is tested against Dolphin's original software renderer. Every EFB copy and every encoded copy output is hashed, single-core, across the 14 FifoCI test traces and about 20 real games, plus three TASVideos input movies played into real gameplay. A built-in check mode (`DOLPHIN_SW_BLOCKS=2`) also runs every 2x2 pixel block through both the fast path and the original per-pixel code and compares the results. Speed changes have to produce identical output. Output only changes on purpose, for the accuracy fixes listed above.

## Speed

Measured on an Intel i9-12900KS, unthrottled. These were measured at an earlier Shark Emulator build, and the current one is faster:

| | Dolphin's software renderer | Shark Emulator |
|---|---|---|
| FifoCI test traces (geometric mean fps) | 2.85 | 54.8 |
| F-Zero GX (fps, first 40 s) | 28.5 | 116.6 |
| Zelda: Twilight Princess | 15.2 | 109.3 |
| Star Wars Rogue Squadron II | 38.0 | 337.6 |
| Super Mario Sunshine | 18.4 | 91.3 |

Current build, single-core, window in front: Beyond Good & Evil's opening runs at about 89 fields/s and Prince of Persia: The Sands of Time at about 155.

Most games now run at or above full speed (60 fields/s) on a fast desktop CPU. Rendering scales with CPU cores. The emulated CPU and the GPU command processing still share one thread, so single-thread speed matters most in CPU-heavy games.

Tip for Windows on Intel hybrid CPUs (12th gen and later): keep the game window in front. Windows runs background windows' threads noticeably slower on these CPUs.

## System requirements

- Windows 10 1903 or later (Linux and macOS may build, but only Windows is tested)
- A 64-bit x86 CPU with SSE4.1. The more cores the better: rendering uses one thread per physical core by default.
- A graphics card with OpenGL 3.3, only for presenting frames

## Building

On Windows, with Visual Studio 2022 and CMake:

```
git clone --recursive https://github.com/rob646464/Fast-Software-Rendering-Dolphin.git
cd Fast-Software-Rendering-Dolphin
cmake --preset visualstudio-release-x64
cmake --build --preset visualstudio-build-release-x64 --target dolphin-emu
```

The program is `build\release\x64\Binaries\Dolphin.exe`. Shark Emulator keeps Dolphin's user folder, so it uses the same settings, saves and game list as an installed Dolphin.

## Credits and license

Shark Emulator is a fork of [Dolphin](https://github.com/dolphin-emu/dolphin), and nearly all of it is the work of the [Dolphin team and contributors](https://github.com/dolphin-emu/dolphin/graphs/contributors). It's licensed the same way: GNU General Public License, version 2 or later (GPLv2+). See [COPYING](COPYING) and [LICENSES](LICENSES).

Shark Emulator is not affiliated with or endorsed by the Dolphin team or Nintendo. "GameCube" and "Wii" are trademarks of Nintendo. Only use it with games you own.

Please report Shark Emulator problems on [this repository's issue tracker](https://github.com/rob646464/Fast-Software-Rendering-Dolphin/issues), not to the Dolphin team.
