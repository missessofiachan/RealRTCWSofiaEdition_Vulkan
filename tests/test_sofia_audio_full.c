#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sofia/client/snd_sofia_occlusion_math.h"
#include "sofia/client/snd_sofia_acoustics_math.h"

static void TestOcclusionClamping( void ) {
	assert( SofiaOcc_Clamp01( -0.5f ) == 0.0f );
	assert( SofiaOcc_Clamp01( 1.5f ) == 1.0f );
	assert( SofiaOcc_Clamp( 5.0f, 0.0f, 2.0f ) == 2.0f );
}

static void TestAirAbsorptionBounds( void ) {
	float nearHF = SofiaAudio_AirAbsorptionGainHF( 100.0f, 300.0f, 2000.0f, 0.25f );
	float midHF  = SofiaAudio_AirAbsorptionGainHF( 1000.0f, 300.0f, 2000.0f, 0.25f );
	float farHF  = SofiaAudio_AirAbsorptionGainHF( 3000.0f, 300.0f, 2000.0f, 0.25f );
	assert( nearHF >= midHF );
	assert( midHF >= farHF );
	assert( farHF >= 0.249f && nearHF <= 1.0f );
}

static void TestConcussionEnvelope( void ) {
	sofiaConcussionState_t st;
	SofiaAudio_ConcussionReset( &st );
	SofiaAudio_ConcussionTrigger( &st, 100.0f, 600.0f, 1.0f );
	float gainDuck = 1.0f, hfDuck = 1.0f;
	SofiaAudio_ConcussionModulators( &st, 1.0f, &gainDuck, &hfDuck );
	assert( gainDuck < 1.0f && hfDuck < 1.0f );

	for ( int i = 0; i < 120; i++ ) {
		SofiaAudio_ConcussionStep( &st, 0.05f );
	}
	SofiaAudio_ConcussionModulators( &st, 1.0f, &gainDuck, &hfDuck );
	assert( gainDuck > 0.99f && hfDuck > 0.99f );
}

int main( void ) {
	TestOcclusionClamping();
	TestAirAbsorptionBounds();
	TestConcussionEnvelope();
	printf( "ALL FULL AUDIO SUBSYSTEM TESTS PASSED\n" );
	return 0;
}
