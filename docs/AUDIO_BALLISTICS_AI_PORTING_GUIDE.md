# Audio, Ballistics, AI & Discord Rich Presence — In-Depth Porting Guide

This guide documents everything implemented in **RealRTCW — Sofia Edition** for **Audio**, **Small-Arms Ballistics**, **AI & Stealth** (including Survival squad/spawn fixes), and **Off-Thread Discord Rich Presence**, so you can cleanly port these four systems into a fresh RealRTCW checkout.

---

## Architecture & Porting Order

All Sofia Edition enhancements are isolated into standalone `code/sofia/` modules connected to upstream engine files via minimal, single-line hooks. Pure mathematical logic is separated into engine-agnostic `*_math.h` headers, enabling host-side unit testing without compiling or linking the full id Tech 3 / RealRTCW game modules.

**Recommended porting order:**
1. **Audio** (`code/sofia/client/snd_sofia_*`) — self-contained in `client/`, zero gameplay dependencies.
2. **Discord Rich Presence** (`code/sofia/client/cl_sofia_discord*`) — self-contained in `client/`, 3 hooks in `cl_main.c`.
3. **Ballistics** (`code/sofia/game/g_sofia_ballistics*`) — self-contained in `game/`, hooks into `g_main.c` and `g_weapon.c`.
4. **AI & Stealth** (`code/sofia/game/g_sofia_ai*`, `ai_sofia_*.h`, `g_sofia_stealth*`, `g_sofia_acoustic_path_math.h`) — lives in `game/`, hooks into `ai_cast*.c`, `g_main.c`, `g_combat.c`, `g_weapon.c`, and `g_cmds.c`.

---

## Part 1: Audio Subsystem

### 1.1 Architecture & Signal Chain
1. **EFX Occlusion (`snd_sofia_occlusion.*`)**:
   - Casts a 5-ray probe bundle from listener to sound source through the BSP (and optionally `SOLID_BMODEL` doors/elevators from the client snapshot).
   - Computes an occlusion factor `[0.0, 1.0]` and drives a per-source `AL_FILTER_LOWPASS` (`AL_LOWPASS_GAIN`, `AL_LOWPASS_GAINHF`) with smooth temporal interpolation.
   - `S_SofiaOcc_Reset()` resets per-slot gains to `1.0f` during `S_AL_ClearSoundBuffer()` without destroying/recreating the 128 OpenAL filter objects.
2. **EFX EAXREVERB (`snd_sofia_reverb.*`)**:
   - Casts 14 rays from the listener to estimate `skyRatio`, `roomSize`, and surface `absorption`, selecting/blending `AL_EFFECT_EAXREVERB` (with `AL_EFFECT_REVERB` fallback) parameters (`decayTime`, `gainHF`, `reflections`, `lateReverb`).
   - Scales per-source auxiliary wet send based on sound role and occlusion.
   - `S_SofiaRev_Reset()` preserves allocated effect/slot/send objects across buffer clears.
3. **Acoustics (`snd_sofia_acoustics.*`)**:
   - **Air Absorption**: Distance-based HF rolloff (`300u`–`2000u`).
   - **Diffraction**: Virtual doorway/corner source bending derived from the 5-ray occlusion bundle.
   - **Micro-Variation**: Anti-repetition pitch & gain jitter (voices, music, and loops locked).
   - **Source Radius**: Volumetric `AL_SOFT_source_radius` sizing on ambient loops and blasts.
   - **Output Limiter & Blast Ducking**: `ALC_OUTPUT_LIMITER_SOFT` context attribute + brief concussion ducking/HF dip on nearby explosions.
4. **Off-Thread Audio Worker (`snd_sofia_worker.*`)**:
   - Lock-free / ring-buffered background worker for offloading heavy audio/codec work.

### 1.2 Files to Copy
```text
code/sofia/client/snd_sofia_occlusion.h
code/sofia/client/snd_sofia_occlusion.c
code/sofia/client/snd_sofia_occlusion_math.h
code/sofia/client/snd_sofia_reverb.h
code/sofia/client/snd_sofia_reverb.c
code/sofia/client/snd_sofia_reverb_math.h
code/sofia/client/snd_sofia_acoustics.h
code/sofia/client/snd_sofia_acoustics.c
code/sofia/client/snd_sofia_acoustics_math.h
code/sofia/client/snd_sofia_worker.h
code/sofia/client/snd_sofia_worker.c
code/sofia/client/snd_sofia_worker_math.h
```

