#include "g_sofia_ai_internal.h"
#if USE_SOFIA_AI

#define SOFIA_TICK_INTERVAL_MS 100
#define SOFIA_SURV_HUNT_INTERVAL 4000
#define SOFIA_MAX_TRACKED_NADES 8
#define SOFIA_COMBAT_SQUAD_RANGE 1200.0f
#define SOFIA_DOOR_PLAYER_RANGE 192.0f
#define SOFIA_MOVE_PROBE_DIST 48.0f
#define SOFIA_LEDGE_DROP_LIMIT 72.0f
#define SOFIA_FLUSH_MIN_DIST 220.0f
#define SOFIA_MAX_SUPP_PER_FRAME 0.14f



sofiaAIState_t g_sofiaAIState[MAX_GENTITIES];
static int g_sofiaDoorState[MAX_GENTITIES];
static qboolean g_doorsInitialized = qfalse;
sofiaPlaystyle_t g_sofiaPlayerStyle = SOFIA_STYLE_BALANCED;
static float g_emaCombatDist = 500.0f;
static float g_emaMoveRatio = 0.35f;
static vec3_t g_campOrigin;
static int g_campTimeMs = 0;
static int g_lastFlushTime = -20000;
vec3_t g_survivalLkp;
int g_survivalLkpTime = 0;
static int g_nextTick = 0;
static int g_nextSurvHuntTick = 0;
static int g_lastLevelTime = 0;
static int g_aiTickCounter = 0;
static int g_survHuntPhase = 0;

vmCvar_t g_sofiaAI;
vmCvar_t g_sofiaSurvivalHunt;
vmCvar_t g_sofiaExemptBosses;
vmCvar_t g_sofiaAiCallouts;
vmCvar_t g_sofiaDynamicScripting;
vmCvar_t g_sofiaDirector;
vmCvar_t g_sofiaAiHardcore;
vmCvar_t g_sofiaMorale;
vmCvar_t g_sofiaRoomPlanner;
vmCvar_t g_sofiaAiTelemetry;
static qboolean g_sofiaAICvarInit = qfalse;

sofiaSquadBelief_t g_squadBelief;
sofiaDynamicScripting_t g_playbookWeights;
sofiaDirector_t g_director;
static sofiaPortalGraph_t g_portalGraph;
static qboolean g_portalGraphBuilt = qfalse;
static sofiaTelemRing_t g_telemRing;
static int g_lastTelemSampleTime = 0;
static int g_lastGlobalBarkTime = -10000;

