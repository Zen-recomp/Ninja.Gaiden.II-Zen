#!/bin/bash
# RecompLauncher's setup step: builds "Ninja Gaiden II.app" in this folder from the player's own copy, with mac/setup.sh.
#   recomplauncher-setup.sh [--game=<disc image or folder with default.xex>]
# Prints "progress <0-1> <text>" lines. Everything it keeps is in this folder and in recompdata.
set -uo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd -P)"
DATA="${RECOMPLAUNCHER_DATA:-$ROOT/recompdata}"
APP="$ROOT/Ninja Gaiden II.app"; COPY="$DATA/game"; PART="$DATA/game.setup-part"
GAME=""
for a in "$@"; do case "$a" in --game=*) GAME="${a#--game=}" ;; esac; done
progress() { echo "progress $1 $2"; }
XEX_SHA="$(sed -n 's/^XEX_SHA=\([0-9a-f]*\).*/\1/p' "$ROOT/mac/setup.sh")"
is_game() { [ -f "$1/default.xex" ] && [ "$(shasum -a 256 "$1/default.xex" | cut -d' ' -f1)" = "$XEX_SHA" ]; }
free_mb() { df -Pk "$1" | awk 'NR == 2 { print int($4 / 1024) }'; }
device() { df -Pk "$1" | awk 'NR == 2 { print $1 }'; }

# Every file of this release that the app is made of: any change builds again, the same files do not.
VERSION="$(cd "$ROOT" && find WHATS_NEW.md LICENSE LICENSES mac render tools ng2/src ng2/config ng2/*.toml -type f \
  ! -path 'tools/rexglue-mac*' ! -name .DS_Store -print0 | LC_ALL=C sort -z | xargs -0 shasum -a 256 | shasum -a 256 | cut -d' ' -f1)"
BUILT="$DATA/built.txt"
mkdir -p "$DATA/logs" || { echo "Cannot write to $DATA"; exit 1; }
if [ -x "$APP/Contents/MacOS/ng2" ] && [ "$(cat "$BUILT" 2>/dev/null)" = "$VERSION" ] && is_game "$COPY"; then
  progress 1 "Already built"; exit 0
fi
rm -f "$BUILT"

# The compilers need a path without spaces, the library folder usually has one: build through a link.
# The same link every time, so that a build that was stopped goes on.
WORK="/private/tmp/ng2-zen-$(id -u)-$(printf '%s' "$ROOT" | shasum | cut -c1-12)"
mkdir -m 700 "$WORK" 2>/dev/null || { [ -d "$WORK" ] && [ ! -L "$WORK" ] && [ -O "$WORK" ]; } || { echo "Cannot use $WORK"; exit 1; }
ln -sfn "$ROOT" "$WORK/src" || exit 1
trap 'rm -f "$WORK/src"; rmdir "$WORK" 2>/dev/null; rm -rf "$PART"' EXIT
trap 'exit 143' TERM INT HUP

progress 0.01 "Checking this Mac"
# A folder is copied too, so that the game plays when the player's own is gone. On the same APFS disk that takes no space.
if [ -n "$GAME" ] && [ -d "$GAME" ]; then
  if is_game "$COPY"; then GAME="$COPY"
  elif [ ! -f "$GAME/default.xex" ]; then
    echo "wrong-input game No default.xex in that folder. Pick the disc image (.iso), or the folder with the disc's files."; exit 1
  elif ! is_game "$GAME"; then
    echo "wrong-input game This is a different version of the game. The World disc without a title update is needed."; exit 1
  else
    if [ -e "$COPY" ] && ! rmdir "$COPY" 2>/dev/null; then echo "$COPY holds something else. Move it away, then press Set Up again."; exit 1; fi
    DISK="$(device "$DATA")"
    if [ "$(device "$GAME")" != "$DISK" ] || ! mount | grep -F "$DISK on " | grep -q '(apfs'; then
      NEED=$(( $(du -skL "$GAME" | cut -f1) / 1024 + 2500 )); FREE="$(free_mb "$DATA")"
      [ "$FREE" -ge "$NEED" ] || { echo "Not enough free space: $NEED MB needed, $FREE MB free. Free some up, then press Set Up again."; exit 1; }
    fi
    progress 0.02 "Copying the game"
    rm -rf "$PART"; mkdir "$PART" && cp -cRL "$GAME/." "$PART/" && is_game "$PART" && mv "$PART" "$COPY" ||
      { echo "The game's files could not be copied from $GAME."; exit 1; }
    GAME="$COPY"
  fi
elif [ -z "$GAME" ] && is_game "$COPY"; then GAME="$COPY"
fi

LOG="$DATA/logs/setup.log"
NG2_SUPPORT="$DATA" NG2_SETTINGS="$DATA/settings.ini" \
  bash "$WORK/src/mac/setup.sh" --app-folder "$WORK/src" ${GAME:+"$GAME"} 2>&1 </dev/null | tee "$LOG" | while IFS= read -r line; do
  case "$line" in
    "== Getting the ReXGlue SDK"*)     progress 0.03 "Downloading the ReXGlue SDK" ;;
    "== Reading your game"*)           progress 0.04 "Reading your game" ;;
    "Copying the game: "*)             n="${line#Copying the game: }"; n="${n%\%}"
                                       progress "$(awk -v n="$n" 'BEGIN { printf "%.2f", 0.04 + 0.16 * n / 100 }')" "$line" ;;
    "== Translating the game's code"*) progress 0.20 "Translating the game's code" ;;
    "== Compiling the game"*)          progress 0.25 "Compiling the game (the long step)" ;;
    "== Making the app"*)              progress 0.95 "Making the app" ;;
    \[*/*\]*) n="${line#[}"; n="${n%%]*}"
      progress "$(awk -v d="${n%/*}" -v t="${n#*/}" 'BEGIN { printf "%.2f", 0.25 + 0.68 * (t > 0 ? d / t : 0) }')" "Compiling the game (${n%/*} of ${n#*/})" ;;
  esac
done
rc=${PIPESTATUS[0]}
if [ "$rc" -eq 0 ] && [ ! -x "$APP/Contents/MacOS/ng2" ]; then rc=1; fi
if [ "$rc" -ne 0 ]; then
  why="$(grep '^ERROR: ' "$LOG" | tail -1)"; why="${why#ERROR: }"
  case "$why" in
    *"different version of the game"*) echo "wrong-input game This is a different version of the game. The World disc without a title update is needed." ;;
    "the disc image cannot be used"*|"no default.xex"*) echo "wrong-input game This is not a disc image or folder of Ninja Gaiden II." ;;
    "the game was not found"*) echo "wrong-input game Pick your copy of the game (.iso, or the folder with default.xex)." ;;
    "Apple's Command Line Tools are missing"*)
      echo "Apple's free Command Line Tools are missing."
      echo "Open Terminal, run  xcode-select --install  and click Install. When it is done, press Set Up again." ;;
    "") tail -8 "$LOG"; echo "The build stopped (code $rc)." ;;
    *) grep -v '^$' "$LOG" | tail -6; echo "$why" ;;
  esac
  exit "$rc"
fi
progress 0.98 "Cleaning up build files"
bash "$WORK/src/mac/cleanup.sh" --all >> "$LOG" 2>&1 || true
echo "$VERSION" > "$BUILT"
progress 1 "Ready"
