#!/bin/bash
# Tries the Mac's launcher on Linux, without a Mac: installing, updating and the launcher changing itself.
#   tools/mac/pretend.sh <a build folder made with -DSBH_PRETEND_MAC=ON> <an empty folder to work in>
# The Mac's own programs (hdiutil, ditto, codesign, open) are small stand-ins here, a "disk" is a .tar, and GitHub is this PC.
set -e; BUILD=$(realpath "$1"); mkdir -p "$2"; W=$(realpath "$2"); cd "$W"; NAME="Schrödinger's Bullet Hell.app"; bad=0
mkdir -p bin web home tmp Applications
cat > bin/hdiutil << 'X'
#!/bin/bash
case $1 in attach) while [ $# -gt 2 ]; do [ "$1" = -mountpoint ] && to=$2; shift; done; [ $# = 2 ] && { [ "$1" = -mountpoint ] || shift; }; tar xf "${@: -1}" -C "$to";; detach) d="${@: -1}"; rm -rf "$d"/* "$d"/.[!.]*;; esac
X
printf '#!/bin/bash\nmkdir -p "$(dirname "$2")" && cp -a "$1" "$2"\n' > bin/ditto; printf '#!/bin/bash\n[ -f "${@: -1}/Contents/Info.plist" ]\n' > bin/codesign
cat > bin/open << X
#!/bin/bash
echo "open \$*" >> "$W/opened.txt"; [ "\$1" = -W ] && { shift 2; exec "\$1"/Contents/MacOS/*; }; [[ \$1 = *.app ]] && "\$1"/Contents/Resources/Launcher --home "$W/games" --from http://127.0.0.1:8123/versions.json > /dev/null 2>&1 & exit 0
X
printf '#!/bin/bash\necho "osascript $*" >> "%s/opened.txt"\n' "$W" > bin/osascript; chmod +x bin/*

game() { # a pretend game: it notes its number and stays open for a second
  rm -rf disk; mkdir -p "disk/$NAME/Contents/MacOS" "disk/$NAME/Contents/Resources/data/text"; echo x > "disk/$NAME/Contents/Info.plist"; echo "[[\"v$1\", \"Name of $1\", \"Text of $1\"]]" > "disk/$NAME/Contents/Resources/data/text/history.json"
  printf '#!/bin/bash\necho "game %s $*" >> "%s/opened.txt"; sleep 1\n' "$1" "$W" > "disk/$NAME/Contents/MacOS/SchrodingersBulletHell"; chmod +x "disk/$NAME/Contents/MacOS/SchrodingersBulletHell"; ln -s /Applications disk/Applications; head -c 3000000 /dev/urandom > "disk/$NAME/Contents/Resources/data/big"; tar cf "web/game-$1.dmg" -C disk .
}
app() { mkdir -p "$1/Contents/Resources" "$1/Contents/MacOS"; echo "$2" > "$1/Contents/Info.plist"; cp "$BUILD/Launcher" "$1/Contents/Resources/"; cp -r "$BUILD/launcher" "$1/Contents/Resources/"; }
entry() { echo "\"file\": \"http://127.0.0.1:8123/$1\"${2:+, \"size\": $(stat -c %s "web/$1"), \"sha256\": \"$(sha256sum "web/$1" | cut -c1-64)\"}"; }
check() { if eval "$2"; then echo "ok     $1"; else echo "WRONG  $1"; bad=1; fi; }
start() { local s=$1; shift; HOME=$W/home XDG_DATA_HOME=$W/home TMPDIR=$W/tmp PATH="$W/bin:$PATH" timeout "$s" "$W/Applications/$NAME/Contents/Resources/Launcher" --home "$W/games" --from http://127.0.0.1:8123/versions.json "$@" > /dev/null 2>&1 || true; }

game 1.7; game 2.0; app "Applications/$NAME" old; sums() { echo "$(sha256sum "web/$1" | cut -c1-64) $(stat -c %s "web/$1")" > "web/$1.sha256"; }; sums game-2.0.dmg
cat > web/versions.json << X
{"mac": {"v": "0.1", $(entry none.dmg)}, "versions": [
 {"v": "2.0", "name": "Name of 2.0", "text": "Two", "date": "2026-12-29", "file": "http://127.0.0.1:8123/no.zip", "size": 5, "sha256": "5", "mac": {$(entry game-2.0.dmg)}},
 {"v": "1.7", "name": "Name of 1.7", "text": "One", "date": "2026-12-27", "file": "http://127.0.0.1:8123/no.zip", "size": 5, "sha256": "5", "mac": {$(entry game-1.7.dmg yes)}},
 {"v": "1.6", "name": "Windows only", "text": "None", "date": "2026-12-27", "file": "http://127.0.0.1:8123/no.zip", "size": 5, "sha256": "5"}]}
X
python3 -m http.server 8123 --bind 127.0.0.1 --directory web > server.txt 2>&1 & server=$!; trap 'kill $server' EXIT; sleep 1
S="home/SchrodingersBulletHell"; mkdir -p "$S/launcher"

echo '{"automatic": true}' > "$S/launcher/launcher.json"; start 8; V="games/versions/2.0"; cat "$S/log.txt" 2> /dev/null | tail -5
check "the newest version is there" '[ -x "$V/$NAME/Contents/MacOS/SchrodingersBulletHell" ]'; check "nothing is left of the download" '[ "$(ls -A games/versions)" = 2.0 ] && [ "$(ls -A $V | wc -l)" = 2 ]'
check "every file has its fingerprint" '(cd "$V" && sha256sum --quiet -c files.txt)'; check "a version for Windows only is not asked for" '! grep -q no.zip server.txt'; check "older ones wait for the player" '[ ! -e games/versions/1.7 ]'

echo '{"skip": true}' > "$S/launcher/launcher.json"; start 8; check "it starts the game by itself, as macOS likes it" 'grep -q "^open -W -n .*versions/2.0/" opened.txt && grep -q "^game 2.0" opened.txt'

game 2.2; sums game-2.2.dmg; rm -rf disk; app "disk/$NAME" new; tar cf web/launcher.dmg -C disk .; sums launcher.dmg
sed -i "s|\"mac\": {\"v\": \"0.1\".*|\"mac\": {\"v\": \"9.9\", $(entry launcher.dmg)}, \"versions\": [{\"v\": \"2.2\", \"name\": \"New\", \"text\": \"New\", \"mac\": {$(entry game-2.2.dmg)}},|" web/versions.json; python3 -m json.tool web/versions.json > /dev/null
echo '{"automatic": true}' > "$S/launcher/launcher.json"; start 12 & sleep 7; cat "$S/launcher/update.txt"
check "the game came first" '[ -d games/versions/2.2 ]'; check "then the launcher changed itself" '[ "$(cat "Applications/$NAME/Contents/Info.plist")" = new ] && [ "$(ls -A Applications | wc -l)" = 1 ]'; check "and opened again" 'grep -q "^open .*Applications/.*app$" opened.txt'
wait %2 2> /dev/null || true; pkill -f "^$W/Applications/.*Launcher" || true
cat opened.txt; [ $bad = 0 ] && echo "all fine"; exit $bad
