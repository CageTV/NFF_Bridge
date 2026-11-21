/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Mcm.h"

#include <nlohmann/json.hpp>

#include "SKSEMenuFramework.h"

#undef GetObject  // the Windows macro hides the Papyrus Variable::GetObject

namespace Mcm
{
	namespace
	{
		using namespace ImGuiMCP;

		constexpr auto kNff = "nwsFollowerFramework.esp";

		struct Option
		{
			std::string id, type, header, label, labelExpr, objName, propName, kind, format, expr;
			bool        conditional{ false };
			std::string shown;  // the value as text, refreshed from the game thread
		};
		struct Page
		{
			std::string         name;
			std::vector<Option> options;
		};

		std::vector<Page>                           g_pages;
		std::unordered_map<std::string, std::string> g_text;  // $FF_... -> text
		std::mutex                                  g_lock;
		std::atomic<long long>                      g_viewed{ 0 };  // tick of the last render
		std::atomic<int>                            g_ticks{ 0 };
		bool                                        g_loaded = false;

		struct ObjRef
		{
			RE::FormID  quest;
			const char* script;
		};
		// the script objects the MCM reads from (quest + script attached to it)
		const std::unordered_map<std::string, ObjRef> kObjects = {
			{ "controlScript", { 0x00434F, "nwsFollowerControllerScript" } },
			{ "varScript", { 0x23CBC0, "nwsFollowerVariableScript" } },
			{ "boxScript", { 0x179283, "nwsFollowerSandboxScript" } },
		};

		std::string Narrow(const std::wstring& w)
		{
			if (w.empty()) {
				return {};
			}
			const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
			std::string s(n, '\0');
			WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
			return s;
		}

		void LoadTranslation()
		{
			// the user's own NFF translation (english; the game language file when present is not needed for a first stage)
			std::ifstream in("Data/Interface/Translations/nwsFollowerFramework_english.txt", std::ios::binary);
			if (!in) {
				SKSE::log::warn("NFF's english translation file was not found: labels show their keys");
				return;
			}
			std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
			if (raw.size() < 4 || static_cast<unsigned char>(raw[0]) != 0xFF || static_cast<unsigned char>(raw[1]) != 0xFE) {
				return;
			}
			std::wstring w(reinterpret_cast<const wchar_t*>(raw.data() + 2), (raw.size() - 2) / 2);
			const auto   text = Narrow(w);
			std::istringstream ss(text);
			std::string        line;
			while (std::getline(ss, line)) {
				if (!line.empty() && line.back() == '\r') {
					line.pop_back();
				}
				const auto tab = line.find('\t');
				if (line.size() > 1 && line[0] == '$' && tab != std::string::npos) {
					g_text[line.substr(0, tab)] = line.substr(tab + 1);
				}
			}
			SKSE::log::info("NFF labels loaded: {}", g_text.size());
		}

		std::string Label(const Option& o)
		{
			if (o.label.empty()) {
				return o.labelExpr.empty() ? "?" : "(depends on the game: " + o.labelExpr + ")";
			}
			if (o.label[0] == '$') {
				const auto it = g_text.find(o.label);
				return it == g_text.end() ? o.label : it->second;
			}
			return o.label;
		}

		std::string Header(const std::string& h)
		{
			if (!h.empty() && h[0] == '$') {
				const auto it = g_text.find(h);
				return it == g_text.end() ? h : it->second;
			}
			return h;
		}

		std::string Num(float v, int decimals)
		{
			return std::format("{:.{}f}", v, decimals);
		}

		// "{1} seconds" -> "2.5 seconds"
		std::string Format(const std::string& fmt, float v)
		{
			const auto open = fmt.find('{');
			const auto close = fmt.find('}');
			if (open == std::string::npos || close == std::string::npos || close < open) {
				return Num(v, 1);
			}
			const int decimals = std::clamp(std::atoi(fmt.substr(open + 1, close - open - 1).c_str()), 0, 4);
			return fmt.substr(0, open) + Num(v, decimals) + fmt.substr(close + 1);
		}

		// game thread: one value as text
		std::string ReadValue(const Option& o)
		{
			if (o.kind == "complex") {
				return "(NFF computes this one)";
			}
			const auto it = kObjects.find(o.objName);
			if (it == kObjects.end()) {
				return "(object not known)";
			}
			auto* dh = RE::TESDataHandler::GetSingleton();
			auto* quest = dh ? dh->LookupForm<RE::TESQuest>(it->second.quest, kNff) : nullptr;
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			auto* policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
			if (!quest || !policy) {
				return "(not ready)";
			}
			const auto                                handle = policy->GetHandleForObject(static_cast<std::uint32_t>(quest->GetFormType()), quest);
			RE::BSTSmartPointer<RE::BSScript::Object> obj;
			if (!vm->FindBoundObject(handle, it->second.script, obj) || !obj) {
				return "(script not found)";
			}
			auto* var = obj->GetProperty(o.propName);
			if (!var) {
				return "(property not found)";
			}
			float v = 0.0f;
			if (o.kind == "global") {
				if (!var->IsObject()) {
					return "(not a form)";
				}
				const auto holder = var->GetObject();
				if (!holder) {
					return "(none)";
				}
				auto* form = policy->GetObjectForHandle(RE::FormType::Global, holder->GetHandle());
				auto* glob = form ? form->As<RE::TESGlobal>() : nullptr;
				if (!glob) {
					return "(global not found)";
				}
				v = glob->value;
			} else if (var->IsBool()) {
				v = var->GetBool() ? 1.0f : 0.0f;
			} else if (var->IsInt()) {
				v = static_cast<float>(var->GetSInt());
			} else if (var->IsFloat()) {
				v = var->GetFloat();
			} else {
				return "(other type)";
			}
			if (o.type == "toggle") {
				return v != 0.0f ? "On" : "Off";
			}
			if (o.type == "slider") {
				return Format(o.format, v);
			}
			if (o.type == "keymap") {
				return v <= 0.0f ? "not set" : "key " + std::to_string(static_cast<int>(v));
			}
			return Num(v, 2);
		}

