#ifndef G_SOFIA_AI_H
#define G_SOFIA_AI_H

#include "../sofia_config.h"

#if USE_SOFIA_AI
void G_SofiaAI_Init( void );
void G_SofiaAI_OnBulletTrace( int attackerNum, vec3_t start, vec3_t end );
float G_SofiaAI_GetSpreadMult( int entNum );
qboolean G_SofiaAI_IsPinned( int entNum );
qboolean G_SofiaAI_HasFriendlyInLineOfFire( gentity_t *attacker, vec3_t start, vec3_t end );
void G_SofiaAI_QueueRadioAlert( int entNum, vec3_t pos );
void G_SofiaAI_OnDamaged( gentity_t *victim, gentity_t *attacker );
void G_SofiaAI_NotifyInterrupt( int entNum );
void G_SofiaAI_SetAcousticCue( int entNum, const vec3_t apparentPos, const vec3_t incomingDir, int pathType );
void G_SofiaAI_ClearAcousticCue( int entNum );
void G_SofiaAI_Tick( void );
void G_SofiaAI_ApplyMoveInput( int entityNum, vec3_t dir, float *speed );
qboolean G_SofiaAI_IsReacting( int entNum );
void G_SofiaAI_ApplyAimTracking( gentity_t *ent, vec3_t muzzle, vec3_t end );
void G_SofiaAI_OnSightUpdate( gentity_t *srcent, gentity_t *destent, qboolean rawVisible );
void G_SofiaAI_OnDeescalate( int entNum );
void G_SofiaAI_Shutdown( void );
int G_SofiaAI_GetHardcoreLevel( void );
#else
static inline void G_SofiaAI_Init( void ) {}
static inline void G_SofiaAI_OnBulletTrace( int attackerNum, vec3_t start, vec3_t end ) { (void)attackerNum; (void)start; (void)end; }
static inline float G_SofiaAI_GetSpreadMult( int entNum ) { (void)entNum; return 1.0f; }
static inline qboolean G_SofiaAI_IsPinned( int entNum ) { (void)entNum; return qfalse; }
static inline qboolean G_SofiaAI_HasFriendlyInLineOfFire( gentity_t *attacker, vec3_t start, vec3_t end ) { (void)attacker; (void)start; (void)end; return qfalse; }
static inline void G_SofiaAI_QueueRadioAlert( int entNum, vec3_t pos ) { (void)entNum; (void)pos; }
static inline void G_SofiaAI_OnDamaged( gentity_t *victim, gentity_t *attacker ) { (void)victim; (void)attacker; }
static inline void G_SofiaAI_NotifyInterrupt( int entNum ) { (void)entNum; }
static inline void G_SofiaAI_SetAcousticCue( int entNum, const vec3_t apparentPos, const vec3_t incomingDir, int pathType ) { (void)entNum; (void)apparentPos; (void)incomingDir; (void)pathType; }
static inline void G_SofiaAI_ClearAcousticCue( int entNum ) { (void)entNum; }
static inline void G_SofiaAI_Tick( void ) {}
static inline void G_SofiaAI_ApplyMoveInput( int entityNum, vec3_t dir, float *speed ) { (void)entityNum; (void)dir; (void)speed; }
static inline qboolean G_SofiaAI_IsReacting( int entNum ) { (void)entNum; return qfalse; }
static inline void G_SofiaAI_ApplyAimTracking( gentity_t *ent, vec3_t muzzle, vec3_t end ) { (void)ent; (void)muzzle; (void)end; }
static inline void G_SofiaAI_OnSightUpdate( gentity_t *srcent, gentity_t *destent, qboolean rawVisible ) { (void)srcent; (void)destent; (void)rawVisible; }
static inline void G_SofiaAI_OnDeescalate( int entNum ) { (void)entNum; }
static inline void G_SofiaAI_Shutdown( void ) {}
static inline int G_SofiaAI_GetHardcoreLevel( void ) { return 0; }
#endif

#endif
