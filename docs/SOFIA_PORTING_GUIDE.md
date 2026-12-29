# Sofia Edition — Master Engine-Agnostic Porting Guide

This document is the authoritative, implementation-ready engineering reference for porting the **Sofia Edition** architecture from **RealRTCW** (`[idTech3]`) to **OpenMoHAA** (`[OpenMoHAA]`, CMake 3.25+, C/C++17, `TIKI`/`Skeletor`, `fgame`/`cgame`) and similar id Tech 3-derived engines.

---

## 0. Global Conventions, Isolation & Architecture

### 0.1 Adapter Tag Legend
Every symbol, file path, and hook in this guide is tagged with its portability boundary:
- **`[idTech3]`**: RealRTCW / ioq3 / iortcw-specific implementation, struct, or file path.
- **`[OpenMoHAA]`**: Open Medal of Honor (`openmohaaSofia_Vulkan`, C++17 `fgame`/`cgame`/`snd_openal_new.cpp`, `TIKI`/`SKB`/`SKD` skeletal models, `Actor`/`Sentient`) verified source path or adaptation.
- **`[Adapter]`**: Engine-agnostic interface boundary you must implement or bind when porting to a new engine.

### 0.2 Compile-Time Isolation (`sofia_config.h`, C/C++17 Linkage & `*_math.h`)
All Sofia subsystems are isolated behind compile-time toggles in [code/sofia/sofia_config.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/sofia_config.h):
- `USE_SOFIA_AUDIO`
- `USE_SOFIA_AI`
- `USE_SOFIA_BALLISTICS`
- `USE_SOFIA_STEALTH`
- `USE_SOFIA_OVERLAY`
- `USE_SOFIA_DISCORD`
- `USE_SOFIA_PROFILER`

Pure mathematical logic (occlusion, reverb, acoustics, ballistics, utility AI, stealth, acoustic pathing, profiler stats, PK3 FNV-1a, Discord JSON formatting) is separated into standalone `*_math.h` headers with **zero engine headers** (with cross-layer acoustic math shared via [sofia_acoustic_shared_math.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/common/sofia_acoustic_shared_math.h)). Each subsystem's public header includes `sofia_config.h` and provides `static inline` no-op stubs when its `USE_SOFIA_*` toggle is `0`. This enables host-side unit testing (`gcc -Icode -lm tests/test_sofia_<name>.c`) without compiling or linking the full engine.

**C vs. C++17 Linkage Rule (`[OpenMoHAA]`):**
OpenMoHAA compiles `code/client/*.cpp` (`cl_main.cpp`, `snd_openal_new.cpp`), `code/qcommon/files.cpp`, `code/qcommon/msg.cpp`, `code/renderergl1/*.cpp` (`tr_model.cpp`, `tr_staticmodels.cpp`), `code/cgame/*.cpp`, and all of `code/fgame/*.cpp` as **C++17**, while `code/qcommon/common.c`, `code/qcommon/cm_*.c`, and `code/sdl/*.c` remain **C17**.
- Every `code/sofia/**/*.h` public header MUST wrap function declarations in `#ifdef __cplusplus extern "C" { #endif ... #ifdef __cplusplus } #endif`.
- All `*_math.h` headers MUST remain valid in both C17 and C++17 (no implicit `void *` conversions, no C++ reserved keywords such as `new`, `class`, `template`, `operator`, or `this` as identifiers).

### 0.3 High-Level System Architecture

```mermaid
flowchart LR
    subgraph Engine["Engine / Core (qcommon / sys)"]
        COM["Com_Frame + MicroPacing"]
        FS["FS + pk3cache.dat"]
        CVAR["CVar Manifest + Shared Configs"]
        PROF["sofia_profiler"]
        ASYNC["sys_sofia_asyncio (Worker Thread)"]
    end

    subgraph Renderer["Renderer (renderer_vk / opengl1)"]
        VK["Vulkan Backend (SDL3 Dynamic Load)"]
        CULL["world_cull.comp + Indirect Draws"]
        CACHE["vkpipelines.bin + vkpipelinekeys.bin"]
        GL1["OpenGL1 Fallback"]
    end

    subgraph Client["Client (cl / snd)"]
        IN["SDL3 Raw Mouse (Sub-pixel + Coalesce)"]
        SND["OpenAL Soft + EFX"]
        SWK["snd_sofia_worker (Ray Thread)"]
        RPC["cl_sofia_discord (IPC Thread)"]
    end

    subgraph Game["Game / CGame"]
        BALL["g_sofia_ballistics"]
        AI["g_sofia_ai + Stealth + Survival"]
        OVL["g_sofia_overlay -> cg_sofia_overlay"]
    end

    FS --> ASYNC
    COM --> PROF
    VK --> PROF
    SND --> SWK
    SWK -- "CM_RayTraceReadOnly" --> Engine
    OVL -- "sofia_markers + cl_sofiaRpcState" --> RPC
```

#### Master `RealRTCW` ↔ `OpenMoHAA` Module Translation Matrix
| Subsystem | RealRTCW (`[idTech3]`) | OpenMoHAA (`[OpenMoHAA]`) |
| :--- | :--- | :--- |
| **Build System** | `Makefile` + `build.sh` | `CMakeLists.txt` + `cmake/*.cmake` (Ninja / `build.sh` wrapper) |
| **Game Modules** | `main` (`cgame.sp`, `qagame.sp`, `ui.sp`) | `main` (`cmake/basegame.cmake`) + `mainta`/`maintt` (`cmake/missionpack.cmake`) |
| **Server Game** | `code/game/*.c` (C) | `code/fgame/*.cpp` (C++17, `Actor`, `Sentient`, `Weapon`, `Archiver`) |
| **Client Game** | `code/cgame/*.c` | `code/cgame/*.c` + `*.cpp` (`cg_drawtools.cpp`, `cg_servercmds.c`) |
| **OpenAL Backend** | `code/client/snd_openal.c` | `code/client/snd_openal_new.cpp` & `snd_openal_new.h` (`snd_openal.c` is dead legacy) |
| **Collision / Trace** | `code/qcommon/cm_trace.c` (`cbrush_t`, `cPatch_t`) | `code/qcommon/cm_trace.c` (`cbrush_t`, `cPatch_t`, `cTerrain_t`, `cterPatch_t`, `cm_fencemask.c`) |
| **Hunk / Memory** | `code/qcommon/common.c` (`Com_AutoHunkMegs`) | `code/qcommon/memory.c` (`Com_InitHunkMemory`) |
| **Filesystem** | `code/qcommon/files.c` | `code/qcommon/files.cpp` |
| **Models & Anim** | `MD3` / `MDC` / `MDS` | `TIKI` / `Skeletor` (`code/tiki/`, `code/skeletor/`, `SF_TIKI_SKEL`, `SF_TIKI_STATIC`) |
| **UI Library** | `code/ui/` | `code/uilib/` (Ubertools UI) |
| **SDL Backend** | `code/sdl/` (SDL3) | `code/sdl/` (currently `code/thirdparty/SDL2-2.32.8`; upgrade to SDL3) |

### 0.4 Minimum Viable Port (MVP) vs. Full Sofia Port Matrix

