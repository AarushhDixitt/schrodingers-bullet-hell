#!/bin/bash
# Installs the app from a .dmg the way a player does, starts it a few times and takes pictures:   try.sh <the .dmg> <folder for the pictures>
# It fails if the game closes by itself or its log speaks of an error.
set -e; export LC_ALL=en_US.UTF-8; DMG=$1; OUT=$2; mkdir -p "$OUT"; bad=0
SAVES="$HOME/Library/Application Support/SchrodingersBulletHell"
disk=$(mktemp -d); hdiutil attach -nobrowse -readonly -mountpoint "$disk" "$DMG"; echo "on the disk:"; ls -la "$disk"
name=$(cd "$disk"; echo *.app); app="/Applications/$name"; rm -rf "$app"; ditto "$disk/$name" "$app"; hdiutil detach -quiet "$disk" || true
codesign --verify --strict --verbose=2 "$app"; sw_vers; uname -m

try() { # a name for the picture, how long to wait, the game's own options
  local name=$1 wait=$2; shift 2; echo; echo "----- $name: $*"
  open -n "$app" --args "$@"; sleep "$wait"
  screencapture -x "$OUT/$name.png" || echo "no picture"
  if pgrep -x SchrodingersBulletHell > /dev/null; then echo "still running"; ps -o %cpu,rss,time -p "$(pgrep -x SchrodingersBulletHell | head -1)"; else echo "IT CLOSED"; bad=1; fi
  osascript -e 'tell application id "io.github.aarushhdixitt.tachyon" to quit' || true; for i in $(seq 20); do pgrep -x SchrodingersBulletHell > /dev/null || break; sleep 1; done # a slow Mac without a graphics card needs a while
  if pgrep -x SchrodingersBulletHell > /dev/null; then echo "Command Q did not close it"; bad=1; pkill -x SchrodingersBulletHell || true; sleep 1; fi
  cp "$SAVES/log.txt" "$OUT/$name-log.txt" && cat "$OUT/$name-log.txt" || bad=1
  if grep -qi "shader:\|shader program:\|missing file\|could not\|no window\|no OpenGL\|has no gl" "$OUT/$name-log.txt"; then echo "THE LOG SPEAKS OF AN ERROR"; bad=1; fi
}
try start 12
try title 15 --no-box
try run 25 --no-box --start rush 4 --watch
cp ~/Library/Logs/DiagnosticReports/Schrodingers* "$OUT/" 2> /dev/null && bad=1
ls -l "$OUT" "$SAVES"
echo; echo "The pictures as text, for reading them out of the log:   sed -n '/^BEGIN start/,/^END/p' log | sed '1d;$d' | base64 -d > start.jpg"
for p in "$OUT"/*.png; do n=$(basename "$p" .png); sips -s format jpeg -s formatOptions 65 -Z 1280 "$p" --out "/tmp/$n.jpg" > /dev/null && { echo "BEGIN $n"; base64 -b 4000 -i "/tmp/$n.jpg"; echo "END $n"; }; done
exit $bad
