#include "../sofia_config.h"

#if USE_SOFIA_BLOOD

#include "../../cgame/cg_local.h"
#include "cg_sofia_blood.h"
#include "cg_sofia_blood_math.h"

#define MAX_SOFIA_BLOOD_MIST 96
#define MAX_SOFIA_LENS_FLECKS 12
#define MAX_SOFIA_CORPSE_CANDIDATES 16

typedef struct {
	int active;
	int entNum;
	vec3_t lastOrigin;
	int settleStartMs;
	sofia_blood_tier_t tier;
} sofiaCorpseCandidate_t;

typedef struct {
	int active;
	int entNum;
	int spawnTimeMs;
	vec3_t origin;
	vec3_t normal;
	float startDelaySec;
	float growDurationSec;
	float startRadius;
	float maxRadius;
	float targetAlpha;
	float rollDeg;
	int variant;
} sofiaCorpsePool_t;

typedef enum {
	SOFIA_PARTICLE_MIST = 0,
	SOFIA_PARTICLE_CLOTH_DUST,
	SOFIA_PARTICLE_DROPLET
} sofiaParticleKind_t;

typedef struct {
	int startTime;
	int duration;
	float startSize;
	float endSize;
	float maxAlpha;
	float dragCoeff;
	float gravity;
	vec3_t origin;
	vec3_t dir;
	float speed;
	byte rgb[3];
	sofiaParticleKind_t kind;
	qhandle_t shader;
} sofiaBloodMist_t;

typedef struct {
	int startTime;
	int duration;
	float normX;
	float normY;
	float sizePx;
	float maxAlpha;
	int variant;
} sofiaLensFleck_t;

typedef struct {
	int active;
	int spawnTimeMs;
	vec3_t origin;
	vec3_t normal;
	float yawDeg;
	float halfSize;
	float alpha;
	int isRight;
} sofiaFootprint_t;

static vmCvar_t cg_sofiaBlood;
static vmCvar_t cg_sofiaBloodScale;
static vmCvar_t cg_sofiaBloodLens;
static vmCvar_t cg_sofiaBloodLensTime;
static vmCvar_t cg_sofiaBloodFootprints;
static vmCvar_t cg_sofiaBloodPoolChance;
static vmCvar_t cg_sofiaBloodDecalChance;
static qboolean s_cvarsInit = qfalse;
static sofiaBloodMist_t s_sofiaBloodMist[MAX_SOFIA_BLOOD_MIST];
static int s_sofiaBloodMistHead = 0;
static sofiaLensFleck_t s_sofiaLensFlecks[MAX_SOFIA_LENS_FLECKS];
static int s_sofiaLensFleckHead = 0;
static sofia_blood_drip_queue_t s_sofiaDripQueue;
static sofia_blood_burst_throttle_t s_sofiaBurstThrottle;
static sofiaCorpseCandidate_t s_corpseCandidates[MAX_SOFIA_CORPSE_CANDIDATES];
static sofiaCorpsePool_t s_corpsePools[SOFIA_BLOOD_MAX_CORPSE_POOLS];
static int s_corpsePoolHead = 0;
static sofiaFootprint_t s_footprints[SOFIA_BLOOD_MAX_FOOTPRINTS];
static int s_footprintHead = 0;
static int s_bootStepsRemaining = 0;
static int s_bootIsRight = 0;
static vec3_t s_bootLastPos = { 0.0f, 0.0f, 0.0f };
static float s_bootStrideAccum = 0.0f;
static int s_bootInPool = 0;
static int s_bootHasLastPos = 0;
static qhandle_t s_sofiaBootShaders[2];
static sofia_blood_tier_t s_lastWoundTier = SOFIA_BLOOD_TIER_DEFAULT;
static uint32_t s_sofiaRngState = 0x5A17C3B1u;
static qhandle_t s_sofiaBloodPools[SOFIA_BLOOD_POOL_COUNT][SOFIA_BLOOD_POOL_VARIANTS];
static qhandle_t s_sofiaLensShaders[SOFIA_BLOOD_LENS_VARIANTS];
static int s_lastPoolVariant[SOFIA_BLOOD_POOL_COUNT] = { -1, -1, -1, -1, -1 };
static int s_lastLensVariant = -1;
static int s_lastLensTimeMs = -10000;

static qhandle_t CG_SofiaBlood_PickPoolShader( sofia_blood_pool_t pool, int *outVariant ) {
	int variant = CG_SofiaBlood_PickShaderVariant(
		SOFIA_BLOOD_POOL_VARIANTS, s_lastPoolVariant[pool], &s_sofiaRngState
	);
	qhandle_t sh = s_sofiaBloodPools[pool][variant];
	s_lastPoolVariant[pool] = variant;
	if ( outVariant ) {
		*outVariant = variant;
	}
	if ( pool != SOFIA_BLOOD_POOL_PUFF && cgs.media.bloodDotShaders[0] &&
		 CG_SofiaBlood_RandFloat01( &s_sofiaRngState ) < 0.30f ) {
		int sv = (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 5u );
		if ( cgs.media.bloodDotShaders[sv] ) {
			return cgs.media.bloodDotShaders[sv];
		}
	}
	if ( sh ) {
		return sh;
	}
	if ( pool == SOFIA_BLOOD_POOL_PUFF ) {
		return cgs.media.bloodCloudShader;
	}
	return cgs.media.bloodDotShaders[variant % 5];
}

static void CG_SofiaBlood_EnsureCvars( void ) {
	if ( !s_cvarsInit ) {
		trap_Cvar_Register( &cg_sofiaBlood, "cg_sofiaBlood", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &cg_sofiaBloodScale, "cg_sofiaBloodScale", "1.0", CVAR_ARCHIVE );
		trap_Cvar_Register( &cg_sofiaBloodLens, "cg_sofiaBloodLens", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &cg_sofiaBloodLensTime, "cg_sofiaBloodLensTime", "1.8", CVAR_ARCHIVE );
		trap_Cvar_Register( &cg_sofiaBloodFootprints, "cg_sofiaBloodFootprints", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &cg_sofiaBloodPoolChance, "cg_sofiaBloodPoolChance", "2.0", CVAR_ARCHIVE );
		trap_Cvar_Register( &cg_sofiaBloodDecalChance, "cg_sofiaBloodDecalChance", "2.0", CVAR_ARCHIVE );
		s_cvarsInit = qtrue;
	}
	trap_Cvar_Update( &cg_sofiaBlood );
	trap_Cvar_Update( &cg_sofiaBloodScale );
	trap_Cvar_Update( &cg_sofiaBloodLens );
	trap_Cvar_Update( &cg_sofiaBloodLensTime );
	trap_Cvar_Update( &cg_sofiaBloodFootprints );
	trap_Cvar_Update( &cg_sofiaBloodPoolChance );
	trap_Cvar_Update( &cg_sofiaBloodDecalChance );
}