| Subsystem | Minimum Viable Port (MVP) | Full Sofia Port | Kill-Switch CVar(s) |
| :--- | :--- | :--- | :--- |
| **Core Engine & QoL** | `com_microFramePacing`, SDL3 raw mouse coalescing, `Com_AutoHunkMegs` (`size_t`), raised limits | + `fs_pk3Cache` (`pk3cache.dat`), `sys_sofia_asyncio`, shared `BASEGAME` configs, `SV_LoadGame_f` fix, `sofia_profiler` + Perfetto export | `com_microFramePacing 0`, `fs_pk3Cache 0`, `sofia_profiler 0` |
| **Renderer & Graphics** | Dynamic SDL3 Vulkan (`cl_renderer "vulkan"`), `vkpipelines.bin`, `r_hdr 1`, `r_mipLodBias`, `opengl1` fallback | + `world_cull.comp` indirect draws, `r_vkBindless`, GPU `SF_TIKI_SKEL` skinning, instanced foliage, `r_dlightMode 2`, `r_softParticles 1`, `.shadow` synthesis | `cl_renderer "opengl1"`, `r_vkGpuCull 0`, `r_vkBindless 0`, `r_dlightMode 0` |
| **Audio & Acoustics** | `s_sofiaResampler 2`, `s_sofiaLoopPhaseLock 1`, `s_sofiaHotplug 1`, `ALC_OUTPUT_LIMITER_SOFT` | + 5-ray EFX occlusion (`SOLID_BMODEL` + terrain), 14-ray EAXREVERB, HRTF, air absorption, diffraction, micro-var, blast ducking, `snd_sofia_worker` | `s_sofiaOcclusion 0`, `s_sofiaReverb 0`, `s_sofiaHRTF 0` |
| **Ballistics** | Sub-stepped projectile sim (`g_sofiaBallistics 1`) with gravity & drag | + Surface-flag penetration, shallow-angle ricochet, per-weapon falloff (`BulletAttack`) | `g_sofiaBallistics 0` |
| **AI, Stealth & Survival** | `g_sofiaStealth 1` (lightgrid/crouch/prone) + `Actor::CanSee` | + Utility scorer, LKP belief, portal/Detour room planner, 1D Director, OCC morale, callouts, dynamic scripting, hardcore tiers | `g_sofiaAI 0`, `g_sofiaStealth 0`, `g_sofiaDirector 0` |
| **Overlays & Discord** | `cl_sofia_discord` off-thread IPC | + `g_sofia_overlay` / `cg_sofia_overlay` (secrets, nav, objectives, focus/offscreen/LOS) | `cl_sofiaDiscordRPC 0`, `cg_sofia*Overlay 0` |
| **Build & Packaging** | `mold` + `sccache` + `--no-pgo` | + Distrobox, static `mimalloc`/`zlib-ng`, 2-pass PGO, Steamshim `launcher`, `lib/` + `$ORIGIN/lib` `DT_RPATH`, `ldd` + ASan/UBSan + `clang-tidy` | `--no-pgo`, `--no-stage` |

### 0.5 Five Critical Cross-Engine Traps (Verified in Source)

1. **`SURF_*` Bitmask Collision (`code/qcommon/surfaceflags.h`):**
   `sofia_acoustic_shared_math.h` and `snd_sofia_reverb_math.h` define fallback `#ifndef SURF_*` constants matching RTCW, and `g_sofia_acoustic_path_math.h` uses hardcoded `0x1000` / `0x2000`. **In OpenMoHAA, these bitmasks collide:**

   | Surface Flag | RealRTCW (`[idTech3]`) | OpenMoHAA (`[OpenMoHAA]`) | Collision Impact if Unfixed |
   | :--- | :--- | :--- | :--- |
   | `SURF_METAL` | `0x1000` | `0x8000` | `0x1000` in MoHAA is `SURF_OVERBRIGHT` |
   | `SURF_WOOD` | `0x40000` | `0x4000` | `0x40000` in MoHAA is `SURF_GRILL` |
   | `SURF_GLASS` | `0x200000` | `0x400000` | `0x200000` in MoHAA is `SURF_PUDDLE` |
   | `SURF_GRAVEL` | `0x100000` | `0x800000` | `0x100000` in MoHAA is `SURF_MUD` |
   | `SURF_SNOW` | `0x400000` | `0x4000000` | `0x400000` in MoHAA is `SURF_GLASS` |
   | `SURF_CARPET` | `0x2000000` | `0x8000000` | `0x2000000` in MoHAA is `SURF_FOLIAGE` |

   - **Mandatory Fix:** Always `#include "../../qcommon/surfaceflags.h"` *before* any `*_math.h` include, replace magic `0x1000` / `0x2000` literals in `g_sofia_acoustic_path_math.h` with `SURF_METAL` / `SURF_PAPER`, and extend acoustic absorption/ballistics for MoHAA-native flags (`SURF_PAPER 0x2000`, `SURF_ROCK 0x10000`, `SURF_DIRT 0x20000`, `SURF_GRILL 0x40000`, `SURF_MUD 0x100000`, `SURF_PUDDLE 0x200000`, `SURF_SAND 0x1000000`, `SURF_FOLIAGE 0x2000000`).

2. **Dead `snd_openal.c` vs. Active `snd_openal_new.cpp` (`[OpenMoHAA]`):**
   `code/client/snd_openal.c` exists in the OpenMoHAA tree as uncompiled legacy ioq3 code. `cmake/client.cmake` compiles `code/client/snd_openal_new.cpp`. All Sofia audio hooks MUST target `snd_openal_new.cpp` and `snd_openal_new.h`.

3. **Terrain & Fence Masks in `CM_RayTraceReadOnly` (`[OpenMoHAA]`):**
   OpenMoHAA's `cm_local.h` / `cm_trace.c` tracks `checkcount` across **four** primitives (`cbrush_t`, `cPatch_t`, `cTerrain_t`, `cterPatch_t`) plus `cm_fencemask.c`. Outdoor MoHAA maps rely heavily on heightmap terrain (`cm_terrain.c`). `CM_RayTraceReadOnly` MUST trace `cTerrain_t` / `cterPatch_t` using caller-owned check bitsets, and skip `cfencemask_t` alpha-fence checks for acoustic rays (chain-link fences and foliage do not block sound).

4. **Closed-Area-Portal Snapshot Event Drop (`code/server/sv_snapshot.c`):**
   If `SV_AddEntitiesVisibleFromPoint()` gates the entire `notVisible:` `if (localClient)` block behind `!doorBlocked`, off-map radio/scripted dialog actors in disconnected BSP areas (`CM_AreasConnected == qfalse`) will have their `EV_GENERAL_SOUND` events dropped while `cpst` subtitles still print. **Always** allow one-shot `ent->r.eventTime == svs.time` events through with `EF_NODRAW`, and only gate continuous keep-alive entities (`ET_PLAYER`) behind `!doorBlocked`.

5. **C++ `Archiver` SP Savegames (`[OpenMoHAA]`, `code/fgame/archive.h`):**
   OpenMoHAA serializes `Level`, `Actor`, `Sentient`, and `Player` via `virtual void Archive(Archiver &arc)` (`ARCHIVE_SUPPORTED`). Sofia `fgame` state (`g_sofia_ai`, `g_sofia_stealth`, `g_sofia_ballistics`) must either reset cleanly on `G_InitGame` / `Level::CleanUp` and rehydrate lazily from live `Actor` state, or serialize a versioned Sofia block at the tail of `Level::Archive(Archiver &arc)` guarded by a magic header for savegame compatibility.

---

## 1. Core Engine & Modpack QoL

### 1.1 Contract & Boundaries
- **Engine/Core (`qcommon/`, `sys/`, `sdl/`):** Owns `Com_Frame` pacing, `Hunk_*` memory, `FS_*` PK3/file table, `Cvar_*` manifest/persistence, `Sys_SofiaAsyncIO_*` worker thread, and `Com_SofiaProfiler_*`.
- **Thread-Safety & Ownership:**
  - `sys_sofia_asyncio` ([sys_sofia_asyncio.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/qcommon/sys_sofia_asyncio.h), [sys_sofia_asyncio.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/qcommon/sys_sofia_asyncio.c)): Single background `pthread` with a fixed 32-slot ring (`SOFIA_ASYNCIO_QUEUE_CAP 32`), max 2 concurrent screenshots (`SOFIA_ASYNCIO_MAX_SCREENSHOTS 2`). **Ownership transfer:** `ownedBuf` / `ownedPixels` must be heap-allocated by the caller and are `free()`d by the worker after I/O completes.
  - `Com_AutoHunkMegs()` uses `static size_t s_hunkTotal` to prevent 32-bit integer overflow when auto-sizing up to `2048` MB.

### 1.2 Required Engine Hooks
- **Frame Pacing (`com_microFramePacing 1`):**
  - `[Adapter]` Implement `int64_t Sys_Microseconds(void)` (`clock_gettime(CLOCK_MONOTONIC, ...)` on Unix in `code/sys/sys_unix.c`; `QueryPerformanceCounter` on Win32 in `code/sys/sys_win32.c`).
  - `[idTech3]` / `[OpenMoHAA]` Replace `minMsec = 1000 / com_maxfps->integer` in `Com_Frame()` (`code/qcommon/common.c`) with microsecond hybrid wait (`NET_Sleep((remainUsec - 1500) / 1000)` when `remainUsec > 2000 && !com_busyWait->integer`, else `NET_Sleep(0)`), clamping `lastFrameUsec` when `now - lastFrameUsec > targetUsec * 2` to prevent burst catch-up after map loads.
