#include "../../game/g_local.h"
#include "../../game/g_survival.h"
#include "g_sofia_rpc_state.h"

#if USE_SOFIA_DISCORD

static char g_lastRpcState[256] = "";
static int g_campaignKills = 0;
static int g_nextRpcUpdateTime = 0;
static int g_lastRpcLevelTime = 0;

void G_SofiaRpcState_Init( void ) {
	g_lastRpcState[0] = '\0';
	g_campaignKills = 0;
	g_nextRpcUpdateTime = 0;
	g_lastRpcLevelTime = 0;
}

void G_SofiaRpcState_Reset( void ) {
	g_lastRpcState[0] = '\0';
	g_campaignKills = 0;
}

void G_SofiaRpcState_OnCampaignKill( gentity_t *self, gentity_t *attacker ) {
	if ( self && self->client && self->client->ps.pm_type != PM_DEAD &&
		 attacker && attacker->client && !attacker->aiCharacter ) {
		g_campaignKills++;
	}
}

void G_SofiaRpcState_Update( void ) {
	gentity_t *pl = &g_entities[0];
	qboolean isSurvival = ( g_gametype.integer == GT_SURVIVAL ) ? qtrue : qfalse;
	int remTreas = 0;
	int i;
	char map[64] = "";
	char rpcBuf[256];
	const char *weap = "None";
	int hp = 0, secF = 0, treasF = 0, isSurv = 0, wave = 0, kills = 0, score = 0;

	if ( level.time < g_lastRpcLevelTime ) {
		G_SofiaRpcState_Reset();
		g_nextRpcUpdateTime = 0;
	}
	g_lastRpcLevelTime = level.time;

	if ( level.time < g_nextRpcUpdateTime ) {
		return;
	}
	g_nextRpcUpdateTime = level.time + 500;

	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t *ent = &g_entities[i];
		if ( ent->inuse && ent->item && ent->item->giType == IT_TREASURE && !( ent->flags & FL_NODRAW ) ) {
			remTreas++;
		}
	}

	trap_Cvar_VariableStringBuffer( "mapname", map, sizeof( map ) );
	if ( pl->inuse && pl->client ) {
		gitem_t *it = BG_FindItemForWeapon( pl->client->ps.weapon );
		hp = pl->health > 0 ? pl->health : 0;
		secF = pl->numSecretsFound;
		score = pl->client->ps.persistant[PERS_SCORE];
		kills = g_campaignKills;
		if ( it && it->pickup_name ) {
			weap = it->pickup_name;
		}
	}

	treasF = level.numTreasure - remTreas;
	if ( treasF < 0 ) {
		treasF = 0;
	}
	if ( isSurvival ) {
		isSurv = 1;
		wave = svParams.waveCount;
		kills = svParams.survivalKillCount;
	}

	Com_sprintf( rpcBuf, sizeof( rpcBuf ), "%s|%d|%s|%d|%d|%d|%d|%d|%d|%d|%d",
				 map, hp, weap, secF, level.numSecrets, treasF, level.numTreasure, isSurv, wave, kills, score );
	if ( strcmp( rpcBuf, g_lastRpcState ) != 0 ) {
		Q_strncpyz( g_lastRpcState, rpcBuf, sizeof( g_lastRpcState ) );
		trap_Cvar_Set( "cl_sofiaRpcState", rpcBuf );
	}
}

#else
typedef int sofia_rpc_state_empty_tu_dummy;
#endif
