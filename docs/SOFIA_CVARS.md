# Sofia Edition — Console Variables (CVars)

Open the in-game console (`~`) and use `/seta` so settings are saved permanently to `wolfconfig.cfg` (and auto-documented in `sofia_cvars.cfg`).
This file lists **only** the live CVars active on the `vulkan-restart` branch.

---

## World-Space Overlay (Secret / Treasure / Nav / Objective Finder)

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `cg_sofiaTreasureOverlay` | `0` | `0` / `1` | Shows **GOLD** waypoints (`<dist>m`) for uncollected treasures (`IT_TREASURE`). |
| `cg_sofiaSecretOverlay` | `0` | `0` / `1` | Shows **SECRET** waypoints (`<dist>m`) for unfound secrets; disappears when triggered. |
| `cg_sofiaNavOverlay` | `0` | `0` / `1` | Shows **ENTRY** (green) and **EXIT** (orange) waypoints. |
| `cg_sofiaObjectiveOverlay` | `0` | `0` / `1` | Shows **OBJECTIVE** (violet) waypoints. |
| `cg_sofiaOverlayAlpha` | `1.0` | `0.1` – `1.5` | Global opacity multiplier for the Sofia overlay. |
| `cg_sofiaOverlayScale` | `1.0` | `0.5` – `2.5` | Global size multiplier for the Sofia overlay. |
| `cg_sofiaOverlayMaxDist` | `0` | `0`+ (meters) | Max overlay distance in meters (`0` = unlimited). |
| `cg_sofiaOverlayShowDist` | `1` | `0` / `1` | Show distance in meters on the overlay pill. |
| `cg_sofiaOverlayFocusOnly` | `1` | `0` / `1` | `1`: crosshair-focused pill only, `0`: all on-screen markers. |
| `cg_sofiaOverlayOffscreen` | `1` | `0` / `1` | Show edge-clamped dots for off-screen markers. |
| `cg_sofiaOverlayLOS` | `0` | `0` / `1` | Hide markers occluded by world geometry. |

```text
/seta cg_sofiaTreasureOverlay 1
/seta cg_sofiaSecretOverlay 1
/seta cg_sofiaNavOverlay 1
/seta cg_sofiaObjectiveOverlay 1
```

---

## OpenAL EFX Sound Occlusion, Reverb & Acoustics

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `s_sofiaOcclusion` | `1` | `0` / `1` | Real-time 5-ray OpenAL EFX low-pass sound occlusion through walls and doors. |
| `s_sofiaOcclusionStrength` | `0.25` | `0.0` – `1.5` | Scales low-pass and gain attenuation intensity. |
| `s_sofiaOcclusionDoors` | `1` | `0` = world BSP only, `1` = include `SOLID_BMODEL` doors | Traces dynamic `SOLID_BMODEL` doors/elevators from the client snapshot. |
| `s_sofiaHRTF` | `1` | `0` = off, `1` = request `ALC_HRTF_SOFT` | Requests OpenAL Soft HRTF binaural spatialization on context creation (`snd_restart` to apply). |
| `s_sofiaOcclusionDebug` | `0` | `0` / `1` | Prints active occluded source count, average occlusion, and cached bmodels. |
| `s_sofiaReverb` | `1` | `0` / `1` | Continuous 14-ray geometry-driven OpenAL EFX reverb. |
| `s_sofiaReverbStrength` | `1.0` | `0.0` – `1.5` | Scales wet reverb gain without altering decay time or HF damping. |
| `s_sofiaReverbDebug` | `0` | `0` / `1` | Prints `skyRatio`, `roomSize`, `absorption`, `decayTime`, and wet `gain`. |
| `s_sofiaAirAbsorption` | `1` | `0` / `1` | Distance-based high-frequency air absorption (`300u`–`2000u`). |
| `s_sofiaDiffraction` | `1` | `0` / `1` | Virtual doorway/corner source bending from the 5-ray occlusion bundle. |
| `s_sofiaMicroVar` | `1` | `0.0` – `1.5` | Anti-repetition pitch & gain micro-variation (voices/music/loops locked). |
| `s_sofiaSourceRadius` | `1` | `0` / `1` | Volumetric `AL_SOFT_source_radius` sizing on ambient loops and blasts. |
| `s_sofiaLimiter` | `1` | `0` / `1` | Enables `ALC_OUTPUT_LIMITER_SOFT` soft output limiting (`snd_restart` to apply). |
| `s_sofiaBlastDuck` | `1` | `0.0` – `1.5` | Brief blast concussion ducking and HF dip on nearby explosions. |

