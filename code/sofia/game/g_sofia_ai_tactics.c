#include "g_sofia_ai_internal.h"

#if USE_SOFIA_AI

void G_SofiaAI_OnBulletTrace( int attackerNum, vec3_t start, vec3_t end ) {
	int i;

	G_SofiaAIUpdateCvars();
	SofiaAI_SyncTimers();
	if ( !g_sofiaAI.integer || attackerNum != 0 || !g_entities[0].inuse ) {
		return;
	}

	for ( i = 1; i < level.num_entities; i++ ) {
		gentity_t *ent = &g_entities[i];
		sofiaAIState_t *st = &g_sofiaAIState[i];
		vec3_t closest, torso;
		trace_t tr;
		float d;

		if ( !ent->inuse || !ent->client || ent->health <= 0 ) {
			continue;
		}
		if ( ent->aiTeam == g_entities[0].aiTeam || SofiaAI_IsNonTactical( ent ) ) {
			continue;
		}

		/* Reset per-frame suppression budget when server timestamp advances */
		if ( st->lastSuppTime != level.time ) {
			st->lastSuppTime = level.time;
			st->tickSuppAdded = 0.0f;
		}
		if ( st->tickSuppAdded >= SOFIA_MAX_SUPP_PER_FRAME ) {
			continue;
		}

		d = PointToSegmentClosest( ent->r.currentOrigin, start, end, closest );
		if ( d < 96.0f ) {
			/* Verify no solid wall separates the bullet path from the guard */
			VectorCopy( ent->r.currentOrigin, torso );
			torso[2] += 36.0f;
			trap_Trace( &tr, torso, NULL, NULL, closest, i, MASK_SOLID );
			if ( tr.fraction >= 0.95f || VectorDistance( tr.endpos, closest ) < 8.0f ) {
				float nextSupp = SofiaAI_AddSuppression( st->suppression, d, 96.0f );
				float delta = nextSupp - st->suppression;
				float budget = SOFIA_MAX_SUPP_PER_FRAME - st->tickSuppAdded;
				if ( delta > budget ) {
					delta = budget;
				}
				if ( delta > 0.0f ) {
					cast_state_t *cs = AICast_GetCastState( i );
					st->suppression = SofiaAI_Clamp01( st->suppression + delta );
					st->tickSuppAdded += delta;
					st->pinned = SofiaAI_IsPinnedHysteresis( st->suppression, st->pinned ) ? qtrue : qfalse;
					/* Alert relaxed/query guards on a close miss without revealing the shooter's exact origin */
					if ( cs && cs->aiState < AISTATE_ALERT ) {
						vec3_t toMiss, missAngles;
						VectorSubtract( closest, ent->r.currentOrigin, toMiss );
						vectoangles( toMiss, missAngles );
						cs->ideal_viewangles[YAW] = missAngles[YAW];
						AICast_StateChange( cs, AISTATE_ALERT );
					}
					if ( st->suppression >= 0.45f ) {
						VectorCopy( ent->r.currentOrigin, st->hotSpotPos );
						st->hotSpotCrouched = ( ent->client->ps.pm_flags & PMF_DUCKED ) ? 1 : 0;
						st->hotSpotTime = level.time;
						st->burstTightness = 0.0f;
					}
				}
			}
		}
	}
}

float G_SofiaAI_GetSpreadMult( int entNum ) {
	float mult;

	G_SofiaAIEnsureCvar();
	if ( !g_sofiaAI.integer || entNum <= 0 || entNum >= MAX_GENTITIES || SofiaAI_IsNonTactical( &g_entities[entNum] ) ) {
		return 1.0f;
	}
	mult = SofiaAI_SpreadMultiplier( g_sofiaAIState[entNum].suppression );
	if ( g_sofiaPlayerStyle == SOFIA_STYLE_RUSHER ) {
		mult *= 0.85f;
	}
	mult *= SofiaAI_DifficultyProfile( g_sofiaAiHardcore.integer ).accuracyMult;
	return mult;
}


qboolean G_SofiaAI_IsPinned( int entNum ) {
	G_SofiaAIEnsureCvar();
	if ( !g_sofiaAI.integer || entNum <= 0 || entNum >= MAX_GENTITIES ) {
		return qfalse;
	}
	if ( !g_entities[entNum].inuse || SofiaAI_IsNonTactical( &g_entities[entNum] ) ) {
		return qfalse;
	}
	return g_sofiaAIState[entNum].pinned;
}

