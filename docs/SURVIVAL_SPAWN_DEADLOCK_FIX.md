# Survival Mode Last-Enemy Spawn Deadlock Fix

**Commit:** `77876b1e`  
**File Modified:** `code/game/ai_cast_survival.c`

## Symptom

During Survival waves (`GT_SURVIVAL`), a wave could stall with one enemy remaining and no enemy ever spawning.

## Root Cause

Two separate bugs combined to create a soft-lock:

1. **Stale spawn cap:** Both `AIChar_AIScript_AlertEntity_Survival()` and `AICast_SurvivalRespawn()` blocked enemy spawning when:
   ```c
   svParams.spawnedThisWave >= svParams.killCountRequirement
   ```
   If any spawned enemy died without incrementing `svParams.waveKillCount` (or failed to enter active play), `spawnedThisWave` reached `killCountRequirement` while `waveKillCount` remained short. That permanently prevented the final enemy from spawning.

2. **Over-counting in the progression failsafe:** `AICast_CheckSurvivalProgression()` counted any `ent->inuse && ent->client && ent->aiTeam != 1` entity without `EF_DEAD` as alive. That included unspawned `AIFL_WAITINGTOSPAWN`, unlinked, and inactive (`aiInactive`) entities, so the `enemiesAlive == 0` failsafe never triggered.

## Fix

Added a shared helper `AICast_SurvivalCountAliveEnemies()` in `code/game/ai_cast_survival.c` that counts only active enemies currently in play:

- `e->inuse && e->client`
- `(e->r.svFlags & SVF_CASTAI) && e->aiTeam != 1`
- `e->r.linked && !e->aiInactive`
- `e->health > 0 && !(e->client->ps.eFlags & EF_DEAD)`
- Not marked `AIFL_WAITINGTOSPAWN`

Updated all three sites to use it:

| Function | Before | After |
| --- | --- | --- |
| `AIChar_AIScript_AlertEntity_Survival()` | `svParams.spawnedThisWave >= svParams.killCountRequirement` | `(svParams.waveKillCount + AICast_SurvivalCountAliveEnemies()) >= svParams.killCountRequirement` |
| `AICast_SurvivalRespawn()` | `svParams.spawnedThisWave >= svParams.killCountRequirement` | `(svParams.waveKillCount + AICast_SurvivalCountAliveEnemies()) >= svParams.killCountRequirement` |
| `AICast_CheckSurvivalProgression()` | Raw entity loop including unspawned/unlinked AI | `AICast_SurvivalCountAliveEnemies()` with `enemiesAlive == 0 && svParams.spawnedThisWave >= svParams.killCountRequirement` |

## Invariant

A wave may spawn another enemy whenever:

```text
waveKillCount + activeAliveEnemies < killCountRequirement
```

If all active enemies are gone and the spawn cap has already been met, the failsafe advances `waveKillCount` to `killCountRequirement` instead of stalling the wave.

## Build and Verification

- Rebuilt and staged `main/qagame.sp.x86_64.so` with `./build.sh --no-pgo`.
- Verified host `ldd` portability checks passed.
- To verify in-game, play through multiple Survival waves (e.g., `sv_escape2`) and confirm the final enemy spawns and every wave transitions cleanly to intermission.
