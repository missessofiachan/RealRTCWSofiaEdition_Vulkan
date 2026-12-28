# Sofia Edition Master Porting Guide (id Tech 3 & OpenMoHAA)

This guide documents every major subsystem in **RealRTCW Sofia Edition**, with exact file paths, real code examples, pitfalls we solved, and practical notes for porting them into another id Tech 3 engine such as **OpenMoHAA** (Open Medal of Honor).

---

## 1. Recommended Porting Order

| Tier | Subsystem | Effort | Impact | Key Files |
| :--- | :--- | :--- | :--- | :--- |
| **1** | Microsecond Frame Pacing & Raw SDL3 Mouse | ~1 hour | Huge feel & 144/240 Hz accuracy | `code/qcommon/common.c`, `code/sys/sys_unix.c`, `code/sdl/sdl_input.c` |
| **1** | Auto Hunk, Raised Limits, Shared Configs | ~2 hours | Eliminates crashes & mod-switch resets | `code/qcommon/common.c`, `code/qcommon/files.c`, `code/qcommon/cvar.c` |
| **2** | `build.sh` Toolchain (`mimalloc`, `mold`, PGO) | ~2 hours | Fast builds, zero-dependency Linux staging | `build.sh`, `code/sofia/qcommon/sofia_profiler.*` |
| **3** | OpenAL Soft EFX Audio & Acoustics | ~1 day | 5-ray occlusion + 14-ray EAXREVERB | `code/sofia/client/snd_sofia_*`, `code/qcommon/cm_patch.c` |
| **4** | Vulkan Renderer (`renderer_vk`) | ~3-5 days | Modern GPU-driven pipeline + HDR/dlights | `code/renderer_vk/`, `code/sdl/sdl_vkimp.c`, `code/renderercommon/` |
| **5** | Gameplay (Ballistics, AI, Stealth, Overlays, Discord) | ~2-4 days | Tactical combat, waypoints, Rich Presence | `code/sofia/game/`, `code/sofia/cgame/`, `code/sofia/client/` |

---

## 2. Tier 1: Engine, Timing & Raw SDL3 Input (Drop-In C)

### 2.1 Microsecond Frame Pacing (`com_microFramePacing 1`)
Stock id Tech 3 / ioq3 computes `minMsec = 1000 / com_maxfps->integer` using integer milliseconds. On a **144 Hz** monitor, `1000 / 144 = 6 ms`, which actually caps the game at **166.7 FPS** and causes frame-pacing judder. Same for 120 Hz (125 FPS) and 240 Hz (250 FPS).