### 1.3 Upstream Hooks (`code/client/snd_openal.c`)
- **Cvar Registration** (`S_AL_Init`):
  - `S_SofiaOcc_RegisterCvars();`
  - `S_SofiaRev_RegisterCvars();`
- **Context Creation** (`S_AL_Init`):
  - `S_SofiaOcc_BuildContextAttrs( alDevice, ctxAttrs, 8 )`
  - `attrCount = S_SofiaAcoustics_AppendContextAttribs( alDevice, ctxAttrs, attrCount, 10 )`
  - After `alcMakeContextCurrent`: `S_SofiaOcc_LogHRTFStatus( alDevice );`
  - After `S_AL_SrcInit()`: `S_SofiaOcc_Init( alDevice, srcCount );`, `S_SofiaRev_Init( alDevice, srcCount );`, `S_SofiaAcoustics_Init( alDevice );`
- **Per-Frame** (`S_AL_Update`):
  - Top of frame: `S_SofiaOcc_BeginFrame( now );`, `S_SofiaAcoustics_Frame( occDt );`, `S_SofiaRev_UpdateEnvironment( lastListenerOrigin, lastListenerInWater, now, occDt );`
  - Handle `S_SofiaRev_CheckDisabledTransition()` and `S_SofiaOcc_CheckDisabledTransition()` by detaching sources / zeroing slot gain.
  - Per active source: `S_SofiaOcc_UpdateSource(...)`, `S_SofiaOcc_GetProbe(...)` → `S_SofiaAcoustics_UpdateSourcePosition(...)`, `S_SofiaAcoustics_ModulateDirect(...)` → `S_SofiaOcc_SetDirectGainHF(...)`, `S_SofiaRev_UpdateSource(...)`.
  - End of frame: `S_SofiaOcc_EndFrame( now );`
- **Source Start / Stop**:
  - Start: `S_SofiaAcoustics_ClassifySound(...)`, `S_SofiaAcoustics_OnSourceStart(...)`, `S_SofiaOcc_OnSourceStart(...)`, `S_SofiaRev_UpdateSource(...)`.
  - Stop/Kill: `S_SofiaAcoustics_OnSourceStop(...)`, `S_SofiaOcc_DetachSource(...)`, `S_SofiaRev_DetachSource(...)`.
- **Buffer Clear & Shutdown**:
  - `S_AL_ClearSoundBuffer()`: `S_SofiaAcoustics_ResetSession();`, `S_SofiaOcc_Reset();`, `S_SofiaRev_Reset();`
  - `S_AL_Shutdown()`: `S_SofiaAcoustics_Shutdown();`, `S_SofiaRev_Shutdown();`, `S_SofiaOcc_Shutdown();`

### 1.4 Audio CVars
| CVar | Default | Description |
| :--- | :---: | :--- |
| `s_sofiaOcclusion` | `1` | 5-ray OpenAL EFX low-pass occlusion through walls and doors. |
| `s_sofiaOcclusionStrength` | `0.25` | Scales low-pass and gain attenuation intensity (`0.0`–`1.5`). |
| `s_sofiaOcclusionDoors` | `1` | Trace dynamic `SOLID_BMODEL` doors/elevators from client snapshot. |
| `s_sofiaHRTF` | `1` | Request `ALC_HRTF_SOFT` binaural spatialization (`snd_restart` to apply). |
| `s_sofiaOcclusionDebug` | `0` | Throttled console stats for occluded sources. |
| `s_sofiaReverb` | `1` | 14-ray geometry-driven OpenAL EFX reverb. |
| `s_sofiaReverbStrength` | `1.0` | Scales wet reverb gain (`0.0`–`1.5`). |
| `s_sofiaReverbDebug` | `0` | Throttled console stats (`skyRatio`, `roomSize`, `absorption`, `decayTime`). |
| `s_sofiaAirAbsorption` | `1` | Distance-based HF air absorption (`300u`–`2000u`). |
| `s_sofiaDiffraction` | `1` | Virtual doorway/corner source bending. |
| `s_sofiaMicroVar` | `1` | Anti-repetition pitch & gain micro-variation. |
| `s_sofiaSourceRadius` | `1` | Volumetric `AL_SOFT_source_radius` sizing. |
| `s_sofiaLimiter` | `1` | `ALC_OUTPUT_LIMITER_SOFT` soft output limiting (`snd_restart` to apply). |
| `s_sofiaBlastDuck` | `1` | Brief blast concussion ducking and HF dip. |

