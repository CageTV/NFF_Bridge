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
#include "Mcm.h"

#include "SKSEMenuFramework.h"

namespace Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		void __stdcall RenderOverview()
		{
			auto& cfg = Bridge::Cfg();
			SeparatorText("NFF Bridge");
			TextWrapped("Hands every follower of any other mod to Nether's Follower Framework, so you no longer import them by hand. An actor must stay a follower for the delay "
			            "below; people NFF already manages, animals, dragons and the ones on your exclude list are left alone.");
			if (!Bridge::NffLoaded()) {
				TextColored(ImVec4(1.0f, 0.55f, 0.45f, 1.0f), "Nether's Follower Framework (nwsFollowerFramework.esp) was not found: nothing is done.");
				return;
			}
			Spacing();
			bool changed = false;
			changed |= Checkbox("Import followers automatically", &cfg.enabled);
			changed |= Checkbox("Show NFF's message when someone joins", &cfg.notify);
			SetNextItemWidth(260.0f);
			changed |= SliderFloat("Seconds a follower must stay before it is imported", &cfg.delay, 1.0f, 15.0f, "%.0f");
			changed |= Checkbox("Ask NFF's \"apply recommended tweak settings?\" for each new follower", &cfg.importPrompt);
			changed |= Checkbox("Dry run (only write the log, import nobody)", &cfg.dryRun);
			changed |= Checkbox("Spot followers that run their own follower system (Recorder, Lucien, Anna's NPCs, Inigo ...)", &cfg.detectFrameworks);
			if (cfg.detectFrameworks) {
				bool leave = cfg.frameworkMode == "skip";
				if (Checkbox("   leave those alone (off = import them with NFF's recommended tweaks, without asking)", &leave)) {
					cfg.frameworkMode = leave ? "skip" : "safe";
					changed = true;
				}
				changed |= Checkbox("   put their Aggression / Assistance / Confidence / Morality back after the import", &cfg.restoreTraits);
			}
			if (changed) {
				Bridge::SaveConfig();
			}
			TextDisabled("Exclude list: edit excludePlugins / excludeNames in Data/SKSE/Plugins/NFFBridge/config.json. Switches here act at once.");
			Spacing();
			SeparatorText("Followers near you");
			const auto seen = Bridge::Snapshot();
			if (seen.empty()) {
				TextDisabled("No follower is near you.");
				return;
			}
			if (BeginTable("##f", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp)) {
				TableSetupColumn("Follower", ImGuiTableColumnFlags_WidthStretch, 2.0f);
				TableSetupColumn("Mod", ImGuiTableColumnFlags_WidthStretch, 2.0f);
				TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 4.0f);
				TableHeadersRow();
				for (const auto& s : seen) {
					TableNextRow();
					TableSetColumnIndex(0);
					TextUnformatted(s.name.c_str());
					TableSetColumnIndex(1);
					TextUnformatted(s.plugin.c_str());
					TableSetColumnIndex(2);
					TextUnformatted(s.state.c_str());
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
				SeparatorText("Ignore token for followers with their own system");
				TextWrapped("Followers such as Inigo, Lucien, Recorder or Auri run their own follower system and break when NFF takes them over. NFF leaves alone anyone who carries its "
				            "\"ignore token\" item. The NPCs on the list below get that token: it is added to the NPC's base inventory at every game start (never stored in your save) and is taken "
				            "away again when you switch the NPC or this whole option off. NFF's import dialogue and this mod's own watcher then skip them.");
				if (!Bridge::NffLoaded()) {
					TextColored(ImVec4(1.0f, 0.55f, 0.45f, 1.0f), "Nether's Follower Framework (nwsFollowerFramework.esp) was not found: nothing is done.");
					return;
				}
				Spacing();
				bool changed = false;
				if (Checkbox("Give the ignore token to the NPCs on the list", &cfg.autoToken)) {
					changed = true;
					SKSE::GetTaskInterface()->AddTask([] { AutoToken::Apply(); });
				}
				if (cfg.autoToken) {
					changed |= Checkbox("   learn new ones: a follower that runs its own system is added to your list when it is spotted (see the Overview page)", &cfg.autoLearn);
				}
				if (changed) {
					Bridge::SaveConfig();
				}
				TextDisabled("Lists: Data/SKSE/Plugins/NFFBridge/autotoken.json (made by the scanner, replaced on regeneration) and autotoken_user.json (yours, never overwritten).");

				Spacing();
				SeparatorText("Add an NPC");
				const auto rows = AutoToken::Rows();
				std::set<std::string> listed;
				for (const auto& r : rows) {
					listed.insert(r.uid);
				}
				const auto look = AutoToken::LastLook();
				if (look.valid && !look.listed) {
					const auto label = std::format("Add {} ({}) - the last NPC your crosshair was on", look.name, look.plugin);
					if (Button(label.c_str())) {
						AutoToken::Add(look.plugin, look.id, look.name, "added by you (crosshair)");
					}
				} else if (look.valid) {
					TextDisabled("%s is already on the list (the last NPC your crosshair was on).", look.name.c_str());
				} else {
					TextDisabled("Point your crosshair at an NPC, then open this page: the button to add that NPC shows up here.");
				}
				const auto seen = Bridge::Snapshot();
				bool       any = false;
				for (size_t i = 0; i < seen.size(); ++i) {
					const auto& f = seen[i];
					if (f.plugin.empty() || !f.localId || listed.count(AutoToken::NpcUid(f.plugin, f.localId))) {
						continue;
					}
					PushID(static_cast<int>(1000 + i));
					const auto label = std::format("Add {} ({}) - a follower near you", f.name, f.plugin);
					if (Button(label.c_str())) {
						AutoToken::Add(f.plugin, f.localId, f.name, "added by you (follower near you)");
					}
					PopID();
					any = true;
				}
				if (!any && !seen.empty()) {
					TextDisabled("Every follower near you is already on the list.");
				}
				static char plug[128] = "";
				static char fid[16] = "";
				static char nm[64] = "";
				static std::string msg;
				SetNextItemWidth(220.0f);
				InputTextWithHint("##plug", "plugin, e.g. Inigo.esp", plug, sizeof(plug));
				SameLine();
				SetNextItemWidth(110.0f);
				InputTextWithHint("##fid", "FormID, e.g. 000D62", fid, sizeof(fid));
				SameLine();
				SetNextItemWidth(160.0f);
				InputTextWithHint("##nm", "name (optional)", nm, sizeof(nm));
				SameLine();
				if (Button("Add by plugin + FormID")) {
					std::uint32_t id = 0;
					try {
						id = static_cast<std::uint32_t>(std::stoul(fid, nullptr, 16)) & 0xFFFFFF;
					} catch (...) {
					}
					if (!plug[0] || !id) {
						msg = "Type the plugin file name and the FormID (hex, without the load-order byte).";
					} else {
						msg = AutoToken::Add(plug, id, nm, "added by you (typed)") ? "Added." : "That NPC is already on the list.";
					}
				}
				if (!msg.empty()) {
					TextDisabled("%s", msg.c_str());
				}

				Spacing();
				SeparatorText("The list");
				if (Button("Read both files again")) {
					AutoToken::Reload();
				}
				if (rows.empty()) {
					TextDisabled("The list is empty. Make autotoken.json with tools/autotoken/scan_followers.py, or add NPCs above.");
					return;
				}
				int on = 0, loaded = 0;
				for (const auto& r : rows) {
					on += r.on;
					loaded += r.status.find("not loaded") == std::string::npos;
				}
				TextDisabled("%d entries, %d switched on, %d in plugins that are loaded.", static_cast<int>(rows.size()), on, loaded);
				if (BeginTable("##tok", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp)) {
					TableSetupColumn("On", ImGuiTableColumnFlags_WidthFixed, 40.0f);
					TableSetupColumn("NPC", ImGuiTableColumnFlags_WidthStretch, 2.0f);
					TableSetupColumn("Plugin", ImGuiTableColumnFlags_WidthStretch, 3.0f);
					TableSetupColumn("From", ImGuiTableColumnFlags_WidthStretch, 3.0f);
					TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 3.0f);
					TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 70.0f);
					TableHeadersRow();
					for (size_t i = 0; i < rows.size(); ++i) {
						const auto& r = rows[i];
						PushID(static_cast<int>(i));
						TableNextRow();
						TableSetColumnIndex(0);
						bool b = r.on;
						if (Checkbox("##on", &b)) {
							AutoToken::SetOn(r.uid, b);
						}
						TableSetColumnIndex(1);
						TextUnformatted((r.kind == "race" ? "Every " + (r.name.empty() ? r.edid : r.name) : r.name).c_str());
						TableSetColumnIndex(2);
						TextUnformatted((r.kind == "race" ? std::format("race {} : {}", r.plugin, r.id ? std::format("{:06X}", r.id) : r.edid) + (r.fromPlugin.empty() ? std::string() : "; only NPCs of " + r.fromPlugin) :
				                                                                       std::format("{} : {:06X}", r.plugin, r.id))
				                         .c_str());
						TableSetColumnIndex(3);
						TextUnformatted((r.source == "yours" ? "yours: " + r.why : r.why).c_str());
						TableSetColumnIndex(4);
						TextUnformatted(r.status.c_str());
						TableSetColumnIndex(5);
						if (r.user && SmallButton("remove")) {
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
