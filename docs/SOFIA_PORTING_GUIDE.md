# Sofia Edition — Master Engine-Agnostic Porting Guide

This document is the authoritative, implementation-ready engineering reference for porting the **Sofia Edition** architecture from **RealRTCW** (`[idTech3]`) to future C/C++ game engines (**id Tech 3** derivatives, **OpenMoHAA**, and similar architectures).

---

## 0. Global Conventions, Isolation & Architecture

### 0.1 Adapter Tag Legend
Every symbol, file path, and hook in this guide is tagged with its portability boundary:
- **`[idTech3]`**: RealRTCW / ioq3 / iortcw-specific implementation, struct, or file path.
- **`[OpenMoHAA]`**: Open Medal of Honor (C++ `fgame`/`cgame`, `TIKI`/`SKB`/`SKD` skeletal models, `Actor`/`Sentient`) adaptation note.
- **`[Adapter]`**: Engine-agnostic interface boundary you must implement or bind when porting to a new engine.

> **Verification Rule:** Any symbol or path not directly verified in this repository is explicitly marked `TODO(verify in source)`.

### 0.2 Compile-Time Isolation (`sofia_config.h` & `*_math.h`)
All Sofia subsystems are isolated behind compile-time toggles in [code/sofia/sofia_config.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/sofia_config.h):
- `USE_SOFIA_AUDIO`
- `USE_SOFIA_AI`
- `USE_SOFIA_BALLISTICS`
- `USE_SOFIA_STEALTH`
- `USE_SOFIA_OVERLAY`
- `USE_SOFIA_DISCORD`
- `USE_SOFIA_PROFILER`

Pure mathematical logic (occlusion, reverb, acoustics, ballistics, utility AI, stealth, acoustic pathing, profiler stats, PK3 FNV-1a, Discord JSON formatting) is separated into standalone `*_math.h` headers with **zero engine headers** (with cross-layer acoustic math shared via `code/sofia/common/sofia_acoustic_shared_math.h`). Each subsystem's public header includes `sofia_config.h` and provides `static inline` no-op stubs when its `USE_SOFIA_*` toggle is `0`. This enables host-side unit testing (`gcc -Icode -lm tests/test_sofia_<name>.c`) without compiling or linking the full engine.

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

### 0.4 Minimum Viable Port (MVP) vs. Full Sofia Port Matrix

