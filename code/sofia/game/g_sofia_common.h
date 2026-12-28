#ifndef G_SOFIA_COMMON_H
#define G_SOFIA_COMMON_H

qboolean G_Sofia_IsMindlessOrBeast( const gentity_t *ent );
qboolean G_Sofia_IsBossOrSpecial( const gentity_t *ent, qboolean exemptBosses );
qboolean G_Sofia_IsActionAllowed( int entNum );

#endif /* G_SOFIA_COMMON_H */
