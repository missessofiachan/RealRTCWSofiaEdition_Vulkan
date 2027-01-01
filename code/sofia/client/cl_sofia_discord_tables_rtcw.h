#ifndef CL_SOFIA_DISCORD_TABLES_RTCW_H
#define CL_SOFIA_DISCORD_TABLES_RTCW_H

static const sofiaMapName_t g_sofiaMapNames[] = {
	/* Base Game (Return to Castle Wolfenstein) */
	{ "escape1", "Ominous Rumors: Escape!" },
	{ "escape2", "Ominous Rumors: Castle Keep" },
	{ "tram", "Ominous Rumors: Tram Ride" },
	{ "village1", "Dark Secret: Village" },
	{ "crypt1", "Dark Secret: Catacombs" },
	{ "crypt2", "Dark Secret: Crypt" },
	{ "church", "Dark Secret: The Defiled Church" },
	{ "boss1", "Dark Secret: The Dark Secret" },
	{ "forest", "Weapons of Vengeance: Forest Compound" },
	{ "rocket", "Weapons of Vengeance: Rocket Base" },
	{ "baseout", "Weapons of Vengeance: Radar Installation" },
	{ "assault", "Weapons of Vengeance: Air Base Assault" },
	{ "sfm", "Deadly Designs: Kugelstadt" },
	{ "factory", "Deadly Designs: The Bombed Factory" },
	{ "trainyard", "Deadly Designs: The Trainyards" },
	{ "swf", "Deadly Designs: Secret Weapons Facility" },
	{ "norway", "Deathshead's Playground: Ice Station Norway" },
	{ "xlabs", "Deathshead's Playground: X-Labs" },
	{ "boss2", "Deathshead's Playground: Super Soldier" },
	{ "dam", "Return Engagement: Bramburg Dam" },
	{ "village2", "Return Engagement: Paderborn Village" },
	{ "chateau", "Return Engagement: Chateau Schufstaffel" },
	{ "dark", "Return Engagement: Unhallowed Ground" },
	{ "dig", "Operation Resurrection: The Dig" },
	{ "castle", "Operation Resurrection: Return to Castle Wolfenstein" },
	{ "end", "Operation Resurrection: Heinrich" },

	/* RealRTCW Interactive Hub (Malta OSA Headquarters) */
	{ "malta_1", "Malta HQ: 1st Visit" },
	{ "malta_2", "Malta HQ: 2nd Visit" },
	{ "malta_3", "Malta HQ: 3rd Visit" },
	{ "malta_4", "Malta HQ: 4th Visit" },
	{ "malta_5", "Malta HQ: Epilogue" },

	/* Cursed Sands DLC (Restored PS2 / Xbox Egypt Prologue) */
	{ "intro", "Cursed Sands: Ras el-Hadid (Intro)" },
	{ "ee1", "Cursed Sands: Ras el-Hadid" },
	{ "ee2", "Cursed Sands: Inner City" },
	{ "ee3", "Cursed Sands: Headquarters" },
	{ "ee4", "Cursed Sands: Ruins" },
	{ "ee5", "Cursed Sands: Ritual Chamber" },
	{ "ee6", "Cursed Sands: Tombs" },
	{ "ee7", "Cursed Sands: Lower Tombs" },

	/* Workshop / Standalone Campaigns */
	{ "karsiah", "Karsiah Raid" },

	/* The Dark Army: Uprising */
	{ "dayprologue", "The Dark Army (Day): Prologue" },
	{ "daystart", "The Dark Army (Day): Cutscene 1" },
	{ "dayvillage", "The Dark Army (Day): Village" },
	{ "daysewers", "The Dark Army (Day): Sewers" },
	{ "daycrypt", "The Dark Army (Day): Crypt" },
	{ "daytrack_cut", "The Dark Army (Day): Cutscene 2" },
	{ "daytrack", "The Dark Army (Day): Track" },
	{ "daybase", "The Dark Army (Day): Base" },
	{ "dayepilogue", "The Dark Army (Day): Epilogue" },
	{ "nightprologue", "The Dark Army (Night): Prologue" },
	{ "nightstart", "The Dark Army (Night): Cutscene 1" },
	{ "nightvillage", "The Dark Army (Night): Village" },
	{ "nightsewers", "The Dark Army (Night): Sewers" },
	{ "nightcrypt", "The Dark Army (Night): Crypt" },
	{ "nighttrack_cut", "The Dark Army (Night): Cutscene 2" },
	{ "nighttrack", "The Dark Army (Night): Track" },
	{ "nightbase", "The Dark Army (Night): Base" },
	{ "nightepilogue", "The Dark Army (Night): Epilogue" },
	{ "darkprologue", "The Dark Army (Dark): Prologue" },
	{ "darkstart", "The Dark Army (Dark): Cutscene 1" },
	{ "darkvillage", "The Dark Army (Dark): Village" },
	{ "darksewers", "The Dark Army (Dark): Sewers" },
	{ "darkcrypt", "The Dark Army (Dark): Crypt" },
	{ "darktrack_cut", "The Dark Army (Dark): Cutscene 2" },
	{ "darktrack", "The Dark Army (Dark): Track" },
	{ "darkbase", "The Dark Army (Dark): Base" },
	{ "darkepilogue", "The Dark Army (Dark): Epilogue" },
	{ "realm1", "The Dark Army: Dark Realm 1" },
	{ "realm2", "The Dark Army: Dark Realm 2" },
	{ "realm3", "The Dark Army: Dark Realm 3" },

	/* Enemy Territory Single-Player */
	{ "oasis", "Siwa Oasis" },
	{ "oasis2", "Siwa Oasis - Part 2" },
	{ "oasis3", "Siwa Oasis - Part 3" },
	{ "battery", "Seawall Battery" },
	{ "battery2", "Seawall Battery - Part 2" },
	{ "battery3", "Seawall Battery - Part 3" },
	{ "goldrush", "Gold Rush" },
	{ "radar", "Wurzburg Radar" },
	{ "radar2", "Wurzburg Radar - Part 2" },
	{ "radar3", "Wurzburg Radar - Part 3" },
	{ "winter_radar", "Winter Wurzburg Radar" },
	{ "winter_radar2", "Winter Wurzburg Radar - Part 2" },
	{ "winter_radar3", "Winter Wurzburg Radar - Part 3" },
	{ "railgun", "Railgun" },
	{ "railgun2", "Railgun - Part 2" },
	{ "fueldump", "Fuel Dump" },
	{ "fueldump2", "Fuel Dump - Part 2" },
	{ "fueldump3", "Fuel Dump - Part 3" },
	{ "fueldump4", "Fuel Dump - Part 4" },
	{ "ice", "Ice" },
	{ "warbell", "Warbell" },
	{ "warbell2", "Warbell - Part 2" },

	/* Survival Mode */
	{ "sv_barn", "Survival: Barn" },
	{ "sv_boss1", "Survival: Defiled Church" },
	{ "sv_castle", "Survival: Castle Wolfenstein" },
	{ "sv_crypt1", "Survival: Crypt" },
	{ "sv_dig", "Survival: Dig" },
	{ "sv_escape2", "Survival: Castle Keep" },
	{ "sv_karsiah", "Survival: Karsiah" },
	{ "sv_kugelstadt", "Survival: Kugelstadt" },
	{ "sv_norway", "Survival: Norway" },
	{ "sv_river_outpost", "Survival: River Outpost" },
	{ "sv_safe", "Survival: Safe" },
	{ "sv_ee1", "Survival: Ras el-Hadid" },
	{ "sv_ee2", "Survival: Inner City" },
	{ "sv_ee3", "Survival: Headquarters" },
	{ "sv_ee4", "Survival: Ruins" },
	{ "sv_ee5", "Survival: Ritual Chamber" },
	{ "sv_ee6", "Survival: Tombs" },
	{ "sv_ee7", "Survival: Lower Tombs" },

	{ NULL, NULL } };