static sofia_blood_tier_t CG_SofiaBlood_ClassifyWeapon( int sourceEntityNum ) {
	const centity_t *src = &cg_entities[sourceEntityNum];
	int weap = src->currentState.weapon;

	if ( src->currentState.eFlags & EF_MG42_ACTIVE ) {
		return SOFIA_BLOOD_TIER_HEAVY;
	}

	switch ( weap ) {
	case WP_LUGER:
	case WP_SILENCER:
	case WP_COLT:
	case WP_AKIMBO:
	case WP_TT33:
	case WP_DUAL_TT33:
	case WP_REVOLVER:
	case WP_HDM:
	case WP_MP34:
	case WP_MP40:
	case WP_THOMPSON:
	case WP_STEN:
	case WP_PPSH:
	case WP_DELISLE:
	case WP_DELISLESCOPE:
		return SOFIA_BLOOD_TIER_LIGHT;

	case WP_MAUSER:
	case WP_SNIPERRIFLE:
	case WP_MOSIN:
	case WP_M1GARAND:
	case WP_G43:
	case WP_M1941:
	case WP_M1941SCOPE:
	case WP_GARAND:
	case WP_SNOOPERSCOPE:
	case WP_MP44:
	case WP_FG42:
	case WP_FG42SCOPE:
	case WP_BAR:
	case WP_BROWNING:
	case WP_MG42M:
	case WP_VENOM:
		return SOFIA_BLOOD_TIER_HEAVY;

	case WP_M97:
	case WP_AUTO5:
	case WP_M30:
		return SOFIA_BLOOD_TIER_SHOTGUN;

	case WP_GRENADE_LAUNCHER:
	case WP_GRENADE_PINEAPPLE:
	case WP_PANZERFAUST:
	case WP_DYNAMITE:
		return SOFIA_BLOOD_TIER_ORDNANCE;

	default:
		return SOFIA_BLOOD_TIER_DEFAULT;
	}
}

static void CG_SofiaBlood_BuildConeDir( const vec3_t baseDir, float coneDeg, float azimDeg, vec3_t outDir ) {
	vec3_t right, up, perp;
	float coneRad = DEG2RAD( coneDeg );
	float azimRad = DEG2RAD( azimDeg );
	float sinCone = sinf( coneRad );
	float cosCone = cosf( coneRad );

	PerpendicularVector( right, baseDir );
	CrossProduct( baseDir, right, up );

	VectorScale( right, cosf( azimRad ), perp );
	VectorMA( perp, sinf( azimRad ), up, perp );

	VectorScale( baseDir, cosCone, outDir );
	VectorMA( outDir, sinCone, perp, outDir );
	VectorNormalize( outDir );
}

static void CG_SofiaBlood_PushParticle(
	const vec3_t origin,
	const vec3_t dir,
	float speed,
	float dragCoeff,
	float gravity,
	int duration,
	float startSize,
	float endSize,
	float maxAlpha,
	byte r,
	byte g,
	byte b,
	sofiaParticleKind_t kind,
	qhandle_t shader ) {
	sofiaBloodMist_t *p = &s_sofiaBloodMist[s_sofiaBloodMistHead % MAX_SOFIA_BLOOD_MIST];
	s_sofiaBloodMistHead++;

	p->startTime = cg.time;
	p->duration = duration;
	p->startSize = startSize;
	p->endSize = endSize;
	p->maxAlpha = maxAlpha;
	p->dragCoeff = dragCoeff;
	p->gravity = gravity;
	p->speed = speed;
	p->kind = kind;
	p->shader = shader;
	VectorCopy( origin, p->origin );
	VectorCopy( dir, p->dir );
	VectorNormalize( p->dir );
	p->rgb[0] = r;
	p->rgb[1] = g;
	p->rgb[2] = b;
}

void CG_SofiaBlood_Init( void ) {
	static const char *s_poolNames[SOFIA_BLOOD_POOL_COUNT] = {
		"primary", "streak", "cluster", "soak", "puff"
	};
	int pool, v;

	CG_SofiaBlood_EnsureCvars();
	for ( pool = 0; pool < SOFIA_BLOOD_POOL_COUNT; pool++ ) {
		for ( v = 0; v < SOFIA_BLOOD_POOL_VARIANTS; v++ ) {
			s_sofiaBloodPools[pool][v] = trap_R_RegisterShader(
				va( "sofia_blood_%s_%02d", s_poolNames[pool], v + 1 )
			);
		}
		s_lastPoolVariant[pool] = -1;
	}
	for ( v = 0; v < SOFIA_BLOOD_LENS_VARIANTS; v++ ) {
		const char *sname = va( "sofia_blood_lens_%02d", v + 1 );
		s_sofiaLensShaders[v] = trap_R_RegisterShaderNoMip( sname );
		if ( !s_sofiaLensShaders[v] ) {
			s_sofiaLensShaders[v] = trap_R_RegisterShader( sname );
		}
	}
	s_sofiaBootShaders[0] = trap_R_RegisterShader( "sofia_blood_boot_l" );
	s_sofiaBootShaders[1] = trap_R_RegisterShader( "sofia_blood_boot_r" );
	s_lastLensVariant = -1;
	s_lastLensTimeMs = -10000;
	memset( s_sofiaBloodMist, 0, sizeof( s_sofiaBloodMist ) );
	s_sofiaBloodMistHead = 0;
	memset( s_sofiaLensFlecks, 0, sizeof( s_sofiaLensFlecks ) );
	s_sofiaLensFleckHead = 0;
	CG_SofiaBlood_DripQueueReset( &s_sofiaDripQueue );
	memset( &s_sofiaBurstThrottle, 0, sizeof( s_sofiaBurstThrottle ) );
	memset( s_corpseCandidates, 0, sizeof( s_corpseCandidates ) );
	memset( s_corpsePools, 0, sizeof( s_corpsePools ) );
	s_corpsePoolHead = 0;
	memset( s_footprints, 0, sizeof( s_footprints ) );
	s_footprintHead = 0;
	s_bootStepsRemaining = 0;
	s_bootIsRight = 0;
	s_bootStrideAccum = 0.0f;
	s_bootInPool = 0;
	s_bootHasLastPos = 0;
	s_lastWoundTier = SOFIA_BLOOD_TIER_DEFAULT;
}

