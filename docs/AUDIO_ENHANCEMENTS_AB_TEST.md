# Sofia Audio Enhancements A/B Test Guide

This guide covers the three OpenAL Soft / ET:Legacy audio improvements added to RealRTCW Sofia Edition, with live console CVars so you can A/B test them in-game without restarting.

---

## 1. Cubic / BSinc24 Resampling (`s_sofiaResampler`)
Most RTCW/ET sound effects are **22 kHz** (with some 11 kHz voices) upsampled to 48 kHz. OpenAL Soft's default linear resampler can sound metallic or harsh on gunshots and voices under HRTF.

- **CVar:** `s_sofiaResampler` (default `2`, live-updatable, no `snd_restart` needed)
  - `0`: OpenAL Soft default
  - `1`: Linear
  - `2`: **Cubic** (default, clean zero-ringing upsampling)
  - `3`: **BSinc12** (12-point windowed sinc)
  - `4`: **BSinc24** (24-point windowed sinc, highest quality)

**How to A/B test:**
1. Load any map (e.g., `devmap escape1`) and fire the Luger/MP40 or listen to NPC dialogue.
2. Open the console and toggle live:
   ```
   s_sofiaResampler 1
   s_sofiaResampler 2
   s_sofiaResampler 4
   ```
   The console prints `Sofia Audio: OpenAL Soft resampler = <name>` immediately.

---

## 2. Looped Sound Phase-Lock (`s_sofiaLoopPhaseLock`)
Fixes an OpenAL bug where ambient loops (torches, generators, radios, rain) restart from `0:00` when you walk out of range or PVS and walk back in, or when `S_AL_NewLoopMaster()` hands off a muted master source.

- **CVar:** `s_sofiaLoopPhaseLock` (default `1`)
  - `0`: Stock behavior (loops restart from `0:00` after leaving PVS/range)
  - `1`: Phase-locked handoff + wall-clock `AL_SEC_OFFSET` resume

**How to A/B test:**
1. Stand near a looping ambient source (such as the courtyard/hallway torches in `escape1` or machinery in `tram`).
2. Walk around a corner out of PVS/range, then walk back in with `s_sofiaLoopPhaseLock 0` vs `s_sofiaLoopPhaseLock 1`.

---

## 3. Automatic Audio Device Hot-Plug (`s_sofiaHotplug`)
Uses OpenAL Soft's `ALC_SOFT_reopen_device` to automatically reopen the audio stream on the system default output if your headphones disconnect or you switch PipeWire output devices mid-game, without dropping loaded sound buffers or EFX filters.

- **CVar:** `s_sofiaHotplug` (default `1`)
- **Manual test command:** `s_sofia_reopen` (reopens the current OpenAL device on the active default output immediately)

**How to test:**
1. While in-game, switch your default PipeWire/PulseAudio output device (or disconnect/reconnect Bluetooth headphones).
2. With `s_sofiaHotplug 1`, audio resumes automatically within ~0.5s. You can also run `s_sofia_reopen` in console at any time.

---

## Implementation Reference
- [code/client/snd_openal.c](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/client/snd_openal.c)
- [code/sofia/qcommon/cvar_sofia_manifest.h](file:///var/mnt/nvme-game-1/github/faa/RealRTCWSofiaEdition/code/sofia/qcommon/cvar_sofia_manifest.h)
