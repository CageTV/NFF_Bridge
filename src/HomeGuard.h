/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

// Keeps one home per follower when "My Home Is Your Home" (MHYH) and NFF's own Home Bases are both in use.
// Both mods send a dismissed follower to a home with a sandbox package from a priority-98 quest, so a follower that has both
// gets two competing packages. The guard sees a character that is in NFF's home faction AND in MHYH's marked faction and removes
// ONE of the two through that mod's own Papyrus function (MHYH: vvvMarkHomeQuest.RemoveAlias, NFF: nwsFollowerHomeScript.ClearFollowerHome),
// never by editing factions. Opt-in (config homeGuard); homePreference = newest | nff | mhyh.
namespace HomeGuard
{
	void        Init();  // once at kDataLoaded: look up the four records (nothing happens when either mod is missing)
	void        Tick();  // game thread, once a second, with the other watcher work
	bool        Ready();  // both mods found
	std::string Status();  // one line for the menu
}
