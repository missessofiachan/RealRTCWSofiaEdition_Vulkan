/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#ifdef USE_LOCAL_HEADERS
#	include "SDL3/SDL.h"
#	include "SDL3/SDL_vulkan.h"
#else
#	include <SDL3/SDL.h>
#	include <SDL3/SDL_vulkan.h>
#endif

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"
#include "../renderer/tr_public.h"
#include "../renderer_vk/vulkan/vk.h"
#include "../sys/sys_local.h"
#include "sdl_icon.h"

#define R_MODE_FALLBACK 3 // 640 * 480

extern refimport_t ri;
extern glconfig_t  glConfig;

extern cvar_t *r_mode;
extern cvar_t *r_fullscreen;
extern cvar_t *r_noborder;
extern cvar_t *r_customwidth;
extern cvar_t *r_customheight;
extern cvar_t *r_customaspect;
extern cvar_t *r_displayRefresh;

qboolean R_GetModeInfo( int *width, int *height, float *windowAspect, int mode );

static SDL_Window *SDL_vkWindow = NULL;
static int        vkimp_winW    = 0;
static int        vkimp_winH    = 0;
static qboolean    s_vkLibLoaded = qfalse;

static cvar_t *r_allowResize;
static cvar_t *r_centerWindow;
static cvar_t *r_sdlDriver;

void *VKimp_GetInstanceProcAddr( void )
{
	return (void *)SDL_Vulkan_GetVkGetInstanceProcAddr();
}

qboolean VKimp_GetInstanceExtensions( unsigned int *count, const char **names )
{
	Uint32 extCount = 0;
	const char * const *exts = SDL_Vulkan_GetInstanceExtensions( &extCount );
	Uint32 i;

	if ( !exts )
	{
		ri.Printf( PRINT_ALL, "SDL_Vulkan_GetInstanceExtensions failed: %s\n", SDL_GetError() );
		return qfalse;
	}

	if ( !names )
	{
		*count = (unsigned int)extCount;
		return qtrue;
	}

	if ( *count > (unsigned int)extCount )
	{
		*count = (unsigned int)extCount;
	}
	for ( i = 0; i < *count; i++ )
	{
		names[i] = exts[i];
	}

	return qtrue;
}

qboolean VKimp_CreateSurface( void *instance, void **surface )
{
	if ( !SDL_vkWindow )
	{
		ri.Printf( PRINT_ALL, "VKimp_CreateSurface: no SDL window\n" );
		return qfalse;
	}

	if ( !SDL_Vulkan_CreateSurface( SDL_vkWindow, (VkInstance)instance, NULL, (VkSurfaceKHR *)surface ) )
	{
		ri.Printf( PRINT_ALL, "SDL_Vulkan_CreateSurface failed: %s\n", SDL_GetError() );
		return qfalse;
	}

	return qtrue;
}

qboolean VKimp_GetWindowPixelSize( int *width, int *height )
{
	int w = 0, h = 0;

	if ( !SDL_vkWindow )
	{
		if ( width ) *width = 0;
		if ( height ) *height = 0;
		return qfalse;
	}

	if ( !SDL_GetWindowSizeInPixels( SDL_vkWindow, &w, &h ) )
	{
		if ( width ) *width = 0;
		if ( height ) *height = 0;
		return qfalse;
	}

	if ( width ) *width = w;
	if ( height ) *height = h;
	return ( w > 0 && h > 0 ) ? qtrue : qfalse;
}

qboolean VKimp_IsMinimized( void )
{
	if ( !SDL_vkWindow )
	{
		return qtrue;
	}
	return ( SDL_GetWindowFlags( SDL_vkWindow ) & SDL_WINDOW_MINIMIZED ) != 0;
}

static qboolean VKimp_SetFullscreenMode( SDL_Window *window, SDL_DisplayID display, int width, int height )
{
	int i, numModes = 0;
	SDL_DisplayMode **modes;
	const SDL_DisplayMode *best = NULL;
	qboolean result = qfalse;

	modes = SDL_GetFullscreenDisplayModes( display, &numModes );
	if ( !modes || numModes <= 0 )
	{
		SDL_free( modes );
		return qfalse;
	}

	for ( i = 0; i < numModes; i++ )
	{
		const SDL_DisplayMode *mode = modes[i];
		if ( mode && mode->w == width && mode->h == height )
		{
			best = mode;
			break;
		}
	}

	if ( best && SDL_SetWindowFullscreenMode( window, best ) )
	{
		result = qtrue;
	}

	SDL_free( modes );
	return result;
}