| Subsystem | Minimum Viable Port (MVP) | Full Sofia Port | Kill-Switch CVar(s) |
| :--- | :--- | :--- | :--- |
| **Core Engine & QoL** | `com_microFramePacing`, SDL3 raw mouse coalescing, `Com_AutoHunkMegs` (`size_t`), raised limits | + `fs_pk3Cache` (`pk3cache.dat`), `sys_sofia_asyncio`, shared `BASEGAME` configs, `SV_LoadGame_f` fix, `sofia_profiler` + Perfetto export | `com_microFramePacing 0`, `fs_pk3Cache 0`, `sofia_profiler 0` |
| **Renderer & Graphics** | Dynamic SDL3 Vulkan (`cl_renderer "vulkan"`), `vkpipelines.bin`, `r_hdr 1`, `r_mipLodBias`, `opengl1` fallback | + `world_cull.comp` indirect draws, `r_vkBindless`, GPU MD3/MDS skinning, instanced foliage, `r_dlightMode 2`, `r_softParticles 1`, `.shadow` synthesis | `cl_renderer "opengl1"`, `r_vkGpuCull 0`, `r_vkBindless 0`, `r_dlightMode 0` |
| **Audio & Acoustics** | `s_sofiaResampler 2`, `s_sofiaLoopPhaseLock 1`, `s_sofiaHotplug 1`, `ALC_OUTPUT_LIMITER_SOFT` | + 5-ray EFX occlusion (`SOLID_BMODEL`), 14-ray EAXREVERB, HRTF, air absorption, diffraction, micro-var, blast ducking, `snd_sofia_worker` | `s_sofiaOcclusion 0`, `s_sofiaReverb 0`, `s_sofiaHRTF 0` |
| **Ballistics** | Sub-stepped projectile sim (`g_sofiaBallistics 1`) with gravity & drag | + Surface-flag penetration, shallow-angle ricochet, per-weapon falloff | `g_sofiaBallistics 0` |
| **AI, Stealth & Survival** | `g_sofiaStealth 1` (lightgrid/crouch) + Survival last-enemy deadlock fix (`AICast_SurvivalCountAliveEnemies`) | + Utility scorer, LKP belief, portal room planner, 1D Director, OCC morale, callouts, dynamic scripting, hardcore tiers | `g_sofiaAI 0`, `g_sofiaStealth 0`, `g_sofiaDirector 0` |
| **Overlays & Discord** | `cl_sofia_discord` off-thread IPC | + `g_sofia_overlay` / `cg_sofia_overlay` (secrets, treasure, nav, objectives, focus/offscreen/LOS) | `cl_sofiaDiscordRPC 0`, `cg_sofia*Overlay 0` |
| **Build & Packaging** | `mold` + `sccache` + `--no-pgo` | + Distrobox, static `mimalloc`/`zlib-ng`, 2-pass PGO, Steamshim `launcher`, `lib/` + `$ORIGIN/lib` `DT_RPATH`, `ldd` + ASan/UBSan + `clang-tidy` | `--no-pgo`, `--no-stage` |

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
- **SDL3 Raw Mouse Input (`code/sdl/sdl_input.c`):**
  - In `IN_Init()`: `SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "0");`.
  - In `IN_ProcessEvents()`: accumulate `float` `e.motion.xrel` / `e.motion.yrel` across all `SDL_EVENT_MOUSE_MOTION` events, carry fractional remainders in `mouseFracX` / `mouseFracY`, and emit **one** coalesced `SE_MOUSE` event per frame.
  - Reset `mouseFracX = mouseFracY = 0.0f` in `IN_ActivateMouse()` and `IN_DeactivateMouse()`.
- **Raised Engine Limits:**
  - `[idTech3]` `code/qcommon/files.c`: `MAX_FOUND_FILES 0x4000`, `MAX_PAKFILES 1024`, `MAX_ZPATH 256`; `code/qcommon/qcommon.h`: `MAX_FILE_HANDLES 64`; `code/qcommon/cvar.c`: `MAX_CVARS 2048`, `FILE_HASH_SIZE 256`.
- **Shared Cross-Mod Configs & Manifest:**
  - `[idTech3]` `code/sofia/qcommon/cvar_sofia_manifest.h`: `Cvar_RegisterSofiaDefaults()` at startup; `Cvar_WriteSofiaVariables()` inside `Com_WriteVariablesToFile()` (`code/qcommon/common.c`) writes `BASEGAME/sofia_cvars.cfg`. `Com_WriteBindingsToFile()` routes `RRTCW_BINDINGS` (`realrtcw_binds.cfg`) and `RRTCW_VARIABLES` (`realrtcw_cvars.cfg`) to `BASEGAME/` so switching `fs_game` mods preserves Vulkan and all user settings.
- **Savegame & Checkpoint Fix (`code/server/sv_ccmds.c`):**
  - `[idTech3]` In `SV_LoadGame_f()`: fall back to `spmap`/`spdevmap` when `g_gametype` is `0` (`GT_NONE` on startup/mod switch), and allow `lastcheckpoint` when `!com_sv_running->integer`.
- **Profiler (`code/sofia/qcommon/com_sofia_profiler.*`):**
  - `Com_SofiaProfiler_Init()` / `Shutdown()`, `Com_SofiaProfiler_BeginFrame()` / `EndFrame(frameNumber)`, `SOFIA_PROF_BEGIN(zone)` / `SOFIA_PROF_END(zone)` around 12 zones (`SOFIA_PROF_FRAME`, `EVENTS`, `SV_FRAME`, `SV_GAME`, `SV_NET`, `CL_FRAME`, `CL_SENDCMD`, `SCR_UPDATE`, `RENDER_ENDFRAME`, `AUDIO`, `NET_FLUSH`, `STORAGE_IO`), `Com_SofiaProfiler_RecordGpuNs(gpuNs)`, `Com_SofiaProfiler_RecordStorageRead(...)`.

