/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "AutoToken.h"
#include "Bridge.h"

#include <nlohmann/json.hpp>

namespace AutoToken
{
	namespace
	{
		using json = nlohmann::json;

		struct Item
		{
			std::string   uid, kind{ "npc" }, plugin, edid, name, why, tier, fromPlugin;
			std::uint32_t id{ 0 };
			bool          user{ false };
			bool          on{ true };
			bool          defaultOn{ true };  // shipped entries can start switched off (a race list for a mod the player may not have)
			std::string   status;
		};

		std::mutex                     g_lock;
		std::vector<Item>              g_items;
		RE::TESForm*                   g_token{ nullptr };
		std::unordered_set<RE::FormID> g_added;  // base NPCs that got the token from us (and so lose it when no entry wants it any more)
		Look                           g_look;

		std::string Lower(std::string s)
		{
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return s;
		}
		std::filesystem::path Dir() { return std::filesystem::path("Data/SKSE/Plugins/NFFBridge"); }

		std::string MakeUid(const Item& i)
		{
			if (i.kind == "race") {
				return std::format("race|{}|{:06X}|{}|{}", Lower(i.plugin), i.id, Lower(i.edid), Lower(i.fromPlugin));
			}
			return std::format("npc|{}|{:06X}", Lower(i.plugin), i.id);
		}

		std::uint32_t ParseId(const json& v)
		{
			try {
				if (v.is_number()) {
					return v.get<std::uint32_t>() & 0xFFFFFF;
				}
				return static_cast<std::uint32_t>(std::stoul(v.get<std::string>(), nullptr, 16)) & 0xFFFFFF;
			} catch (...) {
				return 0;
			}
		}

		// the fields of an entry (both files use the same shape)
		Item FromJson(const json& e)
		{
			Item it;
			it.kind = Lower(e.value("kind", std::string("npc")));
			if (it.kind != "race") {
				it.kind = "npc";
			}
			it.plugin = e.value("plugin", std::string());
			it.id = e.contains("id") ? ParseId(e["id"]) : 0;
			it.edid = e.value("edid", std::string());
			it.fromPlugin = e.value("fromPlugin", std::string());
			it.name = e.value("name", std::string());
			it.why = e.value("why", std::string());
			it.tier = e.value("tier", std::string());
			it.uid = MakeUid(it);
			return it;
		}

		bool Valid(const Item& i) { return !i.plugin.empty() && (i.id || (i.kind == "race" && !i.edid.empty())); }

		std::uint32_t Local(const RE::TESFile* mod, std::uint32_t id) { return mod && mod->IsLight() ? (id & 0xFFF) : id; }

		bool SameFile(const RE::TESForm* f, const std::string& plugin)
		{
			const auto* file = f ? f->GetFile(0) : nullptr;
			return file && Lower(std::string(file->GetFilename())) == Lower(plugin);
		}

		// the base NPCs an entry stands for; empty = why not in `why`
		std::vector<RE::TESNPC*> Targets(const Item& it, std::string& why)
		{
			std::vector<RE::TESNPC*> out;
			auto*                    dh = RE::TESDataHandler::GetSingleton();
			if (!dh) {
				why = "game data not ready";
				return out;
			}
			const auto* mod = dh->LookupModByName(it.plugin);
			if (!mod) {
				why = "plugin not loaded";
				return out;
			}
			if (it.kind != "race") {
				if (auto* npc = dh->LookupForm<RE::TESNPC>(Local(mod, it.id), it.plugin)) {
					out.push_back(npc);
				} else {
					why = "no NPC with that id in the plugin";
				}
				return out;
			}
			if (!it.fromPlugin.empty() && !dh->LookupModByName(it.fromPlugin)) {
				why = it.fromPlugin + " not loaded";
				return out;
			}
			RE::TESRace* race = nullptr;
			if (it.id) {
				race = dh->LookupForm<RE::TESRace>(Local(mod, it.id), it.plugin);
			} else {
				for (auto* r : dh->GetFormArray<RE::TESRace>()) {
					const char* e = r ? r->GetFormEditorID() : nullptr;
					if (e && Lower(e) == Lower(it.edid) && SameFile(r, it.plugin)) {
						race = r;
						break;
					}
				}
			}
			if (!race) {
				why = it.id ? "no race with that id in the plugin" : "race not found by its editor ID (that needs an editor-ID cache such as powerofthree's Tweaks)";
				return out;
			}
			for (auto* n : dh->GetFormArray<RE::TESNPC>()) {
				if (n && n->race == race && (it.fromPlugin.empty() || SameFile(n, it.fromPlugin))) {
					out.push_back(n);
				}
			}
			if (out.empty()) {
				why = "no NPC of that race" + (it.fromPlugin.empty() ? std::string() : " from " + it.fromPlugin);
			}
			return out;
		}

