/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

// Gives NFF's ignore token (nwsIgnoreToken, MiscObject 1CFC8D) to followers that run their own follower system, so NFF leaves them alone.
// Two JSON lists in Data/SKSE/Plugins/NFFBridge/: autotoken.json (made by tools/autotoken/scan_followers.py, replaced on every regeneration)
// and autotoken_user.json (yours: entries you add, and generated entries you switched off; never overwritten by the generator).
namespace AutoToken
{
	struct Row
	{
		std::string   name, plugin, edid, why, source, status;
		std::uint32_t id{ 0 };
		bool          on{ true };
		bool          user{ false };  // a row from your own file (can be removed)
	};

	struct Look
	{
		std::string   name, plugin;
		std::uint32_t id{ 0 };
		bool          valid{ false };
		bool          listed{ false };
	};

	void             Init(RE::TESForm* token);  // once at kDataLoaded: read both files and apply
	void             Reload();                  // menu: read both files again, apply
	void             Apply();                   // game thread: add / remove the token on the base NPCs to match the list and the switch
	std::vector<Row> Rows();
	void             SetOn(const std::string& plugin, std::uint32_t id, bool on);
	void             Remove(const std::string& plugin, std::uint32_t id);
	bool             Add(const std::string& plugin, std::uint32_t id, const std::string& name, const std::string& why, bool reenable = true);  // reenable: an add of a row you switched off switches it on again (buttons yes, learning no)
	bool             Learn(RE::Actor* a, const std::string& why);  // add the actor's base NPC (game thread)
	void             NoteLook(RE::Actor* a);                       // remember the NPC under the crosshair (the menu hides it)
	Look             LastLook();
	std::uint32_t    LocalId(const RE::TESNPC* npc);
	std::string      PluginOf(const RE::TESNPC* npc);
}
