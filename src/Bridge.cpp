/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Bridge.h"
#include "Mcm.h"

#include <nlohmann/json.hpp>

namespace Bridge
{
	namespace
	{
		constexpr auto kNff = "nwsFollowerFramework.esp";

		std::string Lower(std::string s)
		{
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return s;
		}

		std::filesystem::path Dir() { return std::filesystem::path("Data/SKSE/Plugins/NFFBridge"); }

		struct Rule
		{
			RE::TESQuest*    controller{ nullptr };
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

		struct Pending
		{
			int  attempts{ 0 };
			int  sinceCall{ 0 };
			bool gaveUp{ false };
		};

		struct Signals
		{
			RE::TESFaction* current{ nullptr };
			RE::TESFaction* hireling{ nullptr };
		};
		Signals                                     g_signals;
		Config                                      g_cfg;
		Rule                                        g_rule;
		std::mutex                                  g_lock;
		std::unordered_map<RE::FormID, Seen>        g_seen;     // actors near the player that are teammates
		std::unordered_map<RE::FormID, int>         g_seconds;  // seconds as a stable candidate
		std::unordered_map<RE::FormID, Pending>     g_pending;  // import calls made
		std::unordered_map<RE::FormID, std::string> g_last;     // last logged state
		std::atomic<bool>                           g_running{ false };
		bool                                        g_controllerChecked = false;
		bool                                        g_controllerOk = false;

		void LoadConfig()
		{
			g_cfg = Config{};
			std::ifstream in(Dir() / "config.json");
			if (!in) {
				return;
			}
			const auto j = nlohmann::json::parse(in, nullptr, false, true);
			if (j.is_discarded()) {
				SKSE::log::error("config.json is not valid JSON: using the defaults");
				return;
			}
			g_cfg.enabled = j.value("enabled", true);
			g_cfg.notify = j.value("notify", true);
			g_cfg.delay = std::clamp(j.value("delaySeconds", 3.0f), 1.0f, 30.0f);
			g_cfg.importPrompt = j.value("importPrompt", false);
			g_cfg.dryRun = j.value("dryRun", false);
			for (const auto& e : j.value("excludePlugins", nlohmann::json::array())) {
				g_cfg.excludePlugins.insert(Lower(e.get<std::string>()));
			}
			for (const auto& e : j.value("excludeNames", nlohmann::json::array())) {
				g_cfg.excludeNames.insert(Lower(e.get<std::string>()));
			}
		}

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
				return "not a person (animal or creature)";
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
			const auto* base = a->GetActorBase();
			if (g_rule.exclude && base && g_rule.exclude->HasForm(base)) {
				return "in NFF's import-exclude list";
			}
			if (base) {
				if (const auto* f = base->GetFile(0); f && g_cfg.excludePlugins.count(Lower(std::string(f->GetFilename())))) {
					return "its mod is on your exclude list";
				}
				if (const char* n = base->GetName(); n && g_cfg.excludeNames.count(Lower(n))) {
					return "on your exclude list";
				}
			}
			return {};
		}

		// the Papyrus call: NFF's own functions on its controller quest's script
		bool CallImport(RE::Actor* a)
		{
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm || !g_rule.controller) {
				return false;
			}
			auto* policy = vm->GetObjectHandlePolicy();
			if (!policy) {
				return false;
			}
			const auto handle = policy->GetHandleForObject(static_cast<std::uint32_t>(g_rule.controller->GetFormType()), g_rule.controller);
			if (!g_controllerChecked) {
				g_controllerChecked = true;
				RE::BSTSmartPointer<RE::BSScript::Object> obj;
				g_controllerOk = vm->FindBoundObject(handle, "nwsFollowerControllerScript", obj) && obj;
				SKSE::log::info("NFF's controller script {}", g_controllerOk ? "found" : "NOT found on quest 00434F: imports are not possible");
			}
			if (!g_controllerOk) {
				return false;
			}
			// NFF's "apply recommended tweak settings?" box is governed by the controller's nwsShowImportSet (1 = ask, 0 = apply silently); NFF's MCM can reset it, so set it before each import
			{
				RE::BSTSmartPointer<RE::BSScript::Object> obj;
				if (vm->FindBoundObject(handle, "nwsFollowerControllerScript", obj) && obj) {
					if (auto* var = obj->GetProperty("nwsShowImportSet")) {
						var->SetSInt(g_cfg.importPrompt ? 1 : 0);
					}
				}
			}
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> none;
			if (g_cfg.notify) {
				// NFF's public entry: ImportAction(actor, 1, 2) with its own slot message
				vm->DispatchMethodCall(handle, "nwsFollowerControllerScript", "ImportFollower", RE::MakeFunctionArguments(static_cast<RE::Actor*>(a)), none);
			} else {
				// the same action, silent (option 2 = -1: no message, normal package priority)
				vm->DispatchMethodCall(handle, "nwsFollowerControllerScript", "ImportAction", RE::MakeFunctionArguments(static_cast<RE::Actor*>(a), static_cast<std::int32_t>(1), static_cast<std::int32_t>(-1)), none);
			}
			return true;
		}

