#ifndef G_SOFIA_RPC_STATE_H
#define G_SOFIA_RPC_STATE_H

#include "../sofia_config.h"

#if USE_SOFIA_DISCORD
void G_SofiaRpcState_Init( void );
void G_SofiaRpcState_Reset( void );
void G_SofiaRpcState_OnCampaignKill( gentity_t *self, gentity_t *attacker );
void G_SofiaRpcState_Update( void );
#else
static inline void G_SofiaRpcState_Init( void ) {}
static inline void G_SofiaRpcState_Reset( void ) {}
static inline void G_SofiaRpcState_OnCampaignKill( gentity_t *self, gentity_t *attacker ) { (void)self; (void)attacker; }
static inline void G_SofiaRpcState_Update( void ) {}
#endif

#endif /* G_SOFIA_RPC_STATE_H */
