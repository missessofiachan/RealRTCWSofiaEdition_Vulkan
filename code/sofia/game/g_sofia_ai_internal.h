#ifndef G_SOFIA_AI_INTERNAL_H
#define G_SOFIA_AI_INTERNAL_H

#include "../sofia_config.h"

#if USE_SOFIA_AI

#include "../../game/g_local.h"
#include "g_sofia_common.h"
#include "../botlib/botlib.h"
#include "../botlib/be_aas.h"
#include "../botlib/be_ea.h"
#include "../botlib/be_ai_gen.h"
#include "../botlib/be_ai_goal.h"
#include "../botlib/be_ai_move.h"
#include "../botlib/botai.h"
#include "ai_cast.h"
#include "g_sofia_ai.h"
#include "g_sofia_ai_math.h"
#include "g_sofia_stealth.h"
#include "ai_sofia_utility.h"
#include "ai_sofia_belief.h"
#include "ai_sofia_director.h"
#include "ai_sofia_morale.h"
#include "ai_sofia_planner.h"
#include "ai_sofia_telemetry.h"

#define SOFIA_TICK_INTERVAL_MS 100
#define SOFIA_SURV_HUNT_INTERVAL 4000
#define SOFIA_MAX_TRACKED_NADES 8
#define SOFIA_COMBAT_SQUAD_RANGE 1200.0f
#define SOFIA_DOOR_PLAYER_RANGE 192.0f
#define SOFIA_MOVE_PROBE_DIST 48.0f
#define SOFIA_LEDGE_DROP_LIMIT 72.0f
#define SOFIA_FLUSH_MIN_DIST 220.0f
#define SOFIA_MAX_SUPP_PER_FRAME 0.14f

typedef struct {
	float suppression;
	qboolean pinned;
	int lastSuppTime;
	float tickSuppAdded;
	int radioStartTime;
	vec3_t radioPos;
	vec3_t moveDir;
	float moveSpeed;
	int moveUntil;
	int interruptUntil;
	int lofCacheTime;
	qboolean lofCacheResult;
	vec3_t acousticPos;
	vec3_t acousticDir;
	int acousticTime;
	int acousticPathType;

	/* Turing Test Layer: transient per-actor state (never serialized) */
	qboolean personaInit;
	sofiaPersona_t persona;
	qboolean hadCombatLOS;
	int reactUntil;
	int startleUntil;
	qboolean aimTrackInit;
	vec3_t aimTrackPos;
	vec3_t aimTrackVel;
	int lastAimTrackTime;
	float burstTightness;
	int lastFireTime;
	vec3_t lkpPredPos;
	int lkpPredUntil;
	qboolean lkpGullible;
	vec3_t hotSpotPos;
	int hotSpotCrouched;
	int hotSpotTime;
	qboolean pieActive;
	int pieStartTime;
	float pieBaseYaw;
	int deescalateUntil;
	int nextSweepTime;
	qboolean checkedFallenAlly;
	int checkAllyUntil;

	/* Next-Gen Tactical AI: utility, staleness & audible barks */
	sofiaUtilityAction_t lastAction;
	int stalenessMs;
	int lastBarkTime;

	/* Wave 2: Morale & casualty tracking */
	sofiaMoraleState_t morale;
	qboolean moraleInit;
	qboolean wasAlive;
} sofiaAIState_t;

extern sofiaAIState_t g_sofiaAIState[MAX_GENTITIES];
extern sofiaPlaystyle_t g_sofiaPlayerStyle;
extern vec3_t g_survivalLkp;
extern int g_survivalLkpTime;
extern sofiaDynamicScripting_t g_playbookWeights;
extern sofiaDirector_t g_director;
extern sofiaSquadBelief_t g_squadBelief;

extern vmCvar_t g_sofiaAI;
extern vmCvar_t g_sofiaAiHardcore;
extern vmCvar_t g_sofiaAiCallouts;
extern vmCvar_t g_sofiaDynamicScripting;
extern vmCvar_t g_sofiaDirector;
extern vmCvar_t g_sofiaMorale;
extern vmCvar_t g_sofiaRoomPlanner;
extern vmCvar_t g_sofiaAiTelemetry;
extern vmCvar_t g_sofiaSurvivalHunt;
extern vmCvar_t g_sofiaExemptBosses;

void     G_SofiaAIEnsureCvar( void );
void     G_SofiaAIUpdateCvars( void );
void     G_SofiaAI_EnsureCvars( void );
void     G_SofiaAI_UpdateCvars( void );
qboolean SofiaAI_IsDirectorEnabled( void );
qboolean SofiaAI_IsActionAllowed( int entNum );
qboolean SofiaAI_IsNonTactical( const gentity_t *ent );
void     SofiaAI_EnsurePersona( const gentity_t *ent, sofiaAIState_t *st );
void     SofiaAI_TryBark( gentity_t *ent, sofiaAIState_t *st, int scriptIdx );
float    PointToSegmentClosest( const vec3_t p, const vec3_t a, const vec3_t b, vec3_t closestOut );
void     SofiaAI_EmitCallout( int entNum, const char *soundName );
void     SofiaAI_SyncTimers( void );

#endif /* USE_SOFIA_AI */

#endif /* G_SOFIA_AI_INTERNAL_H */
