#include "../../game/g_local.h"
#include "g_sofia_common.h"
#include "../../botlib/botlib.h"
#include "../../botlib/be_aas.h"
#include "../../botlib/be_ea.h"
#include "../../botlib/be_ai_gen.h"
#include "../../botlib/be_ai_goal.h"
#include "../../botlib/be_ai_move.h"
#include "../../game/ai_cast.h"

qboolean G_Sofia_IsMindlessOrBeast( const gentity_t *ent ) {
	if ( !ent ) {
		return qfalse;
	}
	switch ( ent->aiCharacter ) {
	case AICHAR_ZOMBIE:
	case AICHAR_ZOMBIE_SURV:
	case AICHAR_ZOMBIE_GHOST:
	case AICHAR_ZOMBIE_FLAME:
	case AICHAR_WARZOMBIE:
	case AICHAR_LOPER:
	case AICHAR_LOPER_SPECIAL:
	case AICHAR_DOG:
	case AICHAR_XSHEPHERD:
	case AICHAR_FLESH:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean G_Sofia_IsBossOrSpecial( const gentity_t *ent, qboolean exemptBosses ) {
	if ( !exemptBosses || !ent ) {
		return qfalse;
	}
	switch ( ent->aiCharacter ) {
	case AICHAR_PROTOSOLDIER:
	case AICHAR_SUPERSOLDIER:
	case AICHAR_SUPERSOLDIER_LAB:
	case AICHAR_HEINRICH:
	case AICHAR_HELGA:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean G_Sofia_IsActionAllowed( int entNum ) {
	cast_state_t *cs = AICast_GetCastState( entNum );
	if ( !cs || !cs->bs ) {
		return qfalse;
	}
	if ( cs->aiFlags & AIFL_DENYACTION ) {
		return qfalse;
	}
	return qtrue;
}