- **SDL2 → SDL3 Migration & Raw Mouse Input (`[OpenMoHAA]` `code/sdl/`, `cmake/libraries/sdl.cmake`):**
  - OpenMoHAA currently bundles `code/thirdparty/SDL2-2.32.8`. Upgrade `cmake/libraries/sdl.cmake` to SDL3 (or system `SDL3`) and update:
    - `SDL_Init()` boolean return convention.
    - `IN_Init()`: `SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "0");`.
    - `IN_ProcessEvents()` (`code/sdl/sdl_input.c` / `sdl_mouse.c`): accumulate `float` `e.motion.xrel` / `e.motion.yrel` across all `SDL_EVENT_MOUSE_MOTION` events, carry fractional remainders in `mouseFracX` / `mouseFracY`, and emit **one** coalesced `SE_MOUSE` event per frame. Reset `mouseFracX = mouseFracY = 0.0f` in `IN_ActivateMouse()` and `IN_DeactivateMouse()`.
    - Window/Vulkan surface: `SDL_GetWindowSizeInPixels()` for Wayland HiDPI, `SDL_Vulkan_LoadLibrary()`, and `SDL_Vulkan_CreateSurface()`.
- **Hunk Memory & Raised Engine Limits:**
  - `[idTech3]` `code/qcommon/files.c`: `MAX_FOUND_FILES 0x4000`, `MAX_PAKFILES 1024`, `MAX_ZPATH 256`; `code/qcommon/qcommon.h`: `MAX_FILE_HANDLES 64`; `code/qcommon/cvar.c`: `MAX_CVARS 2048`, `FILE_HASH_SIZE 256`.
  - `[OpenMoHAA]` Hunk allocation lives in `code/qcommon/memory.c` (`Com_InitHunkMemory()`, line ~492) — apply `size_t` `Com_AutoHunkMegs()` there. In `code/qcommon/files.cpp` (line ~2301), raise `MAX_FOUND_FILES` from `0x1000` to `0x4000` (`MAX_FILE_HANDLES 64` is already set in `code/qcommon/qcommon.h:736`).
- **Shared Cross-Mod / Cross-Expansion Configs & Manifest:**
  - `[idTech3]` `code/sofia/qcommon/cvar_sofia_manifest.h`: `Cvar_RegisterSofiaDefaults()` at startup; `Cvar_WriteSofiaVariables()` inside `Com_WriteVariablesToFile()` (`code/qcommon/common.c`) writes `BASEGAME/sofia_cvars.cfg`.
  - `[OpenMoHAA]` Route `sofia_cvars.cfg` (and shared video/input bindings) to `BASEGAME` (`main/`) so switching between Allied Assault (`main`), Spearhead (`mainta`), and Breakthrough (`maintt`) preserves Vulkan, audio, sensitivity, and Sofia CVars.
- **Savegame & Checkpoint Fix (`code/server/sv_ccmds.c`):**
  - `[idTech3]` In `SV_LoadGame_f()`: fall back to `spmap`/`spdevmap` when `g_gametype` is `0` (`GT_NONE` on startup/mod switch), and allow `lastcheckpoint` when `!com_sv_running->integer`.
- **Profiler (`code/sofia/qcommon/com_sofia_profiler.*`):**
  - `Com_SofiaProfiler_Init()` / `Shutdown()`, `Com_SofiaProfiler_BeginFrame()` / `EndFrame(frameNumber)`, `SOFIA_PROF_BEGIN(zone)` / `SOFIA_PROF_END(zone)` around 12 zones (`SOFIA_PROF_FRAME`, `EVENTS`, `SV_FRAME`, `SV_GAME`, `SV_NET`, `CL_FRAME`, `CL_SENDCMD`, `SCR_UPDATE`, `RENDER_ENDFRAME`, `AUDIO`, `NET_FLUSH`, `STORAGE_IO`), `Com_SofiaProfiler_RecordGpuNs(gpuNs)`, `Com_SofiaProfiler_RecordStorageRead(...)`.

### 1.3 Data & Wire Formats
- **`pk3cache.dat` (`fs_pk3Cache 1`, [fs_sofia_pk3cache_math.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/qcommon/fs_sofia_pk3cache_math.h)):**
  - Header: `magic = 0x5346504B` (`'SFPK'`), `ver = 2u`, `count`.
  - Per-PK3 record: `path[MAX_OSPATH]`, `size`, `mtime`, `numfiles`, `checksum`, `pure_checksum`, `nameBufLen`, `crc` (FNV-1a over `pos`, `flen`, `names`), followed by `pos[numfiles]` (`uint64_t`), `flen[numfiles]` (`uint32_t`), `names[nameBufLen]`.
  - Written atomically to `pk3cache.dat.tmp` after `Sys_SofiaAsyncIO_Flush()`, then `rename()`d.
  - `[OpenMoHAA]` Ensure `FS_PK3Cache_Save()`/`Load()` keys by full OS path so `main/`, `mainta/`, and `maintt/` PK3s are all cached cleanly without collision.
- **Profiler Rings (`com_sofia_profiler_math.h`):**
  - `SOFIA_PROF_HISTORY_FRAMES 256`, `SOFIA_PROF_MAX_STALLS 16`, `SOFIA_PROF_MAX_FILE_EVENTS 32`.
  - Logs `SESSION`, `STALL`, and 10s `SUMMARY` lines to `sofia_perf.log` (`sofia_profiler_log 1`). Console commands: `sofia_prof`, `sofia_stalls`, `sofia_prof_files`, `sofia_prof_dump` (Perfetto JSON trace export), `sofia_prof_reset`.

### 1.4 Porting Order & Failure Modes
1. Port `Sys_Microseconds()` + `com_microFramePacing` first (immediate 144/240 Hz feel win).
2. Port SDL3 raw mouse coalescing + `mouseFracX/Y` (prevents 8000 Hz event-queue overflow and Wayland micro-aim truncation).
3. Port `Com_AutoHunkMegs` (`size_t`) + raised limits + `fs_pk3Cache` + `sys_sofia_asyncio`.
4. Port `cvar_sofia_manifest.h` + `BASEGAME` shared configs + `sofia_profiler`.
- **Failure Modes:**
  - *32-bit hunk overflow:* Using `int` instead of `size_t` for `s_hunkTotal` overflows at `>= 2048` MB.
  - *Async I/O race on shutdown/cache save:* Always call `Sys_SofiaAsyncIO_Flush()` before `FS_PK3Cache_Save()` and `Sys_SofiaAsyncIO_FlushAndShutdown()` on engine exit.

### 1.5 Verification & Rollback
- **Unit Tests:** `tests/test_sofia_engine_qol.c`, `tests/test_sofia_pk3cache.c`, `tests/test_sofia_profiler.c`, `tests/test_sofia_cvar_manifest.c`, `tests/test_sofia_zlibng.c`.
- **Rollback:** `com_microFramePacing 0`, `fs_pk3Cache 0`, `sofia_profiler 0`, `com_hunkMegs <fixed_mb>`.

---

## 2. Renderer & Graphics (`renderer_vk` & `opengl1`)

### 2.1 Contract & Boundaries
- **Renderer (`code/renderer_vk/`, `code/sdl/sdl_vkimp.c`, `code/renderercommon/`):** Loaded as a separate shared library (`renderer_sp_vulkan_x86_64.so` `[idTech3]`, `renderer_vulkan.so` `[OpenMoHAA]` via `cmake/renderer_vulkan.cmake`), coexisting with `renderer_opengl1`.
- **Zero `-lvulkan` hard link:** Vulkan is loaded dynamically at runtime via `SDL_Vulkan_LoadLibrary()` + `SDL_WINDOW_VULKAN` + Wayland HiDPI `SDL_GetWindowSizeInPixels()`. If Vulkan fails to initialize, the engine automatically falls back to `cl_renderer "opengl1"`.

