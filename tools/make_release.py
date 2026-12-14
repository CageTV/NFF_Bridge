"""Builds release/NFF Bridge <version>.zip (a FOMOD: new + older DLL) from the two built DLLs, package/ and the generated lists."""
import os, sys, zipfile, hashlib, json

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSION = sys.argv[1] if len(sys.argv) > 1 else "1.0.2"
NEW = "E:/WorkSpace/ng-build/build/release/out/NFFBridge/NFFBridge.dll"
OLD = os.path.join(ROOT, "plugin/build/release/NFFBridge.dll")
FILES = [  # (source, path inside the zip)
    (os.path.join(ROOT, "package/fomod/info.xml"), "fomod/info.xml"),
    (os.path.join(ROOT, "package/fomod/ModuleConfig.xml"), "fomod/ModuleConfig.xml"),
    (os.path.join(ROOT, "package/README.txt"), "README.txt"),
    (os.path.join(ROOT, "LICENSE"), "LICENSE.txt"),
    (os.path.join(ROOT, "LICENSE"), "core/SKSE/Plugins/NFFBridge-LICENSE.txt"),
    (os.path.join(ROOT, "package/NFFBridge-THIRD-PARTY.txt"), "core/SKSE/Plugins/NFFBridge-THIRD-PARTY.txt"),
    (os.path.join(ROOT, "tools/autotoken/autotoken.json"), "core/SKSE/Plugins/NFFBridge/autotoken.json"),
    (os.path.join(ROOT, "work/mcm_table.json"), "core/SKSE/Plugins/NFFBridge/mcm_table.json"),
    (NEW, "new/SKSE/Plugins/NFFBridge.dll"),
    (OLD, "older/SKSE/Plugins/NFFBridge.dll"),
    (os.path.join(ROOT, "package/NFF_Logo.png"), "core/Interface/NFFBridge/NFF_Logo.png"),
]
for code in ["de", "fr", "es", "it", "pl", "ru", "cs", "ja", "zh"]:  # optional "Menu language" step; run tools/gen_lang.py first
    FILES.append((os.path.join(ROOT, f"lang-src/{code}.json"), f"lang-{code}/SKSE/Plugins/NFFBridge/lang/{code}.json"))
FILES.append((os.path.join(ROOT, "lang-src/_template.json"), "core/SKSE/Plugins/NFFBridge/lang/_template.json"))
out_dir = os.path.join(ROOT, "release")
os.makedirs(out_dir, exist_ok=True)
zp = os.path.join(out_dir, f"NFF Bridge {VERSION}.zip")
manifest = {}
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
    for src, dst in FILES:
        data = open(src, "rb").read()
        manifest[dst] = {"sha256": hashlib.sha256(data).hexdigest(), "size": len(data), "status": "shipped"}
        z.writestr(zipfile.ZipInfo(dst, (2026, 12, 14, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
json.dump({"version": VERSION, "files": manifest}, open(os.path.join(out_dir, f"SHIPPED-MANIFEST-{VERSION}.json"), "w"), indent=1)
print(zp, os.path.getsize(zp))
for k, v in manifest.items():
    print(f"  {v['size']:>9}  {k}")