		void RenderPage(std::size_t a_page)
		{
			g_viewed = g_ticks.load();
			if (a_page >= g_pages.size()) {
				return;
			}
			TextWrapped("Read-only mirror of NFF's own menu page (stage 0): the values are read from NFF itself. Change them in NFF's SkyUI menu for now.");
			std::lock_guard lk(g_lock);
			if (BeginTable("##opts", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp, ImVec2(0.0f, std::max(200.0f, GetContentRegionAvail().y - 10.0f)))) {
				TableSetupScrollFreeze(0, 1);
				TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthStretch, 4.0f);
				TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 2.0f);
				TableHeadersRow();
				std::string lastHeader = "\x01";
				for (const auto& o : g_pages[a_page].options) {
					if (o.header != lastHeader) {
						lastHeader = o.header;
						TableNextRow();
						TableSetColumnIndex(0);
						TextColored(ImVec4(0.64f, 0.65f, 0.96f, 1.0f), "%s", Header(o.header).c_str());
					}
					TableNextRow();
					TableSetColumnIndex(0);
					TextUnformatted(Label(o).c_str());
					TableSetColumnIndex(1);
					TextUnformatted(o.shown.empty() ? "..." : o.shown.c_str());
				}
				EndTable();
			}
		}

		void __stdcall Page0() { RenderPage(0); }
		void __stdcall Page1() { RenderPage(1); }
		void __stdcall Page2() { RenderPage(2); }
		void __stdcall Page3() { RenderPage(3); }
	}

	bool Available() { return g_loaded; }

	void Load()
	{
		std::ifstream in("Data/SKSE/Plugins/NFFBridge/mcm_table.json");
		if (!in) {
			SKSE::log::info("no mcm_table.json: NFF's pages are not mirrored");
			return;
		}
		const auto j = nlohmann::json::parse(in, nullptr, false, true);
		if (j.is_discarded() || !j.contains("pages")) {
			SKSE::log::error("mcm_table.json is not valid");
			return;
		}
		static const std::pair<const char*, const char*> kOrder[] = { { "Activity", "Activity" }, { "Gameplay", "Gameplay" }, { "Quest", "Interaction" }, { "System", "System" } };
		for (const auto& [key, title] : kOrder) {
			Page p;
			p.name = title;
			if (j["pages"].contains(key)) {
				for (const auto& e : j["pages"][key]) {
					Option o;
					o.id = e.value("id", std::string());
					o.type = e.value("type", std::string());
					o.header = e.value("header", std::string());
					o.label = e["label"].is_string() ? e["label"].get<std::string>() : std::string();
					o.labelExpr = e["labelExpr"].is_string() ? e["labelExpr"].get<std::string>() : std::string();
					o.conditional = e.value("conditional", false);
					o.format = e.value("format", std::string());
					if (e.contains("value")) {
						o.kind = e["value"].value("kind", std::string());
						o.objName = e["value"].value("object", std::string());
						o.propName = e["value"].value("name", std::string());
						o.expr = e["value"].value("expr", std::string());
					}
					p.options.push_back(std::move(o));
				}
			}
			g_pages.push_back(std::move(p));
		}
		LoadTranslation();
		g_loaded = true;
		SKSE::log::info("NFF pages mirrored: {} pages", g_pages.size());
	}

	void Refresh()
	{
		++g_ticks;
		if (!g_loaded || g_ticks.load() - g_viewed.load() > 3) {
			return;  // nobody is looking
		}
		for (std::size_t i = 0; i < g_pages.size(); ++i) {
			for (auto& o : g_pages[i].options) {
				auto text = ReadValue(o);
				std::lock_guard lk(g_lock);
				o.shown = std::move(text);
			}
		}
	}

	void RegisterPages()
	{
		if (!g_loaded) {
			return;
		}
		SKSEMenuFramework::AddSectionItem("NFF: Activity", Page0);
		SKSEMenuFramework::AddSectionItem("NFF: Gameplay", Page1);
		SKSEMenuFramework::AddSectionItem("NFF: Interaction", Page2);
		SKSEMenuFramework::AddSectionItem("NFF: System", Page3);
	}
}