```text
/seta s_sofiaOcclusion 1
/seta s_sofiaOcclusionStrength 0.25
/seta s_sofiaOcclusionDoors 1
/seta s_sofiaHRTF 1
/seta s_sofiaOcclusionDebug 0
/seta s_sofiaReverb 1
/seta s_sofiaReverbStrength 1.0
/seta s_sofiaReverbDebug 0
/seta s_sofiaAirAbsorption 1
/seta s_sofiaDiffraction 1
/seta s_sofiaMicroVar 1
/seta s_sofiaSourceRadius 1
/seta s_sofiaLimiter 1
/seta s_sofiaBlastDuck 1
```

---

## Ballistics, Tactical AI & Stealth

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `g_sofiaBallistics` | `1` | `0` / `1` | Sub-stepped physical small-arms ballistics (gravity, drag, penetration, ricochet; requires `g_realism 1`). |
| `g_sofiaStealth` | `1` | `0` / `1` | Gradual suspicion, light/crouch visibility, BSP acoustic path hearing, LKP decay. |
| `g_sofiaAI` | `1` | `0` / `1` | Tactical AI (suppression/pinning, 2s radio alert delay, friendly-fire hold, utility scorer). |
| `g_sofiaAiHardcore` | `4` | `0` = standard, `1` = Hardened, `2` = Brutal, `3` = Elite, `4` = Nightmare | AI difficulty multiplier: tightens accuracy (`0.78x`–`0.45x`), speeds up reactions, resists suppression, widens stealth hearing (`1.30x`–`1.85x`). |
| `g_sofiaAiCallouts` | `1` | `0` / `1` | Audible contextual squad voice barks on tactic transitions with per-NPC and squad-wide cooldowns. |
| `g_sofiaDynamicScripting` | `1` | `0` / `1` | Online playbook weight adaptation (`[0.5, 2.0]`) feeding into the Utility Scorer. |
| `g_sofiaDirector` | `-1` | `-1` = auto (Survival on, Campaign off), `0` = off, `1` = on | 1D AI Director (`BUILD_UP` / `PEAK` / `RELAX`) pacing scalar. |
| `g_sofiaMorale` | `1` | `0` / `1` | OCC-inspired affective appraisal & squad morale (`STEADY` / `SHAKEN` / `BROKEN`). |
| `g_sofiaRoomPlanner` | `1` | `0` / `1` | Room-level symbolic portal/doorway squad planner (`PLAN_PIN_AND_FLANK`, `PLAN_FALLBACK_REGROUP`). |
| `g_sofiaAiTelemetry` | `0` | `0` / `1` | Opt-in JSONL combat analytics ring buffer written to `sofia_ai_telemetry.jsonl`. |
| `g_sofiaSurvivalHunt` | `0` | `0` / `1` | Survival hide-and-seek: guards sweep LKP & map instead of omnisciently tracking you. |
| `g_sofiaExemptBosses` | `0` | `0` / `1` | Exempts bosses & super-soldiers from human tactical AI overrides. |

```text
/seta g_sofiaBallistics 1
/seta g_sofiaStealth 1
/seta g_sofiaAI 1
/seta g_sofiaAiHardcore 4
/seta g_sofiaAiCallouts 1
/seta g_sofiaDynamicScripting 1
/seta g_sofiaDirector -1
/seta g_sofiaMorale 1
/seta g_sofiaRoomPlanner 1
/seta g_sofiaAiTelemetry 0
/seta g_sofiaSurvivalHunt 0
/seta g_sofiaExemptBosses 0
```

