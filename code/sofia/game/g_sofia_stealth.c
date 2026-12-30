#include "g_sofia_stealth_internal.h"
#if USE_SOFIA_STEALTH

typedef struct {
	int yaw;
	float suspicion;
} sofiaHudEntry_t;

sofiaStealthState_t g_stealth[MAX_GENTITIES];
int g_lastGunfireTime[MAX_GENTITIES];
int g_lastMuzzleFlashTime = -10000;
float g_sofiaPlayerLight = 1.0f;
static int g_nextStealthTick = 0;
static int g_lastStealthLevelTime = 0;



sofiaSunState_t g_sunState;
static char g_lastSentHud[512] = "";
static qboolean g_hudForceSync = qtrue;

vmCvar_t g_sofiaStealth;
static vmCvar_t g_sofiaExemptBosses;
static qboolean g_sofiaStealthCvarInit = qfalse;

/* AICast_SofiaDeescalate is declared in ai_cast.h */

void G_SofiaStealthEnsureCvar( void ) {
	if ( !g_sofiaStealthCvarInit ) {
		trap_Cvar_Register( &g_sofiaStealth, "g_sofiaStealth", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_sofiaExemptBosses, "g_sofiaExemptBosses", "0", CVAR_ARCHIVE );
		g_sofiaStealthCvarInit = qtrue;
	}
}

void G_SofiaStealthUpdateCvars( void ) {
	G_SofiaStealthEnsureCvar();
	trap_Cvar_Update( &g_sofiaStealth );
	trap_Cvar_Update( &g_sofiaExemptBosses );
}

static void SofiaStealth_ResetGunfireTimes( int baseTime ) {
	int i;
	int initial = baseTime - 10000;
	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		g_lastGunfireTime[i] = initial;
	}
}

void SofiaStealth_SyncTimers( void ) {
	if ( level.time < g_lastStealthLevelTime ) {
		/* Quickload or map restart moved level.time backward; clear stale state */
		memset( g_stealth, 0, sizeof( g_stealth ) );
		SofiaStealth_ResetGunfireTimes( level.time );
		g_lastMuzzleFlashTime = level.time - 10000;
		g_nextStealthTick = 0;
		g_cachedVisTime = -1;
		g_cachedFloorTraceTime = -1;
		memset( &g_sunState, 0, sizeof( g_sunState ) );
		g_lastSentHud[0] = '\0';
		g_hudForceSync = qtrue;
	}
	g_lastStealthLevelTime = level.time;
}

qboolean SofiaStealth_IsBossOrSpecial( const gentity_t *ent ) {
	if ( !g_sofiaExemptBosses.integer ) {
		return qfalse;
	}
	return ( G_Sofia_IsMindlessOrBeast( ent ) || G_Sofia_IsBossOrSpecial( ent, qtrue ) ) ? qtrue : qfalse;
}

qboolean SofiaStealth_IsActionAllowed( int entNum ) {
	return G_Sofia_IsActionAllowed( entNum );
}

