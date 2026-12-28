#ifndef G_SOFIA_OVERLAY_H
#define G_SOFIA_OVERLAY_H

#include "../sofia_config.h"

#if USE_SOFIA_OVERLAY
void G_SofiaOverlayInit( void );
void G_RegisterSecretScriptName( const char *name );
void G_MarkSecretScriptFound( const char *name );
void G_RegisterExitScriptName( const char *name );
void G_RegisterObjectiveScriptName( const char *name );
void G_MarkObjectiveScriptDone( const char *name );
void G_SendSofiaMarkers( void );
#else
static inline void G_SofiaOverlayInit( void ) {}
static inline void G_RegisterSecretScriptName( const char *name ) { (void)name; }
static inline void G_MarkSecretScriptFound( const char *name ) { (void)name; }
static inline void G_RegisterExitScriptName( const char *name ) { (void)name; }
static inline void G_RegisterObjectiveScriptName( const char *name ) { (void)name; }
static inline void G_MarkObjectiveScriptDone( const char *name ) { (void)name; }
static inline void G_SendSofiaMarkers( void ) {}
#endif

#endif
