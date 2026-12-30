#include "g_sofia_ai_internal.h"

#if USE_SOFIA_AI

int G_SofiaAI_GetHardcoreLevel( void ) {
	G_SofiaAIEnsureCvar();
	return g_sofiaAiHardcore.integer;
}


#else
typedef int sofia_ai_director_empty_tu;
#endif
