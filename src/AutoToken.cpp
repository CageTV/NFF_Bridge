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
			std::string   plugin, edid, name, why, tier;
			std::uint32_t id{ 0 };
			bool          user{ false };
			bool          on{ true };
			std::string   status;
		};

		std::mutex                    g_lock;
		std::vector<Item>             g_items;
		RE::TESForm*                  g_token{ nullptr };
		std::unordered_set<RE::FormID> g_added;  // base NPCs that got the token from us (and so lose it when switched off)
		Look                          g_look;

		std::string Lower(std::string s)
		{
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return s;
		}
		std::filesystem::path Dir() { return std::filesystem::path("Data/SKSE/Plugins/NFFBridge"); }

		bool Same(const Item& i, const std::string& plugin, std::uint32_t id) { return i.id == id && Lower(i.plugin) == Lower(plugin); }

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

		// the NPC a list entry points at, and why not if it does not
		RE::TESNPC* Resolve(const Item& it, std::string& why)
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			const auto* mod = dh ? dh->LookupModByName(it.plugin) : nullptr;
			if (!mod) {
				why = "plugin not loaded";
				return nullptr;
			}
			const std::uint32_t local = mod->IsLight() ? (it.id & 0xFFF) : it.id;
			auto*               npc = dh->LookupForm<RE::TESNPC>(local, it.plugin);
			if (!npc) {
				why = "no NPC with that id in the plugin";
			}
			return npc;
		}

		void LoadGenerated()
		{
			std::ifstream in(Dir() / "autotoken.json");
			if (!in) {
				SKSE::log::info("autotoken: no autotoken.json (run tools/autotoken/scan_followers.py to make one); only your own list is used");
				return;
			}
			const auto j = json::parse(in, nullptr, false, true);
			if (j.is_discarded() || !j.contains("entries")) {
				SKSE::log::error("autotoken: autotoken.json is not valid: ignored");
				return;
			}
			for (const auto& e : j["entries"]) {
				Item it;
				it.plugin = e.value("plugin", std::string());
				it.id = ParseId(e.value("id", json("0")));
				it.edid = e.value("edid", std::string());
				it.name = e.value("name", std::string());
				it.why = e.value("why", std::string());
				it.tier = e.value("tier", std::string());
				if (!it.plugin.empty() && it.id) {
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
			for (const auto& e : j.value("off", json::array())) {
				const auto plugin = e.value("plugin", std::string());
				const auto id = ParseId(e.value("id", json("0")));
				for (auto& it : g_items) {
					if (!it.user && Same(it, plugin, id)) {
						it.on = false;
					}
				}
			}
			for (const auto& e : j.value("add", json::array())) {
				Item it;
				it.plugin = e.value("plugin", std::string());
				it.id = ParseId(e.value("id", json("0")));
				it.edid = e.value("edid", std::string());
				it.name = e.value("name", std::string());
				it.why = e.value("why", std::string("added by you"));
				it.on = e.value("enabled", true);
				it.user = true;
				if (it.plugin.empty() || !it.id) {
					continue;
				}
				bool dup = false;
				for (const auto& o : g_items) {
					dup |= Same(o, it.plugin, it.id);
				}
				if (!dup) {
					g_items.push_back(std::move(it));
				}
			}
		}

		void SaveUser()  // caller holds g_lock
		{
			json j;
			j["format"] = 1;
			j["_note"] = "Yours. add = NPCs you gave the token (enabled false = parked); off = entries of autotoken.json you switched off. id is the local FormID in hex (without the load-order byte).";
			auto add = json::array();
			auto off = json::array();
			for (const auto& it : g_items) {
				if (it.user) {
					add.push_back({ { "plugin", it.plugin }, { "id", std::format("{:06X}", it.id) }, { "edid", it.edid }, { "name", it.name }, { "why", it.why }, { "enabled", it.on } });
				} else if (!it.on) {
					off.push_back({ { "plugin", it.plugin }, { "id", std::format("{:06X}", it.id) }, { "name", it.name } });
				}
			}
			j["add"] = add;
			j["off"] = off;
			std::error_code ec;
			std::filesystem::create_directories(Dir(), ec);
			std::ofstream out(Dir() / "autotoken_user.json");
			out << j.dump(2);
		}

		// A character that is already loaded keeps its own copy of the token: taking it off the base NPC does not reach it until the next start.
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

		void ApplyLater() { SKSE::GetTaskInterface()->AddTask([] { Apply(); }); }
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
		const bool master = Bridge::Cfg().autoToken;
		int        added = 0, removed = 0, there = 0, stripped = 0;
		for (auto& it : g_items) {
			std::string why;
			auto*       npc = Resolve(it, why);
			if (!npc) {
				it.status = why;
				continue;
			}
			const auto fid = npc->GetFormID();
			const bool ours = g_added.count(fid) > 0;
			if (master && it.on) {
				if (ours) {
					it.status = "token on";
				} else if (npc->GetObjectCount(obj) > 0) {
					it.status = "token on (it had one already)";
					++there;
				} else if (npc->AddObjectToContainer(obj, 1, npc)) {
					g_added.insert(fid);
					it.status = "token on";
					++added;
				} else {
					it.status = "could not add the token";
				}
			} else {
				if (ours) {
					npc->RemoveObjectFromContainer(obj, 1);
					stripped += StripLoaded(npc, obj);
					g_added.erase(fid);
					++removed;
				}
				it.status = master ? "off (your choice)" : "off (the switch is off)";
			}
		}
		SKSE::log::info("autotoken: {} entries, switch {}: token added to {}, taken away from {} (and off {} loaded character(s)), {} had it already", g_items.size(), master ? "on" : "off", added, removed, stripped, there);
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
			r.name = it.name.empty() ? it.edid : it.name;
			r.plugin = it.plugin;
			r.edid = it.edid;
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

	void SetOn(const std::string& plugin, std::uint32_t id, bool on)
	{
		{
			std::lock_guard lk(g_lock);
			for (auto& it : g_items) {
				if (Same(it, plugin, id)) {
					it.on = on;
				}
			}
			SaveUser();
		}
		ApplyLater();
	}

	void Remove(const std::string& plugin, std::uint32_t id)
	{
		{
			std::lock_guard lk(g_lock);
			// switch it off first so Apply takes the token away, then drop the row after that has run
			for (auto& it : g_items) {
				if (it.user && Same(it, plugin, id)) {
					it.on = false;
				}
			}
		}
		SKSE::GetTaskInterface()->AddTask([plugin, id] {
			Apply();
			std::lock_guard lk(g_lock);
			std::erase_if(g_items, [&](const Item& i) { return i.user && Same(i, plugin, id); });
			SaveUser();
		});
	}

	bool Add(const std::string& plugin, std::uint32_t id, const std::string& name, const std::string& why, bool reenable)
	{
		{
			std::lock_guard lk(g_lock);
			for (auto& o : g_items) {
				if (Same(o, plugin, id)) {
					if (!o.on && reenable) {
						o.on = true;  // switched off, and you pressed an add button: that means switch it back on (learning never does this)
						SaveUser();
						ApplyLater();
						return true;
					}
					return false;
				}
			}
			Item it;
			it.plugin = plugin;
			it.id = id;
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
		for (const auto& it : g_items) {
			l.listed |= Same(it, l.plugin, l.id);
		}
		g_look = std::move(l);
	}

	Look LastLook()
	{
		std::lock_guard lk(g_lock);
		auto            l = g_look;
		if (l.valid) {
			l.listed = false;
			for (const auto& it : g_items) {
				l.listed |= Same(it, l.plugin, l.id);
			}
		}
		return l;
	}
}
