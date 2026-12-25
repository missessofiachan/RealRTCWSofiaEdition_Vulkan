#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "zlib.h"

static void TestZlibNgRoundTrip( void ) {
	const char *payload = "RealRTCW Sofia Edition PK3 decompression test payload with repeated patterns: "
	                      "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";
	uLong srcLen = (uLong)strlen( payload ) + 1;
	Bytef compBuf[512];
	uLongf compLen = sizeof( compBuf );
	Bytef outBuf[512];
	uLongf outLen = sizeof( outBuf );

	int rc = compress2( compBuf, &compLen, (const Bytef *)payload, srcLen, Z_BEST_SPEED );
	assert( rc == Z_OK );
	assert( compLen > 0 && compLen < srcLen );

	rc = uncompress( outBuf, &outLen, compBuf, compLen );
	assert( rc == Z_OK );
	assert( outLen == srcLen );
	assert( memcmp( outBuf, payload, srcLen ) == 0 );
}

static void TestZlibNgStreamingInflate( void ) {
	const char *payload = "Streaming inflate test for zlib-ng compat mode in RealRTCW.";
	uLong srcLen = (uLong)strlen( payload ) + 1;
	Bytef compBuf[256];
	uLongf compLen = sizeof( compBuf );
	Bytef outBuf[256];
	z_stream strm;

	assert( compress2( compBuf, &compLen, (const Bytef *)payload, srcLen, Z_DEFAULT_COMPRESSION ) == Z_OK );

	memset( &strm, 0, sizeof( strm ) );
	assert( inflateInit( &strm ) == Z_OK );
	strm.next_in = compBuf;
	strm.avail_in = (uInt)compLen;
	strm.next_out = outBuf;
	strm.avail_out = sizeof( outBuf );

	int rc = inflate( &strm, Z_FINISH );
	assert( rc == Z_STREAM_END );
	assert( strm.total_out == srcLen );
	assert( memcmp( outBuf, payload, srcLen ) == 0 );
	assert( inflateEnd( &strm ) == Z_OK );
}

int main( void ) {
	TestZlibNgRoundTrip();
	TestZlibNgStreamingInflate();
	printf( "ALL ZLIB-NG COMPAT TESTS PASSED (version=%s)\n", zlibVersion() );
	return 0;
}
