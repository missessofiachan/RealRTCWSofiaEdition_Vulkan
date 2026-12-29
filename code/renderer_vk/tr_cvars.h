/*
 * Wolfenstein: Enemy Territory GPL Source Code
 * Copyright (C) 1999-2010 id Software LLC, a ZeniMax Media company.
 *
 * ET: Legacy
 * Copyright (C) 2012-2024 ET:Legacy team <mail@etlegacy.com>
 *
 * This file is part of ET: Legacy - http://www.etlegacy.com
 *
 * ET: Legacy is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * ET: Legacy is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with ET: Legacy. If not, see <http://www.gnu.org/licenses/>.
 *
 * In addition, Wolfenstein: Enemy Territory GPL Source Code is also
 * subject to certain additional terms. You should have received a copy
 * of these additional terms immediately following the terms and conditions
 * of the GNU General Public License which accompanied the source code.
 * If not, please request a copy in writing from id Software at the address below.
 *
 * id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.
 */

#ifndef INCLUDE_TR_CVARS_H
#define INCLUDE_TR_CVARS_H

#include "../qcommon/q_shared.h"

// cvars

extern cvar_t *r_ignoreFastPath;        ///< allows us to ignore our Tess fast paths

extern cvar_t *r_textureBits;           ///< number of desired texture bits
                                        ///< 0 = use framebuffer depth
                                        ///< 16 = use 16-bit textures
                                        ///< 32 = use 32-bit textures
                                        ///< all else = error

///< FIXME: "extern int      maxAnisotropy" founded

extern cvar_t *r_lightMap;              ///< render lightmaps only

extern cvar_t *r_trisColor;             ///< enables modifying of the wireframe colour (in 0xRRGGBB[AA] format, alpha defaults to FF)
extern cvar_t *r_showNormals;           ///< draws wireframe normals
extern cvar_t *r_normalLength;          ///< length of the normals
//extern cvar_t *r_showmodelbounds;		///< see RB_MDM_SurfaceAnim()

extern cvar_t *r_lodCurveError;

extern cvar_t *r_greyScale;

extern cvar_t *r_directedScale;

extern cvar_t *r_cache;
extern cvar_t *r_cacheShaders;
extern cvar_t *r_cacheModels;


extern cvar_t *r_cacheGathering;

extern cvar_t *r_bonesDebug;

extern cvar_t *r_wolfFog;


extern cvar_t *r_scale;

extern cvar_t *r_vkStaticWorld;
extern cvar_t *r_vkFoliageInstance;
extern cvar_t *r_vkGpuCull;
extern cvar_t *r_vkWorldBatch;
extern cvar_t *r_vkModelBatch;
extern cvar_t *r_vkGpuVertex;
extern cvar_t *r_vkBindless;
extern cvar_t *r_vkPipelineCache;
#ifdef _WIN32
extern cvar_t *r_vkFullscreenExclusive;
#endif

// Common renderer cvars (from ET:Legacy tr_common_cvars)
extern cvar_t *r_clear;
extern cvar_t *r_colorMipLevels;
extern cvar_t *r_debugShaderSurfaceFlags;
extern cvar_t *r_debugSort;
extern cvar_t *r_debugSurface;
extern cvar_t *r_detailTextures;
extern cvar_t *r_drawBuffer;
extern cvar_t *r_drawEntities;
extern cvar_t *r_drawFoliage;
extern cvar_t *r_drawSun;
extern cvar_t *r_drawWorld;
extern cvar_t *r_dynamicLight;
extern cvar_t *r_extCompressedTextures;
extern cvar_t *r_ext_multisample;
extern cvar_t *r_extTextureFilterAnisotropic;
extern cvar_t *r_extMaxAnisotropy;
extern cvar_t *r_facePlaneCull;
extern cvar_t *r_fastSky;
extern cvar_t *r_finish;
extern cvar_t *r_flareFade;
extern cvar_t *r_flareSize;
extern cvar_t *r_flares;
extern cvar_t *r_gamma;
extern cvar_t *r_intensity;
extern cvar_t *r_lockPvs;
extern cvar_t *r_lodBias;
extern cvar_t *r_lodScale;
extern cvar_t *r_mapOverBrightBits;
extern cvar_t *r_maxPolys;
extern cvar_t *r_maxPolyVerts;
extern cvar_t *r_measureOverdraw;
extern cvar_t *r_noBind;
extern cvar_t *r_noCull;
extern cvar_t *r_noCurves;
extern cvar_t *r_noportals;
extern cvar_t *r_noreFresh;
extern cvar_t *r_noVis;
extern cvar_t *r_offsetFactor;
extern cvar_t *r_offsetUnits;
extern cvar_t *r_overBrightBits;
extern cvar_t *r_picMip;
extern cvar_t *r_picmip2;
extern cvar_t *r_portalOnly;
extern cvar_t *r_portalSky;
extern cvar_t *r_printShaders;
extern cvar_t *r_railSegmentLength;
extern cvar_t *r_railWidth;
extern cvar_t *r_roundImagesDown;
extern cvar_t *r_shadows;
extern cvar_t *r_showCluster;
extern cvar_t *r_showImages;
extern cvar_t *r_showSky;
extern cvar_t *r_showTris;
extern cvar_t *r_simpleMipMaps;
extern cvar_t *r_singleShader;
extern cvar_t *r_skipBackEnd;
extern cvar_t *r_speeds;
extern cvar_t *r_subDivisions;
extern cvar_t *r_textureMode;
extern cvar_t *r_zFar;
extern cvar_t *r_zNear;
extern cvar_t *r_customwidth;
extern cvar_t *r_customheight;
extern cvar_t *r_customaspect;
extern cvar_t *r_fullscreen;
extern cvar_t *r_mode;
extern cvar_t *r_noborder;
extern cvar_t *r_saveFontData;
extern cvar_t *r_softParticles;
extern cvar_t *r_sofiaSoftParticleRange;
extern cvar_t *r_vkSharpen;
extern cvar_t *r_hdr;
extern cvar_t *r_bloom;
extern cvar_t *r_bloom_threshold;
extern cvar_t *r_bloom_intensity;
extern cvar_t *r_ssao;
extern cvar_t *r_ssao_intensity;
extern cvar_t *r_ssao_radius;
extern cvar_t *r_dlightMode;
extern cvar_t *r_rtShadows;
extern cvar_t *r_vkShadows;
extern cvar_t *r_vkShadowRes;
extern cvar_t *r_mipLodBias;

extern cvar_t *r_screenshotFormat;
extern cvar_t *r_screenshotJpegQuality;

#endif  // #ifndef INCLUDE_TR_CVARS_H
