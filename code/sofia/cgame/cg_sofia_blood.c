#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

vmCvar_t g_cg_sofiaBlood;
vmCvar_t g_cg_sofiaBloodScale;
vmCvar_t g_cg_sofiaBloodLens;
vmCvar_t g_cg_sofiaBloodLensTime;
vmCvar_t g_cg_sofiaBloodFootprints;
vmCvar_t g_cg_sofiaBloodPoolChance;
vmCvar_t g_cg_sofiaBloodDecalChance;
static qboolean s_cvarsInit = qfalse;

qhandle_t g_sofiaBloodPools[SOFIA_BLOOD_POOL_COUNT][SOFIA_BLOOD_POOL_VARIANTS];
qhandle_t g_sofiaLensShaders[SOFIA_BLOOD_LENS_VARIANTS];
qhandle_t g_sofiaBootShaders[2];

sofia_blood_tier_t g_sofiaLastWoundTier = SOFIA_BLOOD_TIER_DEFAULT;
uint32_t           g_sofiaRngState      = 0x5A17C3B1u;
int                g_sofiaLastPoolVariant[SOFIA_BLOOD_POOL_COUNT] = { -1, -1, -1, -1, -1 };

qhandle_t CG_SofiaBlood_PickPoolShader( sofia_blood_pool_t pool, int *outVariant ) {
	int variant = CG_SofiaBlood_PickShaderVariant(
		SOFIA_BLOOD_POOL_VARIANTS, g_sofiaLastPoolVariant[pool], &g_sofiaRngState
	);
	qhandle_t sh = g_sofiaBloodPools[pool][variant];
	g_sofiaLastPoolVariant[pool] = variant;
	if ( outVariant ) {
		*outVariant = variant;
	}
	if ( pool != SOFIA_BLOOD_POOL_PUFF && cgs.media.bloodDotShaders[0] &&
		 CG_SofiaBlood_RandFloat01( &g_sofiaRngState ) < 0.30f ) {
		int sv = (int)( CG_SofiaBlood_NextRandU32( &g_sofiaRngState ) % 5u );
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

void CG_SofiaBlood_EnsureCvars( void ) {
	if ( !s_cvarsInit ) {
		trap_Cvar_Register( &g_cg_sofiaBlood, "cg_sofiaBlood", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_cg_sofiaBloodScale, "cg_sofiaBloodScale", "1.0", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_cg_sofiaBloodLens, "cg_sofiaBloodLens", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_cg_sofiaBloodLensTime, "cg_sofiaBloodLensTime", "1.8", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_cg_sofiaBloodFootprints, "cg_sofiaBloodFootprints", "1", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_cg_sofiaBloodPoolChance, "cg_sofiaBloodPoolChance", "2.0", CVAR_ARCHIVE );
		trap_Cvar_Register( &g_cg_sofiaBloodDecalChance, "cg_sofiaBloodDecalChance", "2.0", CVAR_ARCHIVE );
		s_cvarsInit = qtrue;
	}
	trap_Cvar_Update( &g_cg_sofiaBlood );
	trap_Cvar_Update( &g_cg_sofiaBloodScale );
	trap_Cvar_Update( &g_cg_sofiaBloodLens );
	trap_Cvar_Update( &g_cg_sofiaBloodLensTime );
	trap_Cvar_Update( &g_cg_sofiaBloodFootprints );
	trap_Cvar_Update( &g_cg_sofiaBloodPoolChance );
	trap_Cvar_Update( &g_cg_sofiaBloodDecalChance );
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

void CG_SofiaBlood_BuildConeDir( const vec3_t baseDir, float coneDeg, float azimDeg, vec3_t outDir ) {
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

static qboolean s_shadersRegistered = qfalse;

static void CG_SofiaBlood_RegisterShaders( void ) {
	static const char *s_poolNames[SOFIA_BLOOD_POOL_COUNT] = {
		"primary", "streak", "cluster", "soak", "puff"
	};
	int pool, v;

	if ( s_shadersRegistered ) {
		return;
	}
	for ( pool = 0; pool < SOFIA_BLOOD_POOL_COUNT; pool++ ) {
		for ( v = 0; v < SOFIA_BLOOD_POOL_VARIANTS; v++ ) {
			g_sofiaBloodPools[pool][v] = trap_R_RegisterShader(
				va( "sofia_blood_%s_%02d", s_poolNames[pool], v + 1 )
			);
		}
		g_sofiaLastPoolVariant[pool] = -1;
	}
	for ( v = 0; v < SOFIA_BLOOD_LENS_VARIANTS; v++ ) {
		const char *sname = va( "sofia_blood_lens_%02d", v + 1 );
		g_sofiaLensShaders[v] = trap_R_RegisterShaderNoMip( sname );
		if ( !g_sofiaLensShaders[v] ) {
			g_sofiaLensShaders[v] = trap_R_RegisterShader( sname );
		}
	}
	g_sofiaBootShaders[0] = trap_R_RegisterShader( "sofia_blood_boot_l" );
	g_sofiaBootShaders[1] = trap_R_RegisterShader( "sofia_blood_boot_r" );
	s_shadersRegistered = qtrue;
}

void CG_SofiaBlood_Init( void ) {
	int pool, v;

	CG_SofiaBlood_EnsureCvars();
	for ( pool = 0; pool < SOFIA_BLOOD_POOL_COUNT; pool++ ) {
		for ( v = 0; v < SOFIA_BLOOD_POOL_VARIANTS; v++ ) {
			g_sofiaBloodPools[pool][v] = 0;
		}
		g_sofiaLastPoolVariant[pool] = -1;
	}
	for ( v = 0; v < SOFIA_BLOOD_LENS_VARIANTS; v++ ) {
		g_sofiaLensShaders[v] = 0;
	}
	g_sofiaBootShaders[0] = 0;
	g_sofiaBootShaders[1] = 0;
	s_shadersRegistered = qfalse;
	if ( g_cg_sofiaBlood.integer ) {
		CG_SofiaBlood_RegisterShaders();
	}
	CG_SofiaBloodParticles_Reset();
	CG_SofiaBloodDecals_Reset();
	CG_SofiaBloodPools_Reset();
	CG_SofiaBloodFootprints_Reset();
	CG_SofiaBloodLens_Reset();
	g_sofiaLastWoundTier = SOFIA_BLOOD_TIER_DEFAULT;
}

qboolean CG_SofiaBlood_SpawnImpact( const vec3_t pos, const vec3_t rawExitDir, int sourceEntityNum, int fleshEntityNum ) {
	int aiType;
	sofia_blood_tier_t tier;
	sofia_blood_weapon_profile_t prof;
	sofia_blood_impact_plan_t plan;
	float scale;
	vec3_t exitDir;
	int gMist, gDust, gSat, gDrip;

	CG_SofiaBlood_EnsureCvars();
	if ( !cg_blood.integer || !g_cg_sofiaBlood.integer ) {
		return qfalse;
	}
	if ( !s_shadersRegistered ) {
		CG_SofiaBlood_RegisterShaders();
	}
	if ( !cgs.media.bloodDotShaders[0] && !g_sofiaBloodPools[SOFIA_BLOOD_POOL_PRIMARY][0] ) {
		return qfalse;
	}

	if ( fleshEntityNum >= 0 && fleshEntityNum < MAX_GENTITIES ) {
		aiType = cg_entities[fleshEntityNum].currentState.aiChar;
		if ( aiType == AICHAR_ZOMBIE || aiType == AICHAR_WARZOMBIE || aiType == AICHAR_LOPER ||
			 aiType == AICHAR_PROTOSOLDIER || aiType == AICHAR_SUPERSOLDIER ) {
			return qfalse;
		}
	}

	tier = ( sourceEntityNum >= 0 && sourceEntityNum < MAX_GENTITIES )
		? CG_SofiaBlood_ClassifyWeapon( sourceEntityNum )
		: SOFIA_BLOOD_TIER_DEFAULT;
	g_sofiaLastWoundTier = tier;
	prof = CG_SofiaBlood_ProfileForTier( tier );
	scale = CG_SofiaBlood_ClampScale( g_cg_sofiaBloodScale.value );
	CG_SofiaBlood_PlanImpact( &prof, scale, 0, &g_sofiaRngState, &plan );

	CG_SofiaBloodParticles_BurstAcquire(
		pos, plan.mistPuffCount, plan.spawnClothDust,
		( plan.wallDecalCount > 1 ? plan.wallDecalCount - 1 : 0 ), plan.queueDrip,
		&gMist, &gDust, &gSat, &gDrip
	);

	CG_SofiaBlood_ClampExitDir( rawExitDir, exitDir );

	CG_SofiaBloodParticles_SpawnImpact( pos, exitDir, &plan, scale, gMist, gDust );
	CG_SofiaBloodDecals_SpawnImpact( pos, exitDir, &prof, &plan, scale, gSat, gDrip );
	CG_SofiaBloodLens_OnImpact( pos, tier, scale );

	return qtrue;
}

void CG_SofiaBlood_AddMist( void ) {
	CG_SofiaBlood_EnsureCvars();
	if ( !cg_blood.integer || !g_cg_sofiaBlood.integer ) {
		return;
	}
	if ( !s_shadersRegistered ) {
		CG_SofiaBlood_RegisterShaders();
	}

	CG_SofiaBloodPools_UpdateAndRender();
	CG_SofiaBloodFootprints_UpdateAndRender();
	CG_SofiaBloodDecals_Step();
	CG_SofiaBloodParticles_AddToScene();
}

void CG_SofiaBlood_Draw2D( void ) {
	CG_SofiaBloodLens_Draw2D();
}

#else
typedef int sofia_cg_blood_empty_tu;
#endif /* USE_SOFIA_BLOOD */