void G_SofiaAIEnsureCvar( void ) {
	if ( !g_sofiaAICvarInit ) {
		trap_Cvar_Register( &g_sofiaAI, "g_sofiaAI", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaSurvivalHunt, "g_sofiaSurvivalHunt", "0", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaExemptBosses, "g_sofiaExemptBosses", "0", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaAiCallouts, "g_sofiaAiCallouts", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaDynamicScripting, "g_sofiaDynamicScripting", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaDirector, "g_sofiaDirector", "-1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaAiHardcore, "g_sofiaAiHardcore", "4", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaMorale, "g_sofiaMorale", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaRoomPlanner, "g_sofiaRoomPlanner", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaAiTelemetry, "g_sofiaAiTelemetry", "0", CVAR_ARCHIVE );
		g_sofiaAICvarInit = qtrue;
	}
}

void G_SofiaAIUpdateCvars( void ) {
	G_SofiaAIEnsureCvar();
	trap_Cvar_Update( &g_sofiaAI );
	trap_Cvar_Update( &g_sofiaSurvivalHunt );
	trap_Cvar_Update( &g_sofiaExemptBosses );
	trap_Cvar_Update( &g_sofiaAiCallouts );
	trap_Cvar_Update( &g_sofiaDynamicScripting );
	trap_Cvar_Update( &g_sofiaDirector );
	trap_Cvar_Update( &g_sofiaAiHardcore );
	trap_Cvar_Update( &g_sofiaMorale );
	trap_Cvar_Update( &g_sofiaRoomPlanner );
	trap_Cvar_Update( &g_sofiaAiTelemetry );
}

void SofiaAI_SyncTimers( void ) {
	if ( level.time < g_lastLevelTime ) {
		/* Quickload or map restart moved level.time backward; clear stale state */
		memset( g_sofiaAIState, 0, sizeof( g_sofiaAIState ) );
		memset( g_sofiaDoorState, 0, sizeof( g_sofiaDoorState ) );
		g_doorsInitialized = qfalse;
		g_nextTick = 0;
		g_nextSurvHuntTick = 0;
		g_aiTickCounter = 0;
		g_survHuntPhase = 0;
		g_lastFlushTime = level.time - 20000;
		g_survivalLkpTime = 0;
		g_campTimeMs = 0;
		memset( &g_squadBelief, 0, sizeof( g_squadBelief ) );
		SofiaDir_InitScripting( &g_playbookWeights );
		SofiaDir_InitDirector( &g_director );
		SofiaPlanner_Init( &g_portalGraph );
		g_portalGraphBuilt = qfalse;
		SofiaTelem_Init( &g_telemRing );
		g_lastTelemSampleTime = 0;
		g_lastGlobalBarkTime = level.time - 10000;
	}
	g_lastLevelTime = level.time;
}

static void SofiaAI_FlushTelemetry( void ) {
	fileHandle_t f;
	int i;
	char line[512];

	if ( g_telemRing.count <= 0 ) {
		return;
	}
	if ( trap_FS_FOpenFile( "sofia_ai_telemetry.jsonl", &f, FS_APPEND ) < 0 ) {
		SofiaTelem_Init( &g_telemRing );
		return;
	}
	for ( i = 0; i < g_telemRing.count; i++ ) {
		int idx = ( g_telemRing.head + i ) % SOFIA_TELEM_RING_CAP;
		int len = SofiaTelem_FormatJSONL( &g_telemRing.records[idx], line, sizeof( line ) );
		if ( len > 0 ) {
			trap_FS_Write( line, len, f );
		}
	}
	trap_FS_FCloseFile( f );
	SofiaTelem_Init( &g_telemRing );
}

void G_SofiaAI_Shutdown( void ) {
	SofiaAI_FlushTelemetry();
}

qboolean SofiaAI_IsDirectorEnabled( void ) {
	if ( g_sofiaDirector.integer > 0 ) return qtrue;
	if ( g_sofiaDirector.integer == 0 ) return qfalse;
	return ( g_gametype.integer == GT_SURVIVAL ) ? qtrue : qfalse;
}

void SofiaAI_TryBark( gentity_t *ent, sofiaAIState_t *st, int scriptIdx ) {
	if ( !g_sofiaAiCallouts.integer || !ent || !st || ent->health <= 0 ) {
		return;
	}
	if ( ent->aiCharacter < 0 || ent->aiCharacter >= NUM_CHARACTERS ) {
		return;
	}
	if ( level.time - st->lastBarkTime < 5000 || level.time - g_lastGlobalBarkTime < 3000 ) {
		return;
	}
	if ( aiDefaults[ent->aiCharacter].soundScripts[scriptIdx] &&
		 aiDefaults[ent->aiCharacter].soundScripts[scriptIdx][0] ) {
		G_AddEvent( ent, EV_GENERAL_SOUND, G_SoundIndex( aiDefaults[ent->aiCharacter].soundScripts[scriptIdx] ) );
		st->lastBarkTime = level.time;
		g_lastGlobalBarkTime = level.time;
	}
}

qboolean SofiaAI_IsNonTactical( const gentity_t *ent ) {
	return ( G_Sofia_IsMindlessOrBeast( ent ) || G_Sofia_IsBossOrSpecial( ent, g_sofiaExemptBosses.integer ? qtrue : qfalse ) ) ? qtrue : qfalse;
}

void SofiaAI_EnsurePersona( const gentity_t *ent, sofiaAIState_t *st ) {
	if ( !ent || !st || st->personaInit ) {
		return;
	}
	SofiaAI_ComputePersona(
		ent->s.number,
		(int)ent->s.pos.trBase[0],
		(int)ent->s.pos.trBase[1],
		(int)ent->s.pos.trBase[2],
		&st->persona );
	st->personaInit = qtrue;
}

qboolean SofiaAI_IsActionAllowed( int entNum ) {
	return G_Sofia_IsActionAllowed( entNum );
}

static qboolean SofiaAI_IsInCombat( int entNum ) {
	cast_state_t *cs = AICast_GetCastState( entNum );
	if ( !cs || !cs->bs ) {
		return qfalse;
	}
	if ( cs->aiState < AISTATE_COMBAT ) {
		return qfalse;
	}
	if ( cs->aiFlags & AIFL_DENYACTION ) {
		return qfalse;
	}
	return qtrue;
}

static qboolean SofiaAI_IsTrackedGrenade( const gentity_t *ent ) {
	if ( !ent || ent->s.eType != ET_MISSILE ) {
		return qfalse;
	}
	switch ( ent->s.weapon ) {
	case WP_GRENADE_LAUNCHER:
	case WP_GRENADE_PINEAPPLE:
	case WP_DYNAMITE:
		return qtrue;
	default:
		return qfalse;
	}
}

static float SofiaAI_GetPlayerPreferredDist( const gentity_t *pl ) {
	int isSniper = 0;
	int isShotgun = 0;
	int isExplosive = 0;
	int wp;

	if ( !pl || !pl->client ) {
		return SofiaAI_WeaponThreatRange( 0, 0, 0 );
	}
	wp = pl->client->ps.weapon;

	switch ( wp ) {
	case WP_SNIPERRIFLE:
	case WP_SNOOPERSCOPE:
	case WP_FG42SCOPE:
		isSniper = 1;
		break;

	case WP_PANZERFAUST:
	case WP_FLAMETHROWER:
	case WP_GRENADE_LAUNCHER:
	case WP_GRENADE_PINEAPPLE:
	case WP_DYNAMITE:
		isExplosive = 1;
		break;

	default:
		break;
	}

	return SofiaAI_WeaponThreatRange( isSniper, isShotgun, isExplosive );
}

static void SofiaAI_SetMoveIntent( sofiaAIState_t *st, const vec3_t dir, float speed, int durationMs ) {
	VectorCopy( dir, st->moveDir );
	st->moveSpeed = speed;
	st->moveUntil = level.time + durationMs;
}

static qboolean SofiaAI_CanStepDir( gentity_t *ent, const vec3_t dir ) {
	trace_t tr;
	vec3_t start, end, dropEnd;

	if ( !ent || DotProduct( dir, dir ) < 0.001f ) {
		return qfalse;
	}

	VectorCopy( ent->r.currentOrigin, start );
	start[2] += 18.0f; /* Step-height clearance */
	VectorMA( start, SOFIA_MOVE_PROBE_DIST, dir, end );

	trap_Trace( &tr, start, ent->r.mins, ent->r.maxs, end, ent->s.number, MASK_PLAYERSOLID );
	if ( tr.startsolid || tr.fraction < 0.7f ) {
		return qfalse;
	}

	/* Ensure solid footing below destination so AI does not dodge off rooftops or ledges */
	VectorCopy( tr.endpos, dropEnd );
	dropEnd[2] -= SOFIA_LEDGE_DROP_LIMIT;
	trap_Trace( &tr, tr.endpos, NULL, NULL, dropEnd, ent->s.number, MASK_SOLID );
	return ( tr.fraction < 1.0f ) ? qtrue : qfalse;
}

static qboolean SofiaAI_TrySetMoveIntent( gentity_t *ent, sofiaAIState_t *st, const vec3_t dir, float speed, int durationMs ) {
	if ( !SofiaAI_CanStepDir( ent, dir ) ) {
		return qfalse;
	}
	SofiaAI_SetMoveIntent( st, dir, speed, durationMs );
	return qtrue;
}

static qboolean SofiaAI_NeedsReloadCover( const gentity_t *ent ) {
	int wp, clipIdx, ammoIdx;

	if ( !ent || !ent->client ) {
		return qfalse;
	}
	wp = ent->client->ps.weapon;
	if ( wp <= WP_NONE || wp >= MAX_WEAPONS ||
		 wp == WP_KNIFE ||
		 wp == WP_GRENADE_LAUNCHER ||
		 wp == WP_GRENADE_PINEAPPLE ||
		 wp == WP_DYNAMITE ) {
		return qfalse;
	}

	clipIdx = BG_FindClipForWeapon( wp );
	ammoIdx = BG_FindAmmoForWeapon( wp );
	if ( clipIdx <= WP_NONE || clipIdx >= MAX_WEAPONS ||
		 ammoIdx <= WP_NONE || ammoIdx >= MAX_WEAPONS ) {
		return qfalse;
	}
	/* Do not backpedal permanently if reserve ammo is depleted */
	if ( ent->client->ps.ammo[ammoIdx] <= 0 ) {
		return qfalse;
	}
	return SofiaAI_ShouldTakeReloadCover( ent->client->ps.ammoclip[clipIdx] ) ? qtrue : qfalse;
}

float PointToSegmentClosest( const vec3_t p, const vec3_t a, const vec3_t b, vec3_t closestOut ) {
	vec3_t ab, ap, proj;
	float abLenSq, t;

	VectorSubtract( b, a, ab );
	VectorSubtract( p, a, ap );
	abLenSq = DotProduct( ab, ab );
	if ( abLenSq <= 0.001f ) {
		VectorCopy( a, closestOut );
		return VectorLength( ap );
	}
	t = DotProduct( ap, ab ) / abLenSq;
	if ( t < 0.0f ) t = 0.0f;
	if ( t > 1.0f ) t = 1.0f;
	VectorMA( a, t, ab, proj );
	VectorCopy( proj, closestOut );
	return VectorDistance( (float *)p, proj );
}


void G_SofiaAI_Init( void ) {
	memset( g_sofiaAIState, 0, sizeof( g_sofiaAIState ) );
	memset( g_sofiaDoorState, 0, sizeof( g_sofiaDoorState ) );
	g_doorsInitialized = qfalse;
	g_sofiaPlayerStyle = SOFIA_STYLE_BALANCED;
	g_emaCombatDist = 500.0f;
	g_emaMoveRatio = 0.35f;
	VectorClear( g_campOrigin );
	g_campTimeMs = 0;
	g_lastFlushTime = -20000;
	VectorClear( g_survivalLkp );
	g_survivalLkpTime = 0;
	g_nextTick = 0;
	g_nextSurvHuntTick = 0;
	g_aiTickCounter = 0;
	g_survHuntPhase = 0;
	g_lastLevelTime = 0;
	memset( &g_squadBelief, 0, sizeof( g_squadBelief ) );
	SofiaDir_InitScripting( &g_playbookWeights );
	SofiaDir_InitDirector( &g_director );
	SofiaPlanner_Init( &g_portalGraph );
	g_portalGraphBuilt = qfalse;
	SofiaTelem_Init( &g_telemRing );
	g_lastTelemSampleTime = 0;
	g_lastGlobalBarkTime = -10000;
	G_SofiaAIUpdateCvars();
}


static void SofiaAI_UpdatePlaystyleAndCamp( gentity_t *pl, float nearestCombatDist, int activeSquad ) {
	vec3_t vel2d;
	float spd, moveSample;

	vel2d[0] = pl->client->ps.velocity[0];
	vel2d[1] = pl->client->ps.velocity[1];
	vel2d[2] = 0.0f;
	spd = VectorLength( vel2d );

	if ( spd > 180.0f ) {
		moveSample = 1.0f;
	} else if ( spd > 60.0f ) {
		moveSample = 0.5f;
	} else {
		moveSample = 0.0f;
	}
	g_emaMoveRatio = g_emaMoveRatio * 0.95f + moveSample * 0.05f;

	if ( nearestCombatDist < 9000.0f ) {
		g_emaCombatDist = g_emaCombatDist * 0.92f + nearestCombatDist * 0.08f;
	}
	g_sofiaPlayerStyle = SofiaAI_ClassifyPlaystyle( g_emaCombatDist, g_emaMoveRatio );

	/* Only accumulate camp time during active combat so stealth crouching never pre-charges a flush grenade */
	if ( activeSquad > 0 && VectorDistance( pl->r.currentOrigin, g_campOrigin ) <= 128.0f ) {
		g_campTimeMs += SOFIA_TICK_INTERVAL_MS;
	} else {
		VectorCopy( pl->r.currentOrigin, g_campOrigin );
		g_campTimeMs = 0;
	}
}

static void SofiaAI_UpdateSurvivalHunt( gentity_t *pl ) {
	qboolean isSurv = ( g_gametype.integer == GT_SURVIVAL ) ? qtrue : qfalse;
	qboolean hasLkp = ( g_survivalLkpTime > 0 && level.time - g_survivalLkpTime < 25000 ) ? qtrue : qfalse;
	int i;

	g_nextSurvHuntTick = level.time + ( SOFIA_SURV_HUNT_INTERVAL / 2 );
	g_survHuntPhase ^= 1;
	if ( hasLkp ) {
		SofiaBelief_Expand( &g_squadBelief, level.time, isSurv ? 1024.0f : 512.0f, 95.0f );
	}
	if ( !isSurv && !hasLkp ) {
		return;
	}
	for ( i = 1; i < level.num_entities; i++ ) {
		gentity_t *ent = &g_entities[i];
		float ox, oy;
		vec3_t basePos, offset, searchPos;
		trace_t tr;

		if ( ( ( i + g_survHuntPhase ) & 1 ) != 0 ) {
			continue;
		}
		if ( !ent->inuse || !ent->client || ent->health <= 0 || ent->aiTeam == pl->aiTeam ) {
			continue;
		}
		if ( g_sofiaAIState[i].pinned || !SofiaAI_IsActionAllowed( i ) ) {
			continue;
		}
		if ( !isSurv && ( G_Sofia_IsMindlessOrBeast( ent ) || VectorDistance( ent->r.currentOrigin, g_survivalLkp ) > 700.0f ) ) {
			continue;
		}

		if ( hasLkp ) {
			int sec;
			SofiaBelief_MarkSectorCleared( &g_squadBelief, ent->r.currentOrigin );
			sec = SofiaBelief_PickUnclearedSector( &g_squadBelief, i );
			SofiaBelief_SectorTarget( &g_squadBelief, sec, searchPos );
			VectorCopy( g_squadBelief.lkpOrigin, basePos );
			basePos[2] += 24.0f;
			searchPos[2] += 24.0f;
			VectorSubtract( searchPos, basePos, offset );
		} else {
			SofiaAI_SurvivalSearchOffset( i, level.time, &ox, &oy );
			VectorCopy( ent->r.currentOrigin, basePos );
			basePos[2] += 24.0f;
			offset[0] = ox;
			offset[1] = oy;
			offset[2] = 0.0f;
			VectorAdd( basePos, offset, searchPos );
		}

		/* Keep search offset inside solid room bounds on tight indoor maps */
		trap_Trace( &tr, basePos, NULL, NULL, searchPos, i, MASK_SOLID );
		if ( tr.fraction < 1.0f ) {
			VectorMA( basePos, tr.fraction * 0.85f, offset, searchPos );
		}
		AICast_AudibleEvent( 0, searchPos, 512.0f );
	}
}

static void SofiaAI_SampleTelemetry( gentity_t *pl, qboolean plAlive, int activeSquad ) {
	sofiaTelemRecord_t rec;
	memset( &rec, 0, sizeof( rec ) );
	Q_strncpyz( rec.map, g_entities[0].classname ? "map" : "map", sizeof( rec.map ) );
	rec.timeMs = level.time;
	rec.isSurvival = ( g_gametype.integer == GT_SURVIVAL ) ? 1 : 0;
	rec.directorState = (int)g_director.state;
	rec.directorIntensity = g_director.intensity;
	rec.activeCombatants = activeSquad;
	rec.avgMorale = 1.0f;
	rec.lkpBeliefRadius = g_squadBelief.beliefRadius;
	rec.playbookWeights[0] = g_playbookWeights.weights[0];
	rec.playbookWeights[1] = g_playbookWeights.weights[1];
	rec.playbookWeights[2] = g_playbookWeights.weights[2];
	rec.playbookWeights[3] = g_playbookWeights.weights[3];
	rec.playerArchetype = SofiaTelem_ClassifyArchetype( g_emaCombatDist, ( plAlive && ( pl->client->ps.pm_flags & PMF_DUCKED ) ) ? 0.8f : 0.1f, g_emaMoveRatio );
	SofiaTelem_Push( &g_telemRing, &rec );
	g_lastTelemSampleTime = level.time;
	if ( g_telemRing.count >= 16 ) {
		SofiaAI_FlushTelemetry();
	}
}


void G_SofiaAI_Tick( void ) {
	int i, g, squadIdx = 0, activeSquad = 0;
	sofiaSquadSlots_t slots;
	vec3_t grenades[SOFIA_MAX_TRACKED_NADES];
	int numGrenades = 0;
	vec3_t doorCenters[32];
	int numDoors = 0;
	gentity_t *pl = &g_entities[0];
	qboolean plAlive;
	int plHasMelee = 0;
	float preferredDist = 500.0f;
	float nearestCombatDist = 99999.0f;

	G_SofiaAIUpdateCvars();
	SofiaAI_SyncTimers();
	if ( !g_sofiaAI.integer || level.time < g_nextTick ) {
		return;
	}
	g_nextTick = level.time + SOFIA_TICK_INTERVAL_MS;
	g_aiTickCounter++;

	plAlive = ( pl->inuse && pl->client && pl->health > 0 ) ? qtrue : qfalse;
	if ( plAlive ) {
		if ( pl->client->ps.weapon == WP_KNIFE ) {
			plHasMelee = 1;
		}
		preferredDist = SofiaAI_GetPlayerPreferredDist( pl );
	}

	/* Pre-pass: purge recycled slots, collect live grenades, count active combat squad */
	for ( i = 1; i < level.num_entities; i++ ) {
		gentity_t *ent = &g_entities[i];
		sofiaAIState_t *st = &g_sofiaAIState[i];

		if ( !ent->inuse ) {
			if ( st->suppression > 0.0f || st->pinned || st->radioStartTime != 0 || st->moveUntil != 0 ) {
				memset( st, 0, sizeof( *st ) );
			}
			continue;
		}

		if ( numGrenades < SOFIA_MAX_TRACKED_NADES && SofiaAI_IsTrackedGrenade( ent ) ) {
			VectorCopy( ent->r.currentOrigin, grenades[numGrenades++] );
			continue;
		}

		if ( plAlive && ent->client && ent->health > 0 && ent->aiTeam != pl->aiTeam &&
			 !SofiaAI_IsNonTactical( ent ) && SofiaAI_IsInCombat( i ) ) {
			float distToPl = VectorDistance( ent->r.currentOrigin, pl->r.currentOrigin );
			if ( distToPl < nearestCombatDist ) {
				nearestCombatDist = distToPl;
			}
			if ( !st->pinned && distToPl < SOFIA_COMBAT_SQUAD_RANGE ) {
				activeSquad++;
			}
		}
	}
	SofiaAI_InitSquadSlots( &slots, activeSquad );

	for ( i = 1; i < level.num_entities; i++ ) {
		gentity_t *ent = &g_entities[i];
		sofiaAIState_t *st = &g_sofiaAIState[i];

		if ( !ent->inuse ) {
			continue;
		}

		/* Door sense: baseline initial states on tick 1 and only alert when player is near */
		if ( ent->classname &&
			 ( !Q_stricmp( ent->classname, "func_door" ) || !Q_stricmp( ent->classname, "func_door_rotating" ) ) ) {
			int curState = ( (int)ent->moverState != MOVER_POS1 ) ? 1 : 0;
			vec3_t center;
			VectorAdd( ent->r.absmin, ent->r.absmax, center );
			VectorScale( center, 0.5f, center );
			if ( numDoors < 32 ) {
				VectorCopy( center, doorCenters[numDoors++] );
			}
			if ( !g_portalGraphBuilt && g_sofiaRoomPlanner.integer ) {
				SofiaPlanner_AddPortal( &g_portalGraph, center, curState ? PORTAL_OPEN : PORTAL_CLOSED );
			}
			if ( g_doorsInitialized && plAlive && SofiaAI_DoorChangedToOpen( g_sofiaDoorState[i], curState ) ) {
				if ( VectorDistance( center, pl->r.currentOrigin ) <= SOFIA_DOOR_PLAYER_RANGE ) {
					int k;
					AICast_AudibleEvent( 0, center, 384.0f );
					/* Pre-combat open-door suspicion: alert nearby guards without revealing player */
					for ( k = 1; k < level.num_entities && k < MAX_GENTITIES; k++ ) {
						gentity_t *guard = &g_entities[k];
						sofiaAIState_t *gst = &g_sofiaAIState[k];
						cast_state_t *gcs;
						if ( !guard->inuse || !guard->client || guard->health <= 0 || SofiaAI_IsNonTactical( guard ) ) {
							continue;
						}
						if ( VectorDistance( center, guard->r.currentOrigin ) > 420.0f ) {
							continue;
						}
						gcs = AICast_GetCastState( k );
						if ( gcs && gcs->aiState < AISTATE_COMBAT ) {
							SofiaAI_TryBark( guard, gst, ORDERSDENYSOUNDSCRIPT );
							if ( gcs->aiState < AISTATE_QUERY ) {
								AICast_StateChange( gcs, AISTATE_QUERY );
							}
						}
					}
				}
			}
			g_sofiaDoorState[i] = curState;
			continue;
		}

		if ( ent->health <= 0 ) {
			if ( ent->client && !SofiaAI_IsNonTactical( ent ) && ( ( level.time / 50 ) + i ) % 10 == 0 ) {
				int k;
				for ( k = 1; k < level.num_entities && k < MAX_GENTITIES; k++ ) {
					gentity_t *ally = &g_entities[k];
					sofiaAIState_t *ast = &g_sofiaAIState[k];
					cast_state_t *acs;
					if ( !ally->inuse || !ally->client || ally->health <= 0 || ally->aiTeam != ent->aiTeam ||
						 SofiaAI_IsNonTactical( ally ) ) {
						continue;
					}
					acs = AICast_GetCastState( k );
					/* Pre-combat body discovery: patrolling guard spots fallen ally in forward FOV */
					if ( acs && acs->aiState < AISTATE_COMBAT &&
						 VectorDistance( ent->r.currentOrigin, ally->r.currentOrigin ) <= 360.0f ) {
						trace_t bodyTr;
						vec3_t eye, forward, toBody;
						AngleVectors( ally->client->ps.viewangles, forward, NULL, NULL );
						VectorSubtract( ent->r.currentOrigin, ally->r.currentOrigin, toBody );
						VectorNormalize( toBody );
						if ( DotProduct( forward, toBody ) > 0.25f ) {
							VectorCopy( ally->r.currentOrigin, eye );
							eye[2] += 36.0f;
							trap_Trace( &bodyTr, eye, NULL, NULL, ent->r.currentOrigin, ally->s.number, CONTENTS_SOLID );
							if ( bodyTr.fraction >= 0.95f ) {
								SofiaAI_TryBark( ally, ast, ORDERSDENYSOUNDSCRIPT );
								if ( acs->aiState < AISTATE_QUERY ) {
									AICast_StateChange( acs, AISTATE_QUERY );
								}
							}
						}
					}
				}
			}
			if ( st->wasAlive && ent->client && !SofiaAI_IsNonTactical( ent ) && g_sofiaMorale.integer ) {
				int k;
				for ( k = 1; k < level.num_entities; k++ ) {
					gentity_t *ally = &g_entities[k];
					sofiaAIState_t *ast = &g_sofiaAIState[k];
					if ( ally->inuse && ally->client && ally->health > 0 && ally->aiTeam == ent->aiTeam &&
						 !SofiaAI_IsNonTactical( ally ) ) {
						float d = VectorDistance( ent->r.currentOrigin, ally->r.currentOrigin );
						if ( d <= 600.0f ) {
							sofiaMoraleBand_t prevBand;
							if ( !ast->moraleInit ) {
								SofiaMorale_Init( &ast->morale );
								ast->moraleInit = qtrue;
							}
							prevBand = ast->morale.band;
							SofiaMorale_OnAllyDeath( &ast->morale, d, 600.0f, ast->personaInit ? ast->persona.reactionMult : 1.0f );
							if ( ast->morale.band != prevBand && ast->morale.band >= MORALE_SHAKEN ) {
								SofiaAI_TryBark( ally, ast, ORDERSDENYSOUNDSCRIPT );
							}
						}
					}
				}
			}
			st->wasAlive = qfalse;
			st->suppression = 0.0f;
			st->pinned = qfalse;
			st->lastSuppTime = 0;
			st->tickSuppAdded = 0.0f;
			st->radioStartTime = 0;
			st->moveUntil = 0;
			st->moveSpeed = 0.0f;
			continue;
		}

		if ( st->suppression > 0.0f ) {
			st->suppression = SofiaAI_DecaySuppression( st->suppression, 0.1f );
			st->pinned = SofiaAI_IsPinnedHysteresis( st->suppression, st->pinned ) ? qtrue : qfalse;
		} else {
			st->pinned = qfalse;
		}

		{
			int radioDelay = ( SofiaAI_IsDirectorEnabled() && g_director.state == DIRECTOR_RELAX ) ? 2800 : 2000;
			if ( SofiaAI_RadioAlertReady( st->radioStartTime, level.time, radioDelay, 1 ) ) {
				st->radioStartTime = 0;
				if ( plAlive ) {
					AICast_AudibleEvent( 0, st->radioPos, 1024.0f );
				}
			}
		}

		if ( ent->client && plAlive && ent->aiTeam != pl->aiTeam &&
			 !SofiaAI_IsNonTactical( ent ) && SofiaAI_IsActionAllowed( i ) ) {
			qboolean dodged = qfalse;
			float distToPl;

			/* Grenade dodging runs even if guard was not yet in full combat state */
			for ( g = 0; g < numGrenades; g++ ) {
				float gd = VectorDistance( ent->r.currentOrigin, grenades[g] );
				if ( SofiaAI_ShouldDodgeGrenade( gd, 220.0f ) ) {
					vec3_t away, side;
					VectorSubtract( ent->r.currentOrigin, grenades[g], away );
					away[2] = 0.0f;
					if ( VectorNormalize( away ) < 0.001f ) {
						away[0] = 1.0f;
						away[1] = 0.0f;
					}
					if ( SofiaAI_TrySetMoveIntent( ent, st, away, 240.0f, 250 ) ) {
						dodged = qtrue;
						break;
					}
					/* Wall behind guard: dive perpendicular instead */
					side[0] = -away[1];
					side[1] = away[0];
					side[2] = 0.0f;
					if ( i % 2 == 0 ) {
						VectorNegate( side, side );
					}
					if ( SofiaAI_TrySetMoveIntent( ent, st, side, 240.0f, 250 ) ) {
						dodged = qtrue;
						break;
					}
					VectorNegate( side, side );
					if ( SofiaAI_TrySetMoveIntent( ent, st, side, 240.0f, 250 ) ) {
						dodged = qtrue;
						break;
					}
				}
			}

			if ( dodged ) {
				st->pieActive = qfalse;
				continue;
			}

			SofiaAI_EnsurePersona( ent, st );
			st->wasAlive = qtrue;
			if ( !st->moraleInit ) {
				SofiaMorale_Init( &st->morale );
				st->moraleInit = qtrue;
			}
			if ( g_sofiaMorale.integer ) {
				int maxHp = ent->client->ps.stats[STAT_MAX_HEALTH];
				if ( ent->health > 0 && maxHp > 0 && ( (float)ent->health / (float)maxHp ) < 0.35f ) {
					SofiaMorale_OnShock( &st->morale, 0.05f );
				}
				SofiaMorale_TickRecovery( &st->morale, 0.1f, st->pinned ? 1 : 0, activeSquad );
			}

			if ( !SofiaAI_IsInCombat( i ) ) {
				cast_state_t *cs = AICast_GetCastState( i );

				/* Doorway "pie-ing" during LKP search */
				if ( cs && level.time >= st->interruptUntil &&
					 g_survivalLkpTime > 0 && ( level.time - g_survivalLkpTime ) < 25000 ) {
					int dIdx;
					qboolean nearDoor = qfalse;
					for ( dIdx = 0; dIdx < numDoors; dIdx++ ) {
						// shortcut: 140u doorway threshold radius, upgrade to portal-area check if needed
						if ( VectorDistance( ent->r.currentOrigin, doorCenters[dIdx] ) <= 140.0f ) {
							nearDoor = qtrue;
							break;
						}
					}
					if ( nearDoor ) {
						float progress;
						vec3_t toLkp, ang;
						if ( !st->pieActive ) {
							st->pieActive = qtrue;
							st->pieStartTime = level.time;
							VectorSubtract( g_survivalLkp, ent->r.currentOrigin, toLkp );
							vectoangles( toLkp, ang );
							st->pieBaseYaw = ang[YAW];
						}
						progress = (float)( level.time - st->pieStartTime ) / 2200.0f;
						cs->ideal_viewangles[YAW] = AngleMod( st->pieBaseYaw + SofiaAI_DoorPieYawOffset( progress, 40.0f ) );
						VectorSubtract( g_survivalLkp, ent->r.currentOrigin, toLkp );
						toLkp[2] = 0.0f;
						if ( VectorNormalize( toLkp ) > 0.01f ) {
							SofiaAI_TrySetMoveIntent( ent, st, toLkp, 75.0f, 200 );
						}
						if ( progress >= 1.0f ) {
							st->pieStartTime = level.time;
						}
					} else {
						st->pieActive = qfalse;
					}
				} else {
					st->pieActive = qfalse;
				}

				/* Post-combat nervous de-escalation */
				if ( cs && level.time < st->deescalateUntil ) {
					int wp = ent->client->ps.weapon;
					int clipIdx = ( wp > WP_NONE && wp < MAX_WEAPONS ) ? BG_FindClipForWeapon( wp ) : 0;
					int ammoIdx = ( wp > WP_NONE && wp < MAX_WEAPONS ) ? BG_FindAmmoForWeapon( wp ) : 0;
					if ( clipIdx > WP_NONE && ammoIdx > WP_NONE &&
						 ent->client->ps.weaponstate != WEAPON_RELOADING &&
						 ent->client->ps.ammo[ammoIdx] > 0 &&
						 ent->client->ps.ammoclip[clipIdx] < (int)ammoTable[wp].uses ) {
						trap_EA_Reload( i );
					}
					if ( level.time >= st->nextSweepTime ) {
						float sweep = ( ( i + g_aiTickCounter ) & 1 ) ? 45.0f : -45.0f;
						cs->ideal_viewangles[YAW] = AngleMod( ent->client->ps.viewangles[YAW] + sweep );
						st->nextSweepTime = level.time + 2500;
					}
					if ( !st->checkedFallenAlly ) {
						int k;
						for ( k = 1; k < level.num_entities; k++ ) {
							gentity_t *ally = &g_entities[k];
							if ( ally->inuse && ally->client && ally->health <= 0 &&
								 ally->aiTeam == ent->aiTeam &&
								 VectorDistance( ent->r.currentOrigin, ally->r.currentOrigin ) <= 300.0f ) {
								vec3_t toAlly, ang;
								VectorSubtract( ally->r.currentOrigin, ent->r.currentOrigin, toAlly );
								vectoangles( toAlly, ang );
								cs->ideal_viewangles[YAW] = ang[YAW];
								toAlly[2] = 0.0f;
								if ( VectorNormalize( toAlly ) > 0.01f ) {
									SofiaAI_TrySetMoveIntent( ent, st, toAlly, 80.0f, 1500 );
								}
								st->checkedFallenAlly = qtrue;
								break;
							}
						}
					}
				}
				continue;
			}
			st->pieActive = qfalse;

			distToPl = VectorDistance( ent->r.currentOrigin, pl->r.currentOrigin );
			{
				sofiaAITier_t tier = SofiaAI_ClassifyTier(
					1, 0, 1,
					( level.time < st->interruptUntil || plHasMelee ) ? 1 : 0,
					distToPl * distToPl,
					320.0f * 320.0f,
					SOFIA_COMBAT_SQUAD_RANGE * SOFIA_COMBAT_SQUAD_RANGE );
				if ( !SofiaAI_ShouldRunTier( tier, i, g_aiTickCounter ) ) {
					continue;
				}
			}

			if ( SofiaAI_ShouldMeleeBackpedal( distToPl, plHasMelee ) ) {
				vec3_t away;
				VectorSubtract( ent->r.currentOrigin, pl->r.currentOrigin, away );
				away[2] = 0.0f;
				VectorNormalize( away );
				SofiaAI_TrySetMoveIntent( ent, st, away, 180.0f, 250 );
			} else if ( SofiaAI_NeedsReloadCover( ent ) ) {
				vec3_t away;
				VectorSubtract( ent->r.currentOrigin, pl->r.currentOrigin, away );
				away[2] = 0.0f;
				VectorNormalize( away );
				SofiaAI_TrySetMoveIntent( ent, st, away, 120.0f, 250 );
			} else if ( st->pinned ) {
				ent->client->ps.pm_flags |= PMF_DUCKED;
			} else if ( SofiaAI_IsHotSpotActive(
							ent->r.currentOrigin,
							st->hotSpotPos,
							st->hotSpotTime,
							level.time,
							(int)( 6500.0f * st->persona.coverHoldMult ),
							56.0f ) ) {
				vec3_t right, dir;
				if ( st->hotSpotCrouched ) {
					ent->client->ps.pm_flags &= ~PMF_DUCKED;
				} else {
					ent->client->ps.pm_flags |= PMF_DUCKED;
				}
				VectorSubtract( pl->r.currentOrigin, ent->r.currentOrigin, dir );
				right[0] = -dir[1];
				right[1] = dir[0];
				right[2] = 0.0f;
				if ( VectorNormalize( right ) > 0.01f ) {
					if ( i % 2 == 0 ) {
						VectorNegate( right, right );
					}
					if ( !SofiaAI_TrySetMoveIntent( ent, st, right, 110.0f, 250 ) ) {
						VectorNegate( right, right );
						SofiaAI_TrySetMoveIntent( ent, st, right, 110.0f, 250 );
					}
				}
			} else if ( st->suppression >= 0.35f ) {
				vec3_t right, dir;
				VectorSubtract( pl->r.currentOrigin, ent->r.currentOrigin, dir );
				right[0] = -dir[1];
				right[1] = dir[0];
				right[2] = 0.0f;
				VectorNormalize( right );
				if ( i % 2 == 0 ) {
					VectorNegate( right, right );
				}
				if ( !SofiaAI_TrySetMoveIntent( ent, st, right, 95.0f, 250 ) ) {
					VectorNegate( right, right );
					SofiaAI_TrySetMoveIntent( ent, st, right, 95.0f, 250 );
				}
			} else if ( distToPl >= SOFIA_FLUSH_MIN_DIST &&
						( ent->client->ps.ammoclip[WP_GRENADE_LAUNCHER] > 0 || ent->client->ps.ammoclip[WP_GRENADE_PINEAPPLE] > 0 ) &&
						SofiaAI_ShouldFlushGrenade(
							( st->lkpGullible && level.time < st->lkpPredUntil ) ? 4000 : g_campTimeMs,
							VectorDistance( ent->r.currentOrigin, ( st->lkpGullible && level.time < st->lkpPredUntil ) ? st->lkpPredPos : g_campOrigin ),
							level.time - g_lastFlushTime ) ) {
				trace_t trUp, trFwd;
				vec3_t overhead, start, fwdCheck, dir;
				int nadeWp = ( ent->client->ps.ammoclip[WP_GRENADE_LAUNCHER] > 0 ) ? WP_GRENADE_LAUNCHER : WP_GRENADE_PINEAPPLE;
				const float *flushTarget = ( st->lkpGullible && level.time < st->lkpPredUntil ) ? st->lkpPredPos : g_campOrigin;

				VectorCopy( ent->r.currentOrigin, overhead );
				overhead[2] += 64.0f;
				trap_Trace( &trUp, ent->r.currentOrigin, NULL, NULL, overhead, i, MASK_SOLID );

				VectorCopy( ent->r.currentOrigin, start );
				start[2] += 36.0f;
				VectorSubtract( flushTarget, start, dir );
				VectorNormalize( dir );
				dir[2] += 0.35f;
				VectorNormalize( dir );
				VectorMA( start, 96.0f, dir, fwdCheck );
				trap_Trace( &trFwd, start, NULL, NULL, fwdCheck, i, MASK_SOLID );

				if ( trUp.fraction >= 0.9f && trFwd.fraction >= 0.9f && SofiaAI_TryClaimGrenade( &slots ) ) {
					fire_grenade( ent, start, dir, nadeWp );
					ent->client->ps.ammoclip[nadeWp]--;
					g_lastFlushTime = level.time;
					g_campTimeMs = 0;
				}
			} else if ( distToPl < SOFIA_COMBAT_SQUAD_RANGE ) {
				int roleIdx = squadIdx++;
				sofiaUtilityInput_t uIn;
				sofiaUtilityAction_t chosen;
				int hasNade = ( ent->client->ps.ammoclip[WP_GRENADE_LAUNCHER] > 0 || ent->client->ps.ammoclip[WP_GRENADE_PINEAPPLE] > 0 ) ? 1 : 0;

				if ( st->lastFireTime > 0 && ( level.time - st->lastFireTime ) < 1500 ) {
					st->stalenessMs += SOFIA_TICK_INTERVAL_MS;
				} else if ( st->stalenessMs > 0 ) {
					st->stalenessMs -= SOFIA_TICK_INTERVAL_MS;
					if ( st->stalenessMs < 0 ) st->stalenessMs = 0;
				}

				memset( &uIn, 0, sizeof( uIn ) );
				uIn.distToPlayer = distToPl;
				uIn.preferredDist = preferredDist;
				uIn.suppression = st->suppression;
				uIn.stalenessSec = (float)st->stalenessMs * 0.001f;
				uIn.needsReload = SofiaAI_NeedsReloadCover( ent ) ? 1 : 0;
				uIn.hasGrenade = hasNade;
				uIn.hasAcousticFlank = ( st->acousticTime > 0 && ( level.time - st->acousticTime ) < 3000 ) ? 1 : 0;
				uIn.hasLkp = ( g_survivalLkpTime > 0 && ( level.time - g_survivalLkpTime ) < 25000 ) ? 1 : 0;
				uIn.isPinned = st->pinned ? 1 : 0;
				uIn.canAdvanceSlot = ( slots.usedAdvance < slots.maxAdvance ) ? 1 : 0;
				uIn.canFlankSlot = ( SofiaAI_AssignSquadRole( roleIdx ) == SOFIA_ROLE_FLANK && slots.usedFlank < slots.maxFlank ) ? 1 : 0;
				uIn.canGrenadeSlot = ( slots.usedGrenade < slots.maxGrenade ) ? 1 : 0;
				uIn.currentAction = st->lastAction;
				uIn.seed = i + g_aiTickCounter;
				if ( g_sofiaDynamicScripting.integer ) {
					uIn.playbookMult[0] = g_playbookWeights.weights[PLAYBOOK_SUPPRESS_FLANK];
					uIn.playbookMult[1] = g_playbookWeights.weights[PLAYBOOK_GRENADE_FLUSH];
					uIn.playbookMult[2] = g_playbookWeights.weights[PLAYBOOK_AGGRESSIVE_PUSH];
					uIn.playbookMult[3] = g_playbookWeights.weights[PLAYBOOK_DEFENSIVE_BOUND];
				} else {
					uIn.playbookMult[0] = uIn.playbookMult[1] = uIn.playbookMult[2] = uIn.playbookMult[3] = 1.0f;
				}
				if ( SofiaAI_IsDirectorEnabled() && g_director.state == DIRECTOR_RELAX ) {
					uIn.playbookMult[0] *= 0.80f;
					uIn.playbookMult[2] *= 0.80f;
				}
				if ( g_sofiaMorale.integer ) {
					float mSup, mBnd, mPsh;
					SofiaMorale_UtilityBias( &st->morale, &mSup, &mBnd, &mPsh );
					uIn.playbookMult[0] *= mSup;
					uIn.playbookMult[3] *= mBnd;
					uIn.playbookMult[2] *= mPsh;
				}
				if ( g_sofiaRoomPlanner.integer && g_portalGraph.count > 0 ) {
					sofiaPlanGoal_t goal = SofiaPlanner_SelectPlan(
						&g_portalGraph,
						( st->morale.band == MORALE_BROKEN ) ? 1 : 0,
						ent->r.currentOrigin,
						g_survivalLkpTime > 0 ? g_survivalLkp : pl->r.currentOrigin,
						level.time );
					if ( goal == PLAN_PIN_AND_FLANK && uIn.canFlankSlot ) {
						uIn.playbookMult[0] *= 1.25f;
					} else if ( goal == PLAN_FALLBACK_REGROUP ) {
						uIn.playbookMult[2] *= 0.30f;
					}
				}

				chosen = SofiaUtil_SelectAction( &uIn, NULL );
				if ( chosen != st->lastAction ) {
					st->lastAction = chosen;
					switch ( chosen ) {
					case UTILITY_FLANK_DOORWAY:
						SofiaAI_TryBark( ent, st, FOLLOWSOUNDSCRIPT );
						break;
					case UTILITY_SUPPRESS:
						SofiaAI_TryBark( ent, st, ATTACKSOUNDSCRIPT );
						break;
					case UTILITY_FLUSH_GRENADE:
						SofiaAI_TryBark( ent, st, ATTACKSOUNDSCRIPT );
						break;
					case UTILITY_RELOAD_COVER:
						SofiaAI_TryBark( ent, st, ORDERSDENYSOUNDSCRIPT );
						break;
					case UTILITY_PUSH_LKP:
						SofiaAI_TryBark( ent, st, STAYSOUNDSCRIPT );
						break;
					default:
						break;
					}
				}

				/* Respect WeaponThreatRange: give ground vs shotguns/explosives instead of rushing in */
				if ( preferredDist >= 600.0f && distToPl < preferredDist * 0.65f ) {
					vec3_t away;
					VectorSubtract( ent->r.currentOrigin, pl->r.currentOrigin, away );
					away[2] = 0.0f;
					VectorNormalize( away );
					if ( !SofiaAI_TrySetMoveIntent( ent, st, away, 130.0f, 250 ) ) {
						vec3_t side;
						side[0] = -away[1];
						side[1] = away[0];
						side[2] = 0.0f;
						if ( roleIdx % 2 == 0 ) {
							VectorNegate( side, side );
						}
						SofiaAI_TrySetMoveIntent( ent, st, side, 100.0f, 250 );
					}
				} else if ( chosen == UTILITY_BOUND_COVER &&
							SofiaAI_ShouldBoundAdvance( roleIdx, level.time, st->pinned ) &&
							SofiaAI_TryClaimAdvance( &slots ) ) {
					vec3_t fwd;
					VectorSubtract( pl->r.currentOrigin, ent->r.currentOrigin, fwd );
					fwd[2] = 0.0f;
					VectorNormalize( fwd );
					SofiaAI_TrySetMoveIntent( ent, st, fwd, 90.0f, 250 );
				} else if ( chosen == UTILITY_FLANK_DOORWAY && SofiaAI_TryClaimFlank( &slots ) ) {
					vec3_t right, dir;
					float flankSpd = ( g_sofiaPlayerStyle == SOFIA_STYLE_SNIPER ) ? 105.0f : 65.0f;
					if ( st->acousticTime > 0 && ( level.time - st->acousticTime ) < 3000 &&
						 DotProduct( st->acousticDir, st->acousticDir ) > 0.01f ) {
						VectorCopy( st->acousticDir, dir );
					} else {
						VectorSubtract( pl->r.currentOrigin, ent->r.currentOrigin, dir );
					}
					right[0] = -dir[1];
					right[1] = dir[0];
					right[2] = 0.0f;
					VectorNormalize( right );
					if ( roleIdx % 4 >= 2 ) {
						VectorNegate( right, right );
					}
					if ( !SofiaAI_TrySetMoveIntent( ent, st, right, flankSpd, 250 ) ) {
						VectorNegate( right, right );
						SofiaAI_TrySetMoveIntent( ent, st, right, flankSpd, 250 );
					}
				}
			}
		}
	}

	g_doorsInitialized = qtrue;
	if ( !g_portalGraphBuilt && g_sofiaRoomPlanner.integer ) {
		SofiaPlanner_BuildAdjacency( &g_portalGraph, 900.0f );
		g_portalGraphBuilt = qtrue;
	}

	/* EMA playstyle classification & combat-gated anti-camp tracking */
	if ( plAlive ) {
		SofiaAI_UpdatePlaystyleAndCamp( pl, nearestCombatDist, activeSquad );
	}

	/* Coordinated LKP pack search & Survival hunting */
	if ( plAlive &&
		 ( ( g_gametype.integer == GT_SURVIVAL && g_sofiaSurvivalHunt.integer ) || g_sofiaAI.integer ) &&
		 level.time >= g_nextSurvHuntTick ) {
		SofiaAI_UpdateSurvivalHunt( pl );
	}

	if ( plAlive && SofiaAI_IsDirectorEnabled() ) {
		float hpPressure = ( pl->health < 40 ) ? 0.04f : 0.0f;
		float squadPressure = ( activeSquad >= 3 ) ? 0.02f : 0.0f;
		SofiaDir_UpdateDirector( &g_director, hpPressure + squadPressure, 0.1f, level.time );
	}

	if ( g_sofiaAiTelemetry.integer && activeSquad > 0 && ( level.time - g_lastTelemSampleTime ) >= 1000 ) {
		SofiaAI_SampleTelemetry( pl, plAlive, activeSquad );
	}
}

void G_SofiaAI_ApplyMoveInput( int entityNum, vec3_t dir, float *speed ) {
	sofiaAIState_t *st;
	gentity_t *self;
	vec3_t sep = { 0.0f, 0.0f, 0.0f };
	int i;
	const float sepRadius = 56.0f;
	const float sepRadiusSq = sepRadius * sepRadius;

	G_SofiaAIEnsureCvar();
	if ( !g_sofiaAI.integer || !speed || entityNum <= 0 || entityNum >= MAX_GENTITIES ) {
		return;
	}
	self = &g_entities[entityNum];
	if ( !self->inuse || !self->client || self->health <= 0 || SofiaAI_IsNonTactical( self ) ) {
		return;
	}

	st = &g_sofiaAIState[entityNum];

	/* Urgent dodges/backpedals override; tactical repositions only fill idle movement */
	if ( st->moveUntil > level.time && st->moveUntil <= level.time + 5000 && st->moveSpeed > 0.0f ) {
		if ( *speed < 1.0f || st->moveSpeed >= 180.0f ) {
			VectorCopy( st->moveDir, dir );
			*speed = st->moveSpeed;
			return;
		}
	}

	/* Squad separation: gently push apart overlapping / crowded same-team AI */
	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t *other = &g_entities[i];
		float dx, dy, dz, distSq, dist, weight;

		if ( i == entityNum || !other->inuse || !other->client || other->health <= 0 ) {
			continue;
		}
		if ( !other->aiCharacter || other->aiTeam != self->aiTeam ) {
			continue;
		}
		dz = self->r.currentOrigin[2] - other->r.currentOrigin[2];
		if ( dz > 48.0f || dz < -48.0f ) {
			continue;
		}
		dx = self->r.currentOrigin[0] - other->r.currentOrigin[0];
		dy = self->r.currentOrigin[1] - other->r.currentOrigin[1];
		distSq = dx * dx + dy * dy;
		if ( distSq >= sepRadiusSq ) {
			continue;
		}
		if ( distSq < 1.0f ) {
			/* Exact overlap: deterministic opposite-side breakaway */
			float angle = (float)( ( entityNum * 137 ) % 360 ) * ( M_PI / 180.0f );
			sep[0] += cosf( angle );
			sep[1] += sinf( angle );
		} else {
			dist = sqrtf( distSq );
			weight = ( sepRadius - dist ) / sepRadius;
			sep[0] += ( dx / dist ) * weight;
			sep[1] += ( dy / dist ) * weight;
		}
	}

	if ( sep[0] != 0.0f || sep[1] != 0.0f ) {
		float sepLen = sqrtf( sep[0] * sep[0] + sep[1] * sep[1] );
		if ( sepLen > 0.001f ) {
			sep[0] /= sepLen;
			sep[1] /= sepLen;
			sep[2] = 0.0f;
			if ( *speed < 1.0f ) {
				VectorCopy( sep, dir );
				*speed = 110.0f;
			} else {
				dir[0] += sep[0] * 0.65f;
				dir[1] += sep[1] * 0.65f;
				VectorNormalize( dir );
			}
		}
	}
}

#else
typedef int sofia_g_ai_empty_tu;
#endif
