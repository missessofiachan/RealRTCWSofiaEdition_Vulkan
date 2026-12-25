#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void TestCvarManifestClean( void ) {
	FILE *f = fopen( "code/sofia/qcommon/cvar_sofia_manifest.h", "r" );
	assert( f != NULL );

	char line[1024];
	int inManifest = 0;
	int count = 0;
	const char *dead[] = {
		"\"pm_sofia", "\"cl_subtickAim\"", "\"cl_sofiaLowLatency\"",
		"\"cg_sofiaSmoothAnim\"", "\"cg_sofiaStealthHud\"", "\"com_sofiaFramePacing\""
	};

	while ( fgets( line, sizeof( line ), f ) ) {
		if ( strstr( line, "s_sofiaCvars[]" ) ) {
			inManifest = 1;
			continue;
		}
		if ( inManifest && strstr( line, "};" ) ) {
			break;
		}
		if ( inManifest && strchr( line, '{' ) ) {
			count++;
			for ( size_t i = 0; i < sizeof( dead ) / sizeof( dead[0] ); i++ ) {
				assert( strstr( line, dead[i] ) == NULL );
			}
		}
	}
	fclose( f );
	assert( count >= 35 );
}

int main( void ) {
	TestCvarManifestClean();
	printf( "ALL CVAR MANIFEST TESTS PASSED\n" );
	return 0;
}
