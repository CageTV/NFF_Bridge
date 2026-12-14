"""READ-ONLY dry run: find NPCs that likely run their own follower system. Writes nothing but a report."""
import os, re, struct, zlib, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vmad as VM

INST = "C:/Modlists/Tabula"
PROF = INST + "/profiles/tabula rasa!"
SPID = "E:/MO2_test/mods/SPID - NFF - Add Ignore Token to CustomAI Followers/nwsFF_IgnoreTokens_DISTR.ini"
VANILLA = {"skyrim.esm","update.esm","dawnguard.esm","hearthfires.esm","dragonborn.esm"}
POT, CUR = 0x05C84D, 0x05C84E   # PotentialFollowerFaction / CurrentFollowerFaction (Skyrim.esm)
KW = re.compile(rb"follow|recruit|companion|hireling|dismiss|teammate|sidekick", re.I)
KWS = re.compile(r"follow|recruit|companion|hireling|dismiss|teammate|sidekick", re.I)

# plugin -> path (winner = highest priority = top of modlist.txt among enabled)
mods = [l[1:].strip() for l in open(PROF + "/modlist.txt", encoding="utf-8", errors="replace") if l.startswith("+")]
path = {}
for m in reversed(mods):  # lowest priority first, higher overwrites
    d = f"{INST}/mods/{m}"
    try:
        for f in os.listdir(d):
            if f.lower().endswith((".esp", ".esm", ".esl")):
                path[f.lower()] = (os.path.join(d, f), m)
    except OSError:
        pass
order = [l.strip() for l in open(PROF + "/loadorder.txt", encoding="utf-8", errors="replace") if l.strip() and not l.startswith("#")]
active = {l[1:].strip().lower() for l in open(PROF + "/plugins.txt", encoding="utf-8", errors="replace") if l.startswith("*")} | VANILLA

def subrecs(data):
    i, n, out = 0, len(data), []
    big = None
    while i + 6 <= n:
        t = data[i:i+4]; sz = struct.unpack_from("<H", data, i+4)[0]; i += 6
        if t == b"XXXX":
            big = struct.unpack_from("<I", data, i)[0]; i += 4; continue
        if big is not None: sz, big = big, None
        out.append((t, data[i:i+sz])); i += sz
    return out

def parse(fp):
    b = open(fp, "rb").read()
    res = {"masters": [], "npcs": [], "qusts": [], "refs": {}}
    def walk(i, end):
        while i + 24 <= end:
            t = b[i:i+4]
            sz, = struct.unpack_from("<I", b, i+4)
            if t == b"GRUP":
                walk(i+24, i+sz); i += sz; continue
            flags, fid = struct.unpack_from("<II", b, i+8)
            body = b[i+24:i+24+sz]
            if flags & 0x40000:
                body = zlib.decompress(body[4:])
            if t == b"TES4":
                res["masters"] = [s[:-1].decode("latin1") for tt, s in subrecs(body) if tt == b"MAST"]
            elif t == b"NPC_":
                r = {"fid": fid, "edid": "", "name": "", "facs": [], "vmad": b""}
                for tt, s in subrecs(body):
                    if tt == b"EDID": r["edid"] = s[:-1].decode("latin1")
                    elif tt == b"FULL" and len(s) > 4: r["name"] = s.split(b"\0")[0].decode("latin1")
                    elif tt == b"SNAM" and len(s) >= 4: r["facs"].append(struct.unpack_from("<I", s)[0])
                    elif tt == b"VMAD": r["vmad"] = s
                res["npcs"].append(r)
            elif t in (b"REFR", b"ACHR"):
                for tt, sdat in subrecs(body):
                    if tt == b"NAME": res["refs"][fid & 0xFFFFFF if (fid>>24)>=len(res["masters"]) else -1] = struct.unpack_from("<I", sdat)[0]; break
            elif t == b"QUST":
                r = {"fid": fid, "edid": "", "name": "", "aliases": [], "vmad": b""}
                cur = None
                for tt, s in subrecs(body):
                    if tt == b"EDID": r["edid"] = s[:-1].decode("latin1")
                    elif tt == b"FULL": r["name"] = s.split(b"\0")[0].decode("latin1")
                    elif tt == b"VMAD": r["vmad"] = s
                    elif tt == b"ALST": cur = {"name": "", "id": struct.unpack_from("<I", s)[0], "unique": None, "forced": None}; r["aliases"].append(cur)
                    elif tt == b"ALID" and cur: cur["name"] = s[:-1].decode("latin1")
                    elif tt == b"ALUA" and cur: cur["unique"] = struct.unpack_from("<I", s)[0]
                    elif tt == b"ALFR" and cur: cur["forced"] = struct.unpack_from("<I", s)[0]
                res["qusts"].append(r)
            i += 24 + sz
    walk(0, len(b))
    return res