### 1.5 `Makefile` & Unit Tests
Add to `CLIENT_OBJS`:
```makefile
  $(B)/client/snd_sofia_occlusion.o \
  $(B)/client/snd_sofia_reverb.o \
  $(B)/client/snd_sofia_acoustics.o \
  $(B)/client/snd_sofia_worker.o \
```
Unit tests: `tests/test_sofia_occlusion.c`, `tests/test_sofia_reverb.c`, `tests/test_sofia_acoustics.c`, `tests/test_sofia_worker.c`.

---

## Part 2: Small-Arms Ballistics

### 2.1 Mechanics
- **Sub-stepped Projectile Simulation (`g_sofia_ballistics.*`, `g_sofia_ballistics_math.h`)**:
  - Active when `g_realism.integer != 0 && g_sofiaBallistics.integer != 0`.
  - Replaces instant hitscan with physical projectiles simulated per server tick: gravity drop, aerodynamic drag, and distance-based damage falloff.
  - **Material Penetration**: Surface-flag-aware penetration thickness and energy retention.
  - **Ricochet**: Shallow-angle deflection off hard surfaces.
  - **Weapon Profiles**: Per-weapon muzzle velocity, drag, penetration power, and falloff curves.

### 2.2 Files to Copy
```text
code/sofia/game/g_sofia_ballistics.h
code/sofia/game/g_sofia_ballistics.c
code/sofia/game/g_sofia_ballistics_math.h
```

### 2.3 Upstream Hooks (`code/game/`)
- `code/game/g_main.c`:
  - `G_SofiaBallistics_Init();` in `G_InitGame()`.
  - `G_SofiaBallistics_Tick();` in `G_RunFrame()`.
- `code/game/g_weapon.c`:
  - `if ( G_SofiaBallistics_Fire( ent, muzzleTrace, end, spread, damage ) ) { ... }` in `Bullet_Fire_Extended()` / `Bullet_Fire()`.