### 1.3 Data & Wire Formats
- **`pk3cache.dat` (`fs_pk3Cache 1`, [fs_sofia_pk3cache_math.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/qcommon/fs_sofia_pk3cache_math.h)):**
  - Header: `magic = 0x5346504B` (`'SFPK'`), `ver = 2u`, `count`.
  - Per-PK3 record: `path[MAX_OSPATH]`, `size`, `mtime`, `numfiles`, `checksum`, `pure_checksum`, `nameBufLen`, `crc` (FNV-1a over `pos`, `flen`, `names`), followed by `pos[numfiles]` (`uint64_t`), `flen[numfiles]` (`uint32_t`), `names[nameBufLen]`.
  - Written atomically to `pk3cache.dat.tmp` after `Sys_SofiaAsyncIO_Flush()`, then `rename()`d.
- **Profiler Rings (`com_sofia_profiler_math.h`):**
  - `SOFIA_PROF_HISTORY_FRAMES 256`, `SOFIA_PROF_MAX_STALLS 16`, `SOFIA_PROF_MAX_FILE_EVENTS 32`.
  - Logs `SESSION`, `STALL`, and 10s `SUMMARY` lines to `sofia_perf.log` (`sofia_profiler_log 1`). Console commands: `sofia_prof`, `sofia_stalls`, `sofia_prof_files`, `sofia_prof_dump` (Perfetto JSON trace export), `sofia_prof_reset`.

### 1.4 Porting Order & Failure Modes
1. Port `Sys_Microseconds()` + `com_microFramePacing` first (immediate 144/240 Hz feel win).
2. Port SDL3 raw mouse coalescing + `mouseFracX/Y` (prevents 8000 Hz event-queue overflow and Wayland micro-aim truncation).
3. Port `Com_AutoHunkMegs` (`size_t`) + raised limits + `fs_pk3Cache` + `sys_sofia_asyncio`.
4. Port `cvar_sofia_manifest.h` + `BASEGAME` shared configs + `SV_LoadGame_f` fix + `sofia_profiler`.
- **Failure Modes:**
  - *32-bit hunk overflow:* Using `int` instead of `size_t` for `s_hunkTotal` overflows at `>= 2048` MB.
  - *Async I/O race on shutdown/cache save:* Always call `Sys_SofiaAsyncIO_Flush()` before `FS_PK3Cache_Save()` and `Sys_SofiaAsyncIO_FlushAndShutdown()` on engine exit.

### 1.5 Verification & Rollback
- **Unit Tests:** `tests/test_sofia_engine_qol.c`, `tests/test_sofia_pk3cache.c`, `tests/test_sofia_profiler.c`, `tests/test_sofia_cvar_manifest.c`, `tests/test_sofia_zlibng.c`.
- **Rollback:** `com_microFramePacing 0`, `fs_pk3Cache 0`, `sofia_profiler 0`, `com_hunkMegs <fixed_mb>`.

---

## 2. Renderer & Graphics (`renderer_vk` & `opengl1`)

### 2.1 Contract & Boundaries
- **Renderer (`code/renderer_vk/`, `code/sdl/sdl_vkimp.c`, `code/renderercommon/`):** Loaded as a separate shared library (`renderer_sp_vulkan_x86_64.so` `[idTech3]`), coexisting with `renderer_sp_opengl1_x86_64.so`.
- **Zero `-lvulkan` hard link:** Vulkan is loaded dynamically at runtime via `SDL_Vulkan_LoadLibrary()` + `SDL_WINDOW_VULKAN` + Wayland HiDPI `SDL_GetWindowSizeInPixels()`. If Vulkan fails to initialize, the engine automatically falls back to `cl_renderer "opengl1"`.
- **OpenMoHAA Note (`[OpenMoHAA]`):** Port `sdl_vkimp.c` + `renderer_vk` as a separate `renderer_vulkan` shared library first, then map `TIKI`/`SKB`/`SKD` bone matrices into `vk.boneSet` (`tr3d_skin.vert.glsl`).

