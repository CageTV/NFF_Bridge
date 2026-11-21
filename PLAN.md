# NFF Bridge (working name) - plan, 2026-11-21. Nothing built yet.

Goal: every follower-capable actor that follows the player, from ANY mod, present or future, is handed to Nether's Follower Framework (NFF) automatically, so the user no longer imports them by hand. Separate SKSE DLL, not part of NPC AI AutoPatch. NFF is a soft dependency (looked up by plugin name at runtime; no master, no GetFormFromFile in a script).

## Decisions (user)
- Import ALL followers, including ones from mods installed later; optional exclude list.
- Notification on by default, switch to quiet it.
- Wait a short delay before acting (recruit scripts set the faction before the actor is ready).
- Move as much as possible from NFF's Papyrus into the DLL where it makes it more compatible and less hands-on; extra options welcome.

## How (from NFF 2.8.6b source)
- Hand-off = `nwsFollowerControllerScript.ImportFollower(actor)` (-> ImportAction(actor, 1, 2): slot alias, nwsFF_ImportFac, package-stack, sandbox + stealth factions, SetTweaks, history, EvaluatePackage; does NOT take over the actor's own factions). Fallback if import is refused: leave the actor alone.
- Call it through the Papyrus VM from the DLL: find the controller script object on the NFF quest, DispatchMethodCall on the game thread. (Precedent in this workspace: Frostfall spell-monitor DLL.)
- Detection: there is no engine event for "became a follower". Poll the high-process actor list about once a second (cheap, game thread task): `Actor::IsPlayerTeammate()` or in CurrentFollowerFaction, NPC with ActorTypeNPC and follower-capable (PotentialFollower faction or already teammate), not dead/disabled. Candidate must stay a follower for N seconds (delay setting, default ~3 s) before the call.
- Never act on: animals / creatures (NFF has its own animal path), minions/summons, hirelings, NFF's own slotted followers (alias already filled), actors in nwsFF_NoImport / nwsFF_ImportFac, the player, actors in the exclude list, when all slots are full (log once, notify once).
- Remember handled actors per session; a follower who is dismissed and recruited again is re-evaluated.

## Config (Data/SKSE/Plugins/<Name>/config.json + SKSE Menu Framework page)
enabled, delaySeconds, notify (on/quiet/off), excludePlugins, excludeNames/FormIDs, includeAnimals (default off), pollSeconds, log level. Page: list of followers seen, state (imported / skipped + reason / waiting), a button-less read-only view first.

## Open research before coding (cheap spikes, game closed)
1. Confirm the NFF quest + controller script names/form IDs from nwsFollowerFramework.esp (Spriggit) for a runtime lookup.
2. Confirm ImportFollower's preconditions (nwsFollowerCheckScript, nwsDlgAllowImport, nwsFF_NoImport, slot count) so the DLL can pre-check and give a clear skip reason.
3. How followers of other mods appear: faction / teammate flags for Jenassa-style vanilla followers, Recorder, Sofia (read their plugins).
4. Whether NFF already auto-imports anything (nwsFollowerAutoImport quest) to avoid doing it twice.
5. VM call from a DLL on the game thread without blocking (use the existing precedent).
Then extras: apply NFF settings that are per-follower and currently set by hand (outfits, combat style, sandbox) from a default profile - decide after seeing SetTweaks / the settings script.

## Test (needs the user)
Recruit Recorder and Sofia (both already installed, neither touched by the AI patcher): each should be imported once, after the delay, with one notification; a vanilla follower (Jenassa) likewise; a dismissed follower is not re-imported while dismissed; slot-full case; quiet mode; exclude list. Release as a pre-release first, GPL like the other DLLs.

---
## Research results, 2026-11-21 (NFF 2.8.6b; nothing built)

**Hand-off call.** Quest `nwsFollowerController` (FormKey 00434F:nwsFollowerFramework.esp) carries script `nwsFollowerControllerScript`. `ImportFollower(actor)` calls `ImportAction(actor,1,2)` directly (slot alias, nwsFF_ImportFac, package-stack, sandbox + stealth factions, SetTweaks/SetDmgMult, history, EvaluatePackage); `ImportFollower_DLG(actor,opt,opt2)` is the dialogue variant (deferred via RegisterForSingleUpdate + optional confirm message when nwsShowImport==1). The DLL should call `ImportFollower` (no confirm box). ImportAction itself refuses when the actor is already in nwsFF_ImportFac, already has an alias, or no slot is free (slot count capped at 10; alias 0 = game slot, 1 = animal slot).

**NFF's own eligibility for the manual "import" dialogue (nwsFC_ImportTopic) = the rule the DLL must mirror** (all must hold; the "(none)" comparisons are `== 0`, i.e. NOT in):
- player teammate (GetPlayerTeammate == 1)
- NOT in nwsFF_ImportFac (016EB1), NOT in nwsFF_FollowerFac (016EB3), NOT in 212A1E, NOT in nwsFF_NoImport (5C4445)
- does not carry nwsIgnoreToken (item 1CFC8D)
- NOT in formlist nwsFFImportExclude (1E11BF; vanilla creatures/guards etc.), NOT keyword ActorTypeDragon (Skyrim 035D59)
- controller variable nwsDlgAllowImport == 1 (MCM option; the DLL should respect it as the master switch? decision: own `enabled` + also honour nwsFF_NoImport/exclude list; ignore the MCM dialogue toggle, since it only governs the dialogue)
- (AutoImport faction rank == 0 or not in nwsFF_AutoImport: a per-follower saved choice that NFF writes/reads in its JSON profile)
=> NFF has NO automatic import: nwsFollowerAutoImport is only an alias-finder quest for the dialogue. The bridge adds something NFF does not do; no double-handling risk beyond the ImportFac check.

**Detection.** No engine event; poll high-process actors ~1 s: `Actor::IsPlayerTeammate()` + the rule above. Teammate state is what followers of other mods set (NFF's own RecruitAction also sets teammate + CurrFollowerFac, so NFF's own followers are excluded by nwsFF_FollowerFac/ImportFac/alias checks).

**The test followers.** Recorder (Recorder Follower Base.esp: 0_Recorder 000D70, plus a horse, Omnico, past version) and Sofia (SofiaFollower.esp: JJSofiaFollower 0012C4, horse JJSofiaHorse, plus story NPCs) both define ordinary NPCs with their own Voice types and Skyrim races; the horses must NOT be imported as followers (animals: skip, or route to NFF's animal path later).

**Still to do before coding:** (a) read ImportAction's callee `SearchAlias`, `SetTweaks`, and how nwsFollowerMaxCount is set so slot-full can be pre-checked; (b) read how the Papyrus call is made from a DLL in the Frostfall spell-monitor precedent and copy the pattern; (c) decide the notification text/route (NFF's own uiLIB notify vs SKSE `RE::DebugNotification`); (d) a read-only spike DLL that only LOGS which actors would be imported (no call) so the user can see the candidate list with Recorder/Sofia/Jenassa before anything is imported.

---
## Moving NFF's MCM into the SKSE Menu Framework (user request 2026-11-21) - scoping only, nothing built

**Size (NFF 2.8.6b source):** nwsFollowerMCMScript.psc 4439 lines (page builders) + nwsFollowerMCMExScript.psc 4101 lines (handlers). 11 pages: Activity, Gameplay, Interaction, System (global settings) and Follower Tweaks, Stats, Perks, Abilities, Outfit & Gear, Home Bases, Slots & History (per follower). ~405 options: 162 toggles, 35 sliders, 62 menus, 112 text/readouts, 26 key maps, 8 text inputs.
**Where the values live:** ~520 reads of `controlScript.<property>` (Papyrus script properties on the controller quest, e.g. nwsShowImportSet), ~240 of `varScript.<...>` (the variables script: GlobalVariables, factions, forms), 87 GlobalVariable GetValue, 56 IsInFaction + 33 GetFactionRank (per-follower settings are faction ranks), and 355 JsonUtil calls (settings presets saved/loaded through PapyrusUtil).
**Event model:** OnOptionSelect/SliderAccept/MenuAccept/KeyMapChange/InputAccept/Default each forward to `mcmExScr.Do*(optionId, ...)`: a big if/elseif chain keyed by option id, with side effects (calls into the controller, cache flags, notifications).

**Approach (data-driven, not a hand port):** a generator tool (offline, python) parses the two MCM scripts and builds an option table: page, section, label key, type, backing store (property path / global / faction rank), range and step, the menu entries, and the handler's side-effect call. The DLL reads the table, takes the labels from the user's own NFF translation file at run time, reads/writes values through the Papyrus VM (script properties, GlobalVariables, faction ranks), and calls the same controller functions the MCM handlers call. NFF's own MCM stays installed as the fallback and for anything the table cannot express safely.
**Phases:** 0 generator + read-only mirror of the 4 global pages (compare every value with the SkyUI MCM, side by side); 1 editable global pages (toggles/sliders/menus without side effects first); 2 side-effect options + presets (JSON); 3 per-follower pages (pick a follower, faction-rank backed); 4 key bindings, slots/history, home bases; then streamline the follower commands (separate step).
**Risks:** (a) 8.5k lines of handler logic where a mis-mapped side effect silently leaves NFF in an inconsistent state: mitigated by phase 0 read-only first, one page at a time, MCM fallback; (b) values the MCM caches in its own variables and only pushes on close; (c) key maps use SkyUI's conflict logic; (d) NFF's license/permissions: shipping a table derived from its scripts, or its strings, needs the author's OK, so the DLL should read the table/labels from the user's own install where possible (check NFF's Nexus permissions before any release).