### 2.4 Ballistics CVars & `Makefile`
- `g_sofiaBallistics` (default `1`, `CVAR_ARCHIVE`) — requires `g_realism 1` to activate.
- Add `$(B)/$(BASEGAME)/game/g_sofia_ballistics.o \` to `GAME_OBJS` in `Makefile`.
- Unit test: `tests/test_sofia_ballistics.c`.

---

## Part 3: AI, Stealth & Survival Fixes

### 3.1 Architecture & Capabilities
- **Tactical AI (`g_sofia_ai.*`, `g_sofia_ai_math.h`)**:
  - **Utility & Belief (`ai_sofia_utility.h`, `ai_sofia_belief.h`)**: Last-known-position (LKP) memory, confidence decay, and utility-scored action selection.
  - **Room-Level Tactical Planner (`ai_sofia_planner.h`)**: Portal/doorway squad planning (`PLAN_PIN_AND_FLANK`, `PLAN_FALLBACK_REGROUP`).
  - **Squad Director & Morale (`ai_sofia_director.h`, `ai_sofia_morale.h`)**: 1D AI Director (`BUILD_UP` / `PEAK` / `RELAX`) pacing scalar; OCC-inspired affective appraisal & squad morale (`STEADY` / `SHAKEN` / `BROKEN`) feeding into utility & callouts.
  - **Telemetry (`ai_sofia_telemetry.h`)**: Opt-in JSONL combat analytics ring buffer (`sofia_ai_telemetry.jsonl`).
  - **Hardcore Presets**: `g_sofiaAiHardcore` (`0`–`4`) tightens accuracy (`0.78x`–`0.45x`), speeds up reactions, resists suppression, and widens stealth hearing (`1.30x`–`1.85x`).
  - **Boss/Beast Exemption**: `g_sofiaExemptBosses` exempts bosses/super-soldiers; zombies, lopers, dogs, and flesh are always exempted.
- **Stealth & Acoustic Hearing (`g_sofia_stealth.*`, `g_sofia_stealth_math.h`, `g_sofia_acoustic_path_math.h`)**:
  - Gradual suspicion, light/crouch visibility scaling, BSP-aware acoustic path attenuation for AI hearing, gunfire/distraction lure events, and LKP decay.
- **Survival Mode Fixes**: Wave spawning & squad cohesion fixes (documented in `docs/SURVIVAL_SPAWN_FIXES.md`).

### 3.2 Files to Copy
```text
code/sofia/game/g_sofia_ai.h
code/sofia/game/g_sofia_ai.c
code/sofia/game/g_sofia_ai_math.h
code/sofia/game/ai_sofia_belief.h
code/sofia/game/ai_sofia_director.h
code/sofia/game/ai_sofia_morale.h
code/sofia/game/ai_sofia_planner.h
code/sofia/game/ai_sofia_telemetry.h
code/sofia/game/ai_sofia_utility.h
code/sofia/game/g_sofia_acoustic_path_math.h
code/sofia/game/g_sofia_entity_math.h
code/sofia/game/g_sofia_stealth.h
code/sofia/game/g_sofia_stealth.c
code/sofia/game/g_sofia_stealth_math.h
```

### 3.3 Upstream Hooks (`code/game/`)
- `code/game/g_main.c`: `G_SofiaAI_Init()` (`G_InitGame`), `G_SofiaAI_Shutdown()` (`G_ShutdownGame`), `G_SofiaStealth_Tick()` & `G_SofiaAI_Tick()` (`G_RunFrame`).
- `code/game/ai_cast_sight.c`: `G_SofiaStealth_FilterSight( srcent, destent, ... )`, `G_SofiaAI_OnDeescalate( entNum )`.
- `code/game/ai_cast_fight.c`: `range = G_SofiaStealth_ScaleAudibleRange( srcnum, pos, range )`.
- `code/game/ai_cast_think.c`: `G_SofiaAI_ApplyMoveInput( cs->entityNum, bi.dir, &bi.speed )`.
- `code/game/g_combat.c`: `G_SofiaAI_OnDamaged( targ, attacker )`.
- `code/game/g_weapon.c`: `G_SofiaAI_IsPinned()`, `G_SofiaAI_IsReacting()`, `G_SofiaAI_GetSpreadMult()`, `G_SofiaAI_ApplyAimTracking()`, `G_SofiaAI_HasFriendlyInLineOfFire()`, `G_SofiaAI_OnBulletTrace()`, `G_SofiaStealth_OnGunfire()`, `G_SofiaStealth_OnDistractionLure()`.
- `code/game/g_cmds.c`: `G_SofiaStealth_SetPlayerLight()`.

### 3.4 AI & Stealth CVars
| CVar | Default | Description |
| :--- | :---: | :--- |
| `g_sofiaStealth` | `1` | Gradual suspicion, light/crouch visibility, acoustic path hearing, LKP decay. |
| `g_sofiaAI` | `1` | Tactical AI (suppression/pinning, 2s radio alert delay, friendly-fire hold, utility scorer). |
| `g_sofiaAiHardcore` | `4` | `0`=standard, `1`=Hardened, `2`=Brutal, `3`=Elite, `4`=Nightmare. |
| `g_sofiaAiCallouts` | `1` | Contextual squad voice barks with per-NPC and squad-wide cooldowns. |
| `g_sofiaDynamicScripting` | `1` | Online playbook weight adaptation (`[0.5, 2.0]`). |
| `g_sofiaDirector` | `-1` | `-1`=auto (Survival on, Campaign off), `0`=off, `1`=on. |
| `g_sofiaMorale` | `1` | Squad morale (`STEADY` / `SHAKEN` / `BROKEN`). |
| `g_sofiaRoomPlanner` | `1` | Room-level portal/doorway squad planner. |
| `g_sofiaAiTelemetry` | `0` | Opt-in JSONL combat analytics (`sofia_ai_telemetry.jsonl`). |
| `g_sofiaSurvivalHunt` | `0` | Survival hide-and-seek: guards sweep LKP & map instead of omniscient tracking. |
| `g_sofiaExemptBosses` | `0` | Exempts bosses & super-soldiers from human tactical AI overrides. |

### 3.5 `Makefile` & Unit Tests
Add to `GAME_OBJS`:
```makefile
  $(B)/$(BASEGAME)/game/g_sofia_stealth.o \
  $(B)/$(BASEGAME)/game/g_sofia_ai.o \
