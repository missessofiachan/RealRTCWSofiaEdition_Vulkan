#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "sofia/cgame/cg_sofia_blood_math.h"

static void test_randomization_and_ordering( void ) {
	sofia_blood_tier_t tiers[5] = {
		SOFIA_BLOOD_TIER_LIGHT,
		SOFIA_BLOOD_TIER_HEAVY,
		SOFIA_BLOOD_TIER_SHOTGUN,
		SOFIA_BLOOD_TIER_ORDNANCE,
		SOFIA_BLOOD_TIER_DEFAULT
	};
	float meanRadius[5] = { 0 };
	float meanTrace[5] = { 0 };
	int tIdx;

	for ( tIdx = 0; tIdx < 5; tIdx++ ) {
		sofia_blood_weapon_profile_t prof = CG_SofiaBlood_ProfileForTier( tiers[tIdx] );
		uint32_t rng = 0x12345678u + (uint32_t)tIdx * 997u;
		int minCount = 99, maxCount = -1;
		int seenArch[3] = { 0, 0, 0 };
		int lastVar = -1;
		int s;

		for ( s = 0; s < 200; s++ ) {
			sofia_blood_impact_plan_t plan;
			int var;
			CG_SofiaBlood_PlanImpact( &prof, 1.0f, ( s & 1 ), &rng, &plan );
			assert( plan.wallDecalCount >= 0 && plan.wallDecalCount <= SOFIA_BLOOD_MAX_WALL_DECALS );
			assert( plan.floorDecalCount >= 0 && plan.floorDecalCount <= SOFIA_BLOOD_MAX_FLOOR_DECALS );
			assert( plan.traceDistance > 0.0f && !isnan( plan.traceDistance ) );
			assert( plan.mistRadiusScale > 0.0f && !isnan( plan.mistRadiusScale ) );
			assert( plan.wallDecalRadii[0] > 0.0f && !isnan( plan.wallDecalRadii[0] ) );

			if ( plan.wallDecalCount < minCount ) minCount = plan.wallDecalCount;
			if ( plan.wallDecalCount > maxCount ) maxCount = plan.wallDecalCount;
			seenArch[plan.sprayArchetype] = 1;

			var = CG_SofiaBlood_PickShaderVariant( 5, lastVar, &rng );
			assert( var >= 0 && var < 5 && var != lastVar );
			lastVar = var;

			meanRadius[tIdx] += plan.wallDecalRadii[0];
			meanTrace[tIdx] += plan.traceDistance;
		}
		meanRadius[tIdx] /= 200.0f;
		meanTrace[tIdx] /= 200.0f;
		assert( maxCount > minCount );
		assert( seenArch[0] + seenArch[1] + seenArch[2] >= 2 );
	}

	assert( meanRadius[1] > meanRadius[0] );
	assert( meanTrace[1] > meanTrace[0] );
	assert( meanRadius[2] < meanRadius[4] );
	assert( meanRadius[3] >= meanRadius[1] );
}

static void test_realism_math( void ) {
	float r1, a1, s1, r2, a2, s2, r3, a3, s3;
	CG_SofiaBlood_ComputeWallTransfer( 0.10f, 20.0f, 0.90f, &r1, &a1, &s1 );
	CG_SofiaBlood_ComputeWallTransfer( 0.50f, 20.0f, 0.90f, &r2, &a2, &s2 );
	CG_SofiaBlood_ComputeWallTransfer( 0.90f, 20.0f, 0.90f, &r3, &a3, &s3 );
	assert( r1 > r2 && r2 > r3 );
	assert( a1 >= a2 && a2 > a3 );
	assert( s1 < s2 && s2 < s3 );

	{
		float rm, am;
		assert( CG_SofiaBlood_EvalSurface( SURF_SKY, &rm, &am ) == 0 );
		assert( CG_SofiaBlood_EvalSurface( SURF_NOIMPACT, &rm, &am ) == 0 );
		assert( CG_SofiaBlood_EvalSurface( SURF_NODRAW, &rm, &am ) == 0 );
		assert( CG_SofiaBlood_EvalSurface( SURF_SNOW, &rm, &am ) == 1 && rm > 1.05f );
		assert( CG_SofiaBlood_EvalSurface( 0, &rm, &am ) == 1 && rm < 1.0f );
	}

	{
		float inUp[3] = { 0.4f, 0.0f, 1.0f };
		float outDir[3];
		CG_SofiaBlood_ClampExitDir( inUp, outDir );
		assert( outDir[2] <= 0.45f );
	}

	assert( CG_SofiaBlood_ComputeDragDisplacement( 100.0f, 6.0f, 0.5f ) < 50.0f );
	assert( CG_SofiaBlood_ComputeDropletGravityDrop( 1.0f, 220.0f ) > 100.0f );

	{
		sofia_blood_drip_queue_t q;
		float pos[3] = { 10.0f, 20.0f, 30.0f };
		float outP[3], outS;
		int i;
		CG_SofiaBlood_DripQueueReset( &q );
		for ( i = 0; i < 20; i++ ) {
			CG_SofiaBlood_DripQueuePush( &q, pos, 1000 + i, 2, 10.0f );
		}
		assert( CG_SofiaBlood_DripQueueStep( &q, 1400, outP, &outS ) == 1 );
	}

	{
		uint32_t rng = 0xCAFEBABEu;
		int i;
		assert( CG_SofiaBlood_ShouldTriggerLensFleck( 40.0f, 0.8f, 1, SOFIA_BLOOD_TIER_SHOTGUN ) == 0 );
		assert( CG_SofiaBlood_ShouldTriggerLensFleck( 180.0f, 0.8f, 0, SOFIA_BLOOD_TIER_SHOTGUN ) == 0 );
		assert( CG_SofiaBlood_ShouldTriggerLensFleck( 40.0f, 0.8f, 0, SOFIA_BLOOD_TIER_SHOTGUN ) == 1 );
		for ( i = 0; i < 50; i++ ) {
			float nx, ny, r;
			CG_SofiaBlood_GeneratePeripheralFleckPos( &rng, &nx, &ny );
			r = sqrtf( nx * nx + ny * ny );
			assert( r >= 0.70f && r <= 0.96f );
		}
	}

	{
		sofia_blood_burst_throttle_t bt = { 0 };
		float p[3] = { 0.0f, 0.0f, 0.0f };
		int gm, gd, gs, gr, totM = 0, i;
		for ( i = 0; i < 8; i++ ) {
			CG_SofiaBlood_BurstAcquire( &bt, 1000, p, 3, 1, 2, 1, &gm, &gd, &gs, &gr );
			totM += gm;
		}
		assert( totM <= 8 );
	}
}

