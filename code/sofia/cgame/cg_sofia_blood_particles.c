#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

#define MAX_SOFIA_BLOOD_MIST 96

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

static sofiaBloodMist_t s_sofiaBloodMist[MAX_SOFIA_BLOOD_MIST];
static int s_sofiaBloodMistHead = 0;
static sofia_blood_burst_throttle_t s_sofiaBurstThrottle;

static void CG_SofiaBlood_PushParticle(
	const vec3_t origin,
	const vec3_t dir,
	float speed,
	float dragCoeff,
	float gravity,
	int durationMs,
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
	p->duration = durationMs;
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

void CG_SofiaBloodParticles_Reset( void ) {
	memset( s_sofiaBloodMist, 0, sizeof( s_sofiaBloodMist ) );
	s_sofiaBloodMistHead = 0;
	memset( &s_sofiaBurstThrottle, 0, sizeof( s_sofiaBurstThrottle ) );
}

void CG_SofiaBloodParticles_BurstAcquire(
	const vec3_t pos, int reqMist, int reqDust, int reqSat, int reqDrip,
	int *outMist, int *outDust, int *outSat, int *outDrip ) {
	CG_SofiaBlood_BurstAcquire(
		&s_sofiaBurstThrottle, cg.time, pos,
		reqMist, reqDust, reqSat, reqDrip,
		outMist, outDust, outSat, outDrip
	);
}

void CG_SofiaBloodParticles_SpawnImpact(
	const vec3_t pos, const vec3_t exitDir,
	const sofia_blood_impact_plan_t *plan, float scale,
	int gMist, int gDust ) {
	int i;

	if ( gDust > 0 ) {
		vec3_t dustOrigin, dustDir;
		qhandle_t dustSh = cgs.media.smokePuffShader ? cgs.media.smokePuffShader : CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_PUFF, NULL );
		VectorMA( pos, 2.0f, exitDir, dustOrigin );
		CG_SofiaBlood_BuildConeDir(
			exitDir,
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.0f, 18.0f ),
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.0f, 360.0f ),
			dustDir
		);
		CG_SofiaBlood_PushParticle(
			dustOrigin, dustDir,
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 32.0f, 58.0f ),
			8.5f, 15.0f,
			140 + (int)( CG_SofiaBlood_NextRandU32( &g_sofiaRngState ) % 100 ),
			3.5f * scale, 10.5f * scale, 0.30f,
			155, 145, 130, SOFIA_PARTICLE_CLOTH_DUST, dustSh
		);
	}

	for ( i = 0; i < gMist; i++ ) {
		vec3_t mistOrigin, mistDir;
		qhandle_t mistSh;
		float coneDeg = ( plan->sprayArchetype == SOFIA_BLOOD_SPRAY_EXIT_JET )
			? CG_SofiaBlood_RandRange( &g_sofiaRngState, 2.0f, 12.0f )
			: CG_SofiaBlood_RandRange( &g_sofiaRngState, 8.0f, 28.0f );
		float speed = ( plan->sprayArchetype == SOFIA_BLOOD_SPRAY_EXIT_JET )
			? CG_SofiaBlood_RandRange( &g_sofiaRngState, 75.0f, 130.0f )
			: CG_SofiaBlood_RandRange( &g_sofiaRngState, 42.0f, 82.0f );
		int dur = ( plan->sprayArchetype == SOFIA_BLOOD_SPRAY_TIGHT )
			? ( 160 + (int)( CG_SofiaBlood_NextRandU32( &g_sofiaRngState ) % 100 ) )
			: ( 220 + (int)( CG_SofiaBlood_NextRandU32( &g_sofiaRngState ) % 190 ) );

		if ( g_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][0] &&
			 ( !cgs.media.bloodCloudShader || CG_SofiaBlood_RandFloat01( &g_sofiaRngState ) < 0.75f ) ) {
			mistSh = CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_PUFF, NULL );
		} else {
			mistSh = cgs.media.bloodCloudShader;
		}
		VectorCopy( pos, mistOrigin );
		mistOrigin[0] += CG_SofiaBlood_RandRange( &g_sofiaRngState, -2.5f, 2.5f );
		mistOrigin[1] += CG_SofiaBlood_RandRange( &g_sofiaRngState, -2.5f, 2.5f );
		mistOrigin[2] += CG_SofiaBlood_RandRange( &g_sofiaRngState, -2.5f, 2.5f );

		CG_SofiaBlood_BuildConeDir(
			exitDir, coneDeg, CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.0f, 360.0f ), mistDir
		);

		CG_SofiaBlood_PushParticle(
			mistOrigin, mistDir, speed, 6.8f, 65.0f, dur,
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 2.5f, 4.0f ) * plan->mistRadiusScale,
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 7.0f, 11.0f ) * plan->mistRadiusScale,
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.28f, 0.42f ) * plan->mistAlphaScale,
			140, 18, 18, SOFIA_PARTICLE_MIST, mistSh
		);
	}

	for ( i = 0; i < plan->dropletCount && i < 3; i++ ) {
		vec3_t dropDir;
		qhandle_t dropSh = g_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][0]
			? CG_SofiaBlood_PickPoolShader( SOFIA_BLOOD_POOL_PUFF, NULL )
			: cgs.media.bloodCloudShader;
		CG_SofiaBlood_BuildConeDir(
			exitDir,
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 6.0f, 24.0f ),
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 0.0f, 360.0f ),
			dropDir
		);
		CG_SofiaBlood_PushParticle(
			pos, dropDir,
			CG_SofiaBlood_RandRange( &g_sofiaRngState, 55.0f, 105.0f ),
			2.2f, 260.0f,
			240 + (int)( CG_SofiaBlood_NextRandU32( &g_sofiaRngState ) % 140 ),
			2.6f * scale, 4.2f * scale, 0.82f,
			120, 14, 14, SOFIA_PARTICLE_DROPLET, dropSh
		);
	}
}

void CG_SofiaBloodParticles_AddToScene( void ) {
	int i;
	polyVert_t verts[4];
	vec3_t right, up;

	VectorCopy( cg.refdef.viewaxis[1], right );
	VectorCopy( cg.refdef.viewaxis[2], up );

	for ( i = 0; i < MAX_SOFIA_BLOOD_MIST; i++ ) {
		const sofiaBloodMist_t *p = &s_sofiaBloodMist[i];
		int elapsed, v;
		float t, dt, disp, radius;
		vec3_t center, rVec, uVec;
		byte aByte;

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
		verts[0].st[0] = 0.0f; verts[0].st[1] = 0.0f;

		VectorAdd( center, rVec, verts[1].xyz );
		VectorAdd( verts[1].xyz, uVec, verts[1].xyz );
		verts[1].st[0] = 1.0f; verts[1].st[1] = 0.0f;

		VectorAdd( center, rVec, verts[2].xyz );
		VectorSubtract( verts[2].xyz, uVec, verts[2].xyz );
		verts[2].st[0] = 1.0f; verts[2].st[1] = 1.0f;

		VectorSubtract( center, rVec, verts[3].xyz );
		VectorSubtract( verts[3].xyz, uVec, verts[3].xyz );
		verts[3].st[0] = 0.0f; verts[3].st[1] = 1.0f;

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

#else
typedef int sofia_blood_particles_empty_tu;
#endif