```
Unit tests: `tests/test_sofia_ai.c`, `tests/test_sofia_ai_tactics.c`, `tests/test_sofia_ai_wave2.c`, `tests/test_sofia_acoustic_path.c`, `tests/test_sofia_stealth.c`, `tests/test_sofia_survival_and_squad.c`.

---

## Part 4: Off-Thread Discord Rich Presence

### 4.1 Architecture
- **Zero-Stall IPC (`cl_sofia_discord.*`)**: Runs a dedicated background thread communicating with the local Discord client over Unix domain sockets (`$XDG_RUNTIME_DIR/discord-ipc-0`..`9` on Linux) or named pipes (`\\.\pipe\discord-ipc-0`..`9` on Windows), so socket connects/writes never block the main game loop.
- **Card Formatting (`cl_sofia_discord_math.h`)**: Formats map name, Survival wave, HP%, active weapon, secrets, and gold into Discord Rich Presence JSON payloads.

### 4.2 Files to Copy
```text
code/sofia/client/cl_sofia_discord.h
code/sofia/client/cl_sofia_discord.c
code/sofia/client/cl_sofia_discord_math.h
```

### 4.3 Upstream Hooks (`code/client/cl_main.c`)
- `CL_SofiaDiscordInit();` in `CL_Init()`.
- `CL_SofiaDiscordTick();` in `CL_Frame()`.
- `CL_SofiaDiscordShutdown();` in `CL_Shutdown()`.

### 4.4 CVar, `Makefile` & Unit Test
- **CVar**: `cl_sofiaDiscordRPC` (default `1`).
- **Makefile**: Add `$(B)/client/cl_sofia_discord.o \` to `CLIENT_OBJS`.
- **Unit test**: `tests/test_sofia_discord.c`.

---

## Part 5: Clean-Room Porting Checklist & Verification

1. **Copy `code/sofia/` headers & sources** for Audio, Discord, Ballistics, and AI/Stealth into the fresh RealRTCW tree.
2. **Update `Makefile`** (`CLIENT_OBJS` and `GAME_OBJS`) and add compile rules for `code/sofia/client/*.c` and `code/sofia/game/*.c`.
3. **Wire upstream hooks** in `code/client/snd_openal.c`, `code/client/cl_main.c`, and `code/game/` (`g_main.c`, `g_weapon.c`, `g_combat.c`, `g_cmds.c`, `ai_cast_sight.c`, `ai_cast_fight.c`, `ai_cast_think.c`).
4. **Run host-side unit tests** (`gcc -Icode -lm tests/test_sofia_<name>.c -o /tmp/test && /tmp/test`) for all 12 test suites:
   - Audio: `test_sofia_occlusion.c`, `test_sofia_reverb.c`, `test_sofia_acoustics.c`, `test_sofia_worker.c`
   - Discord: `test_sofia_discord.c`
   - Ballistics: `test_sofia_ballistics.c`
   - AI & Stealth: `test_sofia_ai.c`, `test_sofia_ai_tactics.c`, `test_sofia_ai_wave2.c`, `test_sofia_acoustic_path.c`, `test_sofia_stealth.c`, `test_sofia_survival_and_squad.c`
5. **Build & smoke-test in-game**:
   - Verify OpenAL EFX occlusion/reverb initializes once in `rtcwconsole.log`.
   - Verify Discord Rich Presence updates without frame hitches.
   - Verify ballistics projectiles, penetration, and drop on a test map.
   - Verify AI flanking, suppression, morale, and stealth/acoustic hearing.