qboolean G_SofiaAI_HasFriendlyInLineOfFire( gentity_t *attacker, vec3_t start, vec3_t end ) {
	trace_t tr;
	gentity_t *hit;
	sofiaAIState_t *st;
	qboolean result = qfalse;

	G_SofiaAIEnsureCvar();
	if ( !g_sofiaAI.integer || !attacker || attacker->s.number <= 0 || attacker->s.number >= MAX_GENTITIES || SofiaAI_IsNonTactical( attacker ) ) {
		return qfalse;
	}
	st = &g_sofiaAIState[attacker->s.number];
	// shortcut: 50ms friendly-fire trace cache, upgrade to per-frame if AI fire rate exceeds 20Hz
	if ( st->lofCacheTime > 0 && level.time >= st->lofCacheTime && ( level.time - st->lofCacheTime ) < 50 && level.time >= st->interruptUntil ) {
		return st->lofCacheResult;
	}
	trap_Trace( &tr, start, NULL, NULL, end, attacker->s.number, MASK_SHOT );
	if ( tr.entityNum >= 0 && tr.entityNum < MAX_GENTITIES ) {
		hit = &g_entities[tr.entityNum];
		if ( hit->inuse && hit->client && hit->health > 0 && hit->aiTeam == attacker->aiTeam ) {
			result = qtrue;
		}
	}
	st->lofCacheTime = level.time;
	st->lofCacheResult = result;
	return result;
}


void G_SofiaAI_OnDamaged( gentity_t *victim, gentity_t *attacker ) {
	vec3_t dir, ang;
	cast_state_t *cs;
	sofiaAIState_t *st;

	G_SofiaAIUpdateCvars();
	SofiaAI_SyncTimers();
	if ( !g_sofiaAI.integer || !victim || !attacker ) {
		return;
	}
	if ( victim->s.number <= 0 || victim->s.number >= MAX_GENTITIES || !victim->client || victim->health <= 0 ) {
		return;
	}
	/* Ignore world damage, self-splash, and friendly fire */
	if ( !attacker->inuse || !attacker->client ||
		 attacker->s.number == victim->s.number ||
		 attacker->aiTeam == victim->aiTeam ) {
		return;
	}

	G_SofiaAI_NotifyInterrupt( victim->s.number );
	st = &g_sofiaAIState[victim->s.number];
	if ( !SofiaAI_IsNonTactical( victim ) ) {
		int flinchMs;
		SofiaAI_EnsurePersona( victim, st );
		flinchMs = SofiaAI_FlinchFloorMs( st->persona.reactionMult );
		if ( st->reactUntil < level.time + flinchMs ) {
			st->reactUntil = level.time + flinchMs;
		}
		st->burstTightness = 0.0f;
		st->aimTrackVel[0] += crandom() * 140.0f;
		st->aimTrackVel[1] += crandom() * 140.0f;
		st->aimTrackVel[2] += crandom() * 60.0f;
		VectorCopy( victim->r.currentOrigin, st->hotSpotPos );
		st->hotSpotCrouched = ( victim->client->ps.pm_flags & PMF_DUCKED ) ? 1 : 0;
		st->hotSpotTime = level.time;
		st->pieActive = qfalse;
	}

	if ( SofiaAI_IsActionAllowed( victim->s.number ) ) {
		VectorSubtract( attacker->r.currentOrigin, victim->r.currentOrigin, dir );
		vectoangles( dir, ang );
		victim->client->ps.viewangles[YAW] = ang[YAW];
		cs = AICast_GetCastState( victim->s.number );
		if ( cs ) {
			cs->ideal_viewangles[YAW] = ang[YAW];
		}
	}

	if ( attacker->s.number == 0 ) {
		VectorCopy( attacker->r.currentOrigin, g_survivalLkp );
		g_survivalLkpTime = level.time;
		if ( g_sofiaDynamicScripting.integer ) {
			SofiaDir_UpdatePlaybook( &g_playbookWeights, PLAYBOOK_SUPPRESS_FLANK, -0.05f );
		}
		if ( SofiaAI_IsDirectorEnabled() ) {
			SofiaDir_UpdateDirector( &g_director, 0.08f, 0.0f, level.time );
		}
	}
}

void G_SofiaAI_OnSightUpdate( gentity_t *srcent, gentity_t *destent, qboolean rawVisible ) {
	int idx;
	sofiaAIState_t *st;

	G_SofiaAIEnsureCvar();
	SofiaAI_SyncTimers();
	if ( !g_sofiaAI.integer || !srcent || !destent || destent->s.number != 0 ) {
		return;
	}
	idx = srcent->s.number;
	if ( idx <= 0 || idx >= MAX_GENTITIES || !srcent->inuse || !srcent->client || srcent->health <= 0 ) {
		return;
	}
	if ( srcent->aiTeam == destent->aiTeam || SofiaAI_IsNonTactical( srcent ) ) {
		return;
	}

	st = &g_sofiaAIState[idx];
	SofiaAI_EnsurePersona( srcent, st );

	if ( rawVisible ) {
		SofiaBelief_Reset( &g_squadBelief, destent->r.currentOrigin, destent->client->ps.velocity, level.time );
		if ( !st->hadCombatLOS ) {
			vec3_t toTarget, ang;
			float yawDelta, zDelta;
			int expectedLkp, delayMs;

			VectorSubtract( destent->r.currentOrigin, srcent->r.currentOrigin, toTarget );
			vectoangles( toTarget, ang );
			yawDelta = AngleSubtract( ang[YAW], srcent->client->ps.viewangles[YAW] );
			zDelta = destent->r.currentOrigin[2] - srcent->r.currentOrigin[2];
			expectedLkp = ( g_survivalLkpTime > 0 && ( level.time - g_survivalLkpTime ) < 4000 ) ? 1 : 0;

			delayMs = SofiaAI_ReactionDelayMs( yawDelta, zDelta, expectedLkp, st->persona.reactionMult );
			st->reactUntil = level.time + delayMs;
			if ( delayMs >= 450 ) {
				st->startleUntil = level.time + 300;
			}
			st->lkpGullible = qfalse;
			st->deescalateUntil = 0;
		}
		st->hadCombatLOS = qtrue;
	} else {
		if ( st->hadCombatLOS ) {
			vec3_t start, pred, end;
			trace_t tr;

			VectorCopy( destent->r.currentOrigin, start );
			start[2] += 32.0f;
			// shortcut: 1.5s lookahead capped at 320u, upgrade to nav-mesh corner snap if needed
			SofiaAI_ExtrapolateLKP( start, destent->client->ps.velocity, 1.5f, 320.0f, pred );
			trap_Trace( &tr, start, NULL, NULL, pred, destent->s.number, MASK_SOLID );
			VectorCopy( tr.endpos, end );
			VectorCopy( end, st->lkpPredPos );

			if ( G_SofiaStealth_IsPlayerInShadowOrSilent( destent ) ) {
				st->lkpGullible = qtrue;
				st->lkpPredUntil = level.time + (int)( 3200.0f * st->persona.coverHoldMult );
			} else {
				st->lkpGullible = qfalse;
				st->lkpPredUntil = level.time + 1500;
			}
		}
		st->hadCombatLOS = qfalse;
	}
}

