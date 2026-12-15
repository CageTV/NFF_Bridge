/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "HomeGuard.h"
#include "Bridge.h"

namespace HomeGuard
{
	namespace
	{
		constexpr auto kNff = "nwsFollowerFramework.esp";
		constexpr auto kMhyh = "My Home Is Your Home.esp";

		RE::TESQuest*   g_nffQuest{ nullptr };  // nwsFollowerHomeBase 0CE392 (carries nwsFollowerHomeScript, priority 98)
		RE::TESFaction* g_nffFac{ nullptr };    // nwsFF_HomeFac 0CBBF1 (rank = home base number)
		RE::TESQuest*   g_mhyhQuest{ nullptr };  // vvvMarkHomeQuest 000D62 (priority 98)
		RE::TESFaction* g_mhyhFac{ nullptr };    // vvvMarkHomeFaction 000D6B (the alias puts every registered follower in it)
		bool            g_ready{ false };

		enum Side : std::uint8_t
		{
			kNone = 0,
			kNffOnly = 1,
			kMhyhOnly = 2,
		};

		std::unordered_map<RE::FormID, std::uint8_t> g_prev;   // what each character had the last time it was seen (so the newer home can win)
		std::unordered_map<RE::FormID, int>          g_tries;  // resolve calls made for a character that still has both
		std::unordered_map<RE::FormID, int>          g_wait;   // seconds to wait after a call before looking again
		int                                          g_resolved = 0;
		int                                          g_gaveUp = 0;
		std::string                                  g_last;

		std::string Name(RE::Actor* a)
		{
			const auto* n = a->GetName();
			return n && *n ? n : std::format("{:08X}", a->GetFormID());
		}

		// MHYH forgets the character: its alias is cleared, which also takes the marked factions and parks the markers
		bool DropMhyh(RE::Actor* a)
		{
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm || !g_mhyhQuest) {
				return false;
			}
			auto* policy = vm->GetObjectHandlePolicy();
			if (!policy) {
				return false;
			}
			const auto handle = policy->GetHandleForObject(static_cast<std::uint32_t>(g_mhyhQuest->GetFormType()), g_mhyhQuest);
			RE::BSTSmartPointer<RE::BSScript::Object> obj;
			if (!vm->FindBoundObject(handle, "vvvMarkHomeQuest", obj) || !obj) {
				SKSE::log::warn("home guard: vvvMarkHomeQuest script not found on quest 000D62: nothing done for {}", Name(a));
				return false;
			}
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> none;
			return vm->DispatchMethodCall(handle, "vvvMarkHomeQuest", "RemoveAlias", RE::MakeFunctionArguments(static_cast<RE::TESObjectREFR*>(a)), none);
		}

