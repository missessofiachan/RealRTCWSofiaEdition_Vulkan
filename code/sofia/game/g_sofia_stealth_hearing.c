#include "g_sofia_stealth_internal.h"

#if USE_SOFIA_STEALTH

int g_cachedFloorTraceTime = -1;
static vec3_t g_cachedFloorTracePos;
static int g_cachedFloorSurfFlags = 0;

void G_SofiaStealth_OnPlayerFire( int weapon ) {
	SofiaStealth_SyncTimers();
	if ( SofiaStealth_IsSilencedWeapon( weapon ) ) {
		return;
	}
	g_lastMuzzleFlashTime = level.time;
}

int SofiaStealth_TraceCallback( const float start[3], const float end[3], int passEntNum, float *outFraction, int *outSurfFlags, void *ctx ) {
	trace_t tr;
	(void)ctx;
	trap_Trace( &tr, start, NULL, NULL, end, passEntNum, MASK_SOLID );
	if ( outFraction ) {
		*outFraction = tr.fraction;
	}
	if ( outSurfFlags ) {
		*outSurfFlags = tr.surfaceFlags;
	}
	return ( tr.startsolid || tr.allsolid || tr.fraction < 1.0f ) ? 1 : 0;
}

void G_SofiaStealth_OnGunfire( gentity_t *shooter, int weapon ) {
	int isSilenced, isHeavy, i, snum;
	float maxR, maxHeardRad = 0.0f;
	vec3_t shootEye;
	gentity_t *pl = &g_entities[0];

	if ( !shooter ) {
		return;
	}

	G_SofiaStealthUpdateCvars();
	SofiaStealth_SyncTimers();

	snum = shooter->s.number;
	if ( snum == 0 ) {
		G_SofiaStealth_OnPlayerFire( weapon );
	}
	if ( !g_sofiaStealth.integer || snum < 0 || snum >= MAX_GENTITIES ) {
		return;
	}
	if ( weapon == WP_KNIFE ) {
		return;
	}
	/* Ignore enemy-vs-monster firefights (e.g. Catacombs/Crypt) when player is not the target */
	if ( snum != 0 && shooter->enemy != pl ) {
		return;
	}
	if ( level.time - g_lastGunfireTime[snum] < SOFIA_GUNFIRE_COOLDOWN_MS ) {
		return;
	}
	g_lastGunfireTime[snum] = level.time;

	isSilenced = SofiaStealth_IsSilencedWeapon( weapon ) ? 1 : 0;
	isHeavy = SofiaStealth_IsHeavyWeapon( weapon ) ? 1 : 0;
	maxR = SofiaStealth_GunfireRadius( isSilenced, isHeavy, 0 );
	if ( maxR <= 0.0f ) {
		return;
	}

	VectorCopy( shooter->r.currentOrigin, shootEye );
	shootEye[2] += 32.0f;

	for ( i = 1; i < level.num_entities; i++ ) {
		gentity_t *ent = &g_entities[i];
		sofiaStealthState_t *st = &g_stealth[i];
		vec3_t listenerEye;
		/* trace_t unused */
		int blocked;
		float distSq, dist, rad;

		if ( !ent->inuse || !ent->client || ent->health <= 0 || i == snum ) {
			continue;
		}
		if ( SofiaStealth_IsBossOrSpecial( ent ) ) {
			continue;
		}
		/* Never build stealth suspicion on allies friendly to the player */
		if ( pl->inuse && ent->aiTeam == pl->aiTeam ) {
			continue;
		}

		distSq = DistanceSquared( shooter->r.currentOrigin, ent->r.currentOrigin );
		if ( distSq > maxR * maxR ) {
			continue;
		}
		dist = sqrtf( distSq );

		VectorCopy( ent->r.currentOrigin, listenerEye );
		listenerEye[2] += 32.0f;
		{
			sofiaAcousticPath_t path;
			SofiaAcoustic_EvalPath( shootEye, listenerEye, snum, SofiaStealth_TraceCallback, NULL, &path );
			blocked = ( path.type != SOFIA_ACOUSTIC_CLEAR ) ? 1 : 0;
			rad = SofiaAcoustic_ScaleHearingRadius( maxR, &path );

			if ( dist <= rad ) {
				G_SofiaAI_NotifyInterrupt( i );
				if ( rad > maxHeardRad ) {
					maxHeardRad = rad;
				}
				VectorCopy( path.apparentPos, st->lastKnownPos );
				st->lastSeenTime = level.time;
				st->needsDeescalate = qtrue;
				if ( snum == 0 ) {
					G_SofiaAI_SetAcousticCue( i, path.apparentPos, path.incomingDir, (int)path.type );
				}

				if ( SofiaStealth_IsCloseGunfire( isSilenced, blocked, dist ) ) {
					st->suspicion = 1.0f;
					st->wasAlerted = qtrue;
					if ( SofiaStealth_IsActionAllowed( i ) ) {
						vec3_t ang;
						cast_state_t *cs = AICast_GetCastState( i );
						vectoangles( path.incomingDir, ang );
						ent->client->ps.viewangles[YAW] = ang[YAW];
						if ( cs ) {
							cs->ideal_viewangles[YAW] = ang[YAW];
						}
					}
					if ( snum == 0 ) {
						G_SofiaAI_QueueRadioAlert( i, path.apparentPos );
					}
				} else {
					float baseBump = blocked ? 0.28f : 0.35f;
					float bump = SofiaAcoustic_ScaleSuspicionBump( baseBump, &path );
					if ( st->suspicion < 0.85f ) {
						st->suspicion += bump;
						if ( st->suspicion > 0.85f ) {
							st->suspicion = 0.85f;
						}
					}
				}
			}
		}
	}

	/* Emit audible event once instead of N times inside the listener loop */
	if ( maxHeardRad > 0.0f ) {
		AICast_AudibleEvent( snum, shooter->r.currentOrigin, maxHeardRad );
	}
}

