# NFF Bridge

An SKSE plugin for Skyrim that works with [Nether's Follower Framework](https://www.nexusmods.com/skyrimspecialedition/mods/55653) (NFF).

- **Auto-import:** every follower of any other mod is handed to NFF's own `ImportFollower`, after a short delay, so you no longer import them by hand. NFF is a soft dependency (looked up by plugin name; nothing is mastered). Animals, dragons, people NFF already manages and anyone on your exclude list are left alone.
- **Menu:** an SKSE Menu Framework page with the switches (import on/off, NFF message, delay, dry run) and a list of followers near you with their state.
- **NFF's menu pages (in progress):** a read-only mirror of NFF's four global MCM pages, worked out from NFF itself at run time. The generator (`tools/gen_mcm_table.py`) reads your own NFF install; no NFF text or table is shipped here.

Config: `Data/SKSE/Plugins/NFFBridge/config.json`. Log: `NFFBridge.log` in the SKSE log folder.

Status: pre-release, tested on Skyrim SE 1.6/1.7 with NFF 2.8.6b. See `PLAN.md` for the design notes.

Built on alandtse's CommonLibSSE-NG. Released under the GNU General Public License, version 3 or later (see `LICENSE`).
