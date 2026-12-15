# NFF Bridge

An SKSE plugin for Skyrim that works with [Nether's Follower Framework](https://www.nexusmods.com/skyrimspecialedition/mods/55653) (NFF). Version 1.0.4.

It does four things:

1. **Auto-import.** Every follower of another mod is handed to NFF's own import after a short delay, so you no longer import them by hand. Animals, dragons, people NFF already manages and anyone on your exclude list are left alone.
2. **Followers that run their own system.** Some follower mods (Recorder, Lucien, Inigo, Anna's NPCs and others) have their own follow, recruit and combat scripts and clash with NFF. NFF Bridge can import them in a *safe* way (NFF's recommended tweaks without asking, their own Aggression / Assistance / Confidence / Morality put back), or leave them alone completely with NFF's *ignore token*.
3. **A menu.** Pages in the SKSE Menu Framework: the switches, the followers near you, the ignore token list, and a mirror of NFF's four global MCM pages.
4. **One home per follower** (optional, off by default). If you use [My Home Is Your Home](https://www.nexusmods.com/skyrimspecialedition/mods/7096) (MHYH) together with NFF, a follower can end up with an NFF Home Base and an MHYH home at once. NFF Bridge keeps one of them. See *My Home Is Your Home* below.

## Requirements

- [Nether's Follower Framework](https://www.nexusmods.com/skyrimspecialedition/mods/55653). Tested with NFF 2.8.6b. NFF Bridge looks NFF's records up by their FormIDs, so another NFF version may not start the watcher (the log says so).
- [SKSE](https://skse.silverlock.org/) and the [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444).
- Optional: the [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352). It gives you the menu pages. Without it the mod still works, with the settings in `config.json`.

## Install

Install with your mod manager. The installer asks which game version you have:

- **New:** Skyrim SE/AE 1.6.1170 and newer, including 1.7.x. This is the build that was tested.
- **Older:** Skyrim VR and SE/AE 1.6.1130 and older. This build has **not** been tested on Skyrim VR, and the menu pages need the SKSE Menu Framework, which may not work there.

## Settings

Open the SKSE Menu Framework menu, section **NFF Bridge**. Changes act at once and are saved to `Data/SKSE/Plugins/NFFBridge/config.json`.

| Setting | Default | |
|---|---|---|
| Import followers automatically | on | Off = NFF Bridge does nothing but show the pages. |
| Show NFF's message when someone joins | on | Off = silent import. |
| Seconds a follower must stay before it is imported | 3 | 1 to 15. Recruit scripts set the faction before the actor is ready. |
| Ask NFF's "apply recommended tweak settings?" | off | Off = NFF applies them silently. |
| Dry run | off | Writes the log, imports nobody. |
| Spot followers that run their own system | on | See below. |
| Leave those alone | off | Off = import them safely; on = never import them. |
| Put their four traits back after the import | on | |

Config-only settings: `excludePlugins` and `excludeNames` (never import), `frameworkPlugins` (plugins known to run their own system; default Recorder, Lucien, Anna's NPCs, Inigo), `frameworkMode` (`safe`, `skip` or `full`).

NFF Bridge only imports teammates it finds near you. It leaves alone: the player, the dead, animals and creatures, dragons, anyone NFF already manages or has on its no-import lists, and anyone carrying NFF's ignore token.

### Followers that run their own system

An actor counts as one when its plugin is on `frameworkPlugins`, or when it fills an alias whose quest or alias name speaks of a follower, companion or hireling, **and** that quest comes from the same plugin that defines the actor. In `safe` mode they are imported with NFF's recommended tweaks, and 8 and 25 seconds later the four traits are put back (NFF's tweak step otherwise overwrites them). The log lines start with `compat:`.

## Language

The menu pages follow the language of Windows when a file for it is installed, or the language you pick in the **Language** box at the bottom of the Overview page (saved as `language` in `config.json`). Included: German, French, Spanish, Italian, Polish, Russian, Czech, Japanese and Chinese, as an optional "Menu language" step of the installer (or copy the files into `Data/SKSE/Plugins/NFFBridge/lang/`). The translations are machine-made; corrections are welcome. A missing text stays English. The four **NFF:** pages read NFF's own label files (`Data/Interface/Translations/nwsFollowerFramework_<language>.txt`, which NFF ships for German, French, Spanish, Italian, Polish, Russian, Czech and Japanese), so their labels follow the same language; for Chinese they stay English. The names in the left-hand list of the menu stay English.

To add a language or correct one: copy `lang/_template.json` to `lang/<code>.json` (any code, for example `pt`), set `name`, and fill in `strings` (whole texts) and `phrases` (parts of the status texts). Japanese, Chinese, Korean and Russian need the matching font switched on in `Data/SKSE/Plugins/SKSEMenuFramework.ini`, section `[Fonts]` (`EnableJapanese`, `EnableChinese`, `EnableKorean`, `EnableCyrillic` = true); Polish and Czech need `EnablePolish` = true for their accented letters; the page tells you when it is missing.

## The ignore token

NFF skips any actor that carries its *ignore token*, an invisible item. The **Ignore token** page gives that token to the NPCs on a list. The effect: NFF's import dialogue is not offered for them and NFF Bridge does not import them, so the follower mod's own system runs alone.

- The option is **off by default**: tick "Give the ignore token to the NPCs on the list".
- The token is added to the NPC's definition when the game starts, and is taken away again when you untick an NPC or the whole option (loaded characters included).
- `Data/SKSE/Plugins/NFFBridge/autotoken.json` is the list that ships with the mod (replaced when you update). It holds 21 NPCs from 11 follower plugins and 8 races. `autotoken_user.json` is yours and is never overwritten: it keeps the NPCs you add and the shipped entries you switched on or off.
- On the page you can switch any row on or off, remove your own rows, add the NPC your crosshair was last on, add a follower near you, add an NPC by plugin and FormID, and read both files again.
- **Learn new ones** (also off by default): a follower spotted running its own system is added to your list. Every learned row is visible and can be removed. Learning never switches back on a row you turned off.
- Vanilla followers and hirelings (Jenassa, Belrand and so on) are recruited by NFF itself. The token does not change that.

An entry in the list is either one NPC or every NPC of a race (found by FormID, or by EditorID when the plugin is not at hand), optionally only NPCs defined in one plugin, and can ship switched off. The entries for A Bunny's Life, A Cat's Life and A Dog's Life are in the list; they only act when those mods are loaded. The entry for **horses** (for A Horse's Life) ships switched off, because it covers every horse in the game: switch it on only if you use that mod. The races come from the files of "NFF Ignore Token for Darkfox's Animals - SPID" (Nexus 150449).

## My Home Is Your Home

NFF's Home Bases and MHYH's homes do the same job (both give a follower a place to live and sit at priority 98 in the quest list), and NFF's own notes say not to use both on the same follower. If you use both mods, **Keep only one home per follower** on the Overview page (section *Homes*) takes care of it. It is **off by default** and only shows when both plugins are loaded.

When a follower has both homes, one is removed through that mod's own function (MHYH's `RemoveAlias`, NFF's `ClearFollowerHome`); no faction is edited by hand. **Home that stays** picks which:

- **The home that was set last** (default): the home you just set stays, the older one goes.
- **NFF's home base**: the MHYH home is removed.
- **My Home Is Your Home**: the NFF home base is removed.

A follower who is found with both homes after loading a save (so the order is not known) keeps NFF's home base. The log lines start with `home guard:`. Config: `homeGuard` (true/false) and `homePreference` (`newest`, `nff` or `mhyh`).

MHYH shows its "Let's talk about home..." topic only for followers that meet its own conditions (a teammate that is not in the dismissed-follower faction and is not on MHYH's list of excluded characters). If a follower does not get it, that is MHYH's own filtering and NFF Bridge does not change it.

## NFF's pages in the menu

The pages **NFF: Activity, NFF: Gameplay, NFF: Interaction and NFF: System** mirror NFF's four global MCM pages. Plain toggles and sliders (73 options) can be edited there; the others are shown read-only, and NFF's own MCM stays the place for them. The table that describes the pages (`mcm_table.json`) was generated from NFF 2.8.6b's scripts; the text you see is read from your own NFF install at run time.

## Files

- `Data/SKSE/Plugins/NFFBridge.dll`
- `Data/Interface/NFFBridge/NFF_Logo.png` (the logo, shown faintly behind the Overview page)
- `Data/SKSE/Plugins/NFFBridge/autotoken.json`, `mcm_table.json`, `lang/` (the optional translations and `_template.json`)
- Created by the mod: `config.json`, `autotoken_user.json` in the same folder, and `NFFBridge.log` in the SKSE log folder (`Documents/My Games/Skyrim Special Edition/SKSE`).

Uninstall: remove the mod and the files above. If you used the ignore token, untick the option and play for a moment first, so the token is taken off the characters.

## Credits

- Nether's Follower Framework by Nether.
- The idea of an ignore-token list comes from "SPID - NFF - Add Ignore Token to CustomAI Followers" (Nexus 82945); the animal races come from "NFF Ignore Token for Darkfox's Animals - SPID" (Nexus 150449).
- Built on alandtse's CommonLibSSE-NG (the older build on CharmedBaryon's fork), the SKSE Menu Framework, nlohmann/json and spdlog.

## License and source

Released under the GNU General Public License, version 3 or later (`NFFBridge-LICENSE.txt`, notices in `NFFBridge-THIRD-PARTY.txt`). Source: https://github.com/CageTV/NFF_Bridge