// TODO: Shootable lights (OnLightBroken)

/* Resolve active map sun direction once at level init from BSP sky shaders + scripts .shader */

float G_SofiaStealth_ScaleAudibleRange( int srcnum, vec3_t pos, float range ) {
	gentity_t *ent;
	int crouched = 0, isMetal = 0, isWood = 0, isSoft = 0;
	trace_t tr;
	vec3_t start, down;

	range *= SofiaAI_DifficultyProfile( G_SofiaAI_GetHardcoreLevel() ).awarenessScale;

	G_SofiaStealthEnsureCvar();
	/* Gunfire/explosions (>= 500u) already compute their own radius; only scale footstep/movement sounds */
	if ( !g_sofiaStealth.integer || srcnum != 0 || range >= 500.0f ) {
		return range;
	}

	ent = &g_entities[srcnum];
	if ( ent->inuse && ent->client ) {
		crouched = ( ent->client->ps.pm_flags & PMF_DUCKED ) ? 1 : 0;
	}

	if ( g_cachedFloorTraceTime == level.time &&
		 DistanceSquared( pos, g_cachedFloorTracePos ) <= 64.0f ) {
		int surf = g_cachedFloorSurfFlags;
		if ( surf & SURF_METAL ) {
			isMetal = 1;
		} else if ( surf & SURF_WOOD ) {
			isWood = 1;
		} else if ( surf & ( SURF_GRASS | SURF_CARPET
#ifdef SURF_SNOW
							 | SURF_SNOW
#endif
							 ) ) {
			isSoft = 1;
		}
		return SofiaStealth_CalcNoiseRadius( range, isMetal, isWood, isSoft, crouched, 0 );
	}

	/* Lift trace origin slightly so floor-level footstep events do not start solid */
	VectorCopy( pos, start );
	start[2] += 8.0f;
	VectorCopy( pos, down );
	down[2] -= 48.0f;
	trap_Trace( &tr, start, NULL, NULL, down, srcnum, MASK_SOLID );
	g_cachedFloorTraceTime = level.time;
	VectorCopy( pos, g_cachedFloorTracePos );
	g_cachedFloorSurfFlags = ( !tr.startsolid && tr.fraction < 1.0f ) ? tr.surfaceFlags : 0;
	if ( !tr.startsolid && tr.fraction < 1.0f ) {
		if ( tr.surfaceFlags & SURF_METAL ) {
			isMetal = 1;
		} else if ( tr.surfaceFlags & SURF_WOOD ) {
			isWood = 1;
		} else if ( tr.surfaceFlags & ( SURF_GRASS | SURF_CARPET
#ifdef SURF_SNOW
										| SURF_SNOW
#endif
										) ) {
			isSoft = 1;
		}
	}

	return SofiaStealth_CalcNoiseRadius( range, isMetal, isWood, isSoft, crouched, 0 );
}