---

## Blood FX (`cg_sofiaBlood`)

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `cg_sofiaBlood` | `1` | `0` / `1` | Weapon-tier blood splatters, high-drag mist, drips & corpse blood pools. |
| `cg_sofiaBloodScale` | `1.0` | `0.25`–`3.0` | Blood splatter decal and hit-mist size multiplier. |
| `cg_sofiaBloodFootprints` | `1` | `0` / `1` | (WIP) Restrained WWII blood footprints when stepping in fresh corpse blood pools. |
| `cg_sofiaBloodPoolChance` | `2.0` | `0.0`–`2.0` | Corpse blood pool spawn probability multiplier (`0` = off, `2.0` = always). |
| `cg_sofiaBloodDecalChance` | `2.0` | `0.0`–`2.0` | Wall/floor blood decal spawn probability multiplier (`0` = off, `2.0` = always). |
| `cg_sofiaBloodLens` | `1` | `0` / `1` | Restrained CQB peripheral non-circular droplet lens flecks (suppressed while zoomed). |
| `cg_sofiaBloodLensTime` | `1.8` | `0.4`–`6.0` | Camera-lens blood fleck fade duration in seconds. |

```text
/seta cg_sofiaBlood 1
/seta cg_sofiaBloodScale 1.0
/seta cg_sofiaBloodFootprints 1
/seta cg_sofiaBloodPoolChance 2.0
/seta cg_sofiaBloodDecalChance 2.0
/seta cg_sofiaBloodLens 1
/seta cg_sofiaBloodLensTime 1.8
```

---

## Discord Rich Presence

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `cl_sofiaDiscordRPC` | `1` | `0` / `1` | Off-thread Discord Rich Presence (level name, Survival wave, HP%, weapon, secrets, gold). |
| `cl_sofiaRpcState` | `"MENU"` | Read-only / internal | Current Rich Presence state string. |

```text
/seta cl_sofiaDiscordRPC 1
```

---

## Engine, PK3 Cache & Hunk

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `fs_pk3Cache` | `1` | `0` / `1` | Disk cache (`pk3cache.dat`) for `.pk3` central-directory metadata and FNV-1a checksums. |
| `com_hunkMegs` | `0` | `0` = auto-size from RAM, or MB | Auto-sizes hunk up to `2048` MB based on system RAM (`CVAR_LATCH`). |

---

