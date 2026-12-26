#!/bin/bash
# Installs the app from a .dmg the way a player does, starts it a few times and takes pictures:   try.sh <the .dmg> <folder for the pictures>
# It fails if the game closes by itself or its log speaks of an error.
set -e; DMG=$1; OUT=$2; mkdir -p "$OUT"; bad=0
SAVES="$HOME/Library/Application Support/SchrodingersBulletHell"
disk=$(hdiutil attach -nobrowse -readonly "$DMG" | grep -o '/Volumes/.*' | tail -1); echo "on the disk:"; ls -la "$disk"
rm -rf /Applications/Schr*Bullet\ Hell.app; ditto "$disk/"Schr*.app "/Applications/$(basename "$disk"/Schr*.app)"; hdiutil detach -quiet "$disk" || true
app=$(echo /Applications/Schr*Bullet\ Hell.app); codesign --verify --strict --verbose=2 "$app"; sw_vers; uname -m

try() { # a name for the picture, how long to wait, the game's own options
  local name=$1 wait=$2; shift 2; echo; echo "----- $name: $*"
  open -n "$app" --args "$@"; sleep "$wait"
  screencapture -x "$OUT/$name.png" || echo "no picture"
  if pgrep -x SchrodingersBulletHell > /dev/null; then echo "still running"; ps -o %cpu,rss,time -p "$(pgrep -x SchrodingersBulletHell | head -1)"; else echo "IT CLOSED"; bad=1; fi
  osascript -e 'tell application id "io.github.aarushhdixitt.tachyon" to quit' || true; sleep 4
  if pgrep -x SchrodingersBulletHell > /dev/null; then echo "Command Q did not close it"; bad=1; pkill -x SchrodingersBulletHell || true; sleep 1; fi
  cp "$SAVES/log.txt" "$OUT/$name-log.txt" && cat "$OUT/$name-log.txt" || bad=1
  if grep -qi "shader:\|shader program:\|missing file\|could not\|no window\|no OpenGL\|has no gl" "$OUT/$name-log.txt"; then echo "THE LOG SPEAKS OF AN ERROR"; bad=1; fi
}
try start 12
try title 15 --no-box
try run 25 --no-box --start rush 4 --watch
cp ~/Library/Logs/DiagnosticReports/Schrodingers* "$OUT/" 2> /dev/null && bad=1
ls -l "$OUT" "$SAVES"; exit $bad
