# Followers that run their own follower system - notes and the automatic handling

Written 2026-11-21. Source of facts: NFF 2.8.6b scripts (Source/Scripts), the NFF Nexus page and PDF guide, the Papyrus log, and the scripts inside the follower mods' BSAs.
Everything under "Verified" was read from files; everything under "Not verified" has not been seen in game.

## The type of incompatibility
A follower mod that does not plug into the vanilla DialogueFollower system, but has its own: own quest + own follower alias scripts, own recruit/dismiss, often own catch-up, riding, combat-state, packages.
NFF's page lists Inigo, Shingchen Holysee Knight Followers, Recorder, Lucien, Anna's NPCs (and Hoth in the guide) as "do not import", but gives no reason.

## What NFF's import does to any actor (ImportFollower -> ImportAction(actor, 1, 2)) - Verified
1. Slot alias in NFF's DialogueFollower quest + protect alias, faction nwsFF_ImportFac, high-priority package faction (NFF follow packages at priority 70).
2. SetImportLight (the "recommended tweaks": sandbox/stealth rank 0, DefaultFollow, DefaultCombat, NoHorse, Role 0, essential) - **runs first, and only applies if the box is answered yes** (nwsShowImportSet = 0 answers yes silently).
3. SetTweaks (runs after step 2): packages, bleedout, **SetBehavior = Aggression / Assistance / Confidence / Morality written from NFF's MCM base values (Aggression clamped to 0..1)**, combat style, role, hire cost, regard, speed boost, NFF horse, attack damage multiplier (skipped for nwsFF_MultIgnore).
=> NFF bug found: step 2 contains code that restores the traits, but it runs BEFORE step 3, which overwrites them again. So the "recommended" import still changes the traits that the guide tells you never to change.

## What NFF Bridge does about it (Compat, in src/Bridge.cpp)
- Spots a "own framework" follower: (a) its plugin is on `frameworkPlugins` (default: Recorder Follower Base.esp, Lucien.esp, AnnaNPCs.esp, Inigo.esp), or (b) at run time the teammate sits in a reference alias of a quest from another mod (not vanilla/DLC/CC/NFF) whose quest name or alias name contains follow / companion / hireling. The reason is written to the log.
- Mode `safe` (default): before the call remember the four traits and add the actor to nwsFF_MultIgnore; call ImportFollower with the prompt answered yes (NFF's recommended tweaks, no box); 8 s and 25 s later put the four traits (and NFF's trait-faction ranks) back and log every change. Mode `skip` leaves them alone (Verdict text in the menu). Mode `full` treats them like any other actor.
- config.json: detectFrameworks, frameworkMode (safe|skip|full), restoreTraits, frameworkPlugins. Menu: three switches on the NFF Bridge overview page.

## Per mod
| Mod | Own system (Verified from scripts unless noted) | Notes |
|---|---|---|
| Recorder (modid 4718, 3.0) | own copy of DialogueFollower (RecorderDialogueFollowerScript on quest PPRecorderDialogueFollower, aliases Follower/Animal); SetPlayerTeammate(True, True) | Own bugs without NFF: quest script properties pPlayerFollowerCount, pPlayerAnimalCount, pCurrentHireling, FollowerHuntingBow, FollowerIronArrow never bound (log: SetValue on None in SetFollower); its alias script casts the quest `as dialoguefollowerscript` (vanilla type) -> None; TrainedAnimalScript on its Animal alias cannot bind (12 log errors) |
| Lucien | own LucienController, catch-up (jrluciencatchupscript), riding (jrlucienridingscript/QuestScript), combat-state script, mod checker, Inigo functions, MCM handler | not analysed in depth; overlaps NFF catch-up, mount and combat features |
| Anna's NPCs | bundle of many followers with own recruit/dismiss scripts (an_garrettrecruit, an_nadinafollow, an_tatiyanafolloweraliasscript, an_*dismiss*) | not analysed in depth |
| Inigo | Inigo.esp + Inigo.bsa | not analysed; the author's list says do not import |

## Not verified (needs the game)
- That the trait pass really restores the values (check the log lines "compat: ... back to ...").
- That none of the four own-framework mods break with the safe import; if one does, set frameworkMode to skip or remove its plugin from frameworkPlugins and tell me what happened.
- Whether NFF's FollowerAliasScript re-applies the clamped trait later than 25 s.

## How to test (one follower at a time)
1. Menu NFF Bridge -> Overview: tick "Dry run". Recruit the follower with its own dialogue. The log (Data/SKSE/Plugins or Documents/My Games/.../SKSE/NFFBridge.log) shows `would import safely (dry run): <reason>` for a spotted one. No reason line = the follower is not spotted: tell me the mod.
2. Untick Dry run, recruit/import again, wait 30 s, read the `compat:` lines. Test the follower's own features (recruit, dismiss, wait, follow, catch-up, horse, banter, marriage).
3. Dismiss with the mod's own dialogue, then export from NFF first if you imported it.
