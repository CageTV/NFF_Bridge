/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Menu.h"
#include "Bridge.h"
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
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			SKSE::log::info("SKSE Menu Framework is not installed: the page is not available");
			return;
		}
		SKSEMenuFramework::SetSection("NFF Bridge");
		SKSEMenuFramework::AddSectionItem("Overview", RenderOverview);
		Mcm::Load();
		Mcm::RegisterPages();
		SKSE::log::info("Registered with SKSE Menu Framework {}", SKSEMenuFramework::GetMenuFrameworkVersion());
	}
}