		// NFF forgets the home base of the character (clears its alias in the home quest and its home faction)
		bool DropNff(RE::Actor* a)
		{
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm || !g_nffQuest) {
				return false;
			}
			auto* policy = vm->GetObjectHandlePolicy();
			if (!policy) {
				return false;
			}
			const auto handle = policy->GetHandleForObject(static_cast<std::uint32_t>(g_nffQuest->GetFormType()), g_nffQuest);
			RE::BSTSmartPointer<RE::BSScript::Object> obj;
			if (!vm->FindBoundObject(handle, "nwsFollowerHomeScript", obj) || !obj) {
				SKSE::log::warn("home guard: nwsFollowerHomeScript not found on quest 0CE392: nothing done for {}", Name(a));
				return false;
			}
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> none;
			return vm->DispatchMethodCall(handle, "nwsFollowerHomeScript", "ClearFollowerHome", RE::MakeFunctionArguments(static_cast<std::int32_t>(-1), static_cast<RE::Actor*>(a)), none);
		}
	}

	void Init()
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		g_ready = false;
		if (!dh) {
			return;
		}
		const bool nff = dh->LookupModByName(kNff) != nullptr;
		const bool mhyh = dh->LookupModByName(kMhyh) != nullptr;
		if (nff) {
			g_nffQuest = dh->LookupForm<RE::TESQuest>(0x0CE392, kNff);
			g_nffFac = dh->LookupForm<RE::TESFaction>(0x0CBBF1, kNff);
		}
		if (mhyh) {
			g_mhyhQuest = dh->LookupForm<RE::TESQuest>(0x000D62, kMhyh);
			g_mhyhFac = dh->LookupForm<RE::TESFaction>(0x000D6B, kMhyh);
		}
		g_ready = g_nffQuest && g_nffFac && g_mhyhQuest && g_mhyhFac;
		SKSE::log::info("home guard: NFF loaded {} (home quest {}, home faction {}), MHYH loaded {} (quest {}, faction {}) -> {}", nff, !!g_nffQuest, !!g_nffFac, mhyh, !!g_mhyhQuest, !!g_mhyhFac,
			g_ready ? "ready" : "inactive");
	}

	bool Ready() { return g_ready; }

	std::string Status()
	{
		if (!g_ready) {
			return "My Home Is Your Home (My Home Is Your Home.esp) was not found: nothing to guard.";
		}
		if (g_resolved == 0 && g_gaveUp == 0 && g_last.empty()) {
			return "No follower has both homes.";
		}
		return std::format("{} resolved this session{}{}", g_resolved, g_gaveUp ? std::format(", {} not resolved (see the log)", g_gaveUp) : std::string(), g_last.empty() ? std::string() : " - last: " + g_last);
	}

	void Tick()
	{
		const auto& cfg = Bridge::Cfg();
		if (!g_ready || !cfg.homeGuard) {
			return;
		}
		auto* lists = RE::ProcessLists::GetSingleton();
		if (!lists) {
			return;
		}
		for (auto it = g_wait.begin(); it != g_wait.end();) {
			it = --it->second <= 0 ? g_wait.erase(it) : std::next(it);
		}
		for (auto& h : lists->highActorHandles) {
			auto* a = h.get().get();
			if (!a || a->IsPlayerRef() || a->IsDead()) {
				continue;
			}
			const bool nff = a->IsInFaction(g_nffFac);
			const bool mhyh = a->IsInFaction(g_mhyhFac);
			const auto id = a->GetFormID();
			if (!(nff && mhyh)) {
				// remember who has what, so that the home that comes later can win
				if (nff || mhyh) {
					g_prev[id] = nff ? kNffOnly : kMhyhOnly;
				} else {
					g_prev.erase(id);
				}
				g_tries.erase(id);
				continue;
			}
			if (g_wait.count(id)) {
				continue;
			}
			// who goes: homePreference nff = MHYH goes, mhyh = NFF goes, newest = the one the character already had goes (a new one just came on top);
			// a character first seen with both (loaded from a save) falls back to NFF's home
			bool dropMhyh = cfg.homePreference != "mhyh";
			if (cfg.homePreference == "newest") {
				const auto p = g_prev.find(id);
				if (p != g_prev.end()) {
					dropMhyh = p->second == kMhyhOnly;
				}
			}
			int& tries = g_tries[id];
			if (tries >= 3) {
				if (tries == 3) {
					++tries;
					++g_gaveUp;
					SKSE::log::warn("home guard: {} still has both homes after 3 tries: left alone", Name(a));
				}
				continue;
			}
			++tries;
			const bool ok = dropMhyh ? DropMhyh(a) : DropNff(a);
			SKSE::log::info("home guard: {} has an NFF home base AND an MHYH home (preference {}): {} ({})", Name(a), cfg.homePreference, dropMhyh ? "MHYH home removed (RemoveAlias)" : "NFF home base removed (ClearFollowerHome)",
				ok ? "call made" : "call failed");
			if (ok) {
				++g_resolved;
				g_last = Name(a) + (dropMhyh ? ": MHYH home removed" : ": NFF home base removed");
			}
			g_wait[id] = 10;  // give Papyrus time before looking again
		}
	}
}