**Files:**
- Declaration: [code/qcommon/qcommon.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/qcommon/qcommon.h#L1150-L1151)
- Unix timer: [code/sys/sys_unix.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sys/sys_unix.c#L306-L312)
- Windows timer: [code/sys/sys_win32.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sys/sys_win32.c#L302-L312)
- Frame loop: [code/qcommon/common.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/qcommon/common.c#L2850-L2894)

```c
// code/sys/sys_unix.c
int64_t Sys_Microseconds(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000LL + (int64_t)(ts.tv_nsec / 1000L);
}
```

```c
// code/qcommon/common.c (inside Com_Frame)
if (targetFps > 0)
{
    static int64_t lastFrameUsec = 0;
    int64_t targetUsec = 1000000LL / (int64_t)targetFps;
    int64_t now = Sys_Microseconds();

    // Prevent burst catch-up after map loads or pauses
    if (lastFrameUsec == 0 || now - lastFrameUsec > targetUsec * 2)
        lastFrameUsec = now;

    int64_t nextFrameUsec = lastFrameUsec + targetUsec;
    while (now < nextFrameUsec)
    {
        if (com_sv_running->integer)
            SV_SendQueuedPackets();

        int64_t remainUsec = nextFrameUsec - now;
        if (!com_busyWait->integer && remainUsec > 2000)
            NET_Sleep((int)((remainUsec - 1500) / 1000));
        else
            NET_Sleep(0);

        now = Sys_Microseconds();
    }
    lastFrameUsec = nextFrameUsec;
    goto frame_paced;
}
```

**OpenMoHAA note:** OpenMoHAA's `Com_Frame()` in `code/qcommon/common.c` has the exact same `minMsec = 1000 / com_maxfps->integer` loop. Drop `Sys_Microseconds()` into `sys_unix.c`/`sys_win32.c` and replace the wait block directly.

---

### 2.2 Raw SDL3 Mouse Input (Sub-Pixel Accumulation + Coalescing)
In SDL3, `e.motion.xrel` and `e.motion.yrel` are **`float`**, not `int`. Passing them directly to `Com_QueueEvent(..., SE_MOUSE, e.motion.xrel, e.motion.yrel, ...)` truncates fractional counts toward zero, dropping slow micro-aiming on Wayland/libinput and high-DPI mice.

**File:** [code/sdl/sdl_input.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sdl/sdl_input.c#L345-L410) and [code/sdl/sdl_input.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sdl/sdl_input.c#L1000-L1105)

1. Set the raw relative mouse hint in `IN_Init()`:
   ```c
   SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "0");
   ```
2. Accumulate `float` deltas across all `SDL_EVENT_MOUSE_MOTION` events per `IN_ProcessEvents()` pump, carry fractional remainders (`mouseFracX`, `mouseFracY`), and emit **one** coalesced `SE_MOUSE` event per frame:
   ```c
   if (mouseActive && (mouseDeltaX != 0.0f || mouseDeltaY != 0.0f))
   {
       float totalX = mouseDeltaX + mouseFracX;
       float totalY = mouseDeltaY + mouseFracY;
       int   dx     = (int)totalX;
       int   dy     = (int)totalY;

       mouseFracX = totalX - (float)dx;
       mouseFracY = totalY - (float)dy;
       if (dx || dy)
           Com_QueueEvent(in_eventTime, SE_MOUSE, dx, dy, 0, NULL);
   }
   ```
3. Reset `mouseFracX = mouseFracY = 0.0f` in `IN_ActivateMouse()` and `IN_DeactivateMouse()`.

**OpenMoHAA note:** OpenMoHAA uses SDL2/SDL3 in `code/sdl/sdl_input.c`. Coalescing + fractional accumulation works identically in both SDL2 (if `xrel` is integer, coalescing still prevents 8000 Hz event-queue overflow) and SDL3.

---

### 2.3 Auto-Sized Hunk, `pk3cache.dat`, Shared Configs & Savegame Fixes
- **Auto-sized `com_hunkMegs`:** `Com_AutoHunkMegs()` in [code/qcommon/common.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/qcommon/common.c) auto-sizes `com_hunkMegs 0` up to 2048 MB from system RAM using `size_t s_hunkTotal` (prevents 32-bit overflow).
- **FNV-1a `pk3cache.dat` (`fs_pk3Cache 1`):** [code/qcommon/files.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/qcommon/files.c) caches `.pk3` directory headers and raises file/hash/CVar limits for 15,000+ file modpacks.
- **Auto-generated `sofia_cvars.cfg` + shared mod configs:** [code/sofia/qcommon/cvar_sofia_manifest.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/qcommon/cvar_sofia_manifest.h) is the single source of truth for all Sofia CVar defaults and inline comments.
- **Savegame loading fix:** [code/server/sv_ccmds.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/server/sv_ccmds.c#L526-L600) fixes `SV_LoadGame_f()` so `g_gametype 0` (`GT_NONE` on startup/mod switch) falls back to `spmap`/`spdevmap`, and `lastcheckpoint` is allowed when `!com_sv_running->integer` (from the main menu).

---

## 3. Tier 2: Linux Build Pipeline & Profiler

**Files:**
- Build script: [build.sh](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/build.sh)
- Profiler: [code/sofia/qcommon/sofia_profiler.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/qcommon/sofia_profiler.h)

Key techniques in `build.sh` that translate directly to OpenMoHAA's CMake build:
- **Containerized toolchain:** Runs inside a Fedora Distrobox (`REALRTCW_DISTROBOX=fedora`) with `gcc`/`clang`, `-march=native -flto=auto`, **`mold`** (`-fuse-ld=mold`), and **`sccache`**.
- **Static `mimalloc` v3.7.2 + `zlib-ng`:** Built once into `.deps/` and linked via `-Wl,--whole-archive libmimalloc.a -Wl,--no-whole-archive`.
- **2-pass PGO:** Compiles an instrumented binary, runs a 60s automated `escape1` training pass, and rebuilds with profile data (`--no-pgo` skips for ~5s incremental builds).
- **Portable Steam staging:** Bundles shared libraries into `lib/`, patches `DT_RPATH` to `$ORIGIN/lib`, and runs a host-side `ldd` verification pass.

---

## 4. Tier 3: Vulkan Renderer (`code/renderer_vk/`)

**Core Files:**
- Vulkan backend: [code/renderer_vk/vulkan/vk.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/renderer_vk/vulkan/vk.c), [code/renderer_vk/vulkan/vk.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/renderer_vk/vulkan/vk.h)
- SDL3 Vulkan window/surface: [code/sdl/sdl_vkimp.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sdl/sdl_vkimp.c)
- Decoupled common code: `code/renderercommon/`
- GLSL shaders & SPIR-V embedder: [code/renderer_vk/glsl/embed_shaders.py](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/renderer_vk/glsl/embed_shaders.py)

### 4.1 Architecture Highlights
- **Zero `-lvulkan` hard link:** Loaded dynamically via `SDL_Vulkan_LoadLibrary()` + `SDL_WINDOW_VULKAN` + Wayland HiDPI `SDL_GetWindowSizeInPixels()`, with `renderer_sp_opengl1_x86_64.so` coexisting as automatic fallback.
- **GPU-driven pipeline:** Reversed-Z depth buffer, compute-shader world culling (`world_cull.comp`), indirect draws, bindless 2D/3D batching, GPU MD3/MDC interpolation (`tr3d_md3.vert.glsl`), GPU `MDS` skeletal skinning (`tr3d_skin.vert.glsl`), instanced foliage, and disk pipeline cache (`vkpipelines.bin`).
- **16-bit HDR (`r_hdr 1`) + 8-bit dithering** in `gamma.frag.glsl`.
- **Per-pixel radial HDR dynamic lights (`r_dlightMode 2`)** across world geometry (`tr3d_lm_dlight.frag.glsl`) and models/weapons (`tr3d_model_dlight.frag.glsl`).
- **Negative mipmap LOD bias (`r_mipLodBias -0.35`)** in `VK_CreateMipSampler()` with automatic `-log2(r_scale)` adjustment and live reload in [tr_cmds.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/renderer_vk/tr_cmds.c#L478-L488).

### 4.2 Critical Pitfalls We Solved (Save Yourself Hours!)
1. **`r_scale` quarter-screen bug:** `VKimp_EndFrame()` must track window dimensions separately from `glConfig.vidWidth` / `glConfig.vidHeight` so it doesn't overwrite the `r_scale`-scaled render resolution every frame.
2. **Decals & `r_softParticles 1`:** Soft-particle depth fading must exclude `polygonOffset` and `SS_DECAL` surfaces (`VK_SoftParticleMode()`), otherwise bullet holes and blood splats fade to 0% alpha against the wall they sit on!
3. **`VK_VERTS_MD3_DLIGHT` vertex-attribute binding:** When adding a new `vertexSource` enum in `VK_CreateScenePipelineVariant()`, make sure it is included in **both** the shader-stage selection **and** the vertex-attribute binding `if/else` chain (`vk.c:6028`), or models near dlights will read garbage vertex streams.
4. **Scriptless `.shadow` model decals:** In `R_LoadModelShadow()` ([tr_model.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/renderer_vk/tr_model.c#L131-L152)), if a `.shadow` file references a raw texture without a `.shader` script, synthesize `polygonOffset` + `SS_DECAL` + `GLS_SRCBLEND_ZERO | GLS_DSTBLEND_ONE_MINUS_SRC_COLOR` so it doesn't render as opaque black z-fighting triangles.

**OpenMoHAA note:** OpenMoHAA uses `TIKI` / `SKB` / `SKD` skeletal models instead of `MDS`/`MDM`, and `renderercommon` is structured similarly to ioq3. Port `sdl_vkimp.c` + `renderer_vk` as a separate `renderer_vulkan` shared library first (keeping OpenMoHAA's GL renderer intact), then map `SKD` bone matrices into `vk.boneSet` (`tr3d_skin.vert.glsl`).

---

## 5. Tier 4: OpenAL Soft EFX Audio & Acoustics

For the full deep-dive on the 5-ray EFX occlusion, 14-ray geometry-driven EAXREVERB, HRTF, air absorption, doorway diffraction, `ALC_OUTPUT_LIMITER_SOFT`, blast ducking, and the off-thread `CM_RayTraceReadOnly` worker (`code/qcommon/cm_patch.c`), see:
- [docs/AUDIO_BALLISTICS_AI_PORTING_GUIDE.md](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/docs/AUDIO_BALLISTICS_AI_PORTING_GUIDE.md)

**OpenMoHAA note:** OpenMoHAA already uses OpenAL Soft (`code/client/snd_openal.c`). You can drop in `snd_sofia_acoustics.c`, `snd_sofia_occlusion.c`, `snd_sofia_reverb.c`, and `snd_sofia_worker.c` almost verbatim, hooking `CM_RayTraceReadOnly()` to OpenMoHAA's `CM_BoxTrace`.

---

## 6. Tier 5: Gameplay Subsystems (Ballistics, AI, Stealth, Overlays, Discord)

- **Small-Arms Ballistics (`g_sofiaBallistics 1`):** [code/sofia/game/g_sofia_ballistics.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/game/g_sofia_ballistics.c) — sub-stepped physical projectiles with gravity drop, drag, surface-flag material penetration, and shallow-angle ricochet.
- **Tactical AI & Stealth:** `code/sofia/game/g_sofia_ai*`, `ai_sofia_*`, `g_sofia_stealth*` — utility-scored action selection, LKP memory, room-level portal planner, 1D AI Director, squad morale, and acoustic path hearing (`g_sofia_acoustic_path_math.h`).
- **World-Space Overlays:** `g_sofia_overlay.c` / `cg_sofia_overlay.c` — secret, treasure, nav, and objective waypoints.
- **Off-Thread Discord Rich Presence:** [code/sofia/client/cl_sofia_discord.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/client/cl_sofia_discord.c) — zero-stall background Unix/Windows pipe IPC.

**OpenMoHAA note:** OpenMoHAA's `fgame` and `cgame` are C++ (`Actor`, `Sentient`, `Weapon`), whereas RealRTCW is C (`gentity_t`, `aicast_t`). Port **Ballistics** (`G_FireBullet` -> OpenMoHAA `Projectile`/`Weapon::Fire`) and **Discord RPC** (`cl_sofia_discord.c` in client) first; adapt the AI/stealth utility scoring into OpenMoHAA's `Actor` think loop afterward.