		void LoadGenerated()
		{
			std::ifstream in(Dir() / "autotoken.json");
			if (!in) {
				SKSE::log::info("autotoken: no autotoken.json: only your own list is used");
				return;
			}
			const auto j = json::parse(in, nullptr, false, true);
			if (j.is_discarded() || !j.contains("entries")) {
				SKSE::log::error("autotoken: autotoken.json is not valid: ignored");
				return;
			}
			for (const auto& e : j["entries"]) {
				auto it = FromJson(e);
				it.defaultOn = it.on = e.value("enabled", true);
				if (Valid(it)) {
					g_items.push_back(std::move(it));
				}
			}
		}

		void LoadUser()
		{
			std::ifstream in(Dir() / "autotoken_user.json");
			if (!in) {
				return;
			}
			const auto j = json::parse(in, nullptr, false, true);
			if (j.is_discarded()) {
				SKSE::log::error("autotoken: autotoken_user.json is not valid JSON: ignored (fix it or delete it)");
				return;
			}
			const auto set = [](const char* key, const json& jj, bool value) {
				for (const auto& e : jj.value(key, json::array())) {
					const auto k = FromJson(e);
					for (auto& it : g_items) {
						if (!it.user && it.uid == k.uid) {
							it.on = value;
						}
					}
				}
			};
			set("off", j, false);
			set("on", j, true);
			for (const auto& e : j.value("add", json::array())) {
				auto it = FromJson(e);
				it.why = e.value("why", std::string("added by you"));
				it.on = e.value("enabled", true);
				it.user = true;
				if (!Valid(it)) {
					continue;
				}
				bool dup = false;
				for (const auto& o : g_items) {
					dup |= o.uid == it.uid;
				}
				if (!dup) {
					g_items.push_back(std::move(it));
				}
			}
		}

		json ToJson(const Item& it, bool full)
		{
			json j;
			j["kind"] = it.kind;
			j["plugin"] = it.plugin;
			if (it.id) {
				j["id"] = std::format("{:06X}", it.id);
			}
			if (!it.edid.empty()) {
				j["edid"] = it.edid;
			}
			if (!it.fromPlugin.empty()) {
				j["fromPlugin"] = it.fromPlugin;
			}
			j["name"] = it.name;
			if (full) {
				j["why"] = it.why;
				j["enabled"] = it.on;
			}
			return j;
		}

		void SaveUser()  // caller holds g_lock
		{
			json j;
			j["format"] = 2;
			j["_note"] = "Yours. add = entries you made (enabled false = parked); off / on = entries of autotoken.json you switched off or on against their default. id is the local FormID in hex (without the load-order byte).";
			auto add = json::array();
			auto off = json::array();
			auto on = json::array();
			for (const auto& it : g_items) {
				if (it.user) {
					add.push_back(ToJson(it, true));
				} else if (!it.on && it.defaultOn) {
					off.push_back(ToJson(it, false));
				} else if (it.on && !it.defaultOn) {
					on.push_back(ToJson(it, false));
				}
			}
			j["add"] = add;
			j["off"] = off;
			j["on"] = on;
			std::error_code ec;
			std::filesystem::create_directories(Dir(), ec);
			std::ofstream out(Dir() / "autotoken_user.json");
			out << j.dump(2);
		}

		void ApplyLater() { SKSE::GetTaskInterface()->AddTask([] { Apply(); }); }

