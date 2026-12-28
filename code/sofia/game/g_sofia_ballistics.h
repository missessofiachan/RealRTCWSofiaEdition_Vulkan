#ifndef G_SOFIA_BALLISTICS_H
#define G_SOFIA_BALLISTICS_H

#include "../sofia_config.h"
#include "g_sofia_ballistics_math.h"

#if USE_SOFIA_BALLISTICS
void G_SofiaBallistics_Init( void );
sofiaBallisticWeapon_t G_SofiaBallistics_MapWeapon( int weapon );
sofiaBallisticProfile_t G_SofiaBallistics_GetProfileForWeapon( int weapon );
qboolean G_SofiaBallistics_IsSubsonic( int weapon );
int G_SofiaBallistics_GetPelletCount( int weapon );
qboolean G_SofiaBallistics_Fire( gentity_t *ent, const vec3_t muzzlePos, const vec3_t aimEnd, float spread, int damage );
void G_SofiaBallistics_Tick( void );
#else
static inline void G_SofiaBallistics_Init( void ) {}
static inline sofiaBallisticWeapon_t G_SofiaBallistics_MapWeapon( int weapon ) { (void)weapon; return SOFIA_BALLISTIC_NONE; }
static inline sofiaBallisticProfile_t G_SofiaBallistics_GetProfileForWeapon( int weapon ) { sofiaBallisticProfile_t p = {0}; (void)weapon; return p; }
static inline qboolean G_SofiaBallistics_IsSubsonic( int weapon ) { (void)weapon; return qfalse; }
static inline int G_SofiaBallistics_GetPelletCount( int weapon ) { (void)weapon; return 1; }
static inline qboolean G_SofiaBallistics_Fire( gentity_t *ent, const vec3_t muzzlePos, const vec3_t aimEnd, float spread, int damage ) { (void)ent; (void)muzzlePos; (void)aimEnd; (void)spread; (void)damage; return qfalse; }
static inline void G_SofiaBallistics_Tick( void ) {}
#endif

#endif /* G_SOFIA_BALLISTICS_H */