qboolean CG_SofiaBlood_SpawnImpact( const vec3_t pos, const vec3_t rawExitDir, int sourceEntityNum, int fleshEntityNum ) {
	int aiType;
	sofia_blood_tier_t tier;
	sofia_blood_weapon_profile_t prof;
	sofia_blood_impact_plan_t plan;
	float scale;
	vec3_t exitDir;
	int gMist, gDust, gSat, gDrip;
	int i;

	CG_SofiaBlood_EnsureCvars();
	if ( !cg_blood.integer || !cg_sofiaBlood.integer ) {
		return qfalse;
	}

	aiType = cg_entities[fleshEntityNum].currentState.aiChar;
	if ( aiType == AICHAR_ZOMBIE || aiType == AICHAR_ZOMBIE_SURV ||
		 aiType == AICHAR_ZOMBIE_FLAME || aiType == AICHAR_ZOMBIE_GHOST ||
		 aiType == AICHAR_PROTOSOLDIER || aiType == AICHAR_SUPERSOLDIER_LAB ||
		 aiType == AICHAR_SUPERSOLDIER ) {
		return qtrue;
	}

	scale = CG_SofiaBlood_ClampScale( cg_sofiaBloodScale.value );
	tier = CG_SofiaBlood_ClassifyWeapon( sourceEntityNum );
	s_lastWoundTier = tier;
	prof = CG_SofiaBlood_ProfileForTier( tier );
	CG_SofiaBlood_PlanImpact( &prof, scale, ( tier >= SOFIA_BLOOD_TIER_HEAVY ), &s_sofiaRngState, &plan );

	CG_SofiaBlood_BurstAcquire(
		&s_sofiaBurstThrottle, cg.time, pos,
		plan.mistPuffCount, plan.spawnClothDust,
		( plan.wallDecalCount > 1 ? plan.wallDecalCount - 1 : 0 ), plan.queueDrip,
		&gMist, &gDust, &gSat, &gDrip
	);

	CG_SofiaBlood_ClampExitDir( rawExitDir, exitDir );

	/* 1. Entry-side uniform cloth / dust micro-puff */
	if ( gDust > 0 && ( s_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][0] || cgs.media.smokePuffShader ) ) {
		vec3_t entryNorm, dustOrigin, dustDir;
		qhandle_t dustShader = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_PUFF, NULL );
		if ( cgs.media.smokePuffShader && ( !dustShader || CG_SofiaBlood_RandFloat01( &s_sofiaRngState ) < 0.25f ) ) {
			dustShader = cgs.media.smokePuffShader;
		}
		VectorNegate( exitDir, entryNorm );
		VectorMA( pos, 2.0f, entryNorm, dustOrigin );
		CG_SofiaBlood_BuildConeDir(
			entryNorm,
			CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.0f, 18.0f ),
			CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.0f, 360.0f ),
			dustDir
		);
		CG_SofiaBlood_PushParticle(
			dustOrigin, dustDir,
			CG_SofiaBlood_RandRange( &s_sofiaRngState, 30.0f, 54.0f ),
			7.5f, 18.0f,
			140 + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 90 ),
			3.5f * scale, 10.0f * scale, 0.30f,
			195, 180, 160, SOFIA_PARTICLE_CLOTH_DUST, dustShader
		);
	}

	/* 2. High-drag aerodynamic exit mist */
	if ( s_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][0] || cgs.media.bloodCloudShader ) {
		for ( i = 0; i < gMist; i++ ) {
			vec3_t mistOrigin, mistDir;
			int pVar = 0;
			qhandle_t mistShader = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_PUFF, &pVar );
			int useStock = ( cgs.media.bloodCloudShader && ( !mistShader || CG_SofiaBlood_RandFloat01( &s_sofiaRngState ) < 0.25f ) );
			byte mR = useStock ? 150 : 24;
			byte mG = useStock ? 125 : 4;
			byte mB = useStock ? 125 : 4;
			float coneDeg = ( plan.sprayArchetype == SOFIA_BLOOD_SPRAY_EXIT_JET )
								? CG_SofiaBlood_RandRange( &s_sofiaRngState, 2.0f, 12.0f )
								: CG_SofiaBlood_RandRange( &s_sofiaRngState, 8.0f, 28.0f );
			float speed = ( plan.sprayArchetype == SOFIA_BLOOD_SPRAY_EXIT_JET )
							  ? CG_SofiaBlood_RandRange( &s_sofiaRngState, 70.0f, 125.0f )
							  : CG_SofiaBlood_RandRange( &s_sofiaRngState, 40.0f, 80.0f );
			int dur = ( plan.sprayArchetype == SOFIA_BLOOD_SPRAY_TIGHT )
						  ? ( 160 + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 100 ) )
						  : ( 220 + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 190 ) );

			if ( useStock ) {
				mistShader = cgs.media.bloodCloudShader;
			}
			VectorCopy( pos, mistOrigin );
			mistOrigin[0] += CG_SofiaBlood_RandRange( &s_sofiaRngState, -2.5f, 2.5f );
			mistOrigin[1] += CG_SofiaBlood_RandRange( &s_sofiaRngState, -2.5f, 2.5f );
			mistOrigin[2] += CG_SofiaBlood_RandRange( &s_sofiaRngState, -2.5f, 2.5f );

			CG_SofiaBlood_BuildConeDir(
				exitDir, coneDeg, CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.0f, 360.0f ), mistDir
			);

			CG_SofiaBlood_PushParticle(
				mistOrigin, mistDir, speed, 6.8f, 65.0f, dur,
				CG_SofiaBlood_RandRange( &s_sofiaRngState, 5.5f, 8.5f ) * plan.mistRadiusScale,
				CG_SofiaBlood_RandRange( &s_sofiaRngState, 16.0f, 26.0f ) * plan.mistRadiusScale,
				CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.62f, 0.84f ) * plan.mistAlphaScale,
				mR, mG, mB, SOFIA_PARTICLE_MIST, mistShader
			);
		}

		/* 3. Falling gravity-arcing dark micro-droplets */
		for ( i = 0; i < plan.dropletCount && i < 3; i++ ) {
			vec3_t dropDir;
			qhandle_t dropShader = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_PUFF, NULL );
			int useStock = ( cgs.media.bloodCloudShader && ( !dropShader || CG_SofiaBlood_RandFloat01( &s_sofiaRngState ) < 0.25f ) );
			byte dR = useStock ? 150 : 24;
			byte dG = useStock ? 125 : 4;
			byte dB = useStock ? 125 : 4;
			if ( useStock ) {
				dropShader = cgs.media.bloodCloudShader;
			}
			CG_SofiaBlood_BuildConeDir(
				exitDir,
				CG_SofiaBlood_RandRange( &s_sofiaRngState, 6.0f, 24.0f ),
				CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.0f, 360.0f ),
				dropDir
			);
			CG_SofiaBlood_PushParticle(
				pos, dropDir,
				CG_SofiaBlood_RandRange( &s_sofiaRngState, 55.0f, 105.0f ),
				2.2f, 260.0f,
				240 + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 140 ),
				2.4f * scale, 3.8f * scale, 0.82f,
				dR, dG, dB, SOFIA_PARTICLE_DROPLET, dropShader
			);
		}
	}

	/* 4. Wall / cover splatters (1 primary + throttled satellites) */
	{
		int totalWall = ( plan.wallDecalCount > 0 ) ? ( 1 + gSat ) : 0;
		for ( i = 0; i < totalWall; i++ ) {
			trace_t tr;
			vec3_t traceDir, end;
			float rMult = 1.0f, aMult = 1.0f;

			CG_SofiaBlood_BuildConeDir( exitDir, plan.wallConeAnglesDeg[i], plan.wallConeAzimuthDeg[i], traceDir );
			VectorMA( pos, plan.traceDistance, traceDir, end );
			trap_CM_BoxTrace( &tr, pos, end, NULL, NULL, 0, MASK_SHOT & ~CONTENTS_BODY );

			if ( tr.fraction < 1.0f && !tr.startsolid &&
				 CG_SofiaBlood_EvalSurface( tr.surfaceFlags, &rMult, &aMult ) ) {
				float attRad, attAlpha, extraSpread;
				sofia_blood_pool_t wallPool = CG_SofiaBlood_SelectWallPool( tier, tr.fraction, i > 0 );
				qhandle_t shader = CG_SofiaBlood_PickPoolShader( wallPool, NULL );

				CG_SofiaBlood_ComputeWallTransfer(
					tr.fraction, plan.wallDecalRadii[i], 0.92f, &attRad, &attAlpha, &extraSpread
				);
				if ( shader ) {
					CG_ImpactMark(
						shader, tr.endpos, tr.plane.normal,
						CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.0f, 360.0f ),
						0.94f, 0.86f, 0.86f, attAlpha * aMult,
						qtrue, attRad * rMult, qfalse, cg_bloodTime.integer * 1000
					);
				}
			}
		}
	}

	/* 5. Floor / snow / terrain splatters below target */
	for ( i = 0; i < plan.floorDecalCount; i++ ) {
		trace_t tr;
		vec3_t start, end;
		float rMult = 1.0f, aMult = 1.0f;

		VectorCopy( pos, start );
		start[0] += plan.floorScatterX[i];
		start[1] += plan.floorScatterY[i];
		VectorCopy( start, end );
		end[2] -= 96.0f;
		trap_CM_BoxTrace( &tr, start, end, NULL, NULL, 0, MASK_SHOT & ~CONTENTS_BODY );

		if ( tr.fraction < 1.0f && !tr.startsolid &&
			 CG_SofiaBlood_EvalSurface( tr.surfaceFlags, &rMult, &aMult ) ) {
			qhandle_t shader = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_SOAK, NULL );
			if ( shader ) {
				CG_ImpactMark(
					shader, tr.endpos, tr.plane.normal,
					CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.0f, 360.0f ),
					0.94f, 0.86f, 0.86f, 0.92f * aMult,
					qtrue, plan.floorDecalRadii[i] * rMult, qfalse, cg_bloodTime.integer * 1000
				);
			}
		}
	}

	/* 6. Delayed secondary gravity drips */
	if ( gDrip > 0 ) {
		int dripCount = 2 + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 3 );
		CG_SofiaBlood_DripQueuePush( &s_sofiaDripQueue, pos, cg.time, dripCount, 12.0f * prof.decalScale * scale );
	}

	/* 7. Restrained point-blank peripheral camera lens flecks */
	if ( cg_sofiaBloodLens.integer ) {
		vec3_t toImp;
		float dist;
		int isZoomed = ( cg.zoomedBinoc || cg.zoomedScope || cg.zoomed || cg.simpleZoomed ) ? 1 : 0;
		VectorSubtract( pos, cg.refdef.vieworg, toImp );
		dist = VectorNormalize( toImp );
		if ( CG_SofiaBlood_ShouldTriggerLensFleck(
				 dist, DotProduct( toImp, cg.refdef.viewaxis[0] ), isZoomed, prof.tier ) ) {
			if ( ( cg.time - s_lastLensTimeMs ) < 180 ) {
				for ( i = 0; i < MAX_SOFIA_LENS_FLECKS; i++ ) {
					if ( s_sofiaLensFlecks[i].duration > 0 && cg.time - s_sofiaLensFlecks[i].startTime < s_sofiaLensFlecks[i].duration ) {
						s_sofiaLensFlecks[i].startTime = cg.time;
					}
				}
			} else {
				int count = 2 + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 3 );
				float baseSec = ( cg_sofiaBloodLensTime.value > 0.0f ) ? cg_sofiaBloodLensTime.value : 1.8f;
				int baseMs;
				if ( baseSec < 0.4f ) baseSec = 0.4f;
				if ( baseSec > 6.0f ) baseSec = 6.0f;
				baseMs = (int)( baseSec * 1000.0f );
				s_lastLensTimeMs = cg.time;
				for ( i = 0; i < count; i++ ) {
					sofiaLensFleck_t *f = &s_sofiaLensFlecks[s_sofiaLensFleckHead % MAX_SOFIA_LENS_FLECKS];
					s_sofiaLensFleckHead++;
					f->startTime = cg.time;
					f->duration = baseMs + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) % 400 );
					CG_SofiaBlood_GeneratePeripheralFleckPos( &s_sofiaRngState, &f->normX, &f->normY );
					f->sizePx = CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.26f, 0.40f ) * scale;
					f->maxAlpha = CG_SofiaBlood_ClampLensAlpha( scale );
					s_lastLensVariant = CG_SofiaBlood_PickShaderVariant(
						SOFIA_BLOOD_LENS_VARIANTS, s_lastLensVariant, &s_sofiaRngState
					);
					f->variant = s_lastLensVariant;
				}
			}
		}
	}

	return qtrue;
}