### 2.2 Required Engine Hooks & `REF_API_VERSION 14` (`[OpenMoHAA]`)
- `[Adapter]` Window/surface creation (`VKimp_Init`, `VKimp_EndFrame`), `vid_restart` lifecycle, `R_LightForPoint` (shared with stealth), `Com_SofiaProfiler_RecordGpuNs()` (Vulkan timestamp queries).
- `[idTech3]` `R_LoadModelShadow()` in `code/renderer_vk/tr_model.c` for `.shadow` decal synthesis; `VK_CreateMipSampler()` in `code/renderer_vk/vulkan/vk.c` + live reload in `code/renderer_vk/tr_cmds.c`.
- **`[OpenMoHAA]` `REF_API_VERSION 14` Parity (`code/renderercommon/tr_public.h`):**
  - *TIKI & Skeletal:* `R_Model_GetHandle`, `ForceUpdatePose`, `TIKI_Orientation`, `TIKI_IsOnGround`, `SpawnEffectModel`, `RegisterServerModel`, `UnregisterServerModel`, `FreeModels`, `ModelRadius`, `GetRenderEntity`, plus `ri.TIKI_*` and `ri.SKEL_*` imports (`TIKI_GetSkelAnimFrame`, `SKEL_GetMorphWeightFrame`, `SKEL_GetBoneParent`).
  - *Terrain & Decals:* `AddTerrainMarkToScene`, `MarkFragmentsForInlineModel`, `GetInlineModelBounds`, `GetLightingForDecal`, `GetLightingForSmoke`, plus `ri.CG_PermanentMark`, `ri.CG_PermanentTreadMarkDecal`, `ri.CM_TerrainSquareType`.
  - *Sprites, Swipes & Lighting:* `AddRefSpriteToScene`, `SwipeBegin`/`SwipePoint`/`SwipeEnd`, `R_GatherLightSources` (`tr_sphere_shade.cpp`), `LightForPoint`.
  - *2D / UI / Fonts (4K Scaling):* `Set2DWindow`, `Set2DInitialShaderTime`, `DrawStretchPic2`, `DrawTilePic`, `DrawTilePicOffset`, `DrawTrianglePic`, `DrawBackground`, `DrawBox`, `AddBox`, `Scissor`, `DrawLineLoop`, `LoadFont`, `DrawString` (with `pvVirtualScreen`), `GetFontHeight`, `GetFontStringWidth`, `RefreshShaderNoMip`, `ImageExists`, `LoadRawImage`/`FreeRawImage`.

### 2.3 OpenMoHAA `surfaceType_t` → Vulkan Pipeline Mapping (`[OpenMoHAA]`)
| `surfaceType_t` | OpenMoHAA Source | Vulkan Pipeline Strategy |
| :--- | :--- | :--- |
| `SF_TIKI_SKEL` | `code/tiki/tiki_shared.h`, `tr_model.cpp` | GPU skinning via `tr3d_tiki_skel.vert.glsl` + SSBO bone palette (`skelBoneCache_t` 3×4 matrices from `ri.TIKI_GetSkelAnimFrame`). Each `skeletorVertex_t` stores `numWeights` `skelWeight_t { int boneIndex; float boneWeight; vec3_t offset; }` + `numMorphs` deltas (`ri.SKEL_GetMorphWeightFrame`): `pos += w.boneWeight * (BoneMat[w.boneIndex] * vec4(w.offset + morphDelta, 1.0))`. |
| `SF_TIKI_STATIC` | `tr_staticmodels.cpp` | BSP-baked static TIKI props with spherical lighting -> upload to device-local static VRAM (`r_vkStaticWorld`) and batch foliage via `r_vkFoliageInstance` with alpha-to-coverage. |
| `SF_TERRAIN_PATCH` | `tr_terrain.c` | Dynamic LOD heightmap patches + lightmap + `AddTerrainMarkToScene` decals (`polygonOffset` + soft-particle decal exclusion). |
| `SF_SPRITE` / `SF_SWIPE` | `tr_sprite.c`, `tr_swipe.cpp` | Route `SF_SPRITE` (e.g. `cg_volumetricsmoke.cpp`) through `r_softParticles 1` depth-faded pipelines; stream `SF_SWIPE` into dynamic ring-buffered strips. |
| `portalsky_t` | `tr_sky_portal.cpp` | Render portal skybox pass before main world pass using `portalsky_t` camera offset. |

### 2.4 Data & Wire Formats
- **SPIR-V Shaders:** 44+ GLSL shaders in `code/renderer_vk/glsl/` compiled via `glslc` and embedded at build time by [embed_shaders.py](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/renderer_vk/glsl/embed_shaders.py).
- **Disk Pipeline Cache (`vkpipelines.bin` + `vkpipelinekeys.bin`):**
  - Header (`vkPipelineCacheFile_t` in `code/renderer_vk/vulkan/vk.c`): `magic = 0x50434b56` (`"VKCP"`), `version = 1`, `dataSize`, `checksum` (FNV-1a), `vendorID`, `deviceID`, `driverVersion`, `pipelineCacheUUID[VK_UUID_SIZE]`, max size `128 MB`.
  - **Security Invariant:** Loaded **only** from `fs_homepath` (`FS_FileExists()`), never from `.pk3` files.

### 2.5 Porting Order & Failure Modes (and Solved Pitfalls)
1. Dynamic SDL3 Vulkan loader + swapchain + `opengl1` fallback + `REF_API_VERSION 14` 2D/font/UI stubs.
2. `vkpipelines.bin` + embedded SPIR-V shaders + BSP world + `SF_TERRAIN_PATCH`.
3. `SF_TIKI_SKEL` GPU skinning + `SF_TIKI_STATIC` + instanced foliage + `SF_SPRITE`/`SF_SWIPE`.
4. HDR (`R16G16B16A16_SFLOAT`, `r_hdr 1`) + 8-bit dithering (`gamma.frag.glsl`), `r_dlightMode 2` (fed by `R_GatherLightSources`), `r_softParticles 1`, `r_mipLodBias -0.35`.
- **Critical Solved Pitfalls:**
  1. **`r_scale` quarter-screen bug:** `VKimp_EndFrame()` must track window dimensions separately from `glConfig.vidWidth` / `glConfig.vidHeight` so it does not overwrite `r_scale`-scaled render resolution every frame.
  2. **Soft particles erasing decals:** `VK_SoftParticleMode()` must exclude `polygonOffset` and `SS_DECAL` surfaces so bullet holes/blood splats do not fade to 0% alpha.
  3. **`VK_VERTS_MD3_DLIGHT` binding:** Any new `vertexSource` enum in `VK_CreateScenePipelineVariant()` must be wired in **both** shader-stage selection and the vertex-attribute binding `if/else` chain.
  4. **Scriptless `.shadow` decals:** In `R_LoadModelShadow()`, synthesize `polygonOffset` + `SS_DECAL` + `GLS_SRCBLEND_ZERO | GLS_DSTBLEND_ONE_MINUS_SRC_COLOR` when a `.shadow` references a raw image without a `.shader` script.
  5. **Pipeline cache & `VK_VERTS_MAX` bounds:** Keep `VK_MAX_SCENE_PIPELINES` (`1024`) and `VK_PIPELINE_KEYS_MAX` (`2048`) large enough for all `VK_VERTS_*` × `stateBits` × `cullType` × `polygonOffset` combinations, and validate `key->vertexSource <= VK_VERTS_MAX` (not an older enum like `VK_VERTS_SOFT`) in `VK_CreateKeyedPipelines()`.
  6. **Per-frame scene arena & static GPU model buffer exhaustion ("floating guns / invisible soldiers"):** On heavy HD mods (e.g., ET SP `fueldump` + HD weapon/character packs + `r_subdivisions 1`), undersized static GPU buffers (`VK_MESH_BUFFER_SIZE`, `VK_SKIN_BUFFER_SIZE`) silently kick models onto the CPU per-frame path, exhausting `VK_SCENE_VERTEX_ARENA_SIZE` / `VK_SCENE_INDEX_ARENA_SIZE` mid-frame. Because `RB_SurfaceAnimGPU` allocates LOD-collapsed indexes from `sceneIndexArena` while `VK_Draw3DMesh` binds `vk.meshBuffer` directly, arena exhaustion drops all MDS/MDM character bodies, decals, and multi-stage surfaces while leaving held MD3/MDC weapons floating in mid-air. Size `VK_SCENE_VERTEX_ARENA_SIZE` (`128 MB`), `VK_SCENE_INDEX_ARENA_SIZE` (`32 MB`), `VK_MESH_BUFFER_SIZE` (`256 MB`), `VK_SKIN_BUFFER_SIZE` (`128 MB`), `VK_SKIN_BONE_ARENA_SIZE` (`8 MB`), and `VK_MESH_MAP_SIZE` (`32768`) generously, and log throttled `Ren_Print` warnings (never `Ren_Developer`) on buffer exhaustion.