### 2.2 Required Engine Hooks
- `[Adapter]` Window/surface creation (`VKimp_Init`, `VKimp_EndFrame`), `vid_restart` lifecycle, `R_LightForPoint` (shared with stealth), `Com_SofiaProfiler_RecordGpuNs()` (Vulkan timestamp queries).
- `[idTech3]` `R_LoadModelShadow()` in `code/renderer_vk/tr_model.c` for `.shadow` decal synthesis; `VK_CreateMipSampler()` in `code/renderer_vk/vulkan/vk.c` + live reload in `code/renderer_vk/tr_cmds.c`.

### 2.3 Data & Wire Formats
- **SPIR-V Shaders:** 44+ GLSL shaders in `code/renderer_vk/glsl/` compiled via `glslc` and embedded at build time by [embed_shaders.py](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/renderer_vk/glsl/embed_shaders.py).
- **Disk Pipeline Cache (`vkpipelines.bin` + `vkpipelinekeys.bin`):**
  - Header (`vkPipelineCacheFile_t` in `code/renderer_vk/vulkan/vk.c`): `magic = 0x50434b56` (`"VKCP"`), `version = 1`, `dataSize`, `checksum` (FNV-1a), `vendorID`, `deviceID`, `driverVersion`, `pipelineCacheUUID[VK_UUID_SIZE]`, max size `128 MB`.
  - **Security Invariant:** Loaded **only** from `fs_homepath` (`FS_FileExists()`), never from `.pk3` files.

### 2.4 Porting Order & Failure Modes (and Solved Pitfalls)
1. Dynamic SDL3 Vulkan loader + swapchain + `opengl1` fallback.
2. `vkpipelines.bin` + embedded SPIR-V shaders.
3. GPU-driven world culling (`world_cull.comp.glsl`, `world_gather.comp.glsl`), bindless (`r_vkBindless`), MD3/MDC/MDS GPU skinning, instanced foliage.
4. HDR (`R16G16B16A16_SFLOAT`, `r_hdr 1`) + 8-bit dithering (`gamma.frag.glsl`), `r_dlightMode 2`, `r_softParticles 1`, `r_mipLodBias -0.35`.
- **Critical Solved Pitfalls:**
  1. **`r_scale` quarter-screen bug:** `VKimp_EndFrame()` must track window dimensions separately from `glConfig.vidWidth` / `glConfig.vidHeight` so it does not overwrite `r_scale`-scaled render resolution every frame.
  2. **Soft particles erasing decals:** `VK_SoftParticleMode()` must exclude `polygonOffset` and `SS_DECAL` surfaces so bullet holes/blood splats do not fade to 0% alpha.
  3. **`VK_VERTS_MD3_DLIGHT` binding:** Any new `vertexSource` enum in `VK_CreateScenePipelineVariant()` must be wired in **both** shader-stage selection and the vertex-attribute binding `if/else` chain.
  4. **Scriptless `.shadow` decals:** In `R_LoadModelShadow()`, synthesize `polygonOffset` + `SS_DECAL` + `GLS_SRCBLEND_ZERO | GLS_DSTBLEND_ONE_MINUS_SRC_COLOR` when a `.shadow` references a raw image without a `.shader` script.

#### Shipped Features vs. WIP / Deferred Backlog
Gate all WIP features behind default-off CVars (`0`) until verified:

