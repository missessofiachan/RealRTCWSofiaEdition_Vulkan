#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

static sofia_blood_drip_queue_t s_sofiaDripQueue;

void CG_SofiaBloodDecals_Reset( void ) {
	CG_SofiaBlood_DripQueueReset( &s_sofiaDripQueue );
}

void CG_SofiaBloodDecals_SpawnImpact(
	const vec3_t pos, const vec3_t exitDir,
	const sofia_blood_weapon_profile_t *prof,
	const sofia_blood_impact_plan_t *plan,
	float scale, int gSat, int gDrip ) {
	int i;

	{
		int totalWall = ( plan->wallDecalCount > 0 ) ? ( 1 + gSat ) : 0;
		for ( i = 0; i < totalWall; i++ ) {
			trace_t tr;
			vec3_t traceDir, end;
			float rMult = 1.0f, aMult = 1.0f;

			CG_SofiaBlood_BuildConeDir( exitDir, plan->wallConeAnglesDeg[i], plan->wallConeAzimuthDeg[i], traceDir );
			VectorMA( pos, plan->traceDistance, traceDir, end );
			CG_Trace( &tr, pos, vec3_origin, vec3_origin, end, -1, MASK_SOLID );

			if ( tr.fraction < 1.0f && !tr.startsolid &&
				 CG_SofiaBlood_EvalSurface( tr.surfaceFlags, &rMult, &aMult ) ) {
				float attRad, attAlpha, extraSpread;
				sofia_blood_pool_t wallPool = CG_SofiaBlood_SelectWallPool( prof->tier, tr.fraction, i > 0 );
				qhandle_t shader = CG_SofiaBlood_PickPoolShader( wallPool, NULL );

				CG_SofiaBlood_ComputeWallTransfer(
					tr.fraction, plan->wallDecalRadii[i], 0.90f, &attRad, &attAlpha, &extraSpread
				);
				if ( shader ) {
					CG_ImpactMark(
						shader, tr.endpos, tr.plane.normal,
						CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.0f, 360.0f ),
						0.92f, 0.92f, 0.92f, attAlpha * aMult, qfalse,
						attRad * rMult, qfalse, -1
					);
				}
			}
		}
	}

	for ( i = 0; i < plan->floorDecalCount; i++ ) {
		trace_t tr;
		vec3_t start, end;
		float rMult = 1.0f, aMult = 1.0f;

		VectorCopy( pos, start );
		start[0] += plan->floorScatterX[i];
		start[1] += plan->floorScatterY[i];
		VectorCopy( start, end );
		end[2] -= 104.0f;
		CG_Trace( &tr, start, vec3_origin, vec3_origin, end, -1, MASK_SOLID );

		if ( tr.fraction < 1.0f && !tr.startsolid &&
			 CG_SofiaBlood_EvalSurface( tr.surfaceFlags, &rMult, &aMult ) ) {
			qhandle_t shader = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_SOAK, NULL );
			if ( shader ) {
				CG_ImpactMark(
					shader, tr.endpos, tr.plane.normal,
					CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.0f, 360.0f ),
					0.92f, 0.92f, 0.92f, 0.92f * aMult, qfalse,
					plan->floorDecalRadii[i] * rMult, qfalse, -1
				);
			}
		}
	}

	if ( gDrip > 0 ) {
		int dripCount = 2 + (int)( CG_SofiaBlood_NextRandU32( &g_sofiaRngState ) % 3 );
		CG_SofiaBlood_DripQueuePush(
			&s_sofiaDripQueue, pos, cg.time, dripCount, 12.0f * prof->decalScale * scale
		);
	}
}

void CG_SofiaBloodDecals_Step( void ) {
	float dripPos[3], dripScale;
	while ( CG_SofiaBlood_DripQueueStep( &s_sofiaDripQueue, cg.time, dripPos, &dripScale ) ) {
		trace_t tr;
		vec3_t start, end;
		VectorCopy( dripPos, start );
		start[0] += CG_SofiaBlood_RandRange( &g_sofiaRngState, -6.0f, 6.0f );
		start[1] += CG_SofiaBlood_RandRange( &g_sofiaRngState, -6.0f, 6.0f );
		VectorCopy( start, end );
		end[2] -= 104.0f;
		CG_Trace( &tr, start, vec3_origin, vec3_origin, end, -1, MASK_SOLID );
		if ( tr.fraction < 1.0f && !tr.startsolid ) {
			float rMult = 1.0f, aMult = 1.0f;
			if ( CG_SofiaBlood_EvalSurface( tr.surfaceFlags, &rMult, &aMult ) ) {
				qhandle_t shader = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_SOAK, NULL );
				if ( shader ) {
					CG_ImpactMark(
						shader, tr.endpos, tr.plane.normal,
						CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.0f, 360.0f ),
						0.92f, 0.92f, 0.92f, 0.90f * aMult, qfalse,
						dripScale * CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.30f, 0.55f ) * rMult, qfalse, -1
					);
				}
			}
		}
	}
}

#else
typedef int sofia_blood_decals_empty_tu;
#endif
