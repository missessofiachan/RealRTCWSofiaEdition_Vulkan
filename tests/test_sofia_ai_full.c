#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sofia/game/ai_sofia_director.h"
#include "sofia/game/ai_sofia_morale.h"
#include "sofia/game/ai_sofia_telemetry.h"

static void TestDirectorTransitions( void ) {
	sofiaDirector_t dir;
	SofiaDir_InitDirector( &dir );
	assert( dir.state == DIRECTOR_BUILD_UP );

	/* High intensity should push director to PEAK */
	for ( int i = 0; i < 40; i++ ) {
		SofiaDir_UpdateDirector( &dir, 1.0f, 0.5f, 1000 + i * 500 );
	}
	assert( dir.state == DIRECTOR_PEAK );

	/* Zero intensity should cool down to RELAX or BUILD_UP */
	for ( int i = 0; i < 60; i++ ) {
		SofiaDir_UpdateDirector( &dir, 0.0f, 0.5f, 30000 + i * 500 );
	}
	assert( dir.state == DIRECTOR_RELAX || dir.state == DIRECTOR_BUILD_UP );
}

static void TestMoraleAppraisal( void ) {
	sofiaMoraleState_t m;
	SofiaMorale_Init( &m );
	assert( m.band == MORALE_STEADY );

	for ( int i = 0; i < 6; i++ ) {
		SofiaMorale_OnAllyDeath( &m, 1, 200.0f, 1 );
		SofiaMorale_OnShock( &m, 0.8f );
	}
	assert( m.band == MORALE_SHAKEN || m.band == MORALE_BROKEN );
}

static void TestTelemetryRingBuffer( void ) {
	sofiaTelemRing_t ring;
	SofiaTelem_Init( &ring );

	for ( int i = 0; i < SOFIA_TELEM_RING_CAP + 10; i++ ) {
		sofiaTelemRecord_t rec;
		memset( &rec, 0, sizeof( rec ) );
		rec.timeMs = i * 100;
		SofiaTelem_Push( &ring, &rec );
	}
	assert( ring.count == SOFIA_TELEM_RING_CAP );
}

int main( void ) {
	TestDirectorTransitions();
	TestMoraleAppraisal();
	TestTelemetryRingBuffer();
	printf( "ALL FULL AI SUBSYSTEM TESTS PASSED\n" );
	return 0;
}
