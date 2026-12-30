#include "g_sofia_ai_internal.h"

#if USE_SOFIA_AI

void G_SofiaAI_QueueRadioAlert( int entNum, vec3_t pos ) {
	G_SofiaAIEnsureCvar();
	SofiaAI_SyncTimers();
	if ( !g_sofiaAI.integer || entNum <= 0 || entNum >= MAX_GENTITIES ) {
		return;
	}
	if ( G_Sofia_IsMindlessOrBeast( &g_entities[entNum] ) ) {
		return;
	}
	if ( g_sofiaAIState[entNum].radioStartTime == 0 ) {
		g_sofiaAIState[entNum].radioStartTime = level.time;
		VectorCopy( pos, g_sofiaAIState[entNum].radioPos );
	}
	VectorCopy( pos, g_survivalLkp );
	g_survivalLkpTime = level.time;
	SofiaBelief_Reset( &g_squadBelief, pos, NULL, level.time );
	SofiaAI_TryBark( &g_entities[entNum], &g_sofiaAIState[entNum], ORDERSSOUNDSCRIPT );
}

void G_SofiaAI_NotifyInterrupt( int entNum ) {
	if ( entNum > 0 && entNum < MAX_GENTITIES ) {
		g_sofiaAIState[entNum].interruptUntil = level.time + 500;
	}
}

void G_SofiaAI_SetAcousticCue( int entNum, const vec3_t apparentPos, const vec3_t incomingDir, int pathType ) {
	sofiaAIState_t *st;
	if ( entNum <= 0 || entNum >= MAX_GENTITIES ) {
		return;
	}
	st = &g_sofiaAIState[entNum];
	if ( apparentPos ) {
		VectorCopy( apparentPos, st->acousticPos );
	}
	if ( incomingDir ) {
		VectorCopy( incomingDir, st->acousticDir );
	}
	st->acousticTime = level.time;
	st->acousticPathType = pathType;
}

void G_SofiaAI_ClearAcousticCue( int entNum ) {
	if ( entNum > 0 && entNum < MAX_GENTITIES ) {
		g_sofiaAIState[entNum].acousticTime = 0;
		g_sofiaAIState[entNum].acousticPathType = 0;
	}
}


#else
typedef int sofia_ai_squad_empty_tu;
#endif