static const sofiaWeaponName_t g_sofiaWeaponNames[] = {
	/* Melee */
	{ "Knife", "Combat Knife" },
	{ "Boot", "Boot Kick" },

	/* Pistols & Revolvers */
	{ "Luger", "Luger P08" },
	{ "sp5 pistol", "Luger P08 (Suppressed)" },
	{ "Silencer", "Luger P08 (Suppressed)" },
	{ "Colt", "Colt M1911A1" },
	{ "Dual Colts", "Dual Colt M1911A1" },
	{ "tt33", "Tokarev TT-33" },
	{ "Dual TT33", "Dual Tokarev TT-33" },
	{ "hdm", "High Standard HDM" },
	{ "revolver", "Smith & Wesson M1917" },

	/* Submachine Guns */
	{ "MP34", "Steyr-Solothurn Maschinenpistole 34 (MP 34)" },
	{ "MP40", "Maschinenpistole 40 (MP 40)" },
	{ "Thompson", "Thompson M1A1 Submachine Gun" },
	{ "Sten", "Sten Mk II (Suppressed)" },
	{ "ppsh", "Pistolet-Pulemyot Shpagina (PPSh-41)" },

	/* Rifles & Carbines */
	{ "Mauser Rifle", "Karabiner 98k (Kar98k)" },
	{ "Sniper Scope", "Karabiner 98k (Scoped)" },
	{ "mosin", "Mosin-Nagant M91/30" },
	{ "m1garand", "M1 Garand" },
	{ "m7", "M1 Garand (M7 Grenade Launcher)" },
	{ "g43", "Gewehr 43" },
	{ "m1941", "M1941 Johnson Rifle" },
	{ "m1941scope", "M1941 Johnson Rifle (Scoped)" },
	{ "delisle", "De Lisle Commando Carbine" },
	{ "delislescope", "De Lisle Commando Carbine (Scoped)" },
	{ "garand", "OSA M1S Snooper Rifle" },
	{ "Snooper Rifle", "OSA M1S Snooper Rifle (Scoped)" },

	/* Assault & Automatic Rifles */
	{ "FG42 Paratroop Rifle", "Fallschirmjägergewehr 42 (FG 42)" },
	{ "FG42 Scope", "Fallschirmjägergewehr 42 (FG 42, Scoped)" },
	{ "MP44", "Sturmgewehr 44 (StG 44)" },
	{ "BAR", "Browning Automatic Rifle (M1918A2)" },

	/* Shotguns */
	{ "m97", "Winchester Model 1897 Trench Gun" },
	{ "auto5", "Browning Auto-5" },
	{ "m30", "M30 Luftwaffe Drilling" },

	/* Machine Guns & Heavy / Secret Weapons */
	{ "browning", "Browning M1919A6" },
	{ "mg42m", "Maschinengewehr 42 (MG 42)" },
	{ "Panzerfaust", "Panzerfaust 60" },
	{ "Flamethrower", "Flammenwerfer 41" },
	{ "Venom", "Venom Gun" },
	{ "Tesla Gun", "Tesla Gun" },
	{ "Holy Cross", "Holy Cross" },

	/* Explosives & Equipment */
	{ "Grenade", "Stielhandgranate 24" },
	{ "Pineapple", "Mk 2 Pineapple Grenade" },
	{ "Dynamite Weapon", "Dynamite" },
	{ "poison gas", "Poison Gas Grenade" },
	{ "smokeGrenade", "Airstrike Smoke Marker" },
	{ "smokebomb", "Smoke Bomb" },
	{ "Artillery", "Artillery Spotter" },

	{ NULL, NULL }
};

#endif /* CL_SOFIA_DISCORD_TABLES_RTCW_H */
