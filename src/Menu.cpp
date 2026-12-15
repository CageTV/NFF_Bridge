/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Menu.h"
#include "Bridge.h"
#include "AutoToken.h"
#include "HomeGuard.h"
#include "Mcm.h"
#include "Lang.h"

#include "SKSEMenuFramework.h"

namespace Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		// Every text the pages draw goes through Lang::T (a whole string) first: these are the ImGui calls of this file with the text translated.
		// Texts the plugin builds (states, reasons, table cells) go through Lang::P where they are drawn.
		std::string Fmt(const char* a_fmt, va_list a_args)
		{
			char buf[4096];
			std::vsnprintf(buf, sizeof(buf), a_fmt, a_args);
			return buf;
		}

		void LTextWrapped(const char* a_fmt, ...)
		{
			va_list args;
			va_start(args, a_fmt);
			const auto s = Fmt(Lang::T(a_fmt), args);
			va_end(args);
			ImGuiMCP::TextWrapped("%s", s.c_str());
		}

		void LTextDisabled(const char* a_fmt, ...)
		{
			va_list args;
			va_start(args, a_fmt);
			const auto s = Fmt(Lang::T(a_fmt), args);
			va_end(args);
			ImGuiMCP::TextDisabled("%s", s.c_str());
		}

		void LTextColored(const ImVec4 a_col, const char* a_fmt, ...)
		{
			va_list args;
			va_start(args, a_fmt);
			const auto s = Fmt(Lang::T(a_fmt), args);
			va_end(args);
			ImGuiMCP::TextColored(a_col, "%s", s.c_str());
		}

		void LSeparatorText(const char* a_label) { ImGuiMCP::SeparatorText(Lang::T(a_label)); }
		bool LButton(const char* a_label) { return ImGuiMCP::Button(Lang::T(a_label)); }
		bool LSmallButton(const char* a_label) { return ImGuiMCP::SmallButton(Lang::T(a_label)); }
		bool LCheckbox(const char* a_label, bool* a_v) { return ImGuiMCP::Checkbox(Lang::T(a_label), a_v); }
		bool LSliderFloat(const char* a_label, float* a_v, float a_min, float a_max, const char* a_fmt) { return ImGuiMCP::SliderFloat(Lang::T(a_label), a_v, a_min, a_max, a_fmt); }
		bool LInputTextWithHint(const char* a_label, const char* a_hint, char* a_buf, std::size_t a_size) { return ImGuiMCP::InputTextWithHint(a_label, Lang::T(a_hint), a_buf, a_size); }
		void LTableSetupColumn(const char* a_label, ImGuiTableColumnFlags a_flags, float a_weight) { ImGuiMCP::TableSetupColumn(Lang::T(a_label), a_flags, a_weight); }

		// a text with {} holes: the English text is the key, the translation keeps the holes in order
		template <class... Args>
		std::string LFormat(const char* a_english, const Args&... a_args)
		{
			return std::vformat(Lang::T(a_english), std::make_format_args(a_args...));
		}

		// the logo as a faint background of the Overview page, centred in the page (Data/Interface/NFFBridge/NFF_Logo.png, 770 x 1616);
		// drawn first, so the widgets that follow stay on top of it. Nothing is drawn when the file is missing.
		void Logo()
		{
			static ImTextureID tex = SKSEMenuFramework::LoadTexture("Data\\Interface\\NFFBridge\\NFF_Logo.png");
			if (!tex) {
				return;
			}
			constexpr float kAspect = 770.0f / 1616.0f;
			const ImVec2    pos = GetCursorScreenPos();
			const ImVec2    avail = GetContentRegionAvail();
			const float     areaH = std::max(avail.y, 200.0f);
			float           h = areaH * 0.96f;
			float           w = h * kAspect;
			if (w > avail.x) {
				w = avail.x;
				h = w / kAspect;
			}
			const float x = pos.x + (avail.x - w) * 0.5f;
			const float y = pos.y + (areaH - h) * 0.5f;
			ImDrawListManager::AddImage(GetWindowDrawList(), tex, ImVec2(x, y), ImVec2(x + w, y + h), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 70));
		}

		// the language picker, shown at the end of the Overview page
		void LanguagePicker()
		{
			auto&                    cfg = Bridge::Cfg();
			std::vector<std::string> codes{ "auto" }, labels{ std::string(Lang::T("Windows language")) + ": " };
			for (const auto& [code, name] : Lang::Available()) {
				codes.push_back(code);
				labels.push_back(name);
				if (code == Lang::Detected()) {
					labels[0] += name;
				}
			}
			int cur = 0;
			for (std::size_t i = 0; i < codes.size(); ++i) {
				cur = codes[i] == cfg.language ? static_cast<int>(i) : cur;
			}
			std::vector<const char*> items;
			for (const auto& l : labels) {
				items.push_back(l.c_str());
			}
			SetNextItemWidth(260.0f);
			if (ImGuiMCP::Combo(Lang::T("Language"), &cur, items.data(), static_cast<int>(items.size()))) {
				cfg.language = codes[static_cast<std::size_t>(cur)];
				Bridge::SaveConfig();
			}
			if (const auto font = Lang::FontNeeded(); !font.empty()) {
				ImGuiMCP::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "%s",
					("This language needs a font: set " + font + " = true in Data/SKSE/Plugins/SKSEMenuFramework.ini (section [Fonts]) and restart the game. Until then the pages stay in English.").c_str());
			}
		}

		void __stdcall RenderOverview()
		{
			auto& cfg = Bridge::Cfg();
			Lang::Ensure(cfg.language);
			Logo();
			LSeparatorText("NFF Bridge");
			LTextWrapped("Hands every follower of any other mod to Nether's Follower Framework, so you no longer import them by hand. An actor must stay a follower for the delay "
			            "below; people NFF already manages, animals, dragons and the ones on your exclude list are left alone.");
			if (!Bridge::NffLoaded()) {
				LTextColored(ImVec4(1.0f, 0.55f, 0.45f, 1.0f), "Nether's Follower Framework (nwsFollowerFramework.esp) was not found: nothing is done.");
				return;
			}
			Spacing();
			bool changed = false;
			changed |= LCheckbox("Import followers automatically", &cfg.enabled);
			changed |= LCheckbox("Show NFF's message when someone joins", &cfg.notify);
			SetNextItemWidth(260.0f);
			changed |= LSliderFloat("Seconds a follower must stay before it is imported", &cfg.delay, 1.0f, 15.0f, "%.0f");
			changed |= LCheckbox("Ask NFF's \"apply recommended tweak settings?\" for each new follower", &cfg.importPrompt);
			changed |= LCheckbox("Dry run (only write the log, import nobody)", &cfg.dryRun);
			changed |= LCheckbox("Spot followers that run their own follower system (Recorder, Lucien, Anna's NPCs, Inigo ...)", &cfg.detectFrameworks);
			if (cfg.detectFrameworks) {
				bool leave = cfg.frameworkMode == "skip";
				if (LCheckbox("   leave those alone (off = import them with NFF's recommended tweaks, without asking)", &leave)) {
					cfg.frameworkMode = leave ? "skip" : "safe";
					changed = true;
				}
				changed |= LCheckbox("   put their Aggression / Assistance / Confidence / Morality back after the import", &cfg.restoreTraits);
			}
			Spacing();
			LSeparatorText("Homes: My Home Is Your Home and NFF");
			if (!HomeGuard::Ready()) {
				LTextDisabled("%s", Lang::T(HomeGuard::Status().c_str()));
			} else {
				LTextWrapped("Both mods send a dismissed follower home with a package of their own. A follower that has an NFF home base AND a My Home Is Your Home home gets two competing packages. "
				            "With this on, one of the two homes is removed through that mod's own function.");
				changed |= LCheckbox("Keep only one home per follower", &cfg.homeGuard);
				if (cfg.homeGuard) {
					const char* items[] = { Lang::T("The home that was set last"), Lang::T("NFF's home base"), Lang::T("My Home Is Your Home's home") };
					const char* codes[] = { "newest", "nff", "mhyh" };
					int         cur = cfg.homePreference == "nff" ? 1 : cfg.homePreference == "mhyh" ? 2 : 0;
					SetNextItemWidth(320.0f);
					if (ImGuiMCP::Combo(Lang::T("Home that stays"), &cur, items, 3)) {
						cfg.homePreference = codes[cur];
						changed = true;
					}
					LTextDisabled("%s", Lang::P(HomeGuard::Status()).c_str());
				}
			}
			if (changed) {
				Bridge::SaveConfig();
			}
			LTextDisabled("Exclude list: edit excludePlugins / excludeNames in Data/SKSE/Plugins/NFFBridge/config.json. Switches here act at once.");
			Spacing();
			LanguagePicker();
			Spacing();
			LSeparatorText("Followers near you");
			const auto seen = Bridge::Snapshot();
			if (seen.empty()) {
				LTextDisabled("No follower is near you.");
				return;
			}
			if (BeginTable("##f", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp)) {
				LTableSetupColumn("Follower", ImGuiTableColumnFlags_WidthStretch, 2.0f);
				LTableSetupColumn("Mod", ImGuiTableColumnFlags_WidthStretch, 2.0f);
				LTableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 4.0f);
				TableHeadersRow();
				for (const auto& s : seen) {
					TableNextRow();
					TableSetColumnIndex(0);
					TextUnformatted(s.name.c_str());
					TableSetColumnIndex(1);
					TextUnformatted(s.plugin.c_str());
					TableSetColumnIndex(2);
					TextUnformatted(Lang::P(s.state).c_str());
				}
				EndTable();
			}
		}

			std::string Low(std::string t)
			{
				std::transform(t.begin(), t.end(), t.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				return t;
			}

			void __stdcall RenderAutoToken()
			{
				auto& cfg = Bridge::Cfg();
				Lang::Ensure(cfg.language);
				LSeparatorText("Ignore token for followers with their own system");
				LTextWrapped("Followers such as Inigo, Lucien, Recorder or Auri run their own follower system and break when NFF takes them over. NFF leaves alone anyone who carries its "
				            "\"ignore token\" item. The NPCs on the list below get that token: it is added to the NPC's base inventory at every game start (never stored in your save) and is taken "
				            "away again when you switch the NPC or this whole option off. NFF's import dialogue and this mod's own watcher then skip them.");
				if (!Bridge::NffLoaded()) {
					LTextColored(ImVec4(1.0f, 0.55f, 0.45f, 1.0f), "Nether's Follower Framework (nwsFollowerFramework.esp) was not found: nothing is done.");
					return;
				}
				Spacing();
				bool changed = false;
				if (LCheckbox("Give the ignore token to the NPCs on the list", &cfg.autoToken)) {
					changed = true;
					SKSE::GetTaskInterface()->AddTask([] { AutoToken::Apply(); });
				}
				if (cfg.autoToken) {
					changed |= LCheckbox("   learn new ones: a follower that runs its own system is added to your list when it is spotted (see the Overview page)", &cfg.autoLearn);
				}
				if (changed) {
					Bridge::SaveConfig();
				}
				LTextDisabled("Lists: Data/SKSE/Plugins/NFFBridge/autotoken.json (made by the scanner, replaced on regeneration) and autotoken_user.json (yours, never overwritten).");

				Spacing();
				LSeparatorText("Add an NPC");
				const auto rows = AutoToken::Rows();
				std::set<std::string> listed;
				for (const auto& r : rows) {
					listed.insert(r.uid);
				}
				const auto look = AutoToken::LastLook();
				if (look.valid && !look.listed) {
					const auto label = LFormat("Add {} ({}) - the last NPC your crosshair was on", look.name, look.plugin);
					if (LButton(label.c_str())) {
						AutoToken::Add(look.plugin, look.id, look.name, "added by you (crosshair)");
					}
				} else if (look.valid) {
					LTextDisabled("%s is already on the list (the last NPC your crosshair was on).", look.name.c_str());
				} else {
					LTextDisabled("Point your crosshair at an NPC, then open this page: the button to add that NPC shows up here.");
				}
				const auto seen = Bridge::Snapshot();
				bool       any = false;
				for (size_t i = 0; i < seen.size(); ++i) {
					const auto& f = seen[i];
					if (f.plugin.empty() || !f.localId || listed.count(AutoToken::NpcUid(f.plugin, f.localId))) {
						continue;
					}
					PushID(static_cast<int>(1000 + i));
					const auto label = LFormat("Add {} ({}) - a follower near you", f.name, f.plugin);
					if (LButton(label.c_str())) {
						AutoToken::Add(f.plugin, f.localId, f.name, "added by you (follower near you)");
					}
					PopID();
					any = true;
				}
				if (!any && !seen.empty()) {
					LTextDisabled("Every follower near you is already on the list.");
				}
				static char plug[128] = "";
				static char fid[16] = "";
				static char nm[64] = "";
				static std::string msg;
				SetNextItemWidth(220.0f);
				LInputTextWithHint("##plug", "plugin, e.g. Inigo.esp", plug, sizeof(plug));
				SameLine();
				SetNextItemWidth(110.0f);
				LInputTextWithHint("##fid", "FormID, e.g. 000D62", fid, sizeof(fid));
				SameLine();
				SetNextItemWidth(160.0f);
				LInputTextWithHint("##nm", "name (optional)", nm, sizeof(nm));
				SameLine();
				if (LButton("Add by plugin + FormID")) {
					std::uint32_t id = 0;
					try {
						id = static_cast<std::uint32_t>(std::stoul(fid, nullptr, 16)) & 0xFFFFFF;
					} catch (...) {
					}
					if (!plug[0] || !id) {
						msg = Lang::T("Type the plugin file name and the FormID (hex, without the load-order byte).");
					} else {
						msg = AutoToken::Add(plug, id, nm, "added by you (typed)") ? Lang::T("Added.") : Lang::T("That NPC is already on the list.");
					}
				}
				if (!msg.empty()) {
					ImGuiMCP::TextDisabled("%s", msg.c_str());
				}

				Spacing();
				LSeparatorText("The list");
				if (LButton("Read both files again")) {
					AutoToken::Reload();
				}
				if (rows.empty()) {
					LTextDisabled("The list is empty. Make autotoken.json with tools/autotoken/scan_followers.py, or add NPCs above.");
					return;
				}
				int on = 0, loaded = 0;
				for (const auto& r : rows) {
					on += r.on;
					loaded += r.status.find("not loaded") == std::string::npos;
				}
				LTextDisabled("%d entries, %d switched on, %d in plugins that are loaded.", static_cast<int>(rows.size()), on, loaded);
				if (BeginTable("##tok", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp)) {
					LTableSetupColumn("On", ImGuiTableColumnFlags_WidthFixed, 40.0f);
					LTableSetupColumn("NPC", ImGuiTableColumnFlags_WidthStretch, 2.0f);
					LTableSetupColumn("Plugin", ImGuiTableColumnFlags_WidthStretch, 3.0f);
					LTableSetupColumn("From", ImGuiTableColumnFlags_WidthStretch, 3.0f);
					LTableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 3.0f);
					LTableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 70.0f);
					TableHeadersRow();
					for (size_t i = 0; i < rows.size(); ++i) {
						const auto& r = rows[i];
						PushID(static_cast<int>(i));
						TableNextRow();
						TableSetColumnIndex(0);
						bool b = r.on;
						if (LCheckbox("##on", &b)) {
							AutoToken::SetOn(r.uid, b);
						}
						TableSetColumnIndex(1);
						TextUnformatted((r.kind == "race" ? std::string(Lang::T("Every ")) + (r.name.empty() ? r.edid : r.name) : r.name).c_str());
						TableSetColumnIndex(2);
						TextUnformatted((r.kind == "race" ? std::string(Lang::T("race ")) + std::format("{} : {}", r.plugin, r.id ? std::format("{:06X}", r.id) : r.edid) + (r.fromPlugin.empty() ? std::string() : std::string(Lang::T("; only NPCs of ")) + r.fromPlugin) :
				                                                                       std::format("{} : {:06X}", r.plugin, r.id))
				                         .c_str());
						TableSetColumnIndex(3);
						TextUnformatted((r.source == "yours" ? std::string(Lang::T("yours: ")) + Lang::P(r.why) : Lang::P(r.why)).c_str());
						TableSetColumnIndex(4);
						TextUnformatted(Lang::P(r.status).c_str());
						TableSetColumnIndex(5);
						if (r.user && LSmallButton("remove")) {
							AutoToken::Remove(r.uid);
						}
						PopID();
					}
					EndTable();
				}
			}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			SKSE::log::info("SKSE Menu Framework is not installed: the page is not available");
			return;
		}
		SKSEMenuFramework::SetSection("NFF Bridge");
		SKSEMenuFramework::AddSectionItem("Overview", RenderOverview);
		SKSEMenuFramework::AddSectionItem("Ignore token", RenderAutoToken);
		Mcm::Load();
		Mcm::RegisterPages();
		SKSE::log::info("Registered with SKSE Menu Framework {}", SKSEMenuFramework::GetMenuFrameworkVersion());
	}
}