		void Log(RE::FormID id, RE::Actor* a, const std::string& state)
		{
			auto& last = g_last[id];
			if (last != state) {
				last = state;
				SKSE::log::info("teammate {}: {}", Name(a), state);
			}
		}

		void Scan()
		{
			Mcm::Refresh();
			if (!g_cfg.enabled) {
				return;
			}
			auto* pl = RE::PlayerCharacter::GetSingleton();
			auto* lists = RE::ProcessLists::GetSingleton();
			if (!pl || !lists || !pl->Is3DLoaded()) {
				return;
			}
			std::unordered_map<RE::FormID, Seen> now;
			// diagnostics: actors near you that carry a follower sign but are NOT player teammates (hirelings, faction-only followers): logged once, never imported
			static std::unordered_set<RE::FormID> noted;
			if (g_signals.current || g_signals.hireling) {
				for (auto& h : lists->highActorHandles) {
					auto* a = h.get().get();
					if (!a || a->IsPlayerRef() || a->IsPlayerTeammate() || noted.count(a->GetFormID())) {
						continue;
					}
					const bool cur = g_signals.current && a->IsInFaction(g_signals.current) && a->GetFactionRank(g_signals.current, false) >= 0;
					const bool hire = g_signals.hireling && a->IsInFaction(g_signals.hireling) && a->GetFactionRank(g_signals.hireling, false) >= 0;
					if (cur || hire) {
						noted.insert(a->GetFormID());
						SKSE::log::info("note: {} has a follower sign but is not a teammate (current-follower faction {}, hireling faction {}): not imported", Name(a), cur, hire);
					}
				}
			}
			const int                            need = static_cast<int>(std::ceil(g_cfg.delay));
			for (auto& h : lists->highActorHandles) {
				auto  ptr = h.get();
				auto* a = ptr.get();
				if (!a || !a->IsPlayerTeammate()) {
					continue;
				}
				const auto id = a->GetFormID();
				Seen       s;
				s.name = a->GetName() ? a->GetName() : "?";
				if (const auto* base = a->GetActorBase(); base && base->GetFile(0)) {
					s.plugin = std::string(base->GetFile(0)->GetFilename());
				}
				const auto v = Verdict(a);
				int&       secs = g_seconds[id];
				auto&      pend = g_pending[id];
				if (!v.empty()) {
					secs = 0;
					if (v == "already imported by NFF" && pend.attempts > 0 && !pend.gaveUp) {
						Log(id, a, "imported by NFF Bridge");
						s.state = "imported by NFF Bridge";
						pend = Pending{};
						pend.attempts = -1;  // done this session
					} else {
						s.state = pend.attempts == -1 && v == "already imported by NFF" ? "imported by NFF Bridge" : "skipped: " + v;
						Log(id, a, "skip: " + v);
					}
				} else if (pend.gaveUp) {
					s.state = "NFF did not take her/him (slots full or refused); left alone";
				} else if (pend.attempts > 0) {
					++pend.sinceCall;
					s.state = "imported, waiting for NFF";
					if (pend.sinceCall >= 6) {
						if (pend.attempts >= 2) {
							pend.gaveUp = true;
							SKSE::log::warn("teammate {}: NFF did not import after {} calls (all slots used, or NFF refused): left alone", Name(a), pend.attempts);
						} else {
							pend.attempts++;
							pend.sinceCall = 0;
							CallImport(a);
							SKSE::log::info("teammate {}: NFF has not taken the actor yet: calling again ({} of 2)", Name(a), pend.attempts);
						}
					}
				} else {
					++secs;
					if (secs < need) {
						s.state = "waiting (" + std::to_string(secs) + "/" + std::to_string(need) + " s)";
						Log(id, a, "candidate (waiting)");
					} else if (pl->IsInCombat()) {
						s.state = "waiting: you are in combat";
					} else if (g_cfg.dryRun) {
						s.state = "would be imported (dry run)";
						Log(id, a, "would import (dry run)");
					} else if (CallImport(a)) {
						pend.attempts = 1;
						pend.sinceCall = 0;
						s.state = "imported, waiting for NFF";
						SKSE::log::info("teammate {}: ImportFollower called ({} mode)", Name(a), g_cfg.notify ? "notify" : "quiet");
						g_last[id] = "called";
					} else {
						s.state = "NFF's controller is not available";
						Log(id, a, "NFF's controller is not available");
					}
				}
				now[id] = s;
			}
			for (auto it = g_last.begin(); it != g_last.end();) {
				if (!now.count(it->first)) {
					g_seconds.erase(it->first);
					it = g_last.erase(it);
				} else {
					++it;
				}
			}
			std::lock_guard lk(g_lock);
			g_seen = std::move(now);
		}
	}

	Config& Cfg() { return g_cfg; }
	bool    NffLoaded() { return g_rule.ok; }

	void SaveConfig()
	{
		std::error_code ec;
		std::filesystem::create_directories(Dir(), ec);
		nlohmann::json j;
		j["enabled"] = g_cfg.enabled;
		j["notify"] = g_cfg.notify;
		j["delaySeconds"] = g_cfg.delay;
		j["importPrompt"] = g_cfg.importPrompt;
		j["dryRun"] = g_cfg.dryRun;
		j["excludePlugins"] = g_cfg.excludePlugins;
		j["excludeNames"] = g_cfg.excludeNames;
		std::ofstream out(Dir() / "config.json");
		out << j.dump(2);
	}

	std::vector<Seen> Snapshot()
	{
		std::lock_guard lk(g_lock);
		std::vector<Seen> out;
		for (const auto& [id, s] : g_seen) {
			out.push_back(s);
		}
		return out;
	}

	void Start()
	{
		LoadConfig();
		auto* dh = RE::TESDataHandler::GetSingleton();
		if (!dh || !dh->LookupModByName(kNff)) {
			SKSE::log::info("{} is not loaded: nothing to do", kNff);
			return;
		}
		g_signals.current = dh->LookupForm<RE::TESFaction>(0x05C84E, "Skyrim.esm");
		g_signals.hireling = dh->LookupForm<RE::TESFaction>(0x0BD738, "Skyrim.esm");
		g_rule.controller = dh->LookupForm<RE::TESQuest>(0x00434F, kNff);
		g_rule.importFac = dh->LookupForm<RE::TESFaction>(0x016EB1, kNff);
		g_rule.followerFac = dh->LookupForm<RE::TESFaction>(0x016EB3, kNff);
		g_rule.f212A1E = dh->LookupForm<RE::TESFaction>(0x212A1E, kNff);
		g_rule.noImport = dh->LookupForm<RE::TESFaction>(0x5C4445, kNff);
		g_rule.ignoreToken = dh->LookupForm(0x1CFC8D, kNff);
		g_rule.exclude = dh->LookupForm<RE::BGSListForm>(0x1E11BF, kNff);
		g_rule.dragon = dh->LookupForm<RE::BGSKeyword>(0x035D59, "Skyrim.esm");
		g_rule.npcKw = dh->LookupForm<RE::BGSKeyword>(0x013794, "Skyrim.esm");
		SKSE::log::info("NFF records: controller {} import {} follower {} 212A1E {} noImport {} token {} exclude {} dragon-kw {} npc-kw {}", !!g_rule.controller, !!g_rule.importFac, !!g_rule.followerFac,
			!!g_rule.f212A1E, !!g_rule.noImport, !!g_rule.ignoreToken, !!g_rule.exclude, !!g_rule.dragon, !!g_rule.npcKw);
		g_rule.ok = g_rule.controller && g_rule.importFac && g_rule.followerFac && g_rule.noImport;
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
		SKSE::log::info("watching teammates once a second: enabled {}, notify {}, delay {} s, dry run {}", g_cfg.enabled, g_cfg.notify, g_cfg.delay, g_cfg.dryRun);
	}
}
