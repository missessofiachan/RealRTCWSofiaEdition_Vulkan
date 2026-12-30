#include "g_sofia_stealth_internal.h"

#if USE_SOFIA_STEALTH

int g_cachedVisTime = -1;
static float g_cachedPlayerVis = 1.0f;

static void SofiaStealth_ResolveMapSun( void ) {
	char mapname[64];
	char bspPath[128];
	fileHandle_t f;
	int bspLen;
	dheader_t hdr;
	dshader_t shaders[256];
	int numShaders, i;
	char skyShaders[8][64];
	int numSkyShaders = 0;
	char scriptList[4096];
	int numScripts, offset = 0;

	g_sunState.resolved = qtrue;
	g_sunState.hasSun = qfalse;
	VectorSet( g_sunState.sunDir, 0.0f, 0.0f, 1.0f );

	trap_Cvar_VariableStringBuffer( "mapname", mapname, sizeof( mapname ) );
	if ( !mapname[0] ) {
		return;
	}
	Com_sprintf( bspPath, sizeof( bspPath ), "maps/%s.bsp", mapname );
	bspLen = trap_FS_FOpenFile( bspPath, &f, FS_READ );
	if ( bspLen < (int)sizeof( hdr ) || !f ) {
		if ( f ) trap_FS_FCloseFile( f );
		return;
	}
	trap_FS_Read( &hdr, sizeof( hdr ), f );
	if ( hdr.lumps[LUMP_SHADERS].filelen <= 0 ) {
		trap_FS_FCloseFile( f );
		return;
	}
	/* Seek to LUMP_SHADERS by reading/discarding up to fileofs */
	{
		int toSkip = hdr.lumps[LUMP_SHADERS].fileofs - (int)sizeof( hdr );
		char skipBuf[512];
		while ( toSkip > 0 ) {
			int chunk = ( toSkip > (int)sizeof( skipBuf ) ) ? (int)sizeof( skipBuf ) : toSkip;
			trap_FS_Read( skipBuf, chunk, f );
			toSkip -= chunk;
		}
	}
	numShaders = hdr.lumps[LUMP_SHADERS].filelen / (int)sizeof( dshader_t );
	if ( numShaders > 256 ) {
		numShaders = 256;
	}
	if ( numShaders > 0 ) {
		trap_FS_Read( shaders, numShaders * (int)sizeof( dshader_t ), f );
		for ( i = 0; i < numShaders && numSkyShaders < 8; i++ ) {
			if ( shaders[i].surfaceFlags & SURF_SKY ) {
				Q_strncpyz( skyShaders[numSkyShaders++], shaders[i].shader, sizeof( skyShaders[0] ) );
			}
		}
	}
	trap_FS_FCloseFile( f );

	if ( numSkyShaders == 0 ) {
		return;
	}

	numScripts = trap_FS_GetFileList( "scripts", ".shader", scriptList, sizeof( scriptList ) );
	for ( i = 0; i < numScripts && !g_sunState.hasSun; i++ ) {
		const char *fname = scriptList + offset;
		char fullPath[128];
		fileHandle_t sf;
		int slen;
		char *buf;
		const char *p;
		int k;

		offset += (int)strlen( fname ) + 1;
		Com_sprintf( fullPath, sizeof( fullPath ), "scripts/%s", fname );
		slen = trap_FS_FOpenFile( fullPath, &sf, FS_READ );
		if ( slen <= 0 || slen > 512 * 1024 || !sf ) {
			if ( sf ) trap_FS_FCloseFile( sf );
			continue;
		}
		buf = (char *)malloc( (size_t)slen + 1 );
		if ( !buf ) {
			trap_FS_FCloseFile( sf );
			continue;
		}
		trap_FS_Read( buf, slen, sf );
		buf[slen] = '\0';
		trap_FS_FCloseFile( sf );

		for ( k = 0; k < numSkyShaders && !g_sunState.hasSun; k++ ) {
			p = Q_stristr( buf, skyShaders[k] );
			if ( p ) {
				const char *brace = strchr( p, '{' );
				const char *sun = brace ? Q_stristr( brace, "q3map_sun" ) : NULL;
				if ( !sun && brace ) {
					sun = Q_stristr( brace, "q3gl2_sun" );
				}
				if ( sun ) {
					float r, g, b, intensity, deg, elev;
					const char *args = sun;
					while ( *args && *args != ' ' && *args != '\t' )
						args++;
					if ( sscanf( args, "%f %f %f %f %f %f", &r, &g, &b, &intensity, &deg, &elev ) == 6 ) {
						if ( SofiaStealth_SunDirFromAngles( deg, elev, g_sunState.sunDir ) ) {
							g_sunState.hasSun = qtrue;
						}
					}
				}
			}
		}
		free( buf );
	}
}

