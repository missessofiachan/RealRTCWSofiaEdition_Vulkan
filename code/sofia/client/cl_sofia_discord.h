#ifndef CL_SOFIA_DISCORD_H
#define CL_SOFIA_DISCORD_H

#include "../sofia_config.h"

#if USE_SOFIA_DISCORD
void CL_SofiaDiscordInit( void );
void CL_SofiaDiscordShutdown( void );
void CL_SofiaDiscordTick( void );
#else
static inline void CL_SofiaDiscordInit( void ) {}
static inline void CL_SofiaDiscordShutdown( void ) {}
static inline void CL_SofiaDiscordTick( void ) {}
#endif

#endif
