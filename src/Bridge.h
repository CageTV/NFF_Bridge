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
		bool                  detectFrameworks = true;  // spot followers that run their own follower system (Recorder, Lucien, Anna's NPCs, Inigo ...)
		std::string           frameworkMode = "safe";  // what to do with them: safe = import with NFF's recommended tweaks and their traits kept, skip = leave alone, full = treat like any other
		bool                  restoreTraits = true;     // after an import put Aggression/Assistance/Confidence/Morality back to what the mod set
		std::set<std::string> frameworkPlugins;         // plugin names (lower case) known to run their own follower system, even if no signal is seen
		bool                  autoToken = false;        // give NFF's ignore token to the NPCs on the token list (autotoken.json + autotoken_user.json); opt-in
		bool                  mcmAllowEdit = true;       // "Allow changes from this menu" on the NFF pages (kept between sessions)
		std::string           language = "auto";        // language of the pages: auto = the Windows language, or a code (de, fr, es ...) with a lang/<code>.json
		bool                  autoLearn = false;        // a follower spotted running its own system is added to your token list (needs autoToken)
		bool                  homeGuard = false;        // keep ONE home for a follower that has both an NFF home base and a My Home Is Your Home home (opt-in)
		std::string           homePreference = "newest";  // which home stays: newest = the one set last, nff = NFF's home base, mhyh = MHYH's home
	};

	// one follower seen near the player (for the menu page)
	struct Seen
	{
		std::string   name, plugin, state;
		std::uint32_t localId{ 0 };
	};

	Config&           Cfg();
	void              SaveConfig();
	std::vector<Seen> Snapshot();
	bool              NffLoaded();
	void              Start();  // once the game data is loaded
}
