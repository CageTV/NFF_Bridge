"""Reads NFF's MCM handlers (nwsFollowerMCMExScript.psc) and writes the plain, side-effect-free toggle/slider actions that the NFF Bridge menu may apply itself.

Usage: python gen_mcm_actions.py <NFF mod folder> <mcm_table.json>   (adds an "actions" section to the table)

An option is "plain" only when its handler body consists of nothing but
  toggle:  OBJ.PROP = 1 - OBJ.PROP          |  OBJ.GLOB.SetValue(1.0 - OBJ.GLOB.GetValue())
  slider:  OBJ.PROP = value [as int]        |  OBJ.GLOB.SetValue(value)
plus Set<Kind>OptionValue(...) UI refresh lines (ignored).  Anything else (IDSwitchClose flags, DoTaskAll, Game.Set..., function calls)
makes the option NOT plain: it stays read-only and is counted by reason, so nothing is applied without its side effect.
OBJ must be one of controlScript, varScript, boxScript, mcmScr.  Slider ranges come from DoSliderOpen (numeric literals only).
"""
import json
import os
import re
import sys

NL = chr(10)
OBJS = {"controlScript", "varScript", "boxScript", "mcmScr"}
HEAD = re.compile(r"^(\s*)(?:if|elseif)\s*\(\s*option\s*==\s*mcmScr\.(\w+)\[(\d+)\]\s*\)\s*$", re.I)
UI_ONLY = re.compile(r"^mcmScr\.Set(Toggle|Slider|Menu|Text|KeyMap|Input)OptionValue\(.*\)$", re.I)
NUM = r"-?\d+(?:\.\d+)?"


def function_body(text, name):
    m = re.search(r"^Function %s\(.*?\)(.*?)^EndFunction" % name, text, re.M | re.S)
    return m.group(1).split(NL) if m else []


def blocks(lines):
    """top-level 'if/elseif (option == mcmScr.ARR[N])' chain heads -> (id, [body lines])"""
    out, cur, indent = {}, None, None
    for line in lines:
        m = HEAD.match(line)
        if m and (indent is None or len(m.group(1).expandtabs(4)) == indent):
            indent = len(m.group(1).expandtabs(4))
            cur = "%s[%s]" % (m.group(2), m.group(3))
            out[cur] = []
            continue
        if cur is not None:
            if re.match(r"^\s*(else|endif)\s*$", line, re.I) and len(line) - len(line.lstrip()) <= (indent or 0):
                cur = None
                continue
            out[cur].append(line)
    return out


def clean(body):
    stmts = []
    for line in body:
        t = line.split(";")[0].strip()
        if t:
            stmts.append(t)
    return stmts


def read_ref(m1, m2):
    return {"object": m1, "name": m2}


def toggle_action(stmts):
    real = [s for s in stmts if not UI_ONLY.match(s)]
    if len(real) != 1:
        return None, ("several statements" if real else "empty")
    s = real[0]
    m = re.fullmatch(r"(\w+)\.(\w+)\s*=\s*1\s*-\s*\(?\s*(\w+)\.(\w+)\s*\)?", s)
    if m and m.group(1) == m.group(3) and m.group(2) == m.group(4) and m.group(1) in OBJS:
        return {"act": "flip", "object": m.group(1), "name": m.group(2)}, None
    m = re.fullmatch(r"(\w+)\.(\w+)\.SetValue\(\s*1(?:\.0)?\s*-\s*(\w+)\.(\w+)\.GetValue\(\)\s*\)", s)
    if m and m.group(1) == m.group(3) and m.group(2) == m.group(4) and m.group(1) in OBJS:
        return {"act": "flipGlobal", "object": m.group(1), "name": m.group(2)}, None
    return None, "not a plain flip: " + s[:60]


def slider_action(stmts):
    real = [s for s in stmts if not UI_ONLY.match(s)]
    if len(real) != 1:
        return None, ("several statements: " + "; ".join(r[:40] for r in real[:3]) if real else "empty")
    s = real[0]
    m = re.fullmatch(r"(\w+)\.(\w+)\s*=\s*value(\s+as\s+int)?", s, re.I)
    if m and m.group(1) in OBJS:
        return {"act": "set", "object": m.group(1), "name": m.group(2), "int": bool(m.group(3))}, None
    m = re.fullmatch(r"(\w+)\.(\w+)\.SetValue\(\s*value\s*\)", s, re.I)
    if m and m.group(1) in OBJS:
        return {"act": "setGlobal", "object": m.group(1), "name": m.group(2)}, None
    return None, "not a plain set: " + s[:60]


def slider_range(stmts):
    r = {}
    for s in stmts:
        m = re.fullmatch(r"mcmScr\.SetSliderDialogRange\(\s*(%s)\s*,\s*(%s)\s*\)" % (NUM, NUM), s)
        if m:
            r["min"], r["max"] = float(m.group(1)), float(m.group(2))
        m = re.fullmatch(r"mcmScr\.SetSliderDialogInterval\(\s*(%s)\s*\)" % NUM, s)
        if m:
            r["step"] = float(m.group(1))
        m = re.fullmatch(r"mcmScr\.SetSliderDialogDefaultValue\(\s*(%s)\s*\)" % NUM, s)
        if m:
            r["default"] = float(m.group(1))
    return r


def main():
    nff, table = sys.argv[1], sys.argv[2]
    text = open(os.path.join(nff, "Source", "Scripts", "nwsFollowerMCMExScript.psc"), encoding="utf-8", errors="replace").read().replace(chr(13), "")
    sel = blocks(function_body(text, "DoSelection"))
    sacc = blocks(function_body(text, "DoSliderAccept"))
    sopen = blocks(function_body(text, "DoSliderOpen"))
    actions, why = {}, {}
    for oid, body in sel.items():
        a, reason = toggle_action(clean(body))
        if a:
            a["type"] = "toggle"
            actions[oid] = a
        else:
            why[oid] = reason
    for oid, body in sacc.items():
        a, reason = slider_action(clean(body))
        rng = slider_range(clean(sopen.get(oid, [])))
        if a and "min" in rng and "max" in rng:
            a["type"] = "slider"
            a.update(rng)
            actions[oid] = a
        else:
            why[oid] = reason or "no numeric range in DoSliderOpen"
    t = json.load(open(table, encoding="utf-8"))
    t["actions"] = actions
    json.dump(t, open(table, "w", encoding="utf-8"), indent=1)
    kinds = {}
    for a in actions.values():
        kinds[a["act"]] = kinds.get(a["act"], 0) + 1
    print("plain actions:", len(actions), kinds)
    print("not plain (stay read-only):", len(why))
    top = {}
    for r in why.values():
        k = r.split(":")[0]
        top[k] = top.get(k, 0) + 1
    print(top)


if __name__ == "__main__":
    main()
