#ifndef CG_SOFIA_BLOOD_INTERNAL_H
#define CG_SOFIA_BLOOD_INTERNAL_H

#include "../sofia_config.h"

#if USE_SOFIA_BLOOD

#include "../../cgame/cg_local.h"
#include "cg_sofia_blood.h"
#include "cg_sofia_blood_math.h"

extern vmCvar_t g_cg_sofiaBlood;
extern vmCvar_t g_cg_sofiaBloodScale;
extern vmCvar_t g_cg_sofiaBloodLens;
extern vmCvar_t g_cg_sofiaBloodLensTime;
extern vmCvar_t g_cg_sofiaBloodFootprints;
extern vmCvar_t g_cg_sofiaBloodPoolChance;
extern vmCvar_t g_cg_sofiaBloodDecalChance;

extern qhandle_t g_sofiaBloodPools[SOFIA_BLOOD_POOL_COUNT][SOFIA_BLOOD_POOL_VARIANTS];
extern qhandle_t g_sofiaLensShaders[SOFIA_BLOOD_LENS_VARIANTS];
extern qhandle_t g_sofiaBootShaders[2];

extern sofia_blood_tier_t g_sofiaLastWoundTier;
extern uint32_t           g_sofiaRngState;
extern int                g_sofiaLastPoolVariant[SOFIA_BLOOD_POOL_COUNT];

void      CG_SofiaBlood_EnsureCvars( void );
qhandle_t CG_SofiaBlood_PickPoolShader( sofia_blood_pool_t pool, int *outVariant );
void      CG_SofiaBlood_BuildConeDir( const vec3_t baseDir, float coneDeg, float azimDeg, vec3_t outDir );

/* Particles (cg_sofia_blood_particles.c) */
void CG_SofiaBloodParticles_Reset( void );
void CG_SofiaBloodParticles_BurstAcquire(
	const vec3_t pos, int reqMist, int reqDust, int reqSat, int reqDrip,
	int *outMist, int *outDust, int *outSat, int *outDrip );
void CG_SofiaBloodParticles_SpawnImpact(
	const vec3_t pos, const vec3_t exitDir,
	const sofia_blood_impact_plan_t *plan, float scale,
	int gMist, int gDust );
void CG_SofiaBloodParticles_AddToScene( void );

/* Decals & Drips (cg_sofia_blood_decals.c) */
void CG_SofiaBloodDecals_Reset( void );
void CG_SofiaBloodDecals_SpawnImpact(
	const vec3_t pos, const vec3_t exitDir,
	const sofia_blood_weapon_profile_t *prof,
	const sofia_blood_impact_plan_t *plan,
	float scale, int gSat, int gDrip );
void CG_SofiaBloodDecals_Step( void );

/* Corpse Pools (cg_sofia_blood_pools.c) */
void CG_SofiaBloodPools_Reset( void );
void CG_SofiaBloodPools_UpdateAndRender( void );
int  CG_SofiaBloodPools_IsPlayerInFreshPool( const vec3_t playerPos, int onGround, int inWater );

/* Footprints (cg_sofia_blood_footprints.c) */
void CG_SofiaBloodFootprints_Reset( void );
void CG_SofiaBloodFootprints_UpdateAndRender( void );

/* Lens Flecks (cg_sofia_blood_lens.c) */
void CG_SofiaBloodLens_Reset( void );
void CG_SofiaBloodLens_OnImpact( const vec3_t pos, sofia_blood_tier_t tier, float scale );
void CG_SofiaBloodLens_Draw2D( void );

#endif /* USE_SOFIA_BLOOD */

#endif /* CG_SOFIA_BLOOD_INTERNAL_H */