| Status | Features & CVars |
| :--- | :--- |
| **Shipped (Default On)** | Dynamic SDL3 Vulkan (`cl_renderer "vulkan"`), `r_vkPipelineCache 1`, `r_vkBindless 1`, `r_vkGpuCull 1`, `r_vkStaticWorld 1`, `r_vkWorldBatch 1`, `r_vkModelBatch 1`, `r_vkGpuVertex 1`, `r_vkFoliageInstance 1`, `r_hdr 1`, `r_dlightMode 2`, `r_softParticles 1`, `r_mipLodBias -0.35`, `cg_shadows 1`, MSAA + A2C (`r_ext_multisample`), 16x AF, `r_scale`. |
| **WIP / Deferred (Default Off or Tuning)** | `r_vkShadows 0` / `r_vkShadowRes 2048` (PCF shadow maps), `cg_shadows 2` (stencil volumes under reversed-Z), `r_rtShadows 0` (Phase 1 static BSP BLAS/TLAS done; Phase 2 dynamic MDS/MD3/sun pending), `r_ssao 0` (4K MSAA cost/contrast tuning), `r_bloom` (progressive 4–5 mip pyramid upgrade), `r_vkSharpen` (CAS tuning), filmic tonemapping, normal/specular maps, SSR water, god rays, GPU light flares, live MSAA/`r_scale` rebuild. |

### 2.5 Verification & Rollback
- Verify Vulkan HUD/device via `mangohud ./launcher # %command%` and `sofia_prof` GPU timestamps.
- **Rollback:** `cl_renderer "opengl1"` (automatic on Vulkan init failure), or disable individual GPU features (`r_vkGpuCull 0`, `r_vkBindless 0`, `r_dlightMode 0`, `r_softParticles 0`).

---

## 3. Audio & Acoustics (`snd_sofia_*`)

### 3.1 Contract & Boundaries
- **Client (`code/sofia/client/snd_sofia_*`, `code/client/snd_openal.c`):** Self-contained in `client/` with zero gameplay dependencies.
- **Off-Thread Worker (`snd_sofia_worker.*`):** Runs 5-ray occlusion and 14-ray EAXREVERB probes on a background thread using `CM_RayTraceReadOnly()` (`code/qcommon/cm_trace.c`, thread-safe `cm_patch.c`) so the main audio update never stalls.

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
- `[Adapter]` Read-only BSP raycast `CM_RayTraceReadOnly(results, start, end, brushmask, brushCheck, brushCheckCount, patchCheck, patchCheckCount, checkVal)` using caller-owned scratch arrays (never mutates global `cm.checkcount`).
- `[OpenMoHAA]` Already uses OpenAL Soft (`code/client/snd_openal.c`); hook `CM_RayTraceReadOnly` to OpenMoHAA's `CM_BoxTrace`.

### 3.3 Data & Wire Formats
- **Worker Packets ([snd_sofia_worker_math.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/client/snd_sofia_worker_math.h)):**
  - `sofiaAcousticJobPacket_t`: `uint32_t mapGen`, `listenerOrigin[3]`, `numDoors` (max `SOFIA_WORKER_MAX_DOORS 64` `sofiaDoorAABB_t`), `numOccJobs` (max `SOFIA_WORKER_MAX_OCC_JOBS 32`), `sofiaRevJob_t`.
  - `sofiaAcousticResultPacket_t`: `uint32_t mapGen`, `occResults[32]`, `sofiaRevResult_t`.
  - **Epoch Guard:** `SofiaWorker_IsResultCurrent(resultMapGen, currentMapGen)` discards stale results after map changes.

### 3.4 Porting Order & Failure Modes
1. Copy `code/sofia/client/snd_sofia_*.{h,c}` (including shared EFX loader `snd_sofia_efx.{h,c}`) and `*_math.h`.
2. Wire `S_AL_Init` context attrs (`ALC_HRTF_SOFT`, `ALC_OUTPUT_LIMITER_SOFT`), `S_AL_Update`, and `S_AL_Shutdown`.
3. Add `s_sofiaResampler` (`0`–`4`, live), `s_sofiaLoopPhaseLock` (`AL_SEC_OFFSET` + `S_AL_NewLoopMaster` handoff), and `s_sofiaHotplug` (`ALC_SOFT_reopen_device` + `s_sofia_reopen`).
- **Failure Modes:**
  - *Filter/effect churn on map load:* `S_AL_ClearSoundBuffer()` must call `S_SofiaOcc_Reset()` / `S_SofiaRev_Reset()` (resets gains to `1.0f` without destroying the 128 OpenAL filter/effect objects).