qboolean VKimp_Init( void )
{
	const char *driverName;
	SDL_DisplayID display;
	const SDL_DisplayMode *desktopMode;
	SDL_Surface *icon;
	SDL_WindowFlags flags;
	qboolean fullscreen;
	qboolean noborder;
	int mode;
	int reqW = 640, reqH = 480;
	int pixelW = 0, pixelH = 0;
	int x = SDL_WINDOWPOS_CENTERED, y = SDL_WINDOWPOS_CENTERED;

	r_sdlDriver    = ri.Cvar_Get( "r_sdlDriver", "", CVAR_ROM );
	r_allowResize  = ri.Cvar_Get( "r_allowResize", "0", CVAR_ARCHIVE | CVAR_LATCH );
	r_centerWindow = ri.Cvar_Get( "r_centerWindow", "0", CVAR_ARCHIVE | CVAR_LATCH );

	if ( ri.Cvar_VariableIntegerValue( "com_abnormalExit" ) )
	{
		ri.Cvar_Set( "r_mode", va( "%d", R_MODE_FALLBACK ) );
		ri.Cvar_Set( "r_fullscreen", "0" );
		ri.Cvar_Set( "r_centerWindow", "0" );
		ri.Cvar_Set( "com_abnormalExit", "0" );
	}

	ri.Sys_GLimpInit();

	ri.Cvar_Get( "r_availableModes", "", CVAR_ROM );
	ri.Cvar_Get( "r_maxResolutionWidth", "0", 0 );
	ri.Cvar_Get( "r_maxResolutionHeight", "0", 0 );

	if ( !SDL_WasInit( SDL_INIT_VIDEO ) )
	{
		SDL_SetHint( SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0" );
		if ( !SDL_Init( SDL_INIT_VIDEO ) )
		{
			ri.Printf( PRINT_ALL, "SDL_Init( SDL_INIT_VIDEO ) FAILED (%s)\n", SDL_GetError() );
			return qfalse;
		}
		driverName = SDL_GetCurrentVideoDriver();
		ri.Printf( PRINT_ALL, "SDL using driver \"%s\"\n", driverName ? driverName : "unknown" );
		ri.Cvar_Set( "r_sdlDriver", driverName ? driverName : "" );
	}

	if ( !s_vkLibLoaded )
	{
		if ( !SDL_Vulkan_LoadLibrary( NULL ) )
		{
			ri.Printf( PRINT_ALL, "SDL_Vulkan_LoadLibrary failed: %s\n", SDL_GetError() );
			return qfalse;
		}
		s_vkLibLoaded = qtrue;
	}

	fullscreen = r_fullscreen && r_fullscreen->integer;
	noborder   = r_noborder && r_noborder->integer;
	mode       = r_mode ? r_mode->integer : R_MODE_FALLBACK;

	if ( fullscreen && ri.Cvar_VariableIntegerValue( "in_nograb" ) )
	{
		ri.Printf( PRINT_ALL, "Fullscreen not allowed with in_nograb 1\n" );
		ri.Cvar_Set( "r_fullscreen", "0" );
		if ( r_fullscreen )
		{
			r_fullscreen->modified = qfalse;
		}
		fullscreen = qfalse;
	}

	display = SDL_GetPrimaryDisplay();
	desktopMode = display ? SDL_GetDesktopDisplayMode( display ) : NULL;

	if ( mode == -2 )
	{
		if ( desktopMode && desktopMode->h > 0 )
		{
			reqW = desktopMode->w;
			reqH = desktopMode->h;
		}
		glConfig.windowAspect = (float)reqW / (float)reqH;
	}
	else if ( !R_GetModeInfo( &reqW, &reqH, &glConfig.windowAspect, mode ) )
	{
		ri.Printf( PRINT_ALL, "VKimp_Init: invalid r_mode %d, falling back to %d\n", mode, R_MODE_FALLBACK );
		R_GetModeInfo( &reqW, &reqH, &glConfig.windowAspect, R_MODE_FALLBACK );
	}

	if ( r_centerWindow->integer && !fullscreen && desktopMode )
	{
		x = ( desktopMode->w / 2 ) - ( reqW / 2 );
		y = ( desktopMode->h / 2 ) - ( reqH / 2 );
	}

	if ( SDL_vkWindow != NULL )
	{
		SDL_DestroyWindow( SDL_vkWindow );
		SDL_vkWindow = NULL;
	}

	flags = SDL_WINDOW_VULKAN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
	if ( r_allowResize->integer )
	{
		flags |= SDL_WINDOW_RESIZABLE;
	}
	if ( !fullscreen && noborder )
	{
		flags |= SDL_WINDOW_BORDERLESS;
	}

	SDL_vkWindow = SDL_CreateWindow( CLIENT_WINDOW_TITLE, reqW, reqH, flags );
	if ( !SDL_vkWindow )
	{
		ri.Printf( PRINT_ALL, "SDL_CreateWindow(SDL_WINDOW_VULKAN) failed: %s\n", SDL_GetError() );
		SDL_Vulkan_UnloadLibrary();
		s_vkLibLoaded = qfalse;
		return qfalse;
	}

	SDL_SetWindowPosition( SDL_vkWindow, x, y );

	icon = SDL_CreateSurfaceFrom(
		CLIENT_WINDOW_ICON.width,
		CLIENT_WINDOW_ICON.height,
		SDL_PIXELFORMAT_ABGR8888,
		(void *)CLIENT_WINDOW_ICON.pixel_data,
		CLIENT_WINDOW_ICON.width * 4 );
	if ( icon )
	{
		SDL_SetWindowIcon( SDL_vkWindow, icon );
		SDL_DestroySurface( icon );
	}

	if ( fullscreen )
	{
		display = SDL_GetDisplayForWindow( SDL_vkWindow );
		if ( !VKimp_SetFullscreenMode( SDL_vkWindow, display, reqW, reqH ) )
		{
			SDL_SetWindowFullscreenMode( SDL_vkWindow, NULL );
		}
		if ( !SDL_SetWindowFullscreen( SDL_vkWindow, true ) )
		{
			ri.Printf( PRINT_ALL, "SDL_SetWindowFullscreen failed: %s\n", SDL_GetError() );
			SDL_DestroyWindow( SDL_vkWindow );
			SDL_vkWindow = NULL;
			SDL_Vulkan_UnloadLibrary();
			s_vkLibLoaded = qfalse;
			return qfalse;
		}
		SDL_SyncWindow( SDL_vkWindow );
	}

	if ( !VKimp_GetWindowPixelSize( &pixelW, &pixelH ) )
	{
		pixelW = reqW;
		pixelH = reqH;
	}

	glConfig.vidWidth         = pixelW;
	glConfig.vidHeight        = pixelH;
	vkimp_winW                = pixelW;
	vkimp_winH                = pixelH;
	glConfig.windowAspect     = (float)pixelW / (float)pixelH;
	glConfig.displayFrequency = desktopMode ? (int)desktopMode->refresh_rate : 0;
	glConfig.isFullscreen     = fullscreen;
	glConfig.driverType       = GLDRV_ICD;
	glConfig.hardwareType     = GLHW_GENERIC;

	if ( !VK_Init( pixelW, pixelH ) )
	{
		ri.Printf( PRINT_ALL, "VK_Init(%dx%d) failed\n", pixelW, pixelH );
		SDL_DestroyWindow( SDL_vkWindow );
		SDL_vkWindow = NULL;
		SDL_Vulkan_UnloadLibrary();
		s_vkLibLoaded = qfalse;
		return qfalse;
	}

	ri.IN_Init( SDL_vkWindow );
	return qtrue;
}

void VKimp_EndFrame( void )
{
	int w = 0, h = 0;

	if ( !VKimp_IsMinimized() && VKimp_GetWindowPixelSize( &w, &h ) )
	{
		if ( ( w != vkimp_winW || h != vkimp_winH ) && w > 0 && h > 0 )
		{
			extern cvar_t *r_scale;
			float         scale = ( r_scale && r_scale->value > 0.0f ) ? Com_Clamp( 0.2f, 4.0f, r_scale->value ) : 1.0f;

			vkimp_winW            = w;
			vkimp_winH            = h;
			glConfig.vidWidth     = (int)( w * scale );
			glConfig.vidHeight    = (int)( h * scale );
			glConfig.windowAspect = (float)w / (float)h;
			VK_ResizeSwapchain( w, h );
			VK_SetSceneSize( glConfig.vidWidth, glConfig.vidHeight );
		}
	}

	if ( r_fullscreen && r_fullscreen->modified )
	{
		int      fullscreen = !!( SDL_GetWindowFlags( SDL_vkWindow ) & SDL_WINDOW_FULLSCREEN );
		qboolean needToToggle;

		if ( r_fullscreen->integer && ri.Cvar_VariableIntegerValue( "in_nograb" ) )
		{
			ri.Printf( PRINT_ALL, "Fullscreen not allowed with in_nograb 1\n" );
			ri.Cvar_Set( "r_fullscreen", "0" );
			r_fullscreen->modified = qfalse;
		}

		needToToggle = !!r_fullscreen->integer != fullscreen;
		if ( needToToggle )
		{
			ri.Cmd_ExecuteText( EXEC_APPEND, "vid_restart\n" );
			ri.IN_Restart();
		}

		r_fullscreen->modified = qfalse;
	}
}

void VKimp_Shutdown( void )
{
	ri.IN_Shutdown();

	// Destroy Vulkan device, swapchain, surface, and instance BEFORE destroying the SDL window.
	VK_Shutdown();

	if ( SDL_vkWindow )
	{
		SDL_DestroyWindow( SDL_vkWindow );
		SDL_vkWindow = NULL;
	}

	if ( s_vkLibLoaded )
	{
		SDL_Vulkan_UnloadLibrary();
		s_vkLibLoaded = qfalse;
	}

	SDL_QuitSubSystem( SDL_INIT_VIDEO );
}