## Renderer (Vulkan / OpenGL1) & Profiler

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `cl_renderer` | `"vulkan"` | `"vulkan"` / `"opengl1"` | Active renderer backend (`vid_restart` to switch; falls back to `"opengl1"` if Vulkan fails to load). |
| `r_softParticles` | `1` | `0` / `1` | Depth-faded soft particles for smoke, fire, and explosions in Vulkan (`tr3d_soft*.frag`). |
| `r_sofiaSoftParticleRange` | `24.0` | `4.0`–`128.0` | Soft particle linear depth fade distance in world units (Vulkan). |
| `r_ext_multisample` | `0` | `0`, `2`, `4`, `8` | Hardware MSAA sample count on Vulkan scene target (`CVAR_ARCHIVE \| CVAR_LATCH`; controlled by Graphics menu). |
| `r_scale` | `1` | `0.2` – `4.0` | Vulkan internal 3D render resolution scale factor (`CVAR_ARCHIVE \| CVAR_LATCH`). |
| `r_vkSharpen` | `0.25` | `0.0` – `1.0` | Contrast Adaptive Sharpening (CAS) strength in the Vulkan gamma pass (`CVAR_ARCHIVE`). |
| `r_hdr` | `1` | `0` / `1` | 16-bit float (`R16G16B16A16_SFLOAT`) HDR offscreen scene target in Vulkan (`CVAR_ARCHIVE \| CVAR_LATCH`). |
| `r_bloom` | `1` | `0` / `1` | Native Vulkan quarter-res bloom post-processing (`CVAR_ARCHIVE`). |
| `r_bloom_threshold` | `0.95` | `0.1` – `4.0` | Brightness threshold for Vulkan bloom extraction (`CVAR_ARCHIVE`). |
| `r_bloom_intensity` | `0.25` | `0.0` – `2.0` | Vulkan bloom composite intensity (`CVAR_ARCHIVE`). |
| `r_dlightMode` | `2` | `0` / `1` / `2` | `0` = classic per-vertex box dlights, `1` = smooth per-pixel radial HDR world dlights, `2` = world + `MDS`/`MD3`/`MDC` models & weapons (`CVAR_ARCHIVE`). |
| `r_rtShadows` | `0` | `0` / `1` / `2` | `0` = off, `1` = 1-ray crisp hardware ray-traced dynamic light shadows, `2` = 4-ray soft penumbra RT shadows via `VK_KHR_ray_query` (`CVAR_ARCHIVE`). |
| `cg_shadows` | `1` | `0` - `3` | `0` = off, `1` = blob, `2` = stencil shadow volumes for `MDS` NPCs & `MD3`/`MDC` props, `3` = projection shadows (`CVAR_ARCHIVE`). |
| `r_ssao` | `0` | `0` - `3` | `0` = off, `1` = low (quarter-res, 8 taps), `2` = med (half-res, 12 taps), `3` = high (full-res, 16 taps) SSAO (`CVAR_ARCHIVE`, `vid_restart` between 1/2/3). |
| `r_ssao_intensity` | `1.0` | `0.0` - `2.0` | SSAO darkening strength (`CVAR_ARCHIVE`). |
| `r_ssao_radius` | `32.0` | `> 1.0` | SSAO world-space sampling radius in Quake units (`CVAR_ARCHIVE`). |
| `r_vkPipelineCache` | `1` | `0` / `1` / `2` | Disk pipeline cache (`vkpipelines.bin` + `vkpipelinekeys.bin`) to eliminate mid-frame shader/pipeline hitches. |
| `r_vkBindless` | `1` | `0` / `1` | Bindless descriptor indexing for 2D/3D draw batching. |
| `r_vkGpuCull` | `1` | `0` / `1` | Compute-shader (`world_cull.comp`) GPU frustum/PVS culling + indirect draws. |
| `r_vkStaticWorld` | `1` | `0` / `1` | Upload static BSP world geometry to device-local VRAM. |
| `r_vkWorldBatch` | `1` | `0` / `1` | Merge static world draws into indirect batches. |
| `r_vkModelBatch` | `1` | `0` / `1` | Batch dynamic model draws. |
| `r_vkGpuVertex` | `1` | `0` / `1` | GPU-side MD3/MDC vertex interpolation and normal decoding. |
| `r_vkFoliageInstance` | `1` | `0` / `1` | GPU instanced foliage rendering. |
| `sofia_profiler` | `1` | `0` / `1` | Enable default-on CPU, GPU (Vulkan timestamp queries / OpenGL `GL_ARB_timer_query`), memory, and storage profiling (`0` during PGO training). |
| `sofia_profiler_stall_ms` | `16.6` | ms | Frame CPU time threshold above which a stall record is captured and classified. |
| `sofia_profiler_stall_log` | `0` | `0` / `1` | Print immediate `SOFIA_STALL` alerts to the console when a stall occurs. |
| `sofia_profiler_log` | `1` | `0` / `1` | Auto-append `SESSION`, `STALL`, and 10s `SUMMARY` lines to `sofia_perf.log`. |

**Profiler console commands:** `sofia_prof`, `sofia_stalls`, `sofia_prof_files`, `sofia_prof_dump`, `sofia_prof_reset`.

```text
/seta fs_pk3Cache 1
/seta com_hunkMegs 0
/seta sofia_profiler 1
/seta sofia_profiler_stall_ms 16.6
/seta sofia_profiler_stall_log 0
/seta sofia_profiler_log 1
```

---

## Steam Launch Options

Set in **Steam → Properties → General → Launch Options**:
```bash
./launcher # %command%
```
