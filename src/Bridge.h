/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

namespace Bridge
{
	// Data/SKSE/Plugins/NFFBridge/config.json
	struct Config
	{
		bool                  enabled = true;     // hand followers of other mods to Nether's Follower Framework
		bool                  notify = true;      // NFF's own "joined your group" message; off = silent import
		float                 delay = 3.0f;       // seconds an actor must stay a follower before it is imported
		bool                  importPrompt = false;  // NFF's "apply recommended tweak settings?" box; off = NFF applies them silently
		bool                  dryRun = false;     // only log what would be imported
		std::set<std::string> excludePlugins;     // plugin file names (lower case) whose NPCs are never imported
		std::set<std::string> excludeNames;       // NPC names (lower case, exact) that are never imported
	};

	// one follower seen near the player (for the menu page)
	struct Seen
	{
		std::string name, plugin, state;
	};

	Config&           Cfg();
	void              SaveConfig();
	std::vector<Seen> Snapshot();
	bool              NffLoaded();
	void              Start();  // once the game data is loaded
}