### 3.5 Verification & Rollback
- **Unit Tests:** `tests/test_sofia_occlusion.c`, `tests/test_sofia_reverb.c`, `tests/test_sofia_acoustics.c`, `tests/test_sofia_worker.c`, `tests/test_sofia_audio_full.c`.
- **A/B Testing:** See [docs/AUDIO_ENHANCEMENTS_AB_TEST.md](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/docs/AUDIO_ENHANCEMENTS_AB_TEST.md).
- **Rollback:** `s_sofiaOcclusion 0`, `s_sofiaReverb 0`, `s_sofiaHRTF 0`, `s_sofiaResampler 0`, `s_sofiaLoopPhaseLock 0`, `s_sofiaHotplug 0`.

---

## 4. Ballistics & Combat Feel (`g_sofia_ballistics*`)

### 4.1 Contract & Boundaries
- **Game (`code/sofia/game/g_sofia_ballistics.*`, `g_sofia_ballistics_math.h`):** Server-side only; active when `g_realism.integer != 0 && g_sofiaBallistics.integer != 0`. Falls back cleanly to stock hitscan when disabled.

### 4.2 Required Engine Hooks
- `[idTech3]` `code/game/g_main.c`: `G_SofiaBallistics_Init()` in `G_InitGame()`, `G_SofiaBallistics_Tick()` in `G_RunFrame()`.
- `[idTech3]` `code/game/g_weapon.c`: `G_SofiaBallistics_Fire(ent, muzzleTrace, end, spread, damage)` in `Bullet_Fire_Extended()` / `Bullet_Fire()`.
- `[OpenMoHAA]` Hook into `Weapon::Fire()` / `Projectile` tick.

### 4.3 Data & Wire Formats
- `sofiaBallisticProfile_t` (`g_sofia_ballistics_math.h`): `isBallistic`, `muzzleSpeed`, `gravityScale`, `dragCoeff`, `maxLifeSec`, `zeroDist`, `isSubsonic`, `pelletCount`, `spreadScale`, `minDamageRatio`.
- Per-weapon table (`SofiaBallistics_GetWeaponProfile`) maps 25+ weapons (`SOFIA_BALLISTIC_LUGER` through `SOFIA_BALLISTIC_VENOM`) to sub-stepped gravity, drag, surface-flag penetration, shallow-angle ricochet, and distance falloff.

### 4.4 Porting Order & Failure Modes
1. Copy `g_sofia_ballistics.{h,c}` and `g_sofia_ballistics_math.h`.
2. Map engine weapon IDs in `G_SofiaBallistics_MapWeapon()`.
3. Wire `Init`, `Tick`, and `Fire` hooks.
- **Failure Modes:** Forgetting `g_realism 1` gate or missing `G_SofiaBallistics_Tick()` leaves projectiles frozen in mid-air.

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

### 5.3 Data & Wire Formats
- **Stealth & Acoustic Pathing:** Lightgrid + crouch visibility scaling, gradual suspicion, LKP belief/decay (`ai_sofia_belief.h`), BSP acoustic path attenuation (`g_sofia_acoustic_path_math.h`).
- **Tactical Stack:** Utility scorer (`ai_sofia_utility.h`), room-level portal/doorway planner (`ai_sofia_planner.h`: `PLAN_PIN_AND_FLANK`, `PLAN_FALLBACK_REGROUP`), 1D AI Director (`ai_sofia_director.h`: `BUILD_UP`/`PEAK`/`RELAX`), OCC-inspired morale (`ai_sofia_morale.h`: `STEADY`/`SHAKEN`/`BROKEN`), callouts (`g_sofiaAiCallouts`), hardcore tiers (`g_sofiaAiHardcore 0..4`).
- **Survival Deadlock Guard (`code/game/ai_cast_survival.c`):** `AICast_SurvivalCountAliveEnemies()` enforces the invariant `waveKillCount + activeAliveEnemies < killCountRequirement`, preventing unspawned/unlinked/dead entities from stalling the final enemy spawn.

