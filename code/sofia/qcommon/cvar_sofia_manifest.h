#ifndef CVAR_SOFIA_MANIFEST_H
#define CVAR_SOFIA_MANIFEST_H

typedef struct {
	const char *section;
	const char *name;
	const char *def;
	const char *desc;
} sofiaCvarEntry_t;

static const sofiaCvarEntry_t s_sofiaCvars[] = {
	// Gameplay, AI, Stealth & Parkour
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaAI",               "1",   "0/1: Tactical AI (suppression, flanking, bounding, cover)" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaAiHardcore",       "4",   "0-4: AI scaling tier (0=off, 4=hardcore accuracy/reactions)" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaAiCallouts",       "1",   "0/1: Audible squad tactical voice callouts" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaDynamicScripting", "1",   "0/1: Dynamic AI behavior scripting" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaDirector",         "1",   "-1=auto, 0=off, 1=on: 1D AI pacing director" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaMorale",           "1",   "0/1: OCC morale & fear appraisal" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaRoomPlanner",      "1",   "0/1: Room-level symbolic portal planner" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaAiTelemetry",      "0",   "0/1: Write JSONL combat telemetry log" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaSurvivalHunt",     "0",   "0/1: Map-wide coordinated LKP pack search" },
	{ "Gameplay, AI, Stealth & Parkour", "g_sofiaStealth",          "1",   "0/1: Overhauled stealth, dynamic light & acoustic detection" },
	{ "Gameplay, AI, Stealth & Ballistics", "g_sofiaExemptBosses",     "0",   "0/1: Exempt bosses/super-soldiers from tactical AI" },
	{ "Gameplay, AI, Stealth & Ballistics", "g_sofiaBallistics",       "1",   "0/1: Enhanced weapon ballistics (requires g_realism 1)" },

	// World-Space Overlay, HUD & Visual Smoothing
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaTreasureOverlay",   "0",   "0/1: Show GOLD waypoints for uncollected treasures" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaSecretOverlay",     "0",   "0/1: Show SECRET waypoints for unfound secrets" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaNavOverlay",        "1",   "0/1: Show ENTRY (green) and EXIT (orange) waypoints" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaObjectiveOverlay",  "0",   "0/1: Show OBJECTIVE (violet) waypoints" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaOverlayAlpha",      "1.0", "Global opacity multiplier for Sofia overlay (0.1 - 1.5)" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaOverlayScale",      "1.0", "Global size multiplier for Sofia overlay (0.5 - 2.5)" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaOverlayMaxDist",    "0",   "Max overlay distance in meters (0=unlimited)" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaOverlayShowDist",   "1",   "0/1: Show distance in meters on overlay pill" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaOverlayFocusOnly",  "1",   "1: Crosshair-focused pill only, 0: All on-screen markers" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaOverlayOffscreen",  "1",   "0/1: Show edge-clamped dots for off-screen markers" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaOverlayLOS",        "0",   "0/1: Hide markers occluded by world geometry" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "g_sofiaOverlayMaxDist",     "0",   "Max overlay distance in units (0=unlimited)" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "g_sofiaOverlayLowHp",       "35",  "Low-HP overlay threshold" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "g_sofiaOverlaySurvTrack",   "3",   "Survival wave enemy tracking count" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "g_sofiaOverlayTrackBosses", "1",   "0/1: Track bosses on overlay" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaBlood",           "1",   "0/1: Bodycam weapon-tier blood splatters, high-drag mist, drips & CQB lens flecks" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaBloodScale",      "1.0", "0.25-3.0: Blood splatter decal and mist size multiplier" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaBloodLens",       "1",   "0/1: Restrained CQB peripheral camera-lens blood flecks" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaBloodLensTime",   "1.8", "0.4-6.0: Camera-lens blood fleck fade duration in seconds" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaBloodFootprints", "1",   "0/1: Restrained WWII blood footprints when stepping in fresh corpse blood pools" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaBloodPoolChance", "2.0", "0.0-2.0: Corpse blood pool spawn probability multiplier (0=off, 2.0=always)" },
	{ "World-Space Overlay, HUD & Visual Smoothing", "cg_sofiaBloodDecalChance", "2.0", "0.0-2.0: Wall/floor blood decal spawn probability multiplier (0=off, 2.0=always)" },

	// Discord & Engine QoL
	{ "Discord & Engine QoL", "cl_sofiaDiscordRPC",      "1",   "0/1: Background Discord Rich Presence client" },
	{ "Discord & Engine QoL", "com_maxfps",              "144", "Max FPS cap (e.g. 143 for 144Hz G-Sync/VRR, 0=uncapped)" },
	{ "Discord & Engine QoL", "fs_pk3Cache",             "1",   "0/1: Cache .pk3 directory index for faster startup" },
	{ "Discord & Engine QoL", "com_hunkMegs",            "0",   "0=auto-size up to 2048 MB from system RAM (CVAR_LATCH)" },

	// Sound & OpenAL EFX Acoustics
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaOcclusion",         "1",    "0/1: 5-ray EFX geometry sound occlusion" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaOcclusionStrength", "0.25", "0.0-1.0: Occlusion low-pass damping strength" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaOcclusionDoors",    "1",    "0/1: Include dynamic doors in occlusion traces" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaHRTF",              "1",    "0/1: OpenAL Soft HRTF binaural spatialization" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaOcclusionDebug",    "0",    "0/1: Show occlusion debug overlay" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaReverb",            "1",    "0/1: 14-ray EAXREVERB geometry reverb" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaReverbStrength",    "1.0",  "0.0-2.0: Reverb wet gain multiplier" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaReverbDebug",       "0",    "0/1: Show reverb debug overlay" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaAirAbsorption",     "1",    "0/1: Distance high-frequency air absorption" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaDiffraction",       "1",    "0/1: Doorway/corner sound diffraction" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaMicroVar",          "1",    "0/1: Anti-repetition pitch/gain micro-variation" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaSourceRadius",      "1",    "0/1: Volumetric sound source radius" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaLimiter",           "1",    "0/1: Output peak limiter" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaBlastDuck",         "1",    "0/1: Duck ambient loops on explosions & voice callouts" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaTinnitus",          "0",    "0/1: Optional decaying high-frequency attenuation after nearby explosions" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaVoiceClarity",      "0",    "0/1: 1.2x dialogue gain boost during 4s combat window after gunfire/explosions" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaLoopPhaseLock",     "1",    "0/1: Phase-lock OpenAL ambient loops across PVS/range exits (ET:Legacy fix)" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaResampler",         "2",    "0-4: OpenAL Soft source resampler (0=default, 1=Linear, 2=Cubic, 3=BSinc12, 4=BSinc24; live)" },
	{ "Sound & OpenAL EFX Acoustics", "s_sofiaHotplug",           "1",    "0/1: Auto-reopen OpenAL Soft device on disconnect/output switch (ALC_SOFT_reopen_device)" },

	// Renderer & Visuals
	{ "Renderer & Visuals", "cl_renderer",                   "vulkan",  "vulkan or opengl1; requires vid_restart" },
	{ "Renderer & Visuals", "r_softParticles",               "1",       "0/1: Depth-faded soft particles for smoke/fire/explosions (Vulkan)" },
	{ "Renderer & Visuals", "r_sofiaSoftParticleRange",      "24.0",    "4.0-128.0: Soft particle linear depth fade distance in world units (Vulkan)" },
	{ "Renderer & Visuals", "r_scale",                       "1",       "0.2-4.0: Internal 3D render resolution scale; requires vid_restart" },
	{ "Renderer & Visuals", "r_vkSharpen",                   "0.25",    "0.0-1.0: Contrast Adaptive Sharpening (CAS) strength in Vulkan gamma pass" },
	{ "Renderer & Visuals", "r_hdr",                         "1",       "0/1: 16-bit float (R16G16B16A16_SFLOAT) HDR offscreen scene target; requires vid_restart" },
	{ "Renderer & Visuals", "r_bloom",                       "1",       "0/1: Native Vulkan quarter-res bloom post-processing" },
	{ "Renderer & Visuals", "r_bloom_threshold",             "0.95",    "0.1-4.0: Brightness threshold for Vulkan bloom extraction" },
	{ "Renderer & Visuals", "r_bloom_intensity",             "0.25",    "0.0-2.0: Vulkan bloom composite intensity" },
	{ "Renderer & Visuals", "r_ssao",                        "0",       "0=off, 1=low (quarter-res), 2=med (half-res), 3=high (full-res) SSAO (Vulkan)" },
	{ "Renderer & Visuals", "r_ssao_intensity",              "1.0",     "SSAO darkening strength (0.0 - 2.0, Vulkan)" },
	{ "Renderer & Visuals", "r_ssao_radius",                 "32.0",    "SSAO world-space sampling radius in Quake units (Vulkan)" },
	{ "Renderer & Visuals", "r_dlightMode",                  "2",       "0=classic box dlights, 1=per-pixel world dlights, 2=world + models/weapons (Vulkan)" },
	{ "Renderer & Visuals", "r_rtShadows",                   "0",       "0/1/2: 0=off, 1=1-ray crisp hardware RT shadows, 2=4-ray soft RT shadows (Vulkan)" },
	{ "Renderer & Visuals", "r_vkShadows",                   "0",       "0/1: Vulkan soft PCF shadow maps for NPCs and world props" },
	{ "Renderer & Visuals", "r_vkShadowRes",                 "2048",    "512-4096: Vulkan shadow map resolution (requires vid_restart)" },
	{ "Renderer & Visuals", "r_mipLodBias",                  "-0.35",   "-2.0 to 2.0: Vulkan texture mipmap LOD bias (negative = sharper; auto-adjusted for r_scale)" },
	{ "Engine & Profiler",  "com_microFramePacing",          "1",       "0/1: Microsecond-accurate frame pacing for com_maxfps (fixes 144/165/240 Hz integer-ms drift)" },
	{ "Renderer & Visuals", "cg_shadows",                    "1",       "0=off, 1=blob, 2=stencil shadow volumes, 3=projection shadows" },

	// Profiler & Diagnostics
	{ "Profiler & Diagnostics", "sofia_profiler",            "1",       "0/1: Default-on CPU/GPU/memory/storage profiler" },
	{ "Profiler & Diagnostics", "sofia_profiler_log",        "1",       "0/1: Auto-append SESSION/STALL/SUMMARY lines to sofia_perf.log" },
	{ "Profiler & Diagnostics", "sofia_profiler_stall_ms",   "16.6",    "Frame CPU time threshold (ms) to capture stall records" },
	{ "Profiler & Diagnostics", "sofia_profiler_stall_log",  "0",       "0/1: Print immediate SOFIA_STALL alerts to console" },
};