def resolve(fid, masters, me):
    idx = fid >> 24
    plug = masters[idx] if idx < len(masters) else me
    return plug.lower(), fid & 0xFFFFFF

# Pass 1: every active non-vanilla plugin
vmfail = []
hits = []     # per NPC candidate
allnpc = {}   # (plugin,id) -> info
quests_by_plugin = {}
scanned = 0
for p in order:
    pl = p.lower()
    if pl in VANILLA or pl not in active or pl not in path: continue
    if pl.startswith(("cc", "nwsfollowerframework", "unofficial skyrim")): continue
    try: r = parse(path[pl][0])
    except Exception as e:
        print("PARSE FAIL", p, e, file=sys.stderr); continue
    scanned += 1
    m = r["masters"]
    quests_by_plugin[pl] = r["qusts"]
    for n in r["npcs"]:
        if (n["fid"] >> 24) < len(m) and m[n["fid"] >> 24].lower() != pl:
            continue  # override of someone else's NPC, not defined here
        key = (pl, n["fid"] & 0xFFFFFF)
        facs = {resolve(f, m, p) for f in n["facs"]}
        sig = []
        if ("skyrim.esm", POT) in facs: sig.append("PotentialFollowerFaction")
        if ("skyrim.esm", CUR) in facs: sig.append("CurrentFollowerFaction")
        allnpc[key] = {"plugin": p, "mod": path[pl][1], "edid": n["edid"], "name": n["name"], "sig": sig,
                       "vmad_kw": bool(KW.search(n["vmad"]))}
    # quest aliases pointing at own NPCs
    for q in r["qusts"]:
        try: qscr, ascr = VM.quest_vmad(q["vmad"]) if q["vmad"] else ([], {})
        except Exception as e: qscr, ascr = [], {}; vmfail.append((q["edid"], repr(e)))
        qkw = bool(KWS.search(q["edid"]) or KWS.search(q["name"]))
        qvm = bool(KW.search(q["vmad"]))
        for a in q["aliases"]:
            cands = []
            if a["unique"] is not None: cands.append(a["unique"])
            if a["forced"] is not None and (a["forced"] >> 24) >= len(m) and (a["forced"] & 0xFFFFFF) in r["refs"]:
                cands.append(r["refs"][a["forced"] & 0xFFFFFF])
            for ref in cands:
                pl2, i2 = resolve(ref, m, p)
                if pl2 != pl: continue
                k = (pl, i2)
                if k in allnpc:
                    akw = bool(KWS.search(a["name"]))
                    sc = ascr.get(a["id"], [])
                    allnpc[k].setdefault("al", []).append((q["edid"], a["name"], qkw or akw, qvm, sc, qscr))
                    if qkw or akw or qvm:
                        allnpc[k]["sig"].append(f"alias '{a['name']}' in quest '{q['edid']}'" + (" [own follow script]" if qvm else ""))