qboolean SofiaStealth_IsSilencedWeapon( int weapon ) {
	switch ( weapon ) {
	case WP_SILENCER:
	case WP_STEN:
	case WP_SNOOPERSCOPE:
	case WP_KNIFE:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean SofiaStealth_IsHeavyWeapon( int weapon ) {
	switch ( weapon ) {
	case WP_MAUSER:
	case WP_SNIPERRIFLE:
	case WP_VENOM:
	case WP_FG42:
	case WP_MP44:
	case WP_PANZERFAUST:
		return qtrue;
	default:
		return qfalse;
	}
}

void G_SofiaStealthInit( void ) {
	memset( g_stealth, 0, sizeof( g_stealth ) );
	SofiaStealth_ResetGunfireTimes( 0 );
	g_lastMuzzleFlashTime = -10000;
	g_sofiaPlayerLight = 1.0f;
	g_nextStealthTick = 0;
	g_lastStealthLevelTime = 0;
	g_cachedVisTime = -1;
	g_cachedFloorTraceTime = -1;
	memset( &g_sunState, 0, sizeof( g_sunState ) );
	g_lastSentHud[0] = '\0';
	g_hudForceSync = qtrue;
	G_SofiaStealthUpdateCvars();
}


void G_SofiaStealth_Tick( void ) {
	char buf[512];
	sofiaHudEntry_t entries[SOFIA_MAX_HUD_INDICATORS];
	int i, j, count = 0;
	gentity_t *pl = &g_entities[0];
	qboolean plAlive;

	G_SofiaStealthUpdateCvars();
	SofiaStealth_SyncTimers();
	if ( !g_sofiaStealth.integer ) {
		if ( g_lastSentHud[0] != '\0' ) {
			g_lastSentHud[0] = '\0';
			g_hudForceSync = qfalse;
			/* cg_sofia_stealth HUD is not ported on vulkan-restart */
			/* trap_SendServerCommand( -1, "sofia_stealth " ); */
		}
		return;
	}
	if ( level.time < g_nextStealthTick ) {
		return;
	}
	g_nextStealthTick = level.time + SOFIA_STEALTH_TICK_MS;

	plAlive = ( pl->inuse && pl->client && pl->health > 0 ) ? qtrue : qfalse;

	for ( i = 1; i < level.num_entities; i++ ) {
		sofiaStealthState_t *st = &g_stealth[i];
		gentity_t *ent = &g_entities[i];
		qboolean recentlySeen;

		if ( !ent->inuse ) {
			if ( st->suspicion > 0.0f || st->wasAlerted || st->needsDeescalate || st->lastSeenTime != 0 ) {
				memset( st, 0, sizeof( *st ) );
			}
			continue;
		}

		if ( ent->health <= 0 ) {
			st->suspicion = 0.0f;
			st->hadLOS = qfalse;
			st->needsDeescalate = qfalse;
			continue;
		}

		recentlySeen = ( st->hadLOS || ( st->lastSeenTime > 0 && ( level.time - st->lastSeenTime ) < SOFIA_LOS_GRACE_MS ) ) ? qtrue : qfalse;

		if ( !recentlySeen ) {
			if ( st->suspicion > 0.0f ) {
				st->suspicion = SofiaStealth_StepSuspicion( st->suspicion, 0, 1.0f, 0.0f, SOFIA_MAX_SIGHT_DIST, 0.1f );
			}
			/* Check 30s de-escalation even after suspicion has already decayed to 0.0 */
			if ( st->needsDeescalate && st->lastSeenTime > 0 &&
				 SofiaStealth_ShouldDeescalate( st->suspicion, level.time - st->lastSeenTime, SOFIA_DEESCALATE_DELAY_MS ) ) {
				st->suspicion = 0.0f;
				st->needsDeescalate = qfalse;
				AICast_SofiaDeescalate( i );
			}
		}
		st->hadLOS = qfalse;

		if ( st->suspicion > 0.05f && plAlive && ent->client && ent->aiTeam != pl->aiTeam ) {
			vec3_t dir, ang;
			float relYaw;
			int yawInt;

			VectorSubtract( ent->r.currentOrigin, pl->r.currentOrigin, dir );
			vectoangles( dir, ang );
			relYaw = AngleSubtract( ang[YAW], pl->client->ps.viewangles[YAW] );
			yawInt = (int)relYaw;

			/* Keep the top 8 highest-suspicion threats sorted descending */
			if ( count < SOFIA_MAX_HUD_INDICATORS ) {
				entries[count].yaw = yawInt;
				entries[count].suspicion = st->suspicion;
				count++;
			} else if ( st->suspicion > entries[SOFIA_MAX_HUD_INDICATORS - 1].suspicion ) {
				entries[SOFIA_MAX_HUD_INDICATORS - 1].yaw = yawInt;
				entries[SOFIA_MAX_HUD_INDICATORS - 1].suspicion = st->suspicion;
			} else {
				continue;
			}

			for ( j = count - 1; j > 0 && entries[j].suspicion > entries[j - 1].suspicion; j-- ) {
				sofiaHudEntry_t tmp = entries[j - 1];
				entries[j - 1] = entries[j];
				entries[j] = tmp;
			}
		}
	}

	buf[0] = '\0';
	for ( i = 0; i < count; i++ ) {
		Q_strcat( buf, sizeof( buf ), va( "%s%d,%.2f", i ? " " : "", entries[i].yaw, entries[i].suspicion ) );
	}

	if ( g_hudForceSync || strcmp( buf, g_lastSentHud ) != 0 ) {
		Q_strncpyz( g_lastSentHud, buf, sizeof( g_lastSentHud ) );
		g_hudForceSync = qfalse;
		/* cg_sofia_stealth HUD is not ported on vulkan-restart */
		/* trap_SendServerCommand( -1, va( "sofia_stealth %s", buf ) ); */
	}
}


#else
typedef int sofia_g_stealth_empty_tu;
#endif