static qboolean Cvar_IsInSofiaManifest( const char *name )
{
	int i;
	for ( i = 0; i < (int)ARRAY_LEN( s_sofiaCvars ); i++ ) {
		if ( Q_stricmp( name, s_sofiaCvars[i].name ) == 0 )
			return qtrue;
	}
	return qfalse;
}

static qboolean Cvar_IsSofiaCvar( const char *name )
{
	if ( !name )
		return qfalse;
	if ( Q_stricmp( name, "cl_sofiaRpcState" ) == 0 )
		return qfalse;
	if ( Q_stristr( name, "sofia" ) != NULL )
		return qtrue;
	return Cvar_IsInSofiaManifest( name );
}

void Cvar_RegisterSofiaDefaults( void )
{
	int i;
	for ( i = 0; i < (int)ARRAY_LEN( s_sofiaCvars ); i++ ) {
		Cvar_Get( s_sofiaCvars[i].name, s_sofiaCvars[i].def, CVAR_ARCHIVE );
	}
}

static int Cvar_SortByName( const void *a, const void *b )
{
	const cvar_t *ca = *(const cvar_t * const *)a;
	const cvar_t *cb = *(const cvar_t * const *)b;
	return Q_stricmp( ca->name, cb->name );
}


void Cvar_WriteSofiaVariables( fileHandle_t f )
{
	const char *lastSection = NULL;
	cvar_t     *var;
	cvar_t     *extraList[256];
	int         extraCount = 0;
	int         i;
	char        buffer[1024];

	for ( i = 0; i < (int)ARRAY_LEN( s_sofiaCvars ); i++ ) {
		const sofiaCvarEntry_t *e = &s_sofiaCvars[i];
		const char *val;

		if ( !lastSection || Q_stricmp( lastSection, e->section ) != 0 ) {
			Com_sprintf( buffer, sizeof( buffer ), "\n// === %s ===\n", e->section );
			FS_Write( buffer, strlen( buffer ), f );
			lastSection = e->section;
		}

		var = Cvar_FindVar( e->name );
		val = ( var && var->latchedString ) ? var->latchedString : ( var ? var->string : e->def );
		if ( strlen( e->name ) + strlen( val ) + ( e->desc ? strlen( e->desc ) : 0 ) + 64 > sizeof( buffer ) ) {
			Com_Printf( S_COLOR_YELLOW "WARNING: value of variable \"%s\" too long to write to file\n", e->name );
			continue;
		}
		if ( e->desc && e->desc[0] ) {
			char left[256];
			Com_sprintf( left, sizeof( left ), "seta %s \"%s\"", e->name, val );
			Com_sprintf( buffer, sizeof( buffer ), "%-44s // %s\n", left, e->desc );
		} else {
			Com_sprintf( buffer, sizeof( buffer ), "seta %s \"%s\"\n", e->name, val );
		}
		FS_Write( buffer, strlen( buffer ), f );
	}

	for ( var = cvar_vars; var; var = var->next ) {
		if ( !var->name || !Cvar_IsSofiaCvar( var->name ) )
			continue;
		if ( Cvar_IsInSofiaManifest( var->name ) )
			continue;
		if ( ( var->flags & ( CVAR_ROM | CVAR_INIT ) ) || extraCount >= (int)ARRAY_LEN( extraList ) )
			continue;
		extraList[extraCount++] = var;
	}

	if ( extraCount > 0 ) {
		qsort( extraList, extraCount, sizeof( extraList[0] ), Cvar_SortByName );
		Com_sprintf( buffer, sizeof( buffer ), "\n// === Other Sofia CVars ===\n" );
		FS_Write( buffer, strlen( buffer ), f );
		for ( i = 0; i < extraCount; i++ ) {
			const char *val;
			var = extraList[i];
			val = var->latchedString ? var->latchedString : var->string;
			if ( strlen( var->name ) + strlen( val ) + 10 > sizeof( buffer ) ) {
				Com_Printf( S_COLOR_YELLOW "WARNING: value of variable \"%s\" too long to write to file\n", var->name );
				continue;
			}
			Com_sprintf( buffer, sizeof( buffer ), "seta %s \"%s\"\n", var->name, val );
			FS_Write( buffer, strlen( buffer ), f );
		}
	}
}

#endif /* CVAR_SOFIA_MANIFEST_H */