qboolean G_SofiaAI_IsReacting( int entNum ) {
	G_SofiaAIEnsureCvar();
	if ( !g_sofiaAI.integer || entNum <= 0 || entNum >= MAX_GENTITIES ) {
		return qfalse;
	}
	if ( !g_entities[entNum].inuse || SofiaAI_IsNonTactical( &g_entities[entNum] ) ) {
		return qfalse;
	}
	return ( level.time < g_sofiaAIState[entNum].reactUntil ) ? qtrue : qfalse;
}

void G_SofiaAI_ApplyAimTracking( gentity_t *ent, vec3_t muzzle, vec3_t end ) {
	sofiaAIState_t *st;
	gentity_t *pl = &g_entities[0];
	vec3_t targetPos, err;
	float dt, dist, errorScale;
	int steadyTarget;

	G_SofiaAIEnsureCvar();
	if ( !g_sofiaAI.integer || !ent || ent->s.number <= 0 || ent->s.number >= MAX_GENTITIES ) {
		return;
	}
	if ( SofiaAI_IsNonTactical( ent ) || !pl->inuse || !pl->client || pl->health <= 0 ) {
		return;
	}

	st = &g_sofiaAIState[ent->s.number];
	SofiaAI_EnsurePersona( ent, st );

	VectorCopy( pl->r.currentOrigin, targetPos );
	targetPos[2] += 32.0f;

	if ( !st->aimTrackInit ) {
		VectorCopy( targetPos, st->aimTrackPos );
		VectorClear( st->aimTrackVel );
		st->lastAimTrackTime = level.time;
		st->aimTrackInit = qtrue;
		return;
	}

	dt = (float)( level.time - st->lastAimTrackTime ) * 0.001f;
	if ( dt > 0.0f ) {
		// shortcut: spring stiffness 28, damping 7.5, maxLag 64u; upgrade to per-weapon if needed
		SofiaAI_StepAimTrack( st->aimTrackPos, st->aimTrackVel, targetPos, dt, 28.0f, 7.5f, 64.0f );
		steadyTarget = ( VectorLength( pl->client->ps.velocity ) < 120.0f ) ? 1 : 0;
		st->burstTightness = SofiaAI_BurstTighten( st->burstTightness, dt, steadyTarget );
		st->lastAimTrackTime = level.time;
	}

	if ( level.time - st->lastFireTime > 900 ) {
		st->burstTightness *= 0.5f;
	}
	st->lastFireTime = level.time;

	VectorSubtract( st->aimTrackPos, targetPos, err );
	dist = VectorDistance( muzzle, end );
	if ( dist > 1.0f ) {
		float targetDist = VectorDistance( muzzle, targetPos );
		float projScale = ( targetDist > 1.0f ) ? ( dist / targetDist ) : 1.0f;
		errorScale = ( 1.0f - 0.55f * st->burstTightness ) * ( 1.0f + st->suppression * 0.6f );
		VectorMA( end, errorScale * projScale, err, end );
	}
}

void G_SofiaAI_OnDeescalate( int entNum ) {
	sofiaAIState_t *st;

	G_SofiaAIEnsureCvar();
	if ( !g_sofiaAI.integer || entNum <= 0 || entNum >= MAX_GENTITIES ) {
		return;
	}
	if ( !g_entities[entNum].inuse || SofiaAI_IsNonTactical( &g_entities[entNum] ) ) {
		return;
	}
	st = &g_sofiaAIState[entNum];
	st->deescalateUntil = level.time + 30000;
	st->checkedFallenAlly = qfalse;
	st->nextSweepTime = level.time + 1500;
	st->pieActive = qfalse;
}


#else
typedef int sofia_ai_tactics_empty_tu;
#endif