#### Deterministic Runtime AI vs. Optional Offline/Evaluation Methods
For future engines, keep the **runtime** AI strictly deterministic and authored, and treat heavier methodologies as **optional offline/evaluation** tools:
- **Deterministic Runtime (Shipped):** Utility scoring, LKP belief, portal planner, 1D Director, OCC morale, and `g_sofiaDynamicScripting` (`[0.5, 2.0]` weight adaptation).
- **Optional Offline / Future-Engine Extensions:** Behavior Trees or HTN authoring for complex scripted encounters, offline player modeling, and automated simulation playtesting—fed by `sofia_ai_telemetry.jsonl` (`g_sofiaAiTelemetry 1`) without adding runtime nondeterminism or frame-time spikes.

### 5.4 Porting Order & Failure Modes
1. Port `AICast_SurvivalCountAliveEnemies()` deadlock fix first if porting Survival mode.
2. Port `g_sofia_stealth.*` + `g_sofia_acoustic_path_math.h`.
3. Port `g_sofia_ai.*` + `ai_sofia_*.h` into `[OpenMoHAA]` `Actor` think loop or `[idTech3]` `ai_cast_*`.

### 5.5 Verification & Rollback
- **Unit Tests:** `tests/test_sofia_ai.c`, `test_sofia_ai_tactics.c`, `test_sofia_ai_wave2.c`, `test_sofia_ai_full.c`, `test_sofia_acoustic_path.c`, `test_sofia_stealth.c`, `test_sofia_survival_and_squad.c`.
- **Rollback:** `g_sofiaAI 0`, `g_sofiaStealth 0`, `g_sofiaDirector 0`, `g_sofiaMorale 0`, `g_sofiaRoomPlanner 0`.

---

## 6. Overlays & Discord RPC

### 6.1 Contract & Boundaries
- **Overlays (`g_sofia_overlay.c` -> `cg_sofia_overlay.c`):** Server collects world-space candidates (`SOFIA_PRIO_OBJECTIVE`..`TREASURE`); client projects them with distance, `FocusOnly`, `Offscreen` edge-clamped dots, and optional `LOS` world trace.
- **Discord RPC (`cl_sofia_discord.c`, `g_sofia_rpc_state.c`):** Dedicated `pthread` / Win32 worker thread; main thread never blocks on socket connect/write. Game-side `cl_sofiaRpcState` emission lives in `g_sofia_rpc_state.{h,c}` (guarded by `USE_SOFIA_DISCORD`), independent of `g_sofia_overlay.c`, and RTCW-specific map/weapon display tables are isolated in `cl_sofia_discord_tables_rtcw.h`.

### 6.2 Required Engine Hooks
- `[idTech3]` `G_SofiaOverlayInit()`, `G_SendSofiaMarkers()` in `game/` (plus `G_SofiaRpcState_Init()`, `G_SofiaRpcState_OnCampaignKill()`, `G_SofiaRpcState_Update()` in `g_sofia_rpc_state.c`); `CG_ParseSofiaMarkers()`, `CG_DrawSofiaOverlay()` in `cgame/`.
- `[idTech3]` `CL_SofiaDiscordInit()`, `CL_SofiaDiscordTick()`, `CL_SofiaDiscordShutdown()` in `code/client/cl_main.c`.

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

## 7. Build, PGO & Steam Packaging (`build.sh`)

