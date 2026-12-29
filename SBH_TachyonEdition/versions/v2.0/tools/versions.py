#!/usr/bin/env python3
"""Writes versions.json, the list the launcher reads from GitHub.

    tools/versions.py list.json releases.json files/ [--base address] > versions.json

list.json      data/text/history.json: number, name and what was new
releases.json  where each version's .zip will be, and its date: {"1.3": ["2026-12-26", "tachyon-v1.3/SBH_TachyonEdition.zip", "SBH_TachyonEdition-v1.3.zip"]}
               The last one is its name in files/, from which the size and the fingerprint are taken. "setup" is the installer and "launcher" what it fetches: [version, address, name in files/]
A version without an entry in releases.json is left out."""
import hashlib, json, pathlib, sys

args = sys.argv[1:]; base = "https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/download/"
if "--base" in args: i = args.index("--base"); base = args[i + 1]; del args[i:i + 2]
history, releases, folder = json.load(open(args[0], encoding="utf-8")), json.load(open(args[1], encoding="utf-8")), pathlib.Path(args[2])

def file(address, name):
    data = (folder / name).read_bytes(); return {"file": base + address, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}

out = {**{k: {"v": releases[k][0], **file(*releases[k][1:])} for k in ("setup", "launcher")}, "versions": []}
for number, name, text in history:
    v = number.lstrip("v")
    if v in releases: date, address, local = releases[v]; out["versions"].append({"v": v, "name": name, "text": text, "date": date, **file(address, local)})
json.dump(out, sys.stdout, ensure_ascii=False, indent=1); print()