void G_SofiaStealth_OnDistractionLure( const vec3_t impactPos, int surfFlags, float baseRadius ) {
	static int s_lastLureTime = -2000;
	int i;
	int bestNum = -1;
	float bestDist = 1e9f;
	vec3_t bestApparent;
	float lureRadius;

	if ( !impactPos || baseRadius <= 0.0f ) {
		return;
	}
	if ( level.time >= s_lastLureTime && ( level.time - s_lastLureTime ) < 1000 ) {
		return;
	}
	s_lastLureTime = level.time;
	lureRadius = SofiaAcoustic_LureRadiusForSurface( surfFlags, baseRadius );
	if ( lureRadius <= 0.0f ) {
		return;
	}

	VectorCopy( impactPos, bestApparent );

	for ( i = MAX_CLIENTS; i < level.maxclients + 64 && i < level.num_entities; i++ ) {
		gentity_t *ent = &g_entities[i];
		cast_state_t *cs;
		sofiaAcousticPath_t path;
		vec3_t listenerEye;
		float dist, effRadius;

		if ( !ent->inuse || ent->health <= 0 || !ent->aiCharacter ) {
			continue;
		}
		cs = AICast_GetCastState( ent->s.number );
		if ( !cs || cs->aiState >= AISTATE_COMBAT || cs->aiFlags & AIFL_NO_FLAME_DAMAGE ) {
			continue;
		}
		dist = VectorDistance( (float *)impactPos, ent->r.currentOrigin );
		if ( dist > lureRadius || dist >= bestDist ) {
			continue;
		}

		VectorCopy( ent->r.currentOrigin, listenerEye );
		listenerEye[2] += 36.0f;
		SofiaAcoustic_EvalPath( impactPos, listenerEye, ent->s.number, SofiaStealth_TraceCallback, NULL, &path );
		effRadius = SofiaAcoustic_ScaleHearingRadius( lureRadius, &path );
		if ( dist <= effRadius ) {
			bestDist = dist;
			bestNum = ent->s.number;
			VectorCopy( path.apparentPos, bestApparent );
		}
	}

	if ( bestNum >= 0 ) {
		cast_state_t *cs = AICast_GetCastState( bestNum );
		if ( cs ) {
			/* Pull only the single closest guard to investigate the lure corner */
			VectorCopy( bestApparent, cs->vislist[0].visible_pos );
			cs->lastWeaponFiredPos[0] = bestApparent[0];
			cs->lastWeaponFiredPos[1] = bestApparent[1];
			cs->lastWeaponFiredPos[2] = bestApparent[2];
			if ( cs->aiState < AISTATE_QUERY ) {
				AICast_StateChange( cs, AISTATE_QUERY );
			}
		}
	}
}


#else
typedef int sofia_stealth_hearing_empty_tu;
#endif