static float G_SofiaStealth_ProbeSunExposure( const gentity_t *pl, int crouched ) {
	float zOffsets[2];
	float sunlit = 0.0f;
	int i;

	if ( !g_sunState.resolved ) {
		SofiaStealth_ResolveMapSun();
	}
	if ( !g_sunState.hasSun || !pl ) {
		return 1.0f;
	}

	zOffsets[0] = crouched ? 18.0f : 36.0f;
	zOffsets[1] = crouched ? 28.0f : 56.0f;

	// shortcut: 2-sample chest/head 8192u sun ray, upgrade to 4-sample bounds if partial cover feels coarse
	for ( i = 0; i < 2; i++ ) {
		vec3_t start, end;
		trace_t tr;

		VectorCopy( pl->r.currentOrigin, start );
		start[2] += zOffsets[i];
		VectorMA( start, 8192.0f, g_sunState.sunDir, end );
		trap_Trace( &tr, start, NULL, NULL, end, pl->s.number, CONTENTS_SOLID );
		if ( !tr.startsolid && ( tr.surfaceFlags & SURF_SKY ) ) {
			sunlit += 0.5f;
		}
	}
	return sunlit;
}

static float G_SofiaStealth_SampleDynamicLights( const gentity_t *pl ) {
	int i;
	float best = 0.0f;
	vec3_t plCenter;

	if ( !pl || !pl->client ) {
		return 0.0f;
	}
	VectorCopy( pl->r.currentOrigin, plCenter );
	plCenter[2] += ( pl->client->ps.pm_flags & PMF_DUCKED ) ? 18.0f : 32.0f;

	for ( i = MAX_CLIENTS; i < level.num_entities; i++ ) {
		const gentity_t *ent = &g_entities[i];
		float radius = 0.0f;
		float dist, falloff;
		trace_t tr;

		if ( !ent->inuse ) {
			continue;
		}
		if ( ent->s.constantLight ) {
			radius = (float)( ( ent->s.constantLight >> 24 ) & 0xff ) * 4.0f;
		} else if ( ent->s.dl_intensity > 0 ) {
			radius = (float)ent->s.dl_intensity;
		} else {
			continue;
		}
		if ( radius < 32.0f ) {
			continue;
		}
		if ( radius > 512.0f ) {
			radius = 512.0f;
		}

		dist = VectorDistance( (float *)ent->r.currentOrigin, (float *)plCenter );
		if ( dist >= radius ) {
			continue;
		}

		/* Line-of-sight gate so walls/sconces occlude dynamic lights */
		trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, plCenter, ent->s.number, CONTENTS_SOLID );
		if ( tr.fraction < 0.99f && tr.entityNum != pl->s.number ) {
			continue;
		}

		falloff = 1.0f - ( dist / radius );
		falloff = falloff * falloff;
		if ( falloff > best ) {
			best = falloff;
		}
	}
	return best;
}

float G_SofiaStealth_GetPlayerVisibility( gentity_t *pl ) {
	int crouched;
	int flashAge;
	float speed;
	float light;

	if ( !pl || !pl->client ) {
		return 1.0f;
	}
	if ( g_cachedVisTime == level.time ) {
		return g_cachedPlayerVis;
	}
	crouched = ( pl->client->ps.pm_flags & PMF_DUCKED ) ? 1 : 0;
	speed = VectorLength( pl->client->ps.velocity );
	{
		float dynLight = G_SofiaStealth_SampleDynamicLights( pl );
		float combinedLight = SofiaStealth_ApplyDynamicLight( g_sofiaPlayerLight, dynLight );
		light = SofiaStealth_LightFactor( combinedLight );
	}
	{
		float sunExp = G_SofiaStealth_ProbeSunExposure( pl, crouched );
		light = SofiaStealth_ApplySunShadow( light, sunExp, g_sunState.hasSun ? 1 : 0 );
	}
	flashAge = level.time - g_lastMuzzleFlashTime;
	if ( flashAge < 0 ) {
		flashAge = SOFIA_MUZZLE_FLASH_MS + 1;
	}
	light = SofiaStealth_ApplyMuzzleFlash( light, flashAge, SOFIA_MUZZLE_FLASH_MS );
	/* SofiaStealth_CalcVisibility already applies the 0.55x crouch stance multiplier */
	g_cachedPlayerVis = SofiaStealth_CalcVisibility( light, crouched, speed );
	g_cachedVisTime = level.time;
	return g_cachedPlayerVis;
}