### 7.1 Contract & Boundaries
- **Containerized Toolchain (`[Adapter]`):** [build.sh](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/build.sh) runs inside Fedora Distrobox (`REALRTCW_DISTROBOX=fedora`) using `gcc`/`clang`, `mold` (`-fuse-ld=mold`), and `sccache`.
- **Static Dependencies (`.deps/`):** `mimalloc` v3.7.2 (`-Wl,--whole-archive libmimalloc.a -Wl,--no-whole-archive`) + `zlib-ng` (`libz.a`).

### 7.2 Required Engine Hooks & CLI Flags
- **2-Pass PGO (default on):** Instrumented build (`-fprofile-generate`) -> 60s `escape1` training (`+set sofia_profiler 0`) -> profile-use rebuild (`-fprofile-use -fprofile-correction` for GCC, `llvm-profdata merge` for Clang). Use `--no-pgo` for ~5s incremental builds.
- **CLI Flags:** `--no-pgo`, `--pgo`, `--clang` (`-flto=thin`), `--portable` (`-march=x86-64-v3`), `--clean`, `--no-stage`, `--test`, `--sanitizers` (ASan + UBSan), `--compile-db` (`bear`), `--tidy` (`clang-tidy`), `--format-check` (`.clang-format`), `-v`/`--verbose`.

### 7.3 Data & Wire Formats (Steam Staging)
- Stages `launcher` (`code/steamshim/launcher/steamshim_parent_linux.c`), `RealRTCW.x86_64`, `renderer_sp_vulkan_x86_64.so`, `renderer_sp_opengl1_x86_64.so`, and game `.so`s into `REALRTCW_INSTALL_DIR`.
- Bundles non-system shared libs into `lib/` (including `libopenal.so.1`, preserving `libsteam_api.so`), patches `DT_RPATH` to `$ORIGIN/lib` via `patchelf --force-rpath --set-rpath '$ORIGIN/lib'`, and runs host-side `ldd` portability checks.
- Steam Launch Options: `./launcher # %command%`.

### 7.4 Porting Order & Failure Modes
1. Set up `mold` + `sccache` + `--no-pgo` build.
2. Add static `mimalloc` + `zlib-ng`.
3. Add 2-pass PGO + Steamshim `launcher` + `patchelf` `$ORIGIN/lib` + `ldd` verification.

### 7.5 Verification & Rollback
- Run `./build.sh --no-pgo --test --sanitizers`, `./build.sh --tidy`, `./build.sh --format-check`.
- **Rollback:** `--no-pgo`, `--no-stage`, or `--portable` for distribution builds.

---

## 8. Master Porting Checklists

- [ ] **Tier 1 (Core & Input):** `Sys_Microseconds()`, `com_microFramePacing 1`, SDL3 raw mouse coalescing + `mouseFracX/Y`, `Com_AutoHunkMegs` (`size_t`), raised limits, `fs_pk3Cache 1`, `sys_sofia_asyncio`, `cvar_sofia_manifest.h`, `sofia_profiler`.
- [ ] **Tier 2 (Build & QA):** `mold` + `sccache`, static `mimalloc`/`zlib-ng`, `--test` + `--sanitizers` passing, 2-pass PGO, `patchelf` `$ORIGIN/lib` + `ldd` clean.
- [ ] **Tier 3 (Renderer):** Dynamic SDL3 Vulkan + `opengl1` fallback, `embed_shaders.py`, `vkpipelines.bin`, `r_hdr 1`, `r_dlightMode 2`, `r_softParticles 1`, `r_mipLodBias -0.35`, WIP features gated off.
- [ ] **Tier 4 (Audio):** `snd_sofia_*` + `snd_sofia_worker` + `CM_RayTraceReadOnly`, `s_sofiaResampler 2`, `s_sofiaLoopPhaseLock 1`, `s_sofiaHotplug 1`.
- [ ] **Tier 5 (Gameplay & RPC):** `g_sofia_ballistics`, `g_sofia_stealth` + `g_sofia_ai` + Survival deadlock fix, `g_sofia_overlay`/`cg_sofia_overlay`, `cl_sofia_discord`.