import bsa as BSAM, glob
_bsa = {}
def plugin_scripts(pl):
    """pex bytes available for this plugin: its own BSAs + loose files in its mod folder"""
    if pl in _bsa: return _bsa[pl]
    mod = path[pl][1]; d = f"{INST}/mods/{mod}"; base = os.path.splitext(os.path.basename(path[pl][0]))[0]
    out = {}
    for f in os.listdir(d):
        if f.lower().endswith(".bsa") and (f.lower() == base.lower() + ".bsa" or f.lower().startswith(base.lower() + " - ")) and "texture" not in f.lower():
            try: out.update(BSAM.scripts(os.path.join(d, f)))
            except Exception as e: print("BSA FAIL", f, e, file=sys.stderr)
    sd = os.path.join(d, "Scripts")
    loose = {}
    if os.path.isdir(sd):
        for f in os.listdir(sd):
            if f.lower().endswith(".pex"): loose[f[:-4].lower()] = os.path.join(sd, f)
    _bsa[pl] = (out, loose); return _bsa[pl]
def has_tm(pl, sname):
    bs, loose = plugin_scripts(pl); k = sname.lower()
    data = bs.get(k)
    if data is None and k in loose: data = open(loose[k], "rb").read()
    if data is None: return None
    return b"setplayerteammate" in data.lower()
# scripts used per plugin = quest scripts + alias scripts (+ their fragments) from the parsed quests
plug_tm = {}; plug_tmq = {}
for pl, qs_ in quests_by_plugin.items():
    names = set()
    for q in qs_:
        try: qscr, ascr = VM.quest_vmad(q["vmad"]) if q["vmad"] else ([], {})
        except Exception: continue
        names |= set(qscr)
        for l in ascr.values(): names |= set(l)
    # also any script shipped in the plugin's own archive (covers aliases filled by script)
    names |= set(plugin_scripts(pl)[0].keys())
    QUAL = re.compile(r"follow|controller|recruit|dismiss|companion|hireling|sidekick", re.I)
    hit = sorted(n for n in names if has_tm(pl, n) and QUAL.search(n))
    if hit:
        plug_tm[pl] = hit
        hs = {h.lower() for h in hit}
        qset = set()
        for q in qs_:
            try: qscr, ascr = VM.quest_vmad(q["vmad"]) if q["vmad"] else ([], {})
            except Exception: continue
            allq = set(qscr)
            for l in ascr.values(): allq |= set(l)
            if {x.lower() for x in allq} & hs: qset.add(q["edid"])
        plug_tmq[pl] = qset
capnpcs = {}
for (pl, i), v in allnpc.items():
    if any("FollowerFaction" in x for x in v["sig"]): capnpcs[pl] = capnpcs.get(pl, 0) + 1
for (pl, i), v in allnpc.items():
    v["plugin_tm"] = plug_tm.get(pl, []); v["plugin_cap_npcs"] = capnpcs.get(pl, 0)
    v["linked"] = any(x[0] in plug_tmq.get(pl, ()) for x in v.get("al", []))
# Pass 2: ground truth from the SPID ini
truth = []
for l in open(SPID, encoding="utf-8", errors="replace"):
    if l.startswith("Item"):
        parts = l.split("=", 1)[1].strip().split("|")
        truth.append((parts[1].strip(), parts[2].strip() if len(parts) > 2 else ""))
def truth_hit(n):
    for s, f in truth:
        if f and f.lower() != "none" and f.lower() in n["edid"].lower(): return True
        if s and s.upper() != "NONE" and s.lower() == n["name"].lower() and f == "": return True
    return False

MOUNT = re.compile(r"horse|mount|steed|pony|stallion|charger|guar|\bmare\b|epony", re.I)
BIGPLUG = {pl for pl, n in capnpcs.items() if n > 3}
def tier(v):
    cap = any("FollowerFaction" in x for x in v["sig"])
    al = v.get("al", [])
    named = any(x[2] for x in al); own = any(x[3] for x in al)
    if cap and v["plugin_tm"] and (v["linked"] or v["plugin_cap_npcs"] <= 3): return "A"
    if cap and v["plugin_tm"]: return "B"   # big plugin (many follower-capable NPCs): needs a per-NPC look
    if cap and named: return "C"   # name only, no script proof
    return ""