#### Shipped Features vs. WIP / Deferred Backlog
Gate all WIP features behind default-off CVars (`0`) until verified:

| Status | Features & CVars |
| :--- | :--- |
| **Shipped (Default On)** | Dynamic SDL3 Vulkan (`cl_renderer "vulkan"`), `r_vkPipelineCache 1`, `r_vkBindless 1`, `r_vkGpuCull 1`, `r_vkStaticWorld 1`, `r_vkWorldBatch 1`, `r_vkModelBatch 1`, `r_vkGpuVertex 1`, `r_vkFoliageInstance 1`, `r_hdr 1`, `r_dlightMode 2`, `r_softParticles 1`, `r_mipLodBias -0.35`, `cg_shadows 1`, MSAA + A2C (`r_ext_multisample`), 16x AF, `r_scale`. |
| **WIP / Deferred (Default Off or Tuning)** | `r_vkShadows 0` / `r_vkShadowRes 2048` (PCF shadow maps), `cg_shadows 2` (stencil volumes under reversed-Z), `r_rtShadows 0` (Phase 1 static BSP BLAS/TLAS done; Phase 2 dynamic MDS/MD3/sun pending), `r_ssao 0` (4K MSAA cost/contrast tuning), `r_bloom` (progressive 4–5 mip pyramid upgrade), `r_vkSharpen` (CAS tuning), filmic tonemapping, normal/specular maps, SSR water, god rays, GPU light flares, live MSAA/`r_scale` rebuild. |

### 2.6 Verification & Rollback
- Verify Vulkan HUD/device via `mangohud ./launcher # %command%` and `sofia_prof` GPU timestamps.
- **Rollback:** `cl_renderer "opengl1"` (automatic on Vulkan init failure), or disable individual GPU features (`r_vkGpuCull 0`, `r_vkBindless 0`, `r_dlightMode 0`, `r_softParticles 0`).

---

## 3. Audio & Acoustics (`snd_sofia_*`)

### 3.1 Contract & Boundaries
- **Client (`code/sofia/client/snd_sofia_*`, `code/client/snd_openal.c` `[idTech3]`, `code/client/snd_openal_new.cpp` `[OpenMoHAA]`):** Self-contained in `client/` with zero gameplay dependencies.
- **Off-Thread Worker (`snd_sofia_worker.*`):** Runs 5-ray occlusion and 14-ray EAXREVERB probes on a background thread using `CM_RayTraceReadOnly()` (`code/qcommon/cm_trace.c`, thread-safe `cm_patch.c` + `cm_terrain.c` `[OpenMoHAA]`) so the main audio update never stalls.

```mermaid
flowchart LR
    SRC["Audio Source"] --> RES["Resampler (s_sofiaResampler: Cubic/BSinc24)"]
    RES --> DIR["Direct Filter (AL_FILTER_LOWPASS: 5-ray Occ + AirAbs + BlastDuck)"]
    RES --> AUX["Aux Send (AL_EFFECT_EAXREVERB / REVERB: 14-ray Probe)"]
    DIR --> DIFF["Diffraction Virtual Pos + AL_SOFT_source_radius"]
    AUX --> DIFF
    DIFF --> HRTF["ALC_HRTF_SOFT"]
    HRTF --> LIM["ALC_OUTPUT_LIMITER_SOFT"]
```

### 3.2 Required Engine Hooks
- `[idTech3]` `code/client/snd_openal.c` (`S_AL_Init`, `S_AL_Update`, `S_AL_SrcInit`, `S_AL_ClearSoundBuffer`, `S_AL_Shutdown`, `S_AL_NewLoopMaster`).
- `[OpenMoHAA]` `code/client/snd_openal_new.cpp` & `snd_openal_new.h`:
  - **Context Creation (`S_OPENAL_Init`, ~line 430):** Append `ALC_HRTF_SOFT` (`S_SofiaOcc_BuildContextAttrs`) and `ALC_OUTPUT_LIMITER_SOFT` (`S_SofiaAcoustics_AppendContextAttribs`) to `attrlist` before `qalcCreateContext(al_device, attrlist)`. Save `attrlist` for `ALC_SOFT_reopen_device` hotplug.
  - **3D Channel Scope (~line 660):** Initialize `S_SofiaOcc_Init(al_device, MAX_SOUNDSYSTEM_CHANNELS_3D)`, `S_SofiaRev_Init(...)`, and `S_SofiaAcoustics_Init(...)` **only** for `openal.chan_3D[0..MAX_SOUNDSYSTEM_CHANNELS_3D - 1]`. `chan_2D`, `chan_2D_stream` (scripted radio/narrator dialog), `chan_song`, `chan_mp3`, `chan_trig_music`, and `chan_movie` bypass 3D occlusion/reverb while still benefiting from `s_sofiaResampler` and `ALC_OUTPUT_LIMITER_SOFT`.
  - **Per-Frame & Loops:** Hook `S_OPENAL_Update()` (~line 2498) for occlusion/reverb/hotplug; hook `S_OPENAL_AddLoopSounds()` (~line 2049) for `s_sofiaLoopPhaseLock` (`AL_SEC_OFFSET` using `openal_loop_sound_t::iStartTime`); hook `S_OPENAL_StopAllSounds()` (~line 1815) to call `S_SofiaOcc_Reset()` / `S_SofiaRev_Reset()`; hook `S_OPENAL_Shutdown()` (~line 739).
  - **Map `.scr` Reverb Coexistence:** In `S_OPENAL_SetReverb(int iType, float fLevel)` (~line 2480), when `s_sofiaReverb 1` is active, 14-ray geometry probing drives EAXREVERB; when `s_sofiaReverb 0`, fall back cleanly to OpenMoHAA's stock `iType` preset table.
- `[Adapter]` Read-only BSP + terrain raycast `CM_RayTraceReadOnly(...)` using caller-owned scratch arrays (never mutates global `cm.checkcount`).

### 3.3 Data & Wire Formats
- **Worker Packets ([snd_sofia_worker_math.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/client/snd_sofia_worker_math.h)):**
  - `sofiaAcousticJobPacket_t`: `uint32_t mapGen`, `listenerOrigin[3]`, `numDoors` (max `SOFIA_WORKER_MAX_DOORS 64` `sofiaDoorAABB_t`), `numOccJobs` (max `SOFIA_WORKER_MAX_OCC_JOBS 32`), `sofiaRevJob_t`.
  - `sofiaAcousticResultPacket_t`: `uint32_t mapGen`, `occResults[32]`, `sofiaRevResult_t`.
  - **Epoch Guard:** `SofiaWorker_IsResultCurrent(resultMapGen, currentMapGen)` discards stale results after map changes.

### 3.4 Porting Order & Failure Modes
1. Copy `code/sofia/client/snd_sofia_*.{h,c}` (including shared EFX loader `snd_sofia_efx.{h,c}`) and `*_math.h`.
2. Wire `S_AL_Init` / `S_OPENAL_Init` context attrs (`ALC_HRTF_SOFT`, `ALC_OUTPUT_LIMITER_SOFT`), `S_AL_Update` / `S_OPENAL_Update`, and `Shutdown`.
3. Add `s_sofiaResampler` (`0`–`4`, live), `s_sofiaLoopPhaseLock` (`AL_SEC_OFFSET`), and `s_sofiaHotplug` (`ALC_SOFT_reopen_device` + `s_sofia_reopen`).
- **Failure Modes:**
  - *Filter/effect churn on map load:* `S_AL_ClearSoundBuffer()` / `S_OPENAL_StopAllSounds()` must call `S_SofiaOcc_Reset()` / `S_SofiaRev_Reset()` (resets gains to `1.0f` without destroying the 128 OpenAL filter/effect objects).

