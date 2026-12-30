#ifndef CG_SOFIA_BLOOD_H
#define CG_SOFIA_BLOOD_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"

#if USE_SOFIA_BLOOD
void CG_SofiaBlood_Init( void );
qboolean CG_SofiaBlood_SpawnImpact( const vec3_t pos, const vec3_t exitDir, int sourceEntityNum, int fleshEntityNum );
void CG_SofiaBlood_AddMist( void );
void CG_SofiaBlood_Draw2D( void );
#else
static inline void CG_SofiaBlood_Init( void ) {}
static inline qboolean CG_SofiaBlood_SpawnImpact( const vec3_t pos, const vec3_t exitDir, int sourceEntityNum, int fleshEntityNum ) {
	(void)pos;
	(void)exitDir;
	(void)sourceEntityNum;
	(void)fleshEntityNum;
	return qfalse;
}
static inline void CG_SofiaBlood_AddMist( void ) {}
static inline void CG_SofiaBlood_Draw2D( void ) {}
#endif

#endif /* CG_SOFIA_BLOOD_H */
