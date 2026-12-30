#ifndef G_SOFIA_STEALTH_INTERNAL_H
#define G_SOFIA_STEALTH_INTERNAL_H

#include "../sofia_config.h"

#if USE_SOFIA_STEALTH

#include "../../game/g_local.h"
#include "g_sofia_common.h"
#include "../qcommon/qfiles.h"
#include "../botlib/botlib.h"
#include "../botlib/be_aas.h"
#include "../botlib/be_ea.h"
#include "../botlib/be_ai_gen.h"
#include "../botlib/be_ai_goal.h"
#include "../botlib/be_ai_move.h"
#include "../botlib/botai.h"
#include "ai_cast.h"
#include "g_sofia_ai.h"
#include "g_sofia_stealth.h"
#include "g_sofia_stealth_math.h"
#include "g_sofia_ai_math.h"
#include "g_sofia_acoustic_path_math.h"

#define SOFIA_STEALTH_TICK_MS 100
#define SOFIA_LOS_GRACE_MS 250
#define SOFIA_DEESCALATE_DELAY_MS 30000
#define SOFIA_MUZZLE_FLASH_MS 1500
#define SOFIA_GUNFIRE_COOLDOWN_MS 500
#define SOFIA_MAX_SIGHT_DIST 1500.0f
#define SOFIA_PROXIMITY_VIS_RADIUS 180.0f
#define SOFIA_MAX_HUD_INDICATORS 8

typedef struct {
	float suspicion;
	vec3_t lastKnownPos;
	int lastSeenTime;
	int lastSightCheckTime;
	qboolean hadLOS;
	qboolean wasAlerted;
	qboolean needsDeescalate;
} sofiaStealthState_t;

typedef struct {
	qboolean resolved;
	qboolean hasSun;
	vec3_t sunDir;
} sofiaSunState_t;

extern sofiaStealthState_t g_stealth[MAX_GENTITIES];
extern int g_lastGunfireTime[MAX_GENTITIES];
extern int g_lastMuzzleFlashTime;
extern float g_sofiaPlayerLight;
extern sofiaSunState_t g_sunState;
extern vmCvar_t g_sofiaStealth;
extern int g_cachedVisTime;
extern int g_cachedFloorTraceTime;

void     G_SofiaStealthEnsureCvar( void );
void     G_SofiaStealthUpdateCvars( void );
void     SofiaStealth_SyncTimers( void );
qboolean SofiaStealth_IsBossOrSpecial( const gentity_t *ent );
qboolean SofiaStealth_IsActionAllowed( int entNum );
qboolean SofiaStealth_IsSilencedWeapon( int weapon );
qboolean SofiaStealth_IsHeavyWeapon( int weapon );
int      SofiaStealth_TraceCallback( const float start[3], const float end[3], int passEntNum, float *outFraction, int *outSurfFlags, void *ctx );
float    G_SofiaStealth_GetPlayerVisibility( gentity_t *pl );

#endif /* USE_SOFIA_STEALTH */

#endif /* G_SOFIA_STEALTH_INTERNAL_H */
