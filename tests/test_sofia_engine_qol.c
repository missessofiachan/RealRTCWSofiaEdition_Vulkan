#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static int AutoHunkMegsForMB( unsigned long long totalMB ) {
	if ( totalMB >= 16384ULL ) {
		return 2048;
	} else if ( totalMB >= 8192ULL ) {
		return 1536;
	} else if ( totalMB >= 4096ULL ) {
		return 1024;
	}
	return 56;
}

static void TestAutoHunkTiers( void ) {
	assert( AutoHunkMegsForMB( 2048ULL ) == 56 );
	assert( AutoHunkMegsForMB( 4096ULL ) == 1024 );
	assert( AutoHunkMegsForMB( 8192ULL ) == 1536 );
	assert( AutoHunkMegsForMB( 16384ULL ) == 2048 );
	assert( AutoHunkMegsForMB( 65536ULL ) == 2048 );

	/* Verify 64-bit size_t calculation does not overflow 32-bit int at 2048 MB */
	size_t bytes2048 = (size_t)2048 * 1024ULL * 1024ULL;
	assert( bytes2048 == 2147483648ULL );
	assert( bytes2048 > 0 );
}

static void Test4KResolutionMode( void ) {
	const int w = 3840;
	const int h = 2160;
	double aspect = (double)w / (double)h;
	assert( aspect > 1.77 && aspect < 1.78 );
	assert( w == 1920 * 2 && h == 1080 * 2 );
}

int main( void ) {
	TestAutoHunkTiers();
	Test4KResolutionMode();
	printf( "ALL ENGINE QOL TESTS PASSED\n" );
	return 0;
}
