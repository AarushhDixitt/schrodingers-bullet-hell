#!/bin/bash
# Uses the launcher the way a player does, on a Mac:   try-launcher.sh <folder with both .dmg files> <folder for the pictures>
# It installs 2.0 from the real GitHub, updates that to the version made here, starts it, and lets the launcher change itself.
set -e; export LC_ALL=en_US.UTF-8; FILES=$(cd "$1" && pwd); OUT=$2; mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd); HERE=$(cd "$(dirname "$0")" && pwd); bad=0
SAVES="$HOME/Library/Application Support/SchrodingersBulletHell"; NAME="Schrödinger's Bullet Hell"; APP="/Applications/$NAME.app"; ID=io.github.aarushhdixitt.tachyon; WEB=http://127.0.0.1:8123
check() { if eval "$2"; then echo "ok     $1"; else echo "WRONG  $1"; bad=1; fi; }
until_ok() { local n=$1; shift; for ((i = 0; i < n; i++)); do eval "$1" && return 0; sleep 1; done; return 0; } # waits for something, at most so many seconds
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; } # a program that may wait for a click nobody makes gets so many seconds
picture() { limit 15 screencapture -x "$OUT/$1.png" || echo "no picture"; }
leave() { limit 10 osascript -e "tell application id \"$1\" to quit" || true; until_ok 25 "! pgrep -x $2 > /dev/null"; } # a slow Mac without a graphics card needs a while
options() { mkdir -p "$SAVES/launcher"; echo "$1" > "$SAVES/launcher/launcher.json"; }
begin() { limit 8 open "$APP" --args --from "$WEB/$1" || echo "(macOS did not say that it is open)"; }
sw_vers; uname -m; pkill -x SchrodingersBulletHell || true; rm -rf "$SAVES" "$APP"

date +%T; echo "----- the launcher, as if a browser had downloaded it"
disk=$(mktemp -d); hdiutil attach -quiet -nobrowse -readonly -mountpoint "$disk" "$FILES/SBH_TachyonEdition-Launcher.dmg"; ls -la "$disk"; ditto "$disk/$NAME.app" "$APP"; hdiutil detach -quiet "$disk"
xattr -wr com.apple.quarantine "00c1;$(printf %x "$(date +%s)");Safari;" "$APP" # marked as downloaded, and allowed with "Open Anyway"

