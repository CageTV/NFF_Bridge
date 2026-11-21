/*
 * NFF Bridge - spike 0.0.1: READ-ONLY. Logs which actors NFF's own "import" rule would accept. Calls nothing in NFF, changes nothing.
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Bridge.h"

namespace Bridge
{
	namespace
	{
		constexpr auto kNff = "nwsFollowerFramework.esp";

		struct Rule
		{
			RE::TESFaction*  importFac{ nullptr };
			RE::TESFaction*  followerFac{ nullptr };
			RE::TESFaction*  f212A1E{ nullptr };
			RE::TESFaction*  noImport{ nullptr };
			RE::TESForm*     ignoreToken{ nullptr };
			RE::BGSListForm* exclude{ nullptr };
			RE::BGSKeyword*  dragon{ nullptr };
			RE::BGSKeyword*  npcKw{ nullptr };
			bool             ok{ false };
		};
		Rule                                        g_rule;
		std::unordered_map<RE::FormID, std::string> g_last;     // actor -> last logged verdict
		std::unordered_map<RE::FormID, int>         g_seconds;  // actor -> seconds as a stable candidate
		std::atomic<bool>                           g_running{ false };

		std::string Name(RE::Actor* a)
		{
			const auto* n = a->GetName();
			return std::format("{} [{:08X}]", n ? n : "?", a->GetFormID());
		}

		// the verdict for one teammate: empty = would be imported
		std::string Verdict(RE::Actor* a)
		{
			if (a->IsDead()) {
				return "dead";
			}
			if (a->IsPlayerRef()) {
				return "the player";
			}
			if (g_rule.npcKw && !a->HasKeyword(g_rule.npcKw)) {
				return "not a person (animal or creature: left to NFF's animal path)";
			}
			if (g_rule.dragon && a->HasKeyword(g_rule.dragon)) {
				return "dragon";
			}
			const auto in = [&](RE::TESFaction* f) { return f && a->IsInFaction(f); };
			if (in(g_rule.importFac)) {
				return "already imported by NFF";
			}
			if (in(g_rule.followerFac)) {
				return "already an NFF follower";
			}
			if (in(g_rule.f212A1E)) {
				return "in NFF faction 212A1E";
			}
			if (in(g_rule.noImport)) {
				return "in NFF's no-import faction";
			}
			if (g_rule.ignoreToken) {
				if (auto* obj = g_rule.ignoreToken->As<RE::TESBoundObject>()) {
					const auto inv = a->GetInventoryCounts();
					if (inv.find(obj) != inv.end()) {
						return "carries NFF's ignore token";
					}
				}
			}
			if (g_rule.exclude) {
				if (const auto* base = a->GetActorBase(); base && g_rule.exclude->HasForm(base)) {
					return "in NFF's import-exclude list";
				}
			}
			return {};
		}

		void Scan()
		{
			auto* pl = RE::PlayerCharacter::GetSingleton();
			auto* lists = RE::ProcessLists::GetSingleton();
			if (!pl || !lists || !pl->Is3DLoaded()) {
				return;
			}
			std::unordered_map<RE::FormID, bool> seen;
			for (auto& h : lists->highActorHandles) {
				auto  ptr = h.get();
				auto* a = ptr.get();
				if (!a || !a->IsPlayerTeammate()) {
					continue;
				}
				seen[a->GetFormID()] = true;
				const auto  v = Verdict(a);
				int&        secs = g_seconds[a->GetFormID()];
				std::string now = v.empty() ? "would import" : "skip: " + v;
				if (v.empty()) {
					++secs;
					if (secs < 3) {
						now = "candidate (waiting)";
					} else {
						now = "would import (stable for 3 s: the delay passed)";
					}
				} else {
					secs = 0;
				}
				auto& last = g_last[a->GetFormID()];
				if (last != now) {
					last = now;
					SKSE::log::info("teammate {}: {}", Name(a), now);
				}
			}
			// forget actors that stopped being teammates, so a re-recruit logs again
			for (auto it = g_last.begin(); it != g_last.end();) {
				if (!seen.count(it->first)) {
					SKSE::log::info("actor {:08X}: no longer a teammate in the loaded area", it->first);
					g_seconds.erase(it->first);
					it = g_last.erase(it);
				} else {
					++it;
				}
			}
		}
	}

	void Start()
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		if (!dh || !dh->LookupModByName(kNff)) {
			SKSE::log::info("{} is not loaded: nothing to do", kNff);
			return;
		}
		g_rule.importFac = dh->LookupForm<RE::TESFaction>(0x016EB1, kNff);
		g_rule.followerFac = dh->LookupForm<RE::TESFaction>(0x016EB3, kNff);
		g_rule.f212A1E = dh->LookupForm<RE::TESFaction>(0x212A1E, kNff);
		g_rule.noImport = dh->LookupForm<RE::TESFaction>(0x5C4445, kNff);
		g_rule.ignoreToken = dh->LookupForm(0x1CFC8D, kNff);
		g_rule.exclude = dh->LookupForm<RE::BGSListForm>(0x1E11BF, kNff);
		g_rule.dragon = dh->LookupForm<RE::BGSKeyword>(0x035D59, "Skyrim.esm");
		g_rule.npcKw = dh->LookupForm<RE::BGSKeyword>(0x013794, "Skyrim.esm");
		SKSE::log::info("NFF records: import {} follower {} 212A1E {} noImport {} token {} exclude {} dragon-kw {} npc-kw {}", !!g_rule.importFac, !!g_rule.followerFac, !!g_rule.f212A1E,
			!!g_rule.noImport, !!g_rule.ignoreToken, !!g_rule.exclude, !!g_rule.dragon, !!g_rule.npcKw);
		g_rule.ok = g_rule.importFac && g_rule.followerFac && g_rule.noImport;
		if (!g_rule.ok) {
			SKSE::log::error("NFF's records were not found (another NFF version?): the watcher is not started");
			return;
		}
		if (g_running.exchange(true)) {
			return;
		}
		std::thread([] {
			while (true) {
				std::this_thread::sleep_for(std::chrono::seconds(1));
				SKSE::GetTaskInterface()->AddTask([] { Scan(); });
			}
		}).detach();
		SKSE::log::info("watching teammates once a second (log only; nothing is imported)");
	}
}
