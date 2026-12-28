#ifndef CG_SOFIA_OVERLAY_H
#define CG_SOFIA_OVERLAY_H

#include "../sofia_config.h"

#if USE_SOFIA_OVERLAY
void CG_ParseSofiaMarkers( void );
void CG_DrawSofiaOverlay( void );
#else
static inline void CG_ParseSofiaMarkers( void ) {}
static inline void CG_DrawSofiaOverlay( void ) {}
#endif

#endif
