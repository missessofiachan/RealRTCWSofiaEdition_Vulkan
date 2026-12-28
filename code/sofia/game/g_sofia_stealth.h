#ifndef G_SOFIA_STEALTH_H
#define G_SOFIA_STEALTH_H

#include "../sofia_config.h"

#if USE_SOFIA_STEALTH
void G_SofiaStealthInit( void );
qboolean G_SofiaStealth_FilterSight( gentity_t *srcent, gentity_t *destent, qboolean rawVisible );
float G_SofiaStealth_ScaleAudibleRange( int srcnum, vec3_t pos, float range );
void G_SofiaStealth_OnPlayerFire( int weapon );
void G_SofiaStealth_OnGunfire( gentity_t *shooter, int weapon );
void G_SofiaStealth_OnDistractionLure( const vec3_t impactPos, int surfFlags, float baseRadius );
// TODO: Shootable lights (OnLightBroken)
void G_SofiaStealth_Tick( void );
void G_SofiaStealth_SetPlayerLight( float light01 );
qboolean G_SofiaStealth_IsPlayerInShadowOrSilent( const gentity_t *pl );
#else
static inline void G_SofiaStealthInit( void ) {}
static inline qboolean G_SofiaStealth_FilterSight( gentity_t *srcent, gentity_t *destent, qboolean rawVisible ) { (void)srcent; (void)destent; return rawVisible; }
static inline float G_SofiaStealth_ScaleAudibleRange( int srcnum, vec3_t pos, float range ) { (void)srcnum; (void)pos; return range; }
static inline void G_SofiaStealth_OnPlayerFire( int weapon ) { (void)weapon; }
static inline void G_SofiaStealth_OnGunfire( gentity_t *shooter, int weapon ) { (void)shooter; (void)weapon; }
static inline void G_SofiaStealth_OnDistractionLure( const vec3_t impactPos, int surfFlags, float baseRadius ) { (void)impactPos; (void)surfFlags; (void)baseRadius; }
static inline void G_SofiaStealth_Tick( void ) {}
static inline void G_SofiaStealth_SetPlayerLight( float light01 ) { (void)light01; }
static inline qboolean G_SofiaStealth_IsPlayerInShadowOrSilent( const gentity_t *pl ) { (void)pl; return qfalse; }
#endif

#endif