for v in allnpc.values(): v["tier"] = tier(v)
# no-faction rule (Inigo): unique alias in a quest that holds the plugin's own recruit script, plugin small
DEAD = re.compile(r"dead|corpse", re.I)
for (pl, i), v in allnpc.items():
    if not v["tier"] and v["linked"] and v["plugin_tm"] and v["name"] and pl not in BIGPLUG and not MOUNT.search(v["edid"] + " " + v["name"]) and not DEAD.search(v["edid"]):
        v["tier"] = "A2"
# alternate forms: same plugin + same display name as a tier-A/A2 NPC (wereboar, ghost, past version)
_fl = {(pl, v["name"].lower()) for (pl, i), v in allnpc.items() if v["tier"] in ("A", "A2") and v["name"]}
for (pl, i), v in allnpc.items():
    if not v["tier"] and v["name"] and (pl, v["name"].lower()) in _fl and not DEAD.search(v["edid"]): v["tier"] = "ALT"
# hand-written seed: followers whose own system leaves no static trace (no follower faction, no teammate call)
SEEDDOC = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "seed.json")))
SEED = SEEDDOC["npcs"]
for (pl, i), v in allnpc.items():
    for sd in SEED:
        if sd["plugin"].lower() == pl and sd["edid"].lower() == v["edid"].lower() and not v["tier"]: v["tier"] = "SEED"
cand = {k: v for k, v in allnpc.items() if v["tier"] in ("A","A2","B","C","ALT","SEED")}
out = {"plugins_scanned": scanned, "npcs_total": len(allnpc), "flagged": len(cand), "spid_lines": len(truth)}
rows = []
for k, v in sorted(cand.items(), key=lambda kv: (kv[1]["mod"], kv[1]["edid"])):
    rows.append({**v, "id": f"{k[1]:06X}", "in_spid": truth_hit(v)})
spid_hits = [v for v in allnpc.values() if truth_hit(v)]
missed = [v for v in spid_hits if not v["tier"]]
out["spid_matched_npcs"] = len(spid_hits)
out["spid_matched_and_flagged"] = len(spid_hits) - len(missed)
out["flagged_not_in_spid"] = sum(1 for r in rows if not r["in_spid"])
res = {"summary": out, "flagged": rows, "spid_not_flagged": missed}
res["vmfail"]=len(vmfail); res["vmfail_sample"]=vmfail[:8]
dst = sys.argv[1]
json.dump(res, open(dst, "w", encoding="utf-8"), indent=1)
# the list the NFF Bridge DLL loads: tiers A, A2, ALT and SEED only. B (big plugin, per-NPC look) and C (name hint only) stay in the report.
if len(sys.argv) > 2:
    WHY = {"A": "own recruit script + follower faction", "A2": "own recruit script, no follower faction", "ALT": "other form of a flagged NPC", "SEED": "hand-written seed"}
    ents = [{"plugin": r["plugin"], "id": r["id"], "edid": r["edid"], "name": r["name"], "tier": r["tier"], "why": WHY[r["tier"]]}
            for r in rows if r["tier"] in WHY]
    for r in SEEDDOC.get("races", []):
        e = {"kind": "race", "plugin": r["plugin"], "edid": r.get("edid", ""), "name": r.get("name", ""), "why": r.get("why", ""), "tier": "RACE"}
        if r.get("id"): e["id"] = r["id"]
        if r.get("fromPlugin"): e["fromPlugin"] = r["fromPlugin"]
        if r.get("enabled") is False: e["enabled"] = False
        ents.append(e)
    json.dump({"format": 2, "generator": "scan_followers.py", "entries": ents}, open(sys.argv[2], "w", encoding="utf-8"), indent=1)
    print("autotoken list:", len(ents), "entries ->", sys.argv[2])
print(json.dumps(out, indent=1))