int main( void ) {
	test_randomization_and_ordering();
	test_realism_math();
	{
		uint32_t rng = 0x13579BDFu;
		int pool, i;
		assert( SOFIA_BLOOD_POOL_COUNT == 5 );
		assert( CG_SofiaBlood_SelectWallPool( SOFIA_BLOOD_TIER_SHOTGUN, 0.10f, 0 ) == SOFIA_BLOOD_POOL_CLUSTER );
		assert( CG_SofiaBlood_SelectWallPool( SOFIA_BLOOD_TIER_LIGHT, 0.70f, 0 ) == SOFIA_BLOOD_POOL_CLUSTER );
		assert( CG_SofiaBlood_SelectWallPool( SOFIA_BLOOD_TIER_HEAVY, 0.15f, 0 ) == SOFIA_BLOOD_POOL_STREAK );
		assert( CG_SofiaBlood_SelectWallPool( SOFIA_BLOOD_TIER_LIGHT, 0.15f, 1 ) == SOFIA_BLOOD_POOL_STREAK );
		assert( CG_SofiaBlood_SelectWallPool( SOFIA_BLOOD_TIER_LIGHT, 0.15f, 0 ) == SOFIA_BLOOD_POOL_PRIMARY );

		for ( pool = 0; pool < SOFIA_BLOOD_POOL_COUNT; pool++ ) {
			int lastVar = -1;
			for ( i = 0; i < 40; i++ ) {
				int v = CG_SofiaBlood_PickShaderVariant( SOFIA_BLOOD_POOL_VARIANTS, lastVar, &rng );
				assert( v >= 0 && v < SOFIA_BLOOD_POOL_VARIANTS && v != lastVar );
				lastVar = v;
			}
		}
	}

	/* Lens 8-variant anti-repeat & alpha clamp */
	{
		uint32_t rng = 0x2468ACE0u;
		int lastLens = -1, i;
		assert( SOFIA_BLOOD_LENS_VARIANTS == 8 );
		assert( fabsf( CG_SofiaBlood_ClampLensAlpha( 0.25f ) - 0.45f ) < 1e-6f );
		assert( fabsf( CG_SofiaBlood_ClampLensAlpha( 3.0f ) - 0.85f ) < 1e-6f );
		for ( i = 0; i < 40; i++ ) {
			int v = CG_SofiaBlood_PickShaderVariant( SOFIA_BLOOD_LENS_VARIANTS, lastLens, &rng );
			assert( v >= 0 && v < SOFIA_BLOOD_LENS_VARIANTS && v != lastLens );
			lastLens = v;
		}
	}

	/* Corpse blood pools: tier probabilities, ease-out growth, stair/ledge footprint */
	{
		uint32_t rng = 0x99887766u;
		int lightSpawns = 0, heavySpawns = 0, s, lastSoak = -1;
		for ( s = 0; s < 300; s++ ) {
			sofia_blood_corpse_plan_t pl, ph;
			SofiaBlood_PlanCorpsePool( SOFIA_BLOOD_TIER_LIGHT, 1.0f, lastSoak, &rng, &pl );
			SofiaBlood_PlanCorpsePool( SOFIA_BLOOD_TIER_HEAVY, 1.0f, lastSoak, &rng, &ph );
			if ( pl.shouldSpawn ) {
				lightSpawns++;
				assert( pl.maxRadius <= 32.0f && pl.startRadius < pl.maxRadius );
				assert( pl.soakVariant != lastSoak );
				lastSoak = pl.soakVariant;
			}
			if ( ph.shouldSpawn ) {
				heavySpawns++;
				assert( ph.maxRadius <= 32.0f && ph.startRadius < ph.maxRadius );
			}
		}
		assert( lightSpawns < heavySpawns );

		{
			sofia_blood_corpse_eval_t e0 = SofiaBlood_EvalCorpsePool( 0.5f, 1.5f, 8.0f, 4.0f, 20.0f, 0.82f );
			sofia_blood_corpse_eval_t e1 = SofiaBlood_EvalCorpsePool( 3.5f, 1.5f, 8.0f, 4.0f, 20.0f, 0.82f );
			sofia_blood_corpse_eval_t e2 = SofiaBlood_EvalCorpsePool( 12.0f, 1.5f, 8.0f, 4.0f, 20.0f, 0.82f );
			assert( e0.active == 0 );
			assert( e1.active == 1 && e2.active == 1 );
			assert( e1.radius > 4.0f && e1.radius < e2.radius && fabsf( e2.radius - 20.0f ) < 1e-4f );
			assert( e1.oxidation > e2.oxidation && fabsf( e2.oxidation - 0.82f ) < 1e-4f );
		}

		{
			float cN[3] = { 0.0f, 0.0f, 1.0f }, cP[3] = { 0.0f, 0.0f, 10.0f };
			int cHit[4] = { 1, 1, 1, 1 };
			float cNZ[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
			float cZ[4] = { 10.0f, 10.5f, 9.5f, 10.0f };
			assert( SofiaBlood_ValidatePoolFootprint( 1, 0, cN, cP, cHit, cNZ, cZ ) == 1 );
			assert( SofiaBlood_ValidatePoolFootprint( 1, SURF_SKY, cN, cP, cHit, cNZ, cZ ) == 0 );
			cN[2] = 0.70f;
			assert( SofiaBlood_ValidatePoolFootprint( 1, 0, cN, cP, cHit, cNZ, cZ ) == 0 );
			cN[2] = 1.0f;
			cZ[2] = 4.0f;
			assert( SofiaBlood_ValidatePoolFootprint( 1, 0, cN, cP, cHit, cNZ, cZ ) == 0 );
		}

		/* Restrained blood footprints from fresh corpse pools */
		{
			float pPos[3] = { 5.0f, 0.0f, 10.0f };
			float poolPos[3] = { 0.0f, 0.0f, 10.0f };
			float velXY[2] = { 100.0f, 0.0f };
			float outPosL[3], outPosR[3], yawL = 0.0f, yawR = 0.0f, hs = 0.0f;
			uint32_t fRng = 0x12345u;
			int nextS = 0;
			float a6, a5, a1, aSoft;
			float cN[3] = { 0.0f, 0.0f, 1.0f }, cP[3] = { 0.0f, 0.0f, 10.0f };

			assert( SofiaBlood_CheckPoolStep( pPos, 1, 0, poolPos, 16.0f, 10.0f, 45.0f ) == 1 );
			assert( SofiaBlood_CheckPoolStep( pPos, 1, 0, poolPos, 16.0f, 50.0f, 45.0f ) == 0 );
			assert( SofiaBlood_CheckPoolStep( pPos, 0, 0, poolPos, 16.0f, 10.0f, 45.0f ) == 0 );
			assert( SofiaBlood_CheckPoolStep( pPos, 1, 1, poolPos, 16.0f, 10.0f, 45.0f ) == 0 );

			a6 = SofiaBlood_EvalFootprintStep( 6, 0, 1.0f, &nextS );
			assert( nextS == 5 && a6 <= 0.85f && a6 > 0.70f );
			a5 = SofiaBlood_EvalFootprintStep( 5, 0, 1.0f, &nextS );
			assert( nextS == 4 && a5 < a6 );
			a1 = SofiaBlood_EvalFootprintStep( 1, 0, 1.0f, &nextS );
			assert( nextS == 0 && a1 < a5 && a1 > 0.0f );
			aSoft = SofiaBlood_EvalFootprintStep( 6, 1, 1.0f, &nextS );
			assert( nextS == 4 && aSoft == a6 );

			SofiaBlood_ComputeBootPose( pPos, velXY, 90.0f, 0, 1.0f, &fRng, outPosL, &yawL, &hs );
			SofiaBlood_ComputeBootPose( pPos, velXY, 90.0f, 1, 1.0f, &fRng, outPosR, &yawR, &hs );
			assert( outPosL[1] > pPos[1] && outPosR[1] < pPos[1] );
			assert( hs >= 5.0f && hs <= 9.5f );

			assert( SofiaBlood_ValidateBootSurface( 1, 0, cN, cP, 1, 1.0f, 10.5f, 1, 1.0f, 9.5f ) == 1 );
			assert( SofiaBlood_ValidateBootSurface( 1, SURF_SKY, cN, cP, 1, 1.0f, 10.0f, 1, 1.0f, 10.0f ) == 0 );
			assert( SofiaBlood_ValidateBootSurface( 1, 0, cN, cP, 1, 1.0f, 14.0f, 1, 1.0f, 10.0f ) == 0 );
		}
	}

	printf( "test_sofia_blood_math: all tests passed!\n" );
	return 0;
}