mkdir -p web; cp "$FILES"/* web/; V=$(plutil -extract CFBundleShortVersionString raw "$APP/Contents/Info.plist"); python3 - "$V" "$WEB" "$HERE/../releases.json" << 'X'
import json, sys
v, web, releases = sys.argv[1], sys.argv[2], json.load(open(sys.argv[3])); there = "https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/download/"
old = {"v": "2.0", "name": "Curved space", "text": "The old one", "date": "2026-12-29", "mac": dict(zip(("file", "size", "sha256"), [there + releases["mac"]["2.0"][0], *releases["mac"]["2.0"][1:]]))}
new = {"v": v, "name": "The new one", "text": "The new one", "date": "2026-12-30", "mac": {"file": web + "/SBH_TachyonEdition.dmg"}}
json.dump({"versions": [old]}, open("web/old.json", "w")); json.dump({"versions": [new, old]}, open("web/new.json", "w")); json.dump({"mac": {"v": "9.9", "file": web + "/newer.dmg"}, "versions": [new, old]}, open("web/newer.json", "w"))
X
python3 -m http.server 8123 --bind 127.0.0.1 --directory web > web.txt 2>&1 & server=$!; trap 'kill $server' EXIT; until_ok 90 'curl -s -m 2 $WEB/old.json > /dev/null' # the first time, macOS lets it wait for a while
whole() { local d="$SAVES/versions/$1"; check "$1 is there and whole" '[ -x "$d/$NAME.app/Contents/MacOS/SchrodingersBulletHell" ] && (cd "$d" && shasum -a 256 -c files.txt > /dev/null)'; check "macOS trusts its signature, and it has no mark of a download" 'codesign --verify --strict "$d/$NAME.app" && ! xattr -r "$d/$NAME.app" | grep quarantine'; }

date +%T; echo "----- opened"; begin old.json || true; until_ok 45 "pgrep -x Launcher > /dev/null"; sleep 5; picture 2-opened
if ! pgrep -x Launcher; then echo "(the mark alone was not enough, so it is taken away now)"; pkill -x CoreServicesUIAgent || true; xattr -cr "$APP"; begin old.json; sleep 8; picture 2-opened; fi; check "the launcher is open" 'pgrep -x Launcher'; leave $ID.launcher Launcher; check "and closes" '! pgrep -x Launcher'
date +%T; echo "----- 2.0 from GitHub"; options '{"automatic": true}'; begin old.json; until_ok 60 '[ -d "$SAVES/versions/2.0" ]'; sleep 2; picture 3-installed; leave $ID.launcher Launcher; whole 2.0
date +%T; echo "----- updated to $V"; begin new.json; until_ok 40 '[ -d "$SAVES/versions/$V" ]'; sleep 2; leave $ID.launcher Launcher; whole "$V"; ls "$SAVES/versions"

date +%T; echo "----- the game"; options '{"skip": true}'; begin new.json; sleep 14; picture 4-game; check "the game is open" 'pgrep -x SchrodingersBulletHell'; check "in front of everything" 'lsappinfo info -only bundleid "$(lsappinfo front)" | grep "$ID\""'; check "from its own folder" 'ps -o command= -p "$(pgrep -x SchrodingersBulletHell)" | grep "versions/$V/"'
leave $ID SchrodingersBulletHell; until_ok 8 "! pgrep -x Launcher > /dev/null"; check "the game closes" '! pgrep -x SchrodingersBulletHell'; check "and the launcher with it" '! pgrep -x Launcher'

date +%T; echo "----- a newer launcher"; rm -rf new; mkdir new; ditto "$APP" "new/$NAME.app"; xattr -cr "new/$NAME.app"; plutil -replace CFBundleShortVersionString -string 9.9 "new/$NAME.app/Contents/Info.plist"; codesign --force --sign - "new/$NAME.app"
hdiutil create -quiet -ov -fs HFS+ -format UDZO -volname "$NAME" -srcfolder new web/newer.dmg; echo "$(shasum -a 256 web/newer.dmg | cut -c1-64) $(stat -f %z web/newer.dmg)" > web/newer.dmg.sha256
options '{"automatic": true}'; begin newer.json; until_ok 30 '[ -s "$SAVES/launcher/update.txt" ]'; sleep 16; picture 5-new-launcher; ls -la /Applications | grep -i schr || true; cat "$SAVES/launcher/update.txt"
check "the launcher changed itself" '[ "$(plutil -extract CFBundleShortVersionString raw "$APP/Contents/Info.plist")" = 9.9 ]'; check "and is open again" 'pgrep -x Launcher'; check "nothing is left over" '[ -z "$(ls -A /Applications | grep "new launcher")" ]'; leave $ID.launcher Launcher

date +%T; echo "----- what a player sees the first time"; rm -rf "$APP"; ditto "new/$NAME.app" "$APP"; xattr -w com.apple.quarantine "0081;$(printf %x "$(date +%s)");Safari;" "$APP"; limit 20 spctl --assess --verbose "$APP" || true; begin old.json; picture 6-first-time

cat "$SAVES"/launcher*.txt; cp "$SAVES"/launcher*.txt "$OUT/"; cp ~/Library/Logs/DiagnosticReports/Launcher* "$OUT/" 2> /dev/null && bad=1
for p in "$OUT"/*.png; do n=$(basename "$p" .png); sips -s format jpeg -s formatOptions 65 -Z 1280 "$p" --out "/tmp/$n.jpg" > /dev/null && { echo "BEGIN $n"; base64 -b 4000 -i "/tmp/$n.jpg"; echo "END $n"; }; done
exit $bad