static void CG_SofiaBlood_GetCorpseAnchor( int entNum, vec3_t outPos ) {
	centity_t *cent = &cg_entities[entNum];
	VectorCopy( cent->lerpOrigin, outPos );
	if ( cent->pe.torsoRefEnt.hModel ) {
		if ( CG_GetOriginForTag( cent, &cent->pe.torsoRefEnt, "tag_torso", 0, outPos, NULL ) < 0 ) {
			vec3_t d;
			VectorSubtract( cent->pe.torsoRefEnt.origin, cent->lerpOrigin, d );
			if ( VectorLengthSquared( d ) > 1.0f && VectorLengthSquared( d ) < ( 96.0f * 96.0f ) ) {
				VectorCopy( cent->pe.torsoRefEnt.origin, outPos );
			}
		}
	}
}

void CG_SofiaBlood_AddMist( void ) {
	int i;
	polyVert_t verts[4];
	vec3_t right, up;

	CG_SofiaBlood_EnsureCvars();
	if ( !cg_blood.integer || !cg_sofiaBlood.integer ) {
		return;
	}

	/* Scan for newly dead bodies & step settled corpse blood pools */
	if ( cg.snap ) {
		int c, p;
		for ( c = 0; c < cg.snap->numEntities; c++ ) {
			const entityState_t *es = &cg.snap->entities[c];
			int entNum = es->number;
			int alreadyTracked = 0;
			if ( entNum == cg.snap->ps.clientNum || !( es->eFlags & EF_DEAD ) ) {
				continue;
			}
			if ( es->aiChar == AICHAR_ZOMBIE || es->aiChar == AICHAR_ZOMBIE_SURV ||
				 es->aiChar == AICHAR_ZOMBIE_FLAME || es->aiChar == AICHAR_ZOMBIE_GHOST ||
				 es->aiChar == AICHAR_PROTOSOLDIER || es->aiChar == AICHAR_SUPERSOLDIER_LAB ||
				 es->aiChar == AICHAR_SUPERSOLDIER ) {
				continue;
			}
			for ( p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++ ) {
				if ( s_corpsePools[p].active && s_corpsePools[p].entNum == entNum ) {
					alreadyTracked = 1;
					break;
				}
			}
			if ( !alreadyTracked ) {
				for ( p = 0; p < MAX_SOFIA_CORPSE_CANDIDATES; p++ ) {
					if ( s_corpseCandidates[p].active && s_corpseCandidates[p].entNum == entNum ) {
						alreadyTracked = 1;
						break;
					}
				}
			}
			if ( !alreadyTracked ) {
				for ( p = 0; p < MAX_SOFIA_CORPSE_CANDIDATES; p++ ) {
					if ( !s_corpseCandidates[p].active ) {
						s_corpseCandidates[p].active = 1;
						s_corpseCandidates[p].entNum = entNum;
						CG_SofiaBlood_GetCorpseAnchor( entNum, s_corpseCandidates[p].lastOrigin );
						s_corpseCandidates[p].settleStartMs = cg.time;
						s_corpseCandidates[p].tier = s_lastWoundTier;
						break;
					}
				}
			}
		}

		for ( c = 0; c < MAX_SOFIA_CORPSE_CANDIDATES; c++ ) {
			sofiaCorpseCandidate_t *cand = &s_corpseCandidates[c];
			vec3_t curOrg, delta;
			if ( !cand->active ) {
				continue;
			}
			CG_SofiaBlood_GetCorpseAnchor( cand->entNum, curOrg );
			VectorSubtract( curOrg, cand->lastOrigin, delta );
			if ( VectorLength( delta ) > 2.0f ) {
				VectorCopy( curOrg, cand->lastOrigin );
				cand->settleStartMs = cg.time;
				continue;
			}
			if ( ( cg.time - cand->settleStartMs ) < 900 ) {
				continue;
			}

			{
				sofia_blood_corpse_plan_t plan;
				float scale = CG_SofiaBlood_ClampScale( cg_sofiaBloodScale.value );
				SofiaBlood_PlanCorpsePoolWithChance( cand->tier, scale, cg_sofiaBloodPoolChance.value, s_lastPoolVariant[SOFIA_BLOOD_POOL_SOAK], &s_sofiaRngState, &plan );
				cand->active = 0;
				if ( !plan.shouldSpawn ) {
					continue;
				}

				{
					int dup = 0;
					for ( p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++ ) {
						if ( s_corpsePools[p].active ) {
							vec3_t d;
							VectorSubtract( curOrg, s_corpsePools[p].origin, d );
							if ( VectorLengthSquared( d ) < ( 20.0f * 20.0f ) ) {
								dup = 1;
								break;
							}
						}
					}
					if ( dup ) {
						continue;
					}
				}

				{
					trace_t trC, trP;
					vec3_t start, end;
					int cornerHit[4];
					float cornerNZ[4], cornerZ[4];
					float off = plan.maxRadius * 0.65f;
					static const float ox[4] = { 1.0f, -1.0f, 0.0f, 0.0f };
					static const float oy[4] = { 0.0f, 0.0f, 1.0f, -1.0f };
					int k;

					VectorSet( start, curOrg[0], curOrg[1], curOrg[2] + 16.0f );
					VectorSet( end, curOrg[0], curOrg[1], curOrg[2] - 64.0f );
					trap_CM_BoxTrace( &trC, start, end, NULL, NULL, 0, MASK_SOLID );

					for ( k = 0; k < 4; k++ ) {
						VectorSet( start, curOrg[0] + ox[k] * off, curOrg[1] + oy[k] * off, curOrg[2] + 16.0f );
						VectorSet( end, curOrg[0] + ox[k] * off, curOrg[1] + oy[k] * off, curOrg[2] - 64.0f );
						trap_CM_BoxTrace( &trP, start, end, NULL, NULL, 0, MASK_SOLID );
						cornerHit[k] = ( trP.fraction < 1.0f && !trP.startsolid ) ? 1 : 0;
						cornerNZ[k] = trP.plane.normal[2];
						cornerZ[k] = trP.endpos[2];
					}

					if ( SofiaBlood_ValidatePoolFootprint(
							 ( trC.fraction < 1.0f && !trC.startsolid ) ? 1 : 0,
							 trC.surfaceFlags, trC.plane.normal, trC.endpos,
							 cornerHit, cornerNZ, cornerZ ) ) {
						sofiaCorpsePool_t *pool = &s_corpsePools[s_corpsePoolHead % SOFIA_BLOOD_MAX_CORPSE_POOLS];
						s_corpsePoolHead++;
						s_lastPoolVariant[SOFIA_BLOOD_POOL_SOAK] = plan.soakVariant;
						pool->active = 1;
						pool->entNum = cand->entNum;
						pool->spawnTimeMs = cg.time;
						VectorCopy( trC.endpos, pool->origin );
						VectorCopy( trC.plane.normal, pool->normal );
						pool->startDelaySec = plan.startDelaySec;
						pool->growDurationSec = plan.growDurationSec;
						pool->startRadius = plan.startRadius;
						pool->maxRadius = plan.maxRadius;
						pool->targetAlpha = plan.targetAlpha;
						pool->rollDeg = plan.rollDeg;
						pool->variant = plan.soakVariant;
					}
				}
			}
		}

		for ( p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++ ) {
			const sofiaCorpsePool_t *pool = &s_corpsePools[p];
			sofia_blood_corpse_eval_t ev;
			qhandle_t shader;
			vec3_t axisRight, axisUp, center, rVec, uVec, tmpR;
			polyVert_t pVerts[4];
			byte oxB, aB;
			int v;

			if ( !pool->active ) {
				continue;
			}
			ev = SofiaBlood_EvalCorpsePool(
				(float)( cg.time - pool->spawnTimeMs ) * 0.001f,
				pool->startDelaySec, pool->growDurationSec,
				pool->startRadius, pool->maxRadius, pool->targetAlpha
			);
			if ( !ev.active ) {
				continue;
			}
			shader = s_sofiaBloodPools[SOFIA_BLOOD_POOL_SOAK][pool->variant & 3];
			if ( !shader ) {
				shader = cgs.media.bloodDotShaders[pool->variant % 5];
			}
			if ( !shader ) {
				continue;
			}

			PerpendicularVector( tmpR, pool->normal );
			RotatePointAroundVector( axisRight, pool->normal, tmpR, pool->rollDeg );
			CrossProduct( pool->normal, axisRight, axisUp );
			VectorScale( axisRight, ev.radius, rVec );
			VectorScale( axisUp, ev.radius, uVec );
			VectorMA( pool->origin, 0.35f, pool->normal, center );

			VectorSubtract( center, rVec, pVerts[0].xyz );
			VectorAdd( pVerts[0].xyz, uVec, pVerts[0].xyz );
			pVerts[0].st[0] = 0.0f; pVerts[0].st[1] = 0.0f;

			VectorAdd( center, rVec, pVerts[1].xyz );
			VectorAdd( pVerts[1].xyz, uVec, pVerts[1].xyz );
			pVerts[1].st[0] = 1.0f; pVerts[1].st[1] = 0.0f;

			VectorAdd( center, rVec, pVerts[2].xyz );
			VectorSubtract( pVerts[2].xyz, uVec, pVerts[2].xyz );
			pVerts[2].st[0] = 1.0f; pVerts[2].st[1] = 1.0f;

			VectorSubtract( center, rVec, pVerts[3].xyz );
			VectorSubtract( pVerts[3].xyz, uVec, pVerts[3].xyz );
			pVerts[3].st[0] = 0.0f; pVerts[3].st[1] = 1.0f;

			oxB = (byte)( ev.oxidation * 235.0f );
			aB = (byte)( ev.alpha * 255.0f );
			for ( v = 0; v < 4; v++ ) {
				pVerts[v].modulate[0] = oxB;
				pVerts[v].modulate[1] = oxB;
				pVerts[v].modulate[2] = oxB;
				pVerts[v].modulate[3] = aB;
			}
			trap_R_AddPolyToScene( shader, 4, pVerts );
		}
	}

	/* Restrained blood footprints from fresh corpse pools only */
	if ( cg_sofiaBloodFootprints.integer && cg.snap ) {
		const playerState_t *ps = &cg.snap->ps;
		vec3_t feetPos;
		int onGround = ( ps->groundEntityNum != ENTITYNUM_NONE );
		int inWater = ( CG_PointContents( ps->origin, -1 ) & MASK_WATER ) ? 1 : 0;
		int skipBoot = ( ps->stats[STAT_HEALTH] <= 0 ) || ( ps->eFlags & EF_MG42_ACTIVE );
		float bloodScale = cg_sofiaBloodScale.value;

		VectorCopy( ps->origin, feetPos );
		feetPos[2] -= 24.0f;

		if ( inWater || skipBoot ) {
			s_bootStepsRemaining = 0;
			s_bootInPool = 0;
			s_bootHasLastPos = 0;
		} else {
			int inFreshPool = 0;
			int p;
			for ( p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++ ) {
				const sofiaCorpsePool_t *pool = &s_corpsePools[p];
				float ageSec;
				sofia_blood_corpse_eval_t ev;
				if ( !pool->active ) continue;
				ageSec = (float)( cg.time - pool->spawnTimeMs ) * 0.001f;
				ev = SofiaBlood_EvalCorpsePool(
					ageSec, pool->startDelaySec, pool->growDurationSec,
					pool->startRadius, pool->maxRadius, pool->targetAlpha
				);
				if ( ev.active && SofiaBlood_CheckPoolStep(
					feetPos, onGround, inWater, pool->origin, ev.radius, ageSec, 45.0f ) ) {
					inFreshPool = 1;
					break;
				}
			}

			if ( inFreshPool ) {
				s_bootStepsRemaining = 5 + (int)( CG_SofiaBlood_NextRandU32( &s_sofiaRngState ) & 1u );
				s_bootInPool = 1;
				s_bootStrideAccum = 14.0f;
			} else {
				s_bootInPool = 0;
			}

			if ( onGround && s_bootStepsRemaining > 0 && !s_bootInPool ) {
				if ( s_bootHasLastPos ) {
					float dx = feetPos[0] - s_bootLastPos[0];
					float dy = feetPos[1] - s_bootLastPos[1];
					s_bootStrideAccum += sqrtf( dx * dx + dy * dy );
				}
				VectorCopy( feetPos, s_bootLastPos );
				s_bootHasLastPos = 1;

				if ( s_bootStrideAccum >= 22.0f ) {
					vec3_t bootPos, traceStart, traceEnd;
					float velXY[2] = { ps->velocity[0], ps->velocity[1] };
					float yawDeg = 0.0f, halfSize = 6.5f;
					trace_t trC, trT, trH;
					float yawRad, fwdX, fwdY;

					s_bootStrideAccum = 0.0f;
					SofiaBlood_ComputeBootPose(
						feetPos, velXY, cg.refdefViewAngles[YAW],
						s_bootIsRight, bloodScale, &s_sofiaRngState,
						bootPos, &yawDeg, &halfSize
					);

					yawRad = yawDeg * ( 3.14159265f / 180.0f );
					fwdX = cosf( yawRad );
					fwdY = sinf( yawRad );

					VectorSet( traceStart, bootPos[0], bootPos[1], bootPos[2] + 24.0f );
					VectorSet( traceEnd,   bootPos[0], bootPos[1], bootPos[2] - 36.0f );
					CG_Trace( &trC, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID );

					VectorSet( traceStart, bootPos[0] + fwdX * 5.5f, bootPos[1] + fwdY * 5.5f, bootPos[2] + 24.0f );
					VectorSet( traceEnd,   bootPos[0] + fwdX * 5.5f, bootPos[1] + fwdY * 5.5f, bootPos[2] - 36.0f );
					CG_Trace( &trT, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID );

					VectorSet( traceStart, bootPos[0] - fwdX * 5.5f, bootPos[1] - fwdY * 5.5f, bootPos[2] + 24.0f );
					VectorSet( traceEnd,   bootPos[0] - fwdX * 5.5f, bootPos[1] - fwdY * 5.5f, bootPos[2] - 36.0f );
					CG_Trace( &trH, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID );

					if ( SofiaBlood_ValidateBootSurface(
						trC.fraction < 1.0f, trC.surfaceFlags, trC.plane.normal, trC.endpos,
						trT.fraction < 1.0f, trT.plane.normal[2], trT.endpos[2],
						trH.fraction < 1.0f, trH.plane.normal[2], trH.endpos[2] ) ) {
						int isSoft = ( trC.surfaceFlags & ( SURF_SNOW | SURF_GRASS | SURF_GRAVEL | SURF_CARPET ) ) ? 1 : 0;
						int nextSteps = 0;
						float alpha = SofiaBlood_EvalFootprintStep( s_bootStepsRemaining, isSoft, bloodScale, &nextSteps );
						s_bootStepsRemaining = nextSteps;

						if ( alpha > 0.01f ) {
							sofiaFootprint_t *fp = &s_footprints[s_footprintHead % SOFIA_BLOOD_MAX_FOOTPRINTS];
							s_footprintHead = ( s_footprintHead + 1 ) % SOFIA_BLOOD_MAX_FOOTPRINTS;
							fp->active = 1;
							fp->spawnTimeMs = cg.time;
							VectorCopy( trC.endpos, fp->origin );
							VectorCopy( trC.plane.normal, fp->normal );
							fp->yawDeg = yawDeg;
							fp->halfSize = halfSize;
							fp->alpha = alpha;
							fp->isRight = s_bootIsRight;
						}
					}
					s_bootIsRight = !s_bootIsRight;
				}
			} else {
				VectorCopy( ps->origin, s_bootLastPos );
				s_bootHasLastPos = 1;
			}
		}

		/* Render active footprints */
		{
			float lifeMs = ( cg_bloodTime.value > 0.0f ) ? ( cg_bloodTime.value * 1000.0f ) : 0.0f;
			int f;
			for ( f = 0; f < SOFIA_BLOOD_MAX_FOOTPRINTS; f++ ) {
				sofiaFootprint_t *fp = &s_footprints[f];
				float ageMs, fade = 1.0f;
				polyVert_t fVerts[4];
				vec3_t center, fVec, rVec, fwd, right;
				float yawRad;
				byte aB;
				qhandle_t sh;
				int v;

				if ( !fp->active ) continue;
				ageMs = (float)( cg.time - fp->spawnTimeMs );
				if ( ageMs < 0.0f ) continue;
				if ( lifeMs > 0.0f ) {
					if ( ageMs >= lifeMs ) {
						fp->active = 0;
						continue;
					}
					if ( ageMs > lifeMs - 2000.0f ) {
						fade = ( lifeMs - ageMs ) / 2000.0f;
						if ( fade < 0.0f ) fade = 0.0f;
					}
				}

				sh = s_sofiaBootShaders[fp->isRight ? 1 : 0];
				if ( !sh ) {
					sh = cgs.media.bloodDotShaders[0];
				}
				if ( !sh ) continue;

				yawRad = fp->yawDeg * ( 3.14159265f / 180.0f );
				VectorSet( fwd, cosf( yawRad ), sinf( yawRad ), 0.0f );
				CrossProduct( fwd, fp->normal, right );
				VectorNormalize( right );
				CrossProduct( fp->normal, right, fwd );
				VectorNormalize( fwd );

				VectorMA( fp->origin, 0.30f, fp->normal, center );
				VectorScale( fwd, fp->halfSize, fVec );
				VectorScale( right, fp->halfSize, rVec );

				VectorSubtract( center, rVec, fVerts[0].xyz );
				VectorAdd( fVerts[0].xyz, fVec, fVerts[0].xyz );
				fVerts[0].st[0] = 0.0f; fVerts[0].st[1] = 0.0f;

				VectorAdd( center, rVec, fVerts[1].xyz );
				VectorAdd( fVerts[1].xyz, fVec, fVerts[1].xyz );
				fVerts[1].st[0] = 1.0f; fVerts[1].st[1] = 0.0f;

				VectorAdd( center, rVec, fVerts[2].xyz );
				VectorSubtract( fVerts[2].xyz, fVec, fVerts[2].xyz );
				fVerts[2].st[0] = 1.0f; fVerts[2].st[1] = 1.0f;

				VectorSubtract( center, rVec, fVerts[3].xyz );
				VectorSubtract( fVerts[3].xyz, fVec, fVerts[3].xyz );
				fVerts[3].st[0] = 0.0f; fVerts[3].st[1] = 1.0f;

				aB = (byte)( fp->alpha * fade * 255.0f );
				for ( v = 0; v < 4; v++ ) {
					fVerts[v].modulate[0] = 235;
					fVerts[v].modulate[1] = 235;
					fVerts[v].modulate[2] = 235;
					fVerts[v].modulate[3] = aB;
				}
				trap_R_AddPolyToScene( sh, 4, fVerts );
			}
		}
	}

	/* Step delayed gravity drips onto floor / snow */
	{
		float dripPos[3], dripScale;
		while ( CG_SofiaBlood_DripQueueStep( &s_sofiaDripQueue, cg.time, dripPos, &dripScale ) ) {
			trace_t tr;
			vec3_t start, end;
			VectorCopy( dripPos, start );
			start[0] += CG_SofiaBlood_RandRange( &s_sofiaRngState, -6.0f, 6.0f );
			start[1] += CG_SofiaBlood_RandRange( &s_sofiaRngState, -6.0f, 6.0f );
			VectorCopy( start, end );
			end[2] -= 96.0f;
			trap_CM_BoxTrace( &tr, start, end, NULL, NULL, 0, MASK_SHOT & ~CONTENTS_BODY );
			if ( tr.fraction < 1.0f && !tr.startsolid ) {
				float rMult = 1.0f, aMult = 1.0f;
				if ( CG_SofiaBlood_EvalSurface( tr.surfaceFlags, &rMult, &aMult ) ) {
					qhandle_t shader = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_SOAK, NULL );
					if ( shader ) {
						float sz = dripScale * CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.30f, 0.55f ) * rMult;
						CG_ImpactMark(
							shader, tr.endpos, tr.plane.normal,
							CG_SofiaBlood_RandRange( &s_sofiaRngState, 0.0f, 360.0f ),
							0.94f, 0.86f, 0.86f, 0.90f * aMult,
							qtrue, sz, qfalse, cg_bloodTime.integer * 1000
						);
					}
				}
			}
		}
	}

	VectorCopy( cg.refdef.viewaxis[1], right );
	VectorCopy( cg.refdef.viewaxis[2], up );

	for ( i = 0; i < MAX_SOFIA_BLOOD_MIST; i++ ) {
		const sofiaBloodMist_t *p = &s_sofiaBloodMist[i];
		int elapsed, v;
		float t, dt, disp, radius;
		vec3_t center, rVec, uVec;
		byte aByte;
		qhandle_t shader;

		if ( p->duration <= 0 || cg.time < p->startTime ) {
			continue;
		}
		elapsed = cg.time - p->startTime;
		if ( elapsed >= p->duration ) {
			continue;
		}

		t = (float)elapsed / (float)p->duration;
		dt = (float)elapsed * 0.001f;
		disp = CG_SofiaBlood_ComputeDragDisplacement( p->speed, p->dragCoeff, dt );
		VectorMA( p->origin, disp, p->dir, center );
		center[2] -= CG_SofiaBlood_ComputeDropletGravityDrop( dt, p->gravity );

		radius = CG_SofiaBlood_ComputeMistRadius( p->startSize, p->endSize, t );
		aByte = (byte)CG_SofiaBlood_ComputeMistAlphaByte( p->maxAlpha, t );
		if ( aByte == 0 ) {
			continue;
		}

		VectorScale( right, radius, rVec );
		VectorScale( up, radius, uVec );

		VectorSubtract( center, rVec, verts[0].xyz );
		VectorAdd( verts[0].xyz, uVec, verts[0].xyz );
		verts[0].st[0] = 0.0f;
		verts[0].st[1] = 0.0f;

		VectorAdd( center, rVec, verts[1].xyz );
		VectorAdd( verts[1].xyz, uVec, verts[1].xyz );
		verts[1].st[0] = 1.0f;
		verts[1].st[1] = 0.0f;

		VectorAdd( center, rVec, verts[2].xyz );
		VectorSubtract( verts[2].xyz, uVec, verts[2].xyz );
		verts[2].st[0] = 1.0f;
		verts[2].st[1] = 1.0f;

		VectorSubtract( center, rVec, verts[3].xyz );
		VectorSubtract( verts[3].xyz, uVec, verts[3].xyz );
		verts[3].st[0] = 0.0f;
		verts[3].st[1] = 1.0f;

		for ( v = 0; v < 4; v++ ) {
			verts[v].modulate[0] = p->rgb[0];
			verts[v].modulate[1] = p->rgb[1];
			verts[v].modulate[2] = p->rgb[2];
			verts[v].modulate[3] = aByte;
		}

		if ( p->shader ) {
			trap_R_AddPolyToScene( p->shader, 4, verts );
		}
	}
}