		// how many of `obj` the base NPC's own container holds (TESContainer::GetObjectCount is missing from the older CommonLib)
		std::int32_t CountIn(const RE::TESNPC* npc, const RE::TESBoundObject* obj)
		{
			std::int32_t n = 0;
			for (std::uint32_t i = 0; npc->containerObjects && i < npc->numContainerObjects; ++i) {
				const auto* e = npc->containerObjects[i];
				if (e && e->obj == obj) {
					n += e->count;
				}
			}
			return n;
		}

		// A character that is already loaded may keep its own copy of the token: taking it off the base NPC does not always reach it.
		int StripLoaded(RE::TESNPC* npc, RE::TESBoundObject* obj)
		{
			auto* pl = RE::ProcessLists::GetSingleton();
			if (!pl) {
				return 0;
			}
			int n = 0;
			for (auto* arr : { &pl->highActorHandles, &pl->middleHighActorHandles, &pl->middleLowActorHandles, &pl->lowActorHandles }) {
				for (auto& h : *arr) {
					auto  ptr = h.get();
					auto* a = ptr.get();
					if (!a || a->GetActorBase() != npc) {
						continue;
					}
					const auto inv = a->GetInventoryCounts();
					const auto it = inv.find(obj);
					if (it == inv.end() || it->second <= 0) {
						continue;
					}
					a->RemoveItem(obj, it->second, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
					++n;
				}
			}
			return n;
		}
	}

	std::uint32_t LocalId(const RE::TESNPC* npc)
	{
		if (!npc) {
			return 0;
		}
		const auto* f = npc->GetFile(0);
		const auto  id = npc->GetFormID() & 0xFFFFFF;
		return f && f->IsLight() ? (id & 0xFFF) : id;
	}

	std::string PluginOf(const RE::TESNPC* npc)
	{
		const auto* f = npc ? npc->GetFile(0) : nullptr;
		return f ? std::string(f->GetFilename()) : std::string();
	}

	std::string NpcUid(const std::string& plugin, std::uint32_t id)
	{
		Item it;
		it.plugin = plugin;
		it.id = id;
		return MakeUid(it);
	}

	void Apply()
	{
		std::lock_guard lk(g_lock);
		if (!g_token) {
			return;
		}
		auto* obj = g_token->As<RE::TESBoundObject>();
		if (!obj) {
			return;
		}
		const bool                                  master = Bridge::Cfg().autoToken;
		std::unordered_map<RE::FormID, RE::TESNPC*> want;  // every base NPC that should carry the token now
		for (auto& it : g_items) {
			std::string why;
			const auto  t = Targets(it, why);
			if (t.empty()) {
				it.status = why;
				continue;
			}
			if (master && it.on) {
				for (auto* n : t) {
					want[n->GetFormID()] = n;
				}
				it.status = it.kind == "race" ? std::format("token on ({} NPCs)", t.size()) : "token on";
			} else {
				it.status = master ? "off (your choice)" : "off (the switch is off)";
			}
		}
		int added = 0, removed = 0, there = 0, stripped = 0, failed = 0;
		for (const auto& [fid, npc] : want) {
			if (g_added.count(fid)) {
				continue;
			}
			if (CountIn(npc, obj) > 0) {
				++there;
			} else if (npc->AddObjectToContainer(obj, 1, npc)) {
				g_added.insert(fid);
				++added;
			} else {
				++failed;
			}
		}
		for (auto it = g_added.begin(); it != g_added.end();) {
			if (want.count(*it)) {
				++it;
				continue;
			}
			if (auto* npc = RE::TESForm::LookupByID<RE::TESNPC>(*it)) {
				npc->RemoveObjectFromContainer(obj, 1);
				stripped += StripLoaded(npc, obj);
			}
			++removed;
			it = g_added.erase(it);
		}
		SKSE::log::info("autotoken: {} entries, switch {}: token added to {} NPCs, taken away from {} (and off {} loaded character(s)), {} had it already{}", g_items.size(), master ? "on" : "off", added, removed, stripped, there,
			failed ? std::format(", {} could not be given it", failed) : std::string());
	}

	void Reload()
	{
		{
			std::lock_guard lk(g_lock);
			g_items.clear();
			LoadGenerated();
			LoadUser();
		}
		ApplyLater();
	}