### 3.5 Verification & Rollback
- **Unit Tests:** `tests/test_sofia_occlusion.c`, `tests/test_sofia_reverb.c`, `tests/test_sofia_acoustics.c`, `tests/test_sofia_worker.c`, `tests/test_sofia_audio_full.c`.
- **A/B Testing:** See [docs/AUDIO_ENHANCEMENTS_AB_TEST.md](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/docs/AUDIO_ENHANCEMENTS_AB_TEST.md).
- **Rollback:** `s_sofiaOcclusion 0`, `s_sofiaReverb 0`, `s_sofiaHRTF 0`, `s_sofiaResampler 0`, `s_sofiaLoopPhaseLock 0`, `s_sofiaHotplug 0`.

---

## 4. Ballistics & Combat Feel (`g_sofia_ballistics*`)

### 4.1 Contract & Boundaries
- **Game (`code/sofia/game/g_sofia_ballistics.*`, `g_sofia_ballistics_math.h`):** Server-side only.
  - `[idTech3]` Active when `g_realism.integer != 0 && g_sofiaBallistics.integer != 0`. Falls back cleanly to stock hitscan when disabled.
  - `[OpenMoHAA]` OpenMoHAA has no `g_realism` CVar; gate directly on `g_sofiaBallistics->integer != 0`.

