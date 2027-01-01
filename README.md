# RealRTCW

**RealRTCW** is a community-driven single-player overhaul for **Return to Castle Wolfenstein**, built on top of the original **iortcw** and **rtcw-sp** source code.

The project focuses on modernizing the engine, expanding gameplay systems, and improving overall stability and quality of life, while staying true to the original RTCW experience.

---

# Sofia Edition

This fork builds on `upstream/main` with the **ET:Legacy Vulkan renderer (`code/renderer_vk/`)**, **decoupled `code/renderercommon/`**, and the core **Sofia Edition** subsystems. **Sister project:** [OpenMoHAA Sofia Edition (Vulkan)](https://github.com/missessofiachan/openmohaaSofia_Vulkan).

## Sofia Edition Systems

- **Vulkan Renderer (`code/renderer_vk/`, `code/sdl/sdl_vkimp.c`, `code/renderercommon/`):**
  - **Vulkan Default (`cl_renderer "vulkan"`):** Dynamically loaded at runtime via SDL3 (`SDL_Vulkan_LoadLibrary`, `SDL_WINDOW_VULKAN`, Wayland HiDPI `SDL_GetWindowSizeInPixels`, zero `-lvulkan` hard link), with 44 GLSL shaders compiled to SPIR-V via `glslc` (`embed_shaders.py`) and embedded at build time.
  - **GPU-Driven Pipeline:** Compute-shader world culling (`world_cull.comp`) with indirect draws, bindless 2D/3D texture batching, GPU-side MD3/MDC vertex interpolation and `MDS` skeletal skinning (`tr3d_skin.vert`), instanced foliage, and disk pipeline caching (`vkpipelines.bin`).
  - **Visual Quality & Graphics Menu Parity:** Full Graphics menu support (MSAA `r_ext_multisample` with Alpha-to-Coverage on alpha-tested surfaces, 16x Anisotropic Filtering `r_ext_max_anisotropy`, Trilinear/Bilinear `r_textureMode`), **Reversed-Z 32-bit floating-point depth buffer (`D32_SFLOAT_S8_UINT`)** eliminating long-range Z-fighting, negative mipmap LOD bias (`r_mipLodBias -0.35`, live-reloadable and auto-adjusted for `r_scale`), 16-bit HDR offscreen target (`r_hdr 1`) with 8-bit output dithering, smooth per-pixel radial HDR dynamic lights on world geometry, models, and weapons (`r_dlightMode 2`), depth-faded soft particles (`r_softParticles 1`, `r_sofiaSoftParticleRange 24.0`, with MSAA multi-sample nearest-depth resolve), internal render scaling / supersampling (`r_scale`), bullet-hole/blood-splat decals and blob shadows (`cg_shadows 1`), automatic subtractive decal shader synthesis for Wolf:ET `.shadow` vehicle/prop textures (such as the ET SP Opel Blitz), and Vulkan GPU timestamp queries for `sofia_profiler`. Post-processing tuning (Bloom, CAS sharpening, reversed-Z SSAO) and advanced shadow modes (`r_vkShadows`, `cg_shadows 2`, `r_rtShadows`) are experimental/WIP and tracked in `docs/TODO.md`.
  - **OpenGL1 Fallback (`cl_renderer "opengl1"`):** Upstream `renderer_sp_opengl1_x86_64.so` coexists cleanly and is used automatically if Vulkan fails to load.
- **OpenAL EFX Audio & Acoustics (`code/sofia/client/snd_sofia_*`):**
  - **5-ray EFX Occlusion:** Real-time BSP + dynamic `SOLID_BMODEL` door/elevator low-pass filtering (`s_sofiaOcclusion`).
  - **14-ray Geometry-Driven EFX EAXREVERB:** Continuous room-size, sky-ratio, and surface-absorption reverb (`s_sofiaReverb`).
  - **Acoustics & Limiter:** OpenAL Soft HRTF (`s_sofiaHRTF`), distance-based HF air absorption (`s_sofiaAirAbsorption`), virtual doorway/corner diffraction (`s_sofiaDiffraction`), anti-repetition micro-variation (`s_sofiaMicroVar`), volumetric `AL_SOFT_source_radius` (`s_sofiaSourceRadius`), `ALC_OUTPUT_LIMITER_SOFT` (`s_sofiaLimiter`), blast ducking (`s_sofiaBlastDuck`), Cubic/BSinc24 source resampling (`s_sofiaResampler 2`), PVS/range loop phase-locking (`s_sofiaLoopPhaseLock 1`), automatic device hot-plug (`s_sofiaHotplug 1`, `ALC_SOFT_reopen_device`), and an off-thread ray-trace worker (`snd_sofia_worker`, `CM_RayTraceReadOnly`, thread-safe `cm_patch.c`).
- **Small-Arms Ballistics (`code/sofia/game/g_sofia_ballistics*`):**
  - Sub-stepped physical projectile simulation (`g_sofiaBallistics 1`, active when `g_realism 1`) with gravity drop, aerodynamic drag, surface-flag-aware material penetration, shallow-angle ricochet, and per-weapon falloff curves.
- **Tactical AI, Stealth & Survival (`code/sofia/game/g_sofia_ai*`, `ai_sofia_*`, `g_sofia_stealth*`):**
  - Utility-scored action selection, last-known-position (LKP) belief/memory, room-level portal/doorway squad planner, 1D AI Director pacing, squad morale (`STEADY` / `SHAKEN` / `BROKEN`), contextual squad callouts, and hardcore difficulty presets (`g_sofiaAiHardcore` `0`–`4`).
  - Gradual stealth suspicion, lightgrid (`R_LightForPoint`) & crouch visibility scaling, BSP acoustic path hearing (`g_sofia_acoustic_path_math.h`), and Survival wave-spawning/last-enemy deadlock fixes (`ai_cast_survival.c`).
- **World-Space Overlays (`g_sofia_overlay`, `cg_sofia_overlay`):**
  - Secret, treasure (`GOLD`), navigation (`ENTRY`/`EXIT`), and objective waypoints (`cg_sofiaSecretOverlay`, `cg_sofiaTreasureOverlay`, `cg_sofiaNavOverlay`, `cg_sofiaObjectiveOverlay`) with distance, focus-only, offscreen dots, and optional LOS filtering.
- **Realistic Blood FX (`code/sofia/cgame/cg_sofia_blood*`):**
  - Weapon-tier blood splatter system (`cg_sofiaBlood 1`, `cg_sofiaBloodScale 1.0`, (WIP)`cg_sofiaBloodFootprints 1`, `cg_sofiaBloodPoolChance 2.0`, `cg_sofiaBloodDecalChance 2.0`, `cg_sofiaBloodLens 1`, `cg_sofiaBloodLensTime 1.8`, respects `com_blood` and native zombie/metal effects) coupled with RealRTCW's `CG_Bleed` that probabilistically mixes the 5 categorized `512x512` RGBA sprite pools (`primary`, `streak`, `cluster`, `soak`, `puff`), procedural weathered WWII boot-sole decals (`boot_left`/`boot_right`), and `lens_01..08` non-circular peripheral droplet flecks in `zzzz_sofia_blood.pk3` with stock `bloodDotShaders[0..4]`, `bloodCloudShader`, and `smokePuffShader` (~70/30 decals, ~75/25 mist). Features anti-repeat decal rotation, clamped horizontal exit direction, distance-attenuated wall transfer, surface-aware snow/grass/gravel/carpet soak, entry cloth/dust micro-puffs, high-drag exit mist & falling droplets, delayed floor drips, slow-expanding stair/ledge-safe corpse blood pools (`24`-slot ring buffer), restrained 4–6 step fading blood footprints when walking through fresh corpse pools (with immediate water wash-off), burst throttling, and restrained point-blank peripheral lens flecks (suppressed while zoomed/scoped).
- **Off-Thread Discord Rich Presence (`cl_sofia_discord`):**
  - Zero-stall background IPC (`cl_sofiaDiscordRPC 1`) reporting map name, Survival wave, HP%, active weapon, secrets, and gold.
- **Historical WWII Weapon Names on HUD (`cg_main.c`):**
  - Maps weapon item print names (`cgs.itemPrintNames`) to full historical WWII designations (e.g. `Karabiner 98k (Kar98k)`, `Sturmgewehr 44 (StG 44)`, `Colt M1911A1`, `Flammenwerfer 41`) on the in-game HUD and weapon wheel.
  - Discord uses the same names; the byte-based HUD font displays `ä` as the standard ASCII transliteration `ae`.
- **Engine, Modpack QoL & Profiler (`files.c`, `cvar.c`, `common.c`, `code/sofia/qcommon/`):**
  - FNV-1a-verified `pk3cache.dat` (`fs_pk3Cache 1`, not available on Windows) and raised file, hash, and CVar table limits for large Workshop/modpack loads (15,000+ files).
  - Async disk I/O worker (`sys_sofia_asyncio`).
  - Auto-sized `com_hunkMegs` (`Com_AutoHunkMegs`, `0` = auto-size up to 2048 MB from system RAM) using `size_t` `s_hunkTotal`.
  - Auto-generated `sofia_cvars.cfg` (`Cvar_WriteSofiaVariables` / `Cvar_RegisterSofiaDefaults`) with inline descriptions for every live Sofia CVar (zero dead CVars), plus shared user configs (`realrtcw_binds.cfg`, `realrtcw_cvars.cfg`, `sofia_cvars.cfg`) across `fs_game` mods so switching mods keeps Vulkan and all settings intact.
  - Microsecond-accurate frame pacing (`com_microFramePacing 1`) via `Sys_Microseconds()` for exact 144/165/240 Hz `com_maxfps` caps without integer-millisecond drift.
  - Raw SDL3 mouse input (`sdl_input.c`): disables OS pointer scaling (`SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE=0`), preserves sub-pixel fractional deltas across frames, and coalesces high-polling-rate motion events into one `SE_MOUSE` event per frame.
  - Main menu and mod savegame loading fixes (`SV_LoadGame_f` supporting `g_gametype 0` and `lastcheckpoint` from the main menu).
  - Default-on `sofia_profiler` (`sofia_perf.log`, `sofia_prof`, `sofia_stalls`, Vulkan GPU timestamps, `scr_update`/`render_endframe` zones in `cl_scrn.c`, Perfetto trace export via `sofia_prof_dump`).
- **Native Linux Steamshim Launcher (`code/steamshim/launcher/steamshim_parent_linux.c`):**
  - Native Linux Steam Achievements, Stats, Workshop, and Steam Rich Presence via `./launcher # %command%`.

---

## Windows x64 portable build

From Linux, `./build-windows.sh` cross-builds native Windows binaries and creates `dist/RealRTCW-Sofia-Windows-x64.zip` using a Fedora Distrobox (`REALRTCW_DISTROBOX`, default `fedora`). It needs MinGW-w64 C/C++, `make`, `glslc`, Python, `zip`, and `unzip`; for example, Fedora provides the compiler in `mingw64-gcc-c++`. The ZIP includes the Vulkan and OpenGL renderers, game modules, SDL3, OpenAL Soft, and FFmpeg DLLs.

Set `FFMPEG_WINDOWS_DIR` to an extracted Windows x64 **shared** FFmpeg development build containing `include/`, `lib/`, `bin/`, and `LICENSE.txt` (the [FFmpeg-Builds](https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases) LGPL shared FFmpeg 8.1 SDK was used for the current package). The script defaults to `.deps/ffmpeg-windows` and uses its import libraries and runtime DLLs. It also requires `~/.realrtcw/main/zzzz_sofia_blood.pk3`, or a path supplied via `SOFIA_BLOOD_PK3`. `SOFIA_WINDOWS_BUILD_DIR`, `SOFIA_WINDOWS_OUTPUT_DIR`, and `SOFIA_WINDOWS_JOBS` are optional; the script refuses to overwrite an existing ZIP. Source, build, and FFmpeg SDK paths cannot contain spaces because of the Makefile.

Extract the ZIP into a **writable** RealRTCW installation with your own game data. Original game PK3s are not included. The Sofia blood PK3 is included in `main/`; portable builds write Sofia and game configs, saves, and downloaded PK3s into the game directory instead of Documents or AppData. Configs are generated when the game runs. Normal Windows and Linux builds keep their existing paths.

---

## ✨ Features

### Engine & Platform
- Full **iortcw feature set**, including proper widescreen support
- SDL3 backend
- **Steam integration** via *Steamshim* (by Ryan C. Gordon)
- Steam Achievements and Steam Stats support
- Steam Workshop Integration
- Steam Rich Presence support
- **FFmpeg** video playback support  
- Increased engine limits  
- Custom **BSPC** and **BSPCUI** tools
- Foliage rendering system
- Atmospheric environmental effects
- Extended scripting functionality
- Automatic AI attribute system (`.aidefaults`)   
- Expanded `.weap` file system    

### Gameplay & Content
- Expanded weapon arsenal  
- Survival game mode
- Restored console ports content and features
- Modular HUD system

### Usability & Quality of Life
- Subtitles support
- Weapon wheel
- Improved localization system  
- Enhanced controller/gamepad support
- Aim assist for gamepads
- `.pk3` gating via CVARs  
- Numerous bug fixes and general QoL improvements  

---

## 📄 Original README

The original id Software README that accompanied the RTCW source release is preserved as **`README.txt`** and can be found in the source tree for both the SP and MP codebases.

---

## 📦 Availability

- **ModDB**  
  https://www.moddb.com/mods/realrtcw-realism-mod

- **Steam**  
  https://store.steampowered.com/app/1379630/RealRTCW/

- **GOG**  
  https://www.gog.com/en/game/realrtcw

---

## `build.sh` Linux Build & Steam Pipeline

`build.sh` orchestrates a reproducible, self-contained Linux build inside a Fedora Distrobox container (`REALRTCW_DISTROBOX`, default `fedora`) and stages everything directly into `REALRTCW_INSTALL_DIR` (`/var/mnt/nvme-game-1/SteamLibrary/steamapps/common/RealRTCW` by default):

### Performance, Toolchain & Packaging Improvements
- **Compiler & Linker:** `gcc` with `-march=native -mtune=native` and `-flto=auto` (or `--clang` for Clang + ThinLTO `-flto=thin`, `--portable` for `-march=x86-64-v3`), linked with **`mold`** and cached via **`sccache`**.
- **Static Allocator & Compression:** Builds and caches static **`mimalloc` v3.7.2** (`libmimalloc.a`, linked via `--whole-archive` into `RealRTCW.x86_64`) and static **`zlib-ng`** (`libz.a`) in `.deps/`.
- **2-Pass PGO (default on):** Compiles an instrumented binary, runs an automated 60-second `escape1` training pass (`+set sofia_profiler 0`), and rebuilds with profile-guided optimizations (`--no-pgo` skips PGO for ~5s incremental builds).
- **Portable Steam Staging & Verification:** Builds the native `launcher` (`steamshim_parent_linux.c`), stages `RealRTCW.x86_64`, `renderer_sp_vulkan_x86_64.so`, `renderer_sp_opengl1_x86_64.so`, and game `.so` modules, bundles shared libraries into `lib/` (including `libopenal.so.1` and preserving `libsteam_api.so`), patches `DT_RPATH` (`$ORIGIN/lib`) across all binaries/libraries, and runs a host-side `ldd` portability check.

### CLI Options
| Flag | Description |
| :--- | :--- |
| `--no-pgo` | Disable 2-pass PGO for fast incremental builds |
| `--pgo` | Full 2-pass PGO build (default) |
| `--clang` | Compile with `clang`/`clang++` and ThinLTO (`-flto=thin`) |
| `--portable` | Build with `-march=x86-64-v3` instead of `-march=native` |
| `--clean` | Run `make clean` before compiling |
| `--no-stage` | Skip Steam staging, library bundling, and host `ldd` checks |
| `--test` | Compile and run standalone `tests/test_sofia_*.c` unit tests |
| `--sanitizers` | Run unit tests with ASan + UBSan (implies `--test`) |
| `--compile-db` | Generate `compile_commands.json` via `bear` |
| `--tidy` | Run `clang-tidy` static analysis on `code/sofia/*/*.c` |
| `--format-check` | Verify `code/sofia/` and `tests/` against `.clang-format` |
| `-v`, `--verbose` | Stream raw build output |

Key environment variables: `REALRTCW_INSTALL_DIR`, `REALRTCW_DISTROBOX`, `REALRTCW_PGO_MAP` (default `escape1`), `REALRTCW_PGO_DURATION` (default `60`).

```bash
# Fast native build without PGO training
./build.sh --no-pgo

# Full 2-pass PGO build
./build.sh

# Run standalone Sofia unit tests
./build.sh --no-pgo --test
```

**Steam Launch Options** (**Properties → General → Launch Options**):
```bash
./launcher # %command%
```
*(Optional with MangoHud to verify Vulkan HUD: `mangohud ./launcher # %command%`)*

### Documentation
- [docs/SOFIA_PORTING_GUIDE.md](docs/SOFIA_PORTING_GUIDE.md): Complete master porting guide (Engine, Input, Build, Vulkan, Audio, Gameplay) for id Tech 3 & OpenMoHAA.
- [docs/SOFIA_CVARS.md](docs/SOFIA_CVARS.md): Live Sofia CVar reference.
- [docs/AUDIO_BALLISTICS_AI_PORTING_GUIDE.md](docs/AUDIO_BALLISTICS_AI_PORTING_GUIDE.md): Porting guide for Audio, Ballistics, AI/Stealth, and Discord.
- [docs/AUDIO_ENHANCEMENTS_AB_TEST.md](docs/AUDIO_ENHANCEMENTS_AB_TEST.md): A/B testing guide for Cubic/BSinc24 resampling, loop phase-lock, and device hot-plug.
- [docs/SURVIVAL_SPAWN_DEADLOCK_FIX.md](docs/SURVIVAL_SPAWN_DEADLOCK_FIX.md): Survival last-enemy wave spawn deadlock fix notes.
- [docs/TODO.md](docs/TODO.md): Planned improvements and backlog.
