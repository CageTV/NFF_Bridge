"""Reads NFF's MCM page builders (Source/Scripts/nwsFollowerMCMScript.psc) and writes an option table (json) for the NFF Bridge menu pages.

Usage: python gen_mcm_table.py <NFF mod folder> <out.json> [pages: Activity,Gameplay,Quest,System]
The table names options by label key, type and where the value comes from. It copies no text of NFF: labels stay as '$FF_...' keys that the DLL resolves from the user's own
Interface/Translations/nwsFollowerFramework_<language>.txt at run time.
"""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import papyrus_mini

NL = chr(10)
PAGES = {"Activity": "ActivityPage", "Gameplay": "GameplayPage", "Quest": "QuestPage", "System": "SystemPage", "Tweaks": "TweaksPage"}


def split_args(s):
    out, depth, cur, q = [], 0, "", False
    for ch in s:
        if ch == '"':
            q = not q
        if not q:
            if ch in "([":
                depth += 1
            elif ch in ")]":
                depth -= 1
            elif ch == "," and depth == 0:
                out.append(cur.strip())
                cur = ""
                continue
        cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def classify(expr):
    e = expr.strip()
    m = re.fullmatch(r"(\w+)\.(\w+)", e)
    if m:
        return {"kind": "property", "object": m.group(1), "name": m.group(2)}
    m = re.fullmatch(r"(\w+)\.(\w+)\.GetValue\(\)(?:\s+as\s+\w+)?", e)
    if m:
        return {"kind": "global", "object": m.group(1), "name": m.group(2)}
    m = re.fullmatch(r"\(?(\w+)\.(\w+)\.GetValue\(\)\s+as\s+int\)?", e)
    if m:
        return {"kind": "global", "object": m.group(1), "name": m.group(2)}
    return {"kind": "complex", "expr": e}


def build(src_path, pages):
    text = open(src_path, encoding="utf-8", errors="replace").read().replace(chr(13), "")
    result = {"source": os.path.basename(src_path), "pages": {}}
    for page in pages:
        fn = PAGES[page]
        m = re.search(r"^Function %s\(\)(.*?)^EndFunction" % fn, text, re.M | re.S)
        body = m.group(1)
        opts = []
        header = ""
        depth_if = 0
        for line in body.split(NL):
            t = line.strip()
            if t.startswith(";") or not t:
                continue
            if re.match(r"(if|While)\b", t, re.I):
                depth_if += 1
            if re.match(r"endif\b|endwhile\b", t, re.I):
                depth_if -= 1
            mh = re.search(r'AddHeaderOption\("(?:<[^>]*>)?([^"<]*)', line)
            if mh:
                header = mh.group(1)
                continue
            mo = re.search(r"(\w+)\[(\d+)\]\s*=\s*Add(Toggle|Slider|Menu|Text|KeyMap|Input)Option\((.*)\)\s*(;.*)?$", line)
            if not mo:
                continue
            arr, idx, kind, args_s = mo.group(1), int(mo.group(2)), mo.group(3), mo.group(4)
            args = split_args(args_s)
            label = args[0]
            o = {"id": "%s[%d]" % (arr, idx), "type": kind.lower(), "header": header,
                 "label": label[1:-1] if re.fullmatch(r'"[^"]*"', label) else None,
                 "labelExpr": None if re.fullmatch(r'"[^"]*"', label) else label,
                 "conditional": depth_if > 0}
            if len(args) > 1:
                o["value"] = classify(args[1])
            if kind == "Slider" and len(args) > 2:
                o["format"] = args[2].strip('"')
            if len(args) > (3 if kind == "Slider" else 2):
                o["disabledWhen"] = args[3 if kind == "Slider" else 2]
            opts.append(o)
        result["pages"][page] = opts
    # programs: the page builders as statement trees, plus the string arrays NFF's menus index into
    result["programs"] = {}
    for page in pages:
        fn = PAGES[page]
        m = re.search(r"^Function %s\(\)(.*?)^EndFunction" % fn, text, re.M | re.S)
        result["programs"][page] = papyrus_mini.parse_function(m.group(1).split(NL))
    arrays = {}
    mb = re.search(r"^Function mBuildArrays\(\)(.*?)^EndFunction", text, re.M | re.S)
    for line in mb.group(1).split(NL):
        line = papyrus_mini.strip_comment(line).strip()
        mn = re.match(r"(\w+)\s*=\s*new\s+string\[(\d+)\]", line, re.I)
        if mn:
            arrays[mn.group(1)] = [""] * int(mn.group(2))
            continue
        me = re.match(r'(\w+)\[(\d+)\]\s*=\s*"([^"]*)"', line)
        if me and me.group(1) in arrays and int(me.group(2)) < len(arrays[me.group(1)]):
            arrays[me.group(1)][int(me.group(2))] = me.group(3)
    result["arrays"] = arrays
    return result


def main():
    nff, out = sys.argv[1], sys.argv[2]
    pages = (sys.argv[3] if len(sys.argv) > 3 else "Activity,Gameplay,Quest,System").split(",")
    res = build(os.path.join(nff, "Source", "Scripts", "nwsFollowerMCMScript.psc"), pages)
    json.dump(res, open(out, "w", encoding="utf-8"), indent=1)
    for p, o in res["pages"].items():
        kinds = {}
        for x in o:
            k = x["type"] + ("/" + x["value"]["kind"] if "value" in x else "")
            kinds[k] = kinds.get(k, 0) + 1
        print(p, len(o), "options:", kinds)


if __name__ == "__main__":
    main()
