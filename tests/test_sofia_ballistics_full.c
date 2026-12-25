#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sofia/game/g_sofia_ballistics_math.h"
#include "sofia/game/g_sofia_stealth_math.h"
#include "sofia/game/g_sofia_acoustic_path_math.h"

static void TestBallisticsStepAndFalloff( void ) {
	float pos[3] = { 0.0f, 0.0f, 100.0f };
	float vel[3] = { 24000.0f, 0.0f, 0.0f };
	float outEnd[3];
	SofiaBallistics_Step( pos, vel, 0.05f, 1.0f, 800.0f, 0.0001f, outEnd );
	assert( outEnd[0] > 0.0f );
	assert( outEnd[2] < 100.0f ); /* gravity drop */

	float nearScale = SofiaBallistics_DamageScale( 2000.0f, 2000.0f, 0.4f );
	float farScale  = SofiaBallistics_DamageScale( 500.0f, 2000.0f, 0.4f );
	assert( nearScale == 1.0f );
	assert( farScale < 1.0f && farScale >= 0.4f );
}

static void TestStealthVisibilityAndNoise( void ) {
	float darkCrouch = SofiaStealth_CalcVisibility( 0.1f, 1, 0.0f );
	float litStand   = SofiaStealth_CalcVisibility( 1.0f, 0, 300.0f );
	assert( darkCrouch < litStand );

	float openNoise = SofiaStealth_CalcNoiseRadius( 500.0f, 0, 0, 0, 0, 0 );
	float wallNoise = SofiaStealth_CalcNoiseRadius( 500.0f, 0, 0, 0, 1, 1 );
	assert( wallNoise < openNoise );
}

static void TestAcousticPathLure( void ) {
	float r = SofiaAcoustic_LureRadiusForSurface( 0, 288.0f );
	assert( r > 0.0f );
}

int main( void ) {
	TestBallisticsStepAndFalloff();
	TestStealthVisibilityAndNoise();
	TestAcousticPathLure();
	printf( "ALL FULL BALLISTICS & STEALTH TESTS PASSED\n" );
	return 0;
}
