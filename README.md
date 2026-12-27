# RealRTCW

**RealRTCW** is a community-driven single-player overhaul for **Return to Castle Wolfenstein**, built on top of the original **iortcw** and **rtcw-sp** source code.

The project focuses on modernizing the engine, expanding gameplay systems, and improving overall stability and quality of life—while staying true to the original RTCW experience.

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

# Sofia Edition (`vulkan-restart`)

This branch is a clean rebuild from `upstream/main` with the **ET:Legacy Vulkan renderer (`code/renderer_vk/`)**, **decoupled `code/renderercommon/`**, and the core **Sofia Edition** systems:

## Sofia Edition Systems

- **OpenAL EFX Audio & Acoustics (`snd_sofia_*`):**
  - **5-ray EFX Occlusion:** Real-time BSP + dynamic `SOLID_BMODEL` door/elevator low-pass filtering (`s_sofiaOcclusion`).
  - **14-ray Geometry-Driven EFX EAXREVERB:** Continuous room-size, sky-ratio, and surface-absorption reverb (`s_sofiaReverb`).
  - **Acoustics & Limiter:** Distance-based HF air absorption (`s_sofiaAirAbsorption`), virtual doorway/corner diffraction (`s_sofiaDiffraction`), anti-repetition micro-variation (`s_sofiaMicroVar`), volumetric `AL_SOFT_source_radius` (`s_sofiaSourceRadius`), `ALC_OUTPUT_LIMITER_SOFT` (`s_sofiaLimiter`), blast ducking (`s_sofiaBlastDuck`), and an off-thread ray-trace worker (`snd_sofia_worker`, `CM_RayTraceReadOnly`, thread-safe `cm_patch.c`).
- **Small-Arms Ballistics (`g_sofia_ballistics`):**
  - Sub-stepped physical projectile simulation (`g_sofiaBallistics 1`, active when `g_realism 1`) with gravity drop, aerodynamic drag, surface-flag-aware material penetration, shallow-angle ricochet, and per-weapon falloff curves.
- **Tactical AI, Stealth & Survival (`g_sofia_ai`, `ai_sofia_*`, `g_sofia_stealth`):**
  - Utility-scored action selection, last-known-position (LKP) belief/memory, room-level portal/doorway squad planner, 1D AI Director pacing, squad morale (`STEADY` / `SHAKEN` / `BROKEN`), contextual squad callouts, and hardcore difficulty presets (`g_sofiaAiHardcore` `0`–`4`).
  - Gradual stealth suspicion, light/crouch visibility scaling, BSP acoustic path hearing (`g_sofia_acoustic_path_math.h`), and Survival wave-spawning/squad-cohesion fixes (`ai_cast_survival.c`).
- **World-Space Overlay (`g_sofia_overlay`, `cg_sofia_overlay`):**
  - Secret, treasure (`GOLD`), navigation (`ENTRY`/`EXIT`), and objective waypoints (`cg_sofiaSecretOverlay`, `cg_sofiaTreasureOverlay`, `cg_sofiaNavOverlay`, `cg_sofiaObjectiveOverlay`) with distance, focus-only, offscreen dots, and optional LOS filtering.
- **Off-Thread Discord Rich Presence (`cl_sofia_discord`):**
  - Zero-stall background IPC (`cl_sofiaDiscordRPC 1`) reporting map name, Survival wave, HP%, active weapon, secrets, and gold.
- **Native Linux Steamshim Launcher (`code/steamshim/launcher/steamshim_parent_linux.c`):**
  - Native Linux Steam Achievements, Stats, Workshop, and Steam Rich Presence via `./launcher # %command%`.
- **Engine, Modpack QoL & Profiler (`files.c`, `cvar.c`, `common.c`, `com_sofia_profiler`):**
  - FNV-1a-verified `pk3cache.dat` (`fs_pk3Cache 1`) and raised file, hash, and CVar table limits for large Workshop/modpack loads (15,000+ files).
  - Async disk I/O worker (`sys_sofia_asyncio`).
  - Auto-sized `com_hunkMegs` (`Com_AutoHunkMegs`, `0` = auto-size up to 2048 MB from system RAM) using `size_t` `s_hunkTotal`.
  - Auto-generated `sofia_cvars.cfg` (`Cvar_WriteSofiaVariables` / `Cvar_RegisterSofiaDefaults`) with inline descriptions for every live Sofia CVar (zero dead CVars).
  - Default-on `com_sofia_profiler` (`sofia_perf.log`, `sofia_prof`, `sofia_stalls`, `scr_update`/`render_endframe` zones in `cl_scrn.c`, Perfetto trace export via `sofia_prof_dump`).
- **Renderer & Vulkan Backend (`code/renderer_vk/`, `code/sdl/sdl_vkimp.c`):**
  - **Vulkan Default (`cl_renderer "vulkan"`):** Dynamically loaded via SDL3 (`SDL_Vulkan_LoadLibrary`, `SDL_WINDOW_VULKAN`, Wayland HiDPI `SDL_GetWindowSizeInPixels`, zero `-lvulkan` hard link), with 32 GLSL shaders compiled to SPIR-V via `glslc` and embedded at build time.
  - **GPU-Driven Pipeline:** Compute-shader world culling (`world_cull.comp`) with indirect draws, bindless 2D/3D texture batching, GPU-side MD3/MDC vertex interpolation and MDS skeletal skinning (`tr3d_skin.vert`), instanced foliage, disk pipeline caching (`vkpipelines.bin`), MSAA (`r_ext_multisample`, controlled by the Graphics menu), soft particles (`r_softParticles 1`), render scaling (`r_scale`), Contrast Adaptive Sharpening (`r_vkSharpen 0.25`), and Vulkan GPU timestamp queries for `sofia_profiler`.
  - **OpenGL1 Fallback (`cl_renderer "opengl1"`):** Upstream `renderer_sp_opengl1_x86_64.so` coexists cleanly and is used automatically if Vulkan fails to load.

---

## `build.sh` Linux Build & Steam Pipeline

`build.sh` orchestrates a reproducible, self-contained Linux build inside a Fedora Distrobox container and stages everything directly into `/var/mnt/nvme-game-1/SteamLibrary/steamapps/common/RealRTCW`:

- **Toolchain:** `gcc` + `-march=native -mtune=native` + `-flto=auto` + `mold` linker + static `mimalloc` allocator + `sccache` compiler caching.
- **2-Pass PGO (default):** Builds an instrumented binary, runs a 60-second `escape1` training pass (`+set sofia_profiler 0`), then rebuilds with profile-guided optimizations.
- **Portable Staging:** Builds the native `launcher` (`steamshim_parent_linux.c`), bundles shared libraries into `lib/` (with `libopenal.so.1` and `libsteam_api.so`), patches `DT_RPATH` across all binaries/libraries, and runs a host-side `ldd` verification check.

```bash
# Fast native build without PGO training
./build.sh --no-pgo

# Full 2-pass PGO build
./build.sh

# Run standalone Sofia unit tests (tests/test_sofia_*.c)
./build.sh --test
```

**Steam Launch Options** (**Properties → General → Launch Options**):
```bash
./launcher # %command%
```

### Documentation
- [docs/SOFIA_CVARS.md](docs/SOFIA_CVARS.md) — Live Sofia CVar reference.
- [docs/AUDIO_BALLISTICS_AI_PORTING_GUIDE.md](docs/AUDIO_BALLISTICS_AI_PORTING_GUIDE.md) — In-depth porting guide for Audio, Ballistics, AI/Stealth, and Discord.