	void Init(RE::TESForm* token)
	{
		g_token = token;
		if (!token) {
			SKSE::log::warn("autotoken: NFF's ignore token (1CFC8D) was not found: the token list does nothing");
		}
		{
			std::lock_guard lk(g_lock);
			g_items.clear();
			LoadGenerated();
			LoadUser();
		}
		Apply();
	}

	std::vector<Row> Rows()
	{
		std::lock_guard  lk(g_lock);
		std::vector<Row> out;
		for (const auto& it : g_items) {
			Row r;
			r.uid = it.uid;
			r.kind = it.kind;
			r.name = it.name.empty() ? it.edid : it.name;
			r.plugin = it.plugin;
			r.edid = it.edid;
			r.fromPlugin = it.fromPlugin;
			r.why = it.why;
			r.source = it.user ? "yours" : "list";
			r.status = it.status;
			r.id = it.id;
			r.on = it.on;
			r.user = it.user;
			out.push_back(std::move(r));
		}
		return out;
	}

	void SetOn(const std::string& uid, bool on)
	{
		{
			std::lock_guard lk(g_lock);
			for (auto& it : g_items) {
				if (it.uid == uid) {
					it.on = on;
				}
			}
			SaveUser();
		}
		ApplyLater();
	}

	void Remove(const std::string& uid)
	{
		{
			std::lock_guard lk(g_lock);
			// switch it off first so Apply takes the token away, then drop the row after that has run
			for (auto& it : g_items) {
				if (it.user && it.uid == uid) {
					it.on = false;
				}
			}
		}
		SKSE::GetTaskInterface()->AddTask([uid] {
			Apply();
			std::lock_guard lk(g_lock);
			std::erase_if(g_items, [&](const Item& i) { return i.user && i.uid == uid; });
			SaveUser();
		});
	}

	bool Add(const std::string& plugin, std::uint32_t id, const std::string& name, const std::string& why, bool reenable)
	{
		{
			std::lock_guard lk(g_lock);
			Item            it;
			it.plugin = plugin;
			it.id = id;
			it.uid = MakeUid(it);
			for (auto& o : g_items) {
				if (o.uid == it.uid) {
					if (!o.on && reenable) {
						o.on = true;  // switched off, and you pressed an add button: that means switch it back on (learning never does this)
						SaveUser();
						ApplyLater();
						return true;
					}
					return false;
				}
			}
			it.name = name;
			it.why = why;
			it.user = true;
			g_items.push_back(std::move(it));
			SaveUser();
		}
		ApplyLater();
		return true;
	}

	bool Learn(RE::Actor* a, const std::string& why)
	{
		const auto* npc = a ? a->GetActorBase() : nullptr;
		if (!npc) {
			return false;
		}
		const auto plugin = PluginOf(npc);
		const auto id = LocalId(npc);
		if (plugin.empty() || !id) {
			return false;
		}
		const std::string nm = npc->GetName() ? npc->GetName() : "";
		if (!Add(plugin, id, nm, "learned in game: " + why, false)) {
			return false;
		}
		SKSE::log::info("autotoken: learned {} [{}:{:06X}]: {}", nm, plugin, id, why);
		return true;
	}

	void NoteLook(RE::Actor* a)
	{
		const auto* npc = a && !a->IsPlayerRef() ? a->GetActorBase() : nullptr;
		if (!npc) {
			return;
		}
		Look l;
		l.name = npc->GetName() ? npc->GetName() : "?";
		l.plugin = PluginOf(npc);
		l.id = LocalId(npc);
		l.valid = !l.plugin.empty() && l.id;
		std::lock_guard lk(g_lock);
		const auto      uid = NpcUid(l.plugin, l.id);
		for (const auto& it : g_items) {
			l.listed |= it.uid == uid;
		}
		g_look = std::move(l);
	}

	Look LastLook()
	{
		std::lock_guard lk(g_lock);
		auto            l = g_look;
		if (l.valid) {
			l.listed = false;
			const auto uid = NpcUid(l.plugin, l.id);
			for (const auto& it : g_items) {
				l.listed |= it.uid == uid;
			}
		}
		return l;
	}
}
