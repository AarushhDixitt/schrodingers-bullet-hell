#!/usr/bin/env python3
"""Writes versions.json, the list the launcher reads from GitHub.

    tools/versions.py list.json releases.json files/ [--base address] > versions.json

list.json      data/text/history.json: number, name and what was new
releases.json  where each version's .zip will be, and its date: {"1.3": ["2026-12-26", "tachyon-v1.3/SBH_TachyonEdition.zip", "SBH_TachyonEdition-v1.3.zip"]}
               The last one is its name in files/, from which the size and the fingerprint are taken. "setup" is the installer and "launcher" what it fetches: [version, address, name in files/]
A version without an entry in releases.json is left out.
"mac" says the same for the Mac: under "launcher" [version, address], under a version [address], both with size and fingerprint after it if they are known.
If not, the launcher asks for them itself, because GitHub's Macs only make the files after this list is written."""
import hashlib, json, pathlib, sys

args = sys.argv[1:]; base = "https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/download/"
if "--base" in args: i = args.index("--base"); base = args[i + 1]; del args[i:i + 2]
history, releases, folder = json.load(open(args[0], encoding="utf-8")), json.load(open(args[1], encoding="utf-8")), pathlib.Path(args[2])

def file(address, name):
    data = (folder / name).read_bytes(); return {"file": base + address, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}

def mac(address, size=0, sum=""): return {"file": base + address, **({"size": size, "sha256": sum} if sum else {})}

apple = releases.get("mac", {}); out = {**{k: {"v": releases[k][0], **file(*releases[k][1:])} for k in ("setup", "launcher")}, **({"mac": {"v": apple["launcher"][0], **mac(*apple["launcher"][1:])}} if apple else {}), "versions": []}
for number, name, text in history:
    v = number.lstrip("v")
    if v in releases: date, address, local = releases[v]; out["versions"].append({"v": v, "name": name, "text": text, "date": date, **file(address, local), **({"mac": mac(*apple[v])} if v in apple else {})})
json.dump(out, sys.stdout, ensure_ascii=False, indent=1); print()