### 4.2 Required Engine Hooks
- `[idTech3]` `code/game/g_main.c`: `G_SofiaBallistics_Init()` in `G_InitGame()`, `G_SofiaBallistics_Tick()` in `G_RunFrame()`.
- `[idTech3]` `code/game/g_weapon.c`: `G_SofiaBallistics_Fire(ent, muzzleTrace, end, spread, damage)` in `Bullet_Fire_Extended()` / `Bullet_Fire()`.
- `[OpenMoHAA]`
  - `code/fgame/g_main.cpp`: `G_SofiaBallistics_Init()` in `G_InitGame()`, `G_SofiaBallistics_Tick()` in `G_RunFrame()`.
  - `code/fgame/weaputils.cpp` (`BulletAttack(...)`, declared in `code/fgame/weaputils.h:291`):
    - Use a static re-entrancy guard `s_resolvingBallisticHit` so that when a sub-stepped projectile hits along `r->pos -> nextPos`, calling `BulletAttack` across that short segment invokes OpenMoHAA's native `bulletthroughwood`, `bulletthroughmetal`, `cm_trace_lbd.cpp` skeletal location damage, and impact VFX without spawning a second projectile.
    - Map Allied Assault, Spearhead, and Breakthrough `Weapon *weap` TIKI names / `meansofdeath` (Colt .45, P38, Hi-Standard Silenced, Nagant, Webley, M1 Garand, Springfield '03, Kar98k, G43, Mosin, SVT-40, Carcano, Lee-Enfield, DeLisle, Thompson, MP40, Sten, PPSh-41, Beretta M38, BAR, StG 44, FG42, Bren, Breda, Shotgun, MG42, `.30 cal`, Vickers) in `G_SofiaBallistics_MapMohaaWeapon()`.

### 4.3 Data & Wire Formats
- `sofiaBallisticProfile_t` (`g_sofia_ballistics_math.h`): `isBallistic`, `muzzleSpeed`, `gravityScale`, `dragCoeff`, `maxLifeSec`, `zeroDist`, `isSubsonic`, `pelletCount`, `spreadScale`, `minDamageRatio`.
- Per-weapon table (`SofiaBallistics_GetWeaponProfile`) maps 25+ weapons (`SOFIA_BALLISTIC_LUGER` through `SOFIA_BALLISTIC_VENOM`) to sub-stepped gravity, drag, surface-flag penetration, shallow-angle ricochet, and distance falloff.

### 4.4 Porting Order & Failure Modes
1. Copy `g_sofia_ballistics.{h,c}` and `g_sofia_ballistics_math.h`.
2. Map engine weapon IDs in `G_SofiaBallistics_MapWeapon()` / `G_SofiaBallistics_MapMohaaWeapon()`.
3. Wire `Init`, `Tick`, and `Fire` hooks with the `s_resolvingBallisticHit` re-entrancy guard.
- **Failure Modes:** Forgetting `g_realism 1` gate (`[idTech3]`), missing `G_SofiaBallistics_Tick()` (leaves projectiles frozen in mid-air), or omitting `s_resolvingBallisticHit` (`[OpenMoHAA]` infinite recursion).

### 4.5 Verification & Rollback
- **Unit Tests:** `tests/test_sofia_ballistics.c`, `tests/test_sofia_ballistics_full.c`.
- **Rollback:** `g_sofiaBallistics 0` (instant revert to stock hitscan).

---

## 5. AI, Stealth & Survival (`g_sofia_ai*`, `g_sofia_stealth*`)

### 5.1 Contract & Boundaries
- **Game (`code/sofia/game/`):** Server-side simulation in `g_sofia_common.*`, `g_sofia_ai.*`, `g_sofia_stealth.*`, `ai_sofia_*.h`, `g_sofia_acoustic_path_math.h`.
- **Exemptions:** `g_sofiaExemptBosses` exempts bosses/super-soldiers; zombies, lopers, dogs, and flesh are always exempted.

### 5.2 Required Engine Hooks
- `[idTech3]` `g_main.c`: `G_SofiaAI_Init()`, `G_SofiaAI_Shutdown()`, `G_SofiaStealth_Tick()`, `G_SofiaAI_Tick()`.
- `[idTech3]` `ai_cast_sight.c`: `G_SofiaStealth_FilterSight()`, `G_SofiaAI_OnDeescalate()`.
- `[idTech3]` `ai_cast_fight.c`: `G_SofiaStealth_ScaleAudibleRange()`.
- `[idTech3]` `ai_cast_think.c`: `G_SofiaAI_ApplyMoveInput()`.
- `[idTech3]` `g_combat.c`: `G_SofiaAI_OnDamaged()`.
- `[idTech3]` `g_weapon.c`: `G_SofiaAI_IsPinned()`, `IsReacting()`, `GetSpreadMult()`, `ApplyAimTracking()`, `HasFriendlyInLineOfFire()`, `OnBulletTrace()`, `G_SofiaStealth_OnGunfire()`, `OnDistractionLure()`.
- `[idTech3]` `g_cmds.c`: `G_SofiaStealth_SetPlayerLight()` (driven by `R_LightForPoint`).
- `[OpenMoHAA]` (`code/fgame/` C++17):
  - `g_main.cpp`: `G_SofiaAI_Init()`, `G_SofiaAI_Shutdown()`, `G_SofiaStealth_Tick()`, `G_SofiaAI_Tick()`.
  - `actor.cpp` (`Actor::CanSee` at `actor.h:1293`, `MachineGunner_CanSee`): Filter sight using player light (`R_GatherLightSources` / `LightForPoint`) + stance (`pm_flags` crouch + **prone** `0.35x`), composing multiplicatively with `cm_trace_obfuscation.cpp` foliage/smoke obfuscation.
  - `actor.h:848` (`Actor::m_fHearing`) & AI sound dispatch: Scale audible range via `g_sofia_acoustic_path_math.h` (using OpenMoHAA `SURF_*` flags).
  - `actor.cpp` / `actor_cover.cpp` / `actor_aim.cpp`: `Actor::Think()` (`actor.h:1245`), `Actor::EventPain()` (`actor.h:1312`), `Actor::EventKilled()` (`actor.h:1316`) feeding OCC morale (`ai_sofia_morale.h`) and contextual voice barks (`g_sofiaAiCallouts`).
  - **Recast/Detour Synergy:** `cmake/basegame.cmake` already links `RecastNavigation::Detour` & `DetourCrowd`, which pairs directly with `ai_sofia_planner.h` (`PLAN_PIN_AND_FLANK`, `PLAN_FALLBACK_REGROUP`).
  - **Mandatory MoHAA Exemptions:** Never override `Actor` movement or aggro when the actor is in an undercover/disguise state (`actor_disguise_*.cpp`, `m_DisguiseAcceptThread`), executing a scripted Morpheus thread, mounted on a turret (`actor_turret.cpp`), weaponless/prisoner (`actor_weaponless.cpp`), or `actor_dog.cpp`.

### 5.3 Data & Wire Formats
- **Stealth & Acoustic Pathing:** Lightgrid + crouch/prone visibility scaling, gradual suspicion, LKP belief/decay (`ai_sofia_belief.h`), BSP acoustic path attenuation (`g_sofia_acoustic_path_math.h`).
- **Tactical Stack:** Utility scorer (`ai_sofia_utility.h`), room-level portal/doorway planner (`ai_sofia_planner.h`: `PLAN_PIN_AND_FLANK`, `PLAN_FALLBACK_REGROUP`), 1D AI Director (`ai_sofia_director.h`: `BUILD_UP`/`PEAK`/`RELAX`), OCC-inspired morale (`ai_sofia_morale.h`: `STEADY`/`SHAKEN`/`BROKEN`), callouts (`g_sofiaAiCallouts`), hardcore tiers (`g_sofiaAiHardcore 0..4`).
- **Survival Deadlock Guard (`code/game/ai_cast_survival.c` `[idTech3]`):** `AICast_SurvivalCountAliveEnemies()` enforces the invariant `waveKillCount + activeAliveEnemies < killCountRequirement`, preventing unspawned/unlinked/dead entities from stalling the final enemy spawn.

#### Deterministic Runtime AI vs. Optional Offline/Evaluation Methods
For future engines, keep the **runtime** AI strictly deterministic and authored, and treat heavier methodologies as **optional offline/evaluation** tools:
- **Deterministic Runtime (Shipped):** Utility scoring, LKP belief, portal planner, 1D Director, OCC morale, and `g_sofiaDynamicScripting` (`[0.5, 2.0]` weight adaptation).
- **Optional Offline / Future-Engine Extensions:** Behavior Trees or HTN authoring for complex scripted encounters, offline player modeling, and automated simulation playtesting—fed by `sofia_ai_telemetry.jsonl` (`g_sofiaAiTelemetry 1`) without adding runtime nondeterminism or frame-time spikes.

### 5.4 Porting Order & Failure Modes
1. Port `AICast_SurvivalCountAliveEnemies()` deadlock fix first if porting Survival mode (`[idTech3]`).
2. Port `g_sofia_stealth.*` + `g_sofia_acoustic_path_math.h` (with OpenMoHAA `SURF_*` fix).
3. Port `g_sofia_ai.*` + `ai_sofia_*.h` into `[OpenMoHAA]` `Actor` think loop or `[idTech3]` `ai_cast_*`.

### 5.5 Verification & Rollback
- **Unit Tests:** `tests/test_sofia_ai.c`, `tests/test_sofia_ai_tactics.c`, `tests/test_sofia_ai_wave2.c`, `tests/test_sofia_ai_full.c`, `tests/test_sofia_acoustic_path.c`, `tests/test_sofia_stealth.c`, `tests/test_sofia_survival_and_squad.c`.
- **Rollback:** `g_sofiaAI 0`, `g_sofiaStealth 0`, `g_sofiaDirector 0`, `g_sofiaMorale 0`, `g_sofiaRoomPlanner 0`.

---

## 6. Overlays & Discord RPC

### 6.1 Contract & Boundaries
- **Overlays (`g_sofia_overlay.c` -> `cg_sofia_overlay.c`):** Server collects world-space candidates (`SOFIA_PRIO_OBJECTIVE`..`TREASURE`); client projects them with distance, `FocusOnly`, `Offscreen` edge-clamped dots, and optional `LOS` world trace.
- **Discord RPC (`cl_sofia_discord.c`, `g_sofia_rpc_state.c`):** Dedicated `pthread` / Win32 worker thread; main thread never blocks on socket connect/write. Game-side `cl_sofiaRpcState` emission lives in `g_sofia_rpc_state.{h,c}` (guarded by `USE_SOFIA_DISCORD`), independent of `g_sofia_overlay.c`, and game-specific map/weapon display tables are isolated in `cl_sofia_discord_tables_rtcw.h` (`[idTech3]`) / `cl_sofia_discord_tables_mohaa.h` (`[OpenMoHAA]`).

### 6.2 Required Engine Hooks
- `[idTech3]` `G_SofiaOverlayInit()`, `G_SendSofiaMarkers()` in `game/` (plus `G_SofiaRpcState_Init()`, `G_SofiaRpcState_OnCampaignKill()`, `G_SofiaRpcState_Update()` in `g_sofia_rpc_state.c`); `CG_ParseSofiaMarkers()`, `CG_DrawSofiaOverlay()` in `cgame/`.
- `[idTech3]` `CL_SofiaDiscordInit()`, `CL_SofiaDiscordTick()`, `CL_SofiaDiscordShutdown()` in `code/client/cl_main.c`.
- `[OpenMoHAA]`
  - `code/client/cl_main.cpp`: Call `CL_SofiaDiscordInit()`, `CL_SofiaDiscordTick()`, `CL_SofiaDiscordShutdown()`; add `cl_sofia_discord_tables_mohaa.h` for `m1l1`..`m6l3` (Allied Assault), `t1l1`..`t3l3` (Spearhead), `e1l1`..`e3l4` (Breakthrough), and MP maps.
  - `code/fgame/` (`g_sofia_overlay_mohaa.cpp`): Gather active objective world positions, unfound `trigger_secret` entities (`level.total_secrets` in `code/fgame/level.h:158`), and `trigger_changelevel` exits; emit `sofia_markers`.
  - `code/cgame/`: Parse `sofia_markers` in `CG_ServerCommand()` (`code/cgame/cg_servercmds.c:308`) and render in `CG_Draw2D()` (`code/cgame/cg_drawtools.cpp:1527`) using `cgi.R_DrawStretchPic` and `cgi.R_DrawString` (`LoadFont("facfont-20")`), respecting `Set2DWindow` 4K scaling.

### 6.3 Data & Wire Formats
- **Overlay Wire Format:** Server command `sofia_markers <entries>` (max `960` bytes, `500ms`/`200ms` tick, `3000ms` resync): `O,<x>,<y>,<z>,<label>` for objectives, `<type>,<x>,<y>,<z>` for others.
- **Discord Telemetry CVar:** `cl_sofiaRpcState` = `map|hp|weap|secF|numSec|treasF|numTreas|isSurv|wave|kills|score`.
- **Discord IPC:** Unix domain socket `$XDG_RUNTIME_DIR/discord-ipc-0..9` (`MSG_NOSIGNAL`, `SOCK_CLOEXEC`) or Win32 `\\.\pipe\discord-ipc-0..9`; little-endian `(opcode, length)` + JSON payload.

### 6.4 Porting Order & Failure Modes
1. Port `cl_sofia_discord.*` (zero gameplay dependencies).
2. Port `g_sofia_overlay.*` + `cg_sofia_overlay.*`.
- **Failure Modes:** Blocking sockets on the main thread cause frame hitches; always use `RPC_SOCKET_TIMEOUT_MS` (`1500ms`) on the worker thread.

### 6.5 Verification & Rollback
- **Unit Test:** `tests/test_sofia_discord.c`.
- **Rollback:** `cl_sofiaDiscordRPC 0`, `cg_sofia*Overlay 0`.

---

## 7. Build, CMake, PGO & Steam Packaging

### 7.1 Contract & Boundaries
- **Containerized Toolchain (`[Adapter]`):** [build.sh](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/build.sh) runs inside Fedora Distrobox (`REALRTCW_DISTROBOX=fedora`) using `gcc`/`clang`, `mold` (`-fuse-ld=mold`), and `sccache`.
- **Static Dependencies (`.deps/`):** `mimalloc` v3.7.2 (`-Wl,--whole-archive libmimalloc.a -Wl,--no-whole-archive`) + `zlib-ng` (`libz.a`).

### 7.2 CMake Integration (`[OpenMoHAA]`)
Add `cmake/sofia.cmake` and `cmake/renderer_vulkan.cmake` to `CMakeLists.txt`:
- **`cmake/sofia.cmake`:**
  - Define `option(USE_SOFIA_AUDIO ON)` .. `option(USE_SOFIA_PROFILER ON)` and `target_compile_definitions(... USE_SOFIA_*=1)`.
  - Inject `code/sofia/qcommon/*.c` into `COMMON_SOURCES` (`cmake/shared_sources.cmake`), `code/sofia/client/*.c` into `CLIENT_SOURCES` (`cmake/client.cmake`), and `code/sofia/cgame/*.c` + `code/sofia/game/*.{c,cpp}` into **both** `cmake/basegame.cmake` (`main`) and `cmake/missionpack.cmake` (`mainta` / `maintt`).
  - Register standalone `tests/test_sofia_*.c` targets with `CTest` (`add_executable` + `add_test`).
- **`cmake/renderer_vulkan.cmake`:**
  - Add `option(BUILD_RENDERER_VULKAN "Build Vulkan renderer" ON)`.
  - Run `glslc` + `embed_shaders.py` via `add_custom_command` and build `renderer_vulkan` (`SHARED`, `USE_RENDERER_DLOPEN ON`) with zero `-lvulkan` link dependency.
- **OpenMoHAA `build.sh` Wrapper:** Drive `cmake -B build -G Ninja` with `mold`, `sccache`, static `mimalloc` + `zlib-ng` (`-DUSE_INTERNAL_ZLIB=OFF`), 2-pass PGO training on `+devmap m1l1` (`+set sofia_profiler 0`), `$ORIGIN/lib` `patchelf`, and host-side `ldd` verification.

### 7.3 Required Engine Hooks & CLI Flags (`[idTech3]` `build.sh`)
- **2-Pass PGO (default on):** Instrumented build (`-fprofile-generate`) -> 60s `escape1` training (`+set sofia_profiler 0`) -> profile-use rebuild (`-fprofile-use -fprofile-correction` for GCC, `llvm-profdata merge` for Clang). Use `--no-pgo` for ~5s incremental builds.
- **CLI Flags:** `--no-pgo`, `--pgo`, `--clang` (`-flto=thin`), `--portable` (`-march=x86-64-v3`), `--clean`, `--no-stage`, `--test`, `--sanitizers` (ASan + UBSan), `--compile-db` (`bear`), `--tidy` (`clang-tidy`), `--format-check` (`.clang-format`), `-v`/`--verbose`.

### 7.4 Data & Wire Formats (Steam Staging)
- Stages `launcher` (`code/steamshim/launcher/steamshim_parent_linux.c`), `RealRTCW.x86_64`, `renderer_sp_vulkan_x86_64.so`, `renderer_sp_opengl1_x86_64.so`, and game `.so`s into `REALRTCW_INSTALL_DIR`.
- Bundles non-system shared libs into `lib/` (including `libopenal.so.1`, preserving `libsteam_api.so`), patches `DT_RPATH` to `$ORIGIN/lib` via `patchelf --force-rpath --set-rpath '$ORIGIN/lib'`, and runs host-side `ldd` portability checks.
- Steam Launch Options: `./launcher # %command%`.

### 7.5 Verification & Rollback
- Run `./build.sh --no-pgo --test --sanitizers`, `./build.sh --tidy`, `./build.sh --format-check`.
- **Rollback:** `--no-pgo`, `--no-stage`, or `--portable` for distribution builds.

---

## 8. Master Porting Checklists & OpenMoHAA 7-Phase PR Roadmap

### 8.1 Tiered Verification Checklist
- [ ] **Tier 1 (Core & Input):** `Sys_Microseconds()`, `com_microFramePacing 1`, SDL3 raw mouse coalescing + `mouseFracX/Y`, `Com_InitHunkMemory` (`size_t`), raised limits, `fs_pk3Cache 1`, `sys_sofia_asyncio`, `cvar_sofia_manifest.h`, `sofia_profiler`.
- [ ] **Tier 2 (Build & QA):** `mold` + `sccache`, static `mimalloc`/`zlib-ng`, `--test` + `--sanitizers` / `ctest` passing, 2-pass PGO, `patchelf` `$ORIGIN/lib` + `ldd` clean.
- [ ] **Tier 3 (Renderer):** Dynamic SDL3 Vulkan + `opengl1` fallback, `embed_shaders.py`, `vkpipelines.bin`, `r_hdr 1`, `r_dlightMode 2`, `r_softParticles 1`, `r_mipLodBias -0.35`, WIP features gated off.
- [ ] **Tier 4 (Audio):** `snd_sofia_*` + `snd_sofia_worker` + `CM_RayTraceReadOnly` (with `cTerrain_t` + `surfaceflags.h` fix), `s_sofiaResampler 2`, `s_sofiaLoopPhaseLock 1`, `s_sofiaHotplug 1`.
- [ ] **Tier 5 (Gameplay & RPC):** `g_sofia_ballistics`, `g_sofia_stealth` + `g_sofia_ai` + Survival deadlock fix, `g_sofia_overlay`/`cg_sofia_overlay`, `cl_sofia_discord`.

### 8.2 OpenMoHAA 7-Phase PR Execution Plan (`openmohaaSofia_Vulkan`)
1. **PR 1 — Build, `sofia_config.h`, Core QoL & Profiler:** Add `cmake/sofia.cmake`, `CTest` math tests, `Sys_Microseconds()` + `com_microFramePacing`, `memory.c` `size_t` hunk, `files.cpp` `MAX_FOUND_FILES 0x4000` + `pk3cache.dat`, `sys_sofia_asyncio`, `cvar_sofia_manifest.h`, and `sofia_profiler`.
2. **PR 2 — SDL3 Migration & Raw Mouse Coalescing:** Upgrade `cmake/libraries/sdl.cmake` to SDL3; port `mouseFracX/Y` + 1-event/frame coalescing and `SDL_GetWindowSizeInPixels()`.
3. **PR 3 — Audio & Terrain-Aware `CM_RayTraceReadOnly`:** Fix `SURF_*` bitmasks via `surfaceflags.h`; implement `CM_RayTraceReadOnly` with `cTerrain_t` support; wire `snd_sofia_*` into `snd_openal_new.cpp` (`chan_3D` only) + `s_sofiaResampler`, `s_sofiaLoopPhaseLock`, and `s_sofiaHotplug`.
4. **PR 4 — Discord RPC & World Overlays:** Wire `cl_sofia_discord` (`cl_sofia_discord_tables_mohaa.h`) into `cl_main.cpp`; wire `g_sofia_overlay_mohaa.cpp` + `cg_sofia_overlay_mohaa.cpp` into `CG_ServerCommand` and `CG_Draw2D`.
5. **PR 5 — Vulkan Renderer Core, BSP/Terrain & 2D UI:** Add `cmake/renderer_vulkan.cmake`, `REF_API_VERSION 14` 2D/font/UI/terrain/portal-sky support, `vkpipelines.bin`, and `opengl1` fallback.
6. **PR 6 — `SF_TIKI_SKEL` GPU Skinning, Static Models & HDR:** Implement Skeletor bone-palette SSBO skinning (`tr3d_tiki_skel.vert.glsl`), `SF_TIKI_STATIC` instanced foliage, `r_hdr 1`, `r_dlightMode 2` (`R_GatherLightSources`), and `r_softParticles 1` (`SF_SPRITE`).
7. **PR 7 — C++17 `fgame` Ballistics, Stealth & Tactical `Actor` AI:** Hook `BulletAttack` in `weaputils.cpp` (with `s_resolvingBallisticHit` guard) and `Actor::CanSee`/`Think`/`EventPain`/`EventKilled` (preserving disguise, turret, weaponless, and dog exemptions).

### 8.3 Enhanced Console `TAB` Autocomplete (OpenMoHAA -> RealRTCW Backport)
- **Reference implementation:** `UI_ConsoleTabComplete()` in `openmohaaSofia_Vulkan/code/uilib/uiconsole.cpp`.
- **Behavior:** Strips optional leading `/` or `\`, completes longest common prefix, prints up to 64 matching commands and CVars (with current values formatted as `  <cvar> = "<val>"`) directly into the console on first `TAB`, and cycles through matches on repeated `TAB` presses with wrap-around.
- **RealRTCW target hook:** `Field_AutoComplete()` in `code/qcommon/common.c` (invoked from `code/client/cl_keys.c` on `K_TAB`). RealRTCW already has ioq3 prefix completion and match printing; backporting adds inline `Cvar_VariableString(match)` values on CVar matches and optional repeated-`TAB` cycling through matches.