qboolean G_SofiaStealth_FilterSight( gentity_t *srcent, gentity_t *destent, qboolean rawVisible ) {
	int idx;
	sofiaStealthState_t *st;

	G_SofiaStealthEnsureCvar();
	SofiaStealth_SyncTimers();
	G_SofiaAI_OnSightUpdate( srcent, destent, rawVisible );
	if ( !g_sofiaStealth.integer ) {
		return rawVisible;
	}
	if ( !srcent || !destent || destent->s.number != 0 ) {
		return rawVisible;
	}
	if ( !srcent->inuse || !srcent->client || srcent->health <= 0 || srcent->aiTeam == destent->aiTeam ) {
		return rawVisible;
	}
	if ( SofiaStealth_IsBossOrSpecial( srcent ) ) {
		return rawVisible;
	}
	idx = srcent->s.number;
	if ( idx <= 0 || idx >= MAX_GENTITIES ) {
		return rawVisible;
	}

	st = &g_stealth[idx];
	if ( rawVisible ) {
		G_SofiaAI_ClearAcousticCue( idx );
		if ( st->lastSightCheckTime != level.time ) {
			int elapsedMs = ( st->lastSightCheckTime > 0 ) ? ( level.time - st->lastSightCheckTime ) : 100;
			float dist = VectorDistance( srcent->r.currentOrigin, destent->r.currentOrigin );
			float vis = SofiaStealth_ApplyProximityVis(
				G_SofiaStealth_GetPlayerVisibility( destent ), dist, SOFIA_PROXIMITY_VIS_RADIUS );
			float dt;

			/* Clamp dt so irregular AI sight intervals stay consistent in real time */
			if ( elapsedMs < 25 ) {
				elapsedMs = 25;
			} else if ( elapsedMs > 200 ) {
				elapsedMs = 200;
			}
			dt = ( (float)elapsedMs * 0.001f ) * SofiaStealth_HighAlertFillMult( st->wasAlerted );
			st->suspicion = SofiaStealth_StepSuspicion( st->suspicion, 1, vis, dist, SOFIA_MAX_SIGHT_DIST, dt );
			st->lastSightCheckTime = level.time;
		}
		VectorCopy( destent->r.currentOrigin, st->lastKnownPos );
		st->lastSeenTime = level.time;
		st->hadLOS = qtrue;
		if ( st->suspicion >= 0.35f ) {
			st->needsDeescalate = qtrue;
		}
	} else {
		st->hadLOS = qfalse;
	}

	if ( st->suspicion >= 1.0f ) {
		st->wasAlerted = qtrue;
		st->needsDeescalate = qtrue;
		G_SofiaAI_QueueRadioAlert( idx, destent->r.currentOrigin );
		return qtrue;
	}
	return qfalse;
}


void G_SofiaStealth_SetPlayerLight( float light01 ) {
	if ( light01 < 0.0f ) {
		light01 = 0.0f;
	} else if ( light01 > 1.0f ) {
		light01 = 1.0f;
	}
	g_sofiaPlayerLight = light01;
}

qboolean G_SofiaStealth_IsPlayerInShadowOrSilent( const gentity_t *pl ) {
	float vis, spd2d;
	int crouched;

	if ( !pl || !pl->inuse || !pl->client ) {
		return qfalse;
	}
	vis = G_SofiaStealth_GetPlayerVisibility( (gentity_t *)pl );
	if ( vis < 0.35f ) {
		return qtrue;
	}
	crouched = ( pl->client->ps.pm_flags & PMF_DUCKED ) ? 1 : 0;
	spd2d = sqrtf( pl->client->ps.velocity[0] * pl->client->ps.velocity[0] +
				   pl->client->ps.velocity[1] * pl->client->ps.velocity[1] );
	if ( crouched && spd2d < 120.0f && ( level.time - g_lastMuzzleFlashTime ) > 2000 ) {
		return qtrue;
	}
	return qfalse;
}


#else
typedef int sofia_stealth_vision_empty_tu;
#endif