void CG_SofiaBlood_Draw2D( void ) {
	int i;
	float w, h, cx, cy, halfW, halfH;

	CG_SofiaBlood_EnsureCvars();
	if ( !cg_blood.integer || !cg_sofiaBlood.integer || !cg_sofiaBloodLens.integer || !cg.snap ) {
		return;
	}
	if ( cg.zoomedBinoc || cg.zoomedScope || cg.zoomed || cg.simpleZoomed ) {
		return;
	}

	w = (float)cgs.glconfig.vidWidth;
	h = (float)cgs.glconfig.vidHeight;
	cx = w * 0.5f;
	cy = h * 0.5f;
	halfW = w * 0.5f;
	halfH = h * 0.5f;

	for ( i = 0; i < MAX_SOFIA_LENS_FLECKS; i++ ) {
		const sofiaLensFleck_t *f = &s_sofiaLensFlecks[i];
		int elapsed;
		float t, alpha, sz;
		vec4_t col;
		qhandle_t shader;

		if ( f->duration <= 0 || cg.time < f->startTime ) {
			continue;
		}
		elapsed = cg.time - f->startTime;
		if ( elapsed >= f->duration ) {
			continue;
		}
		shader = s_sofiaLensShaders[f->variant & 7];
		if ( !shader ) {
			shader = s_sofiaBloodPools[SOFIA_BLOOD_POOL_CLUSTER][f->variant & 3];
		}
		if ( !shader ) {
			shader = cgs.media.bloodDotShaders[f->variant % 5];
		}
		if ( !shader ) {
			continue;
		}

		t = (float)elapsed / (float)f->duration;
		alpha = f->maxAlpha * ( 1.0f - t ) * ( 1.0f - t );
		if ( alpha <= 0.01f ) {
			continue;
		}

		sz = f->sizePx * h;
		col[0] = 1.0f;
		col[1] = 1.0f;
		col[2] = 1.0f;
		col[3] = alpha;

		trap_R_SetColor( col );
		trap_R_DrawStretchPic(
			cx + f->normX * halfW - sz * 0.5f,
			cy + f->normY * halfH - sz * 0.5f,
			sz,
			sz,
			0.0f, 0.0f, 1.0f, 1.0f,
			shader
		);
	}
	trap_R_SetColor( NULL );
}

#endif /* USE_SOFIA_BLOOD */
