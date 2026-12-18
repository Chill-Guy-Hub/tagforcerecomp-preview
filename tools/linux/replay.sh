#!/bin/sh
# Replay a recorded session on the native Linux runtime in an isolated work directory.
#
#   tools/linux/replay.sh SESSION [TAG]
#
# SESSION   name of logs/SESSION.inputs (+ logs/SESSION_ms0 save copy), looked up in $TF_SESSION_DIRS
#           (colon separated), then in the environment's logs/ and gen/logs/.
# TAG       suffix for the work directory, so several runs (swaps on/off) stay side by side.
# Environment: TF_LINUX_ENV (default gen/linux-env, from stage_env.sh), ENDF (last frame),
#   TF_DECOMP / TF_DECOMP_SKIP / TF_DECOMP_VERIFY / TF_DECOMP_VERIFY_ONLY (swap control),
#   SNAPS=a,b,c (capture frames), TIMEOUT (seconds, default 1800).
# Output: gen/linux-replay/SESSION+TAG/{log.txt,exit.txt,logs/,snap_*.bmp}. The game data and the
# installation are never written; the saves are the session's own ms0 copy.
set -eu
cd "$(dirname "$0")/../.."
ROOT=$(pwd)
S="${1:?session name}"; TAG="${2:-}"
ENVD="${TF_LINUX_ENV:-$ROOT/gen/linux-env}"
[ -x "$ENVD/TagForceRecomp" ] || { echo "run tools/linux/stage_env.sh first"; exit 1; }
LOGD=""
OLDIFS=$IFS; IFS=:
for d in ${TF_SESSION_DIRS:-} "$ENVD/logs" "$ROOT/gen/logs" "$ROOT/logs"; do
  [ -n "$d" ] && [ -f "$d/$S.inputs" ] && { LOGD="$d"; break; }
done
IFS=$OLDIFS
[ -n "$LOGD" ] || { echo "no $S.inputs (set TF_SESSION_DIRS)"; exit 1; }
IN="$LOGD/$S.inputs"
W="$ROOT/gen/linux-replay/$S$TAG"
rm -rf "$W"; mkdir -p "$W/logs" "$W/gen"
[ -d "$LOGD/${S}_ms0" ] && cp -r "$LOGD/${S}_ms0" "$W/ms0"
LAST=$(tr ',' '\n' < "$IN" | grep : | tail -1 | cut -d: -f1)
END="${ENDF:-$((LAST + 600))}"
SNAPLIST="${SNAPS:-$END}"
export TF_LOG_DIR="$W/logs" TF_INI="$W/logs/test.ini" TF_KEEP_CWD=1 NO_PACE=1 NO_AUDIO=1
export TF_NO_ISO_CACHE=1 TF_GPU=0 TF_NO_DIALOG=1 TF_CONFIRM_AUTO=0 SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
export EXIT_FRAME=$((END + 1)) AUTO_PRESS_FILE="$IN" SNAP_FRAME="$SNAPLIST"
grep -q '^\[mpeg\]' "$LOGD/$S.log" 2>/dev/null || export TF_NO_MOVIES=1
echo "replaying $S to frame $END -> $W"
set +e
(cd "$W" && timeout "${TIMEOUT:-1800}" "$ENVD/TagForceRecomp" --data "$ENVD/jogo" > "$W/stdout.txt" 2>&1)
echo "$?" > "$W/exit.txt"
cat "$W"/logs/*.log "$W/stdout.txt" > "$W/log.txt" 2>/dev/null
echo "exit=$(cat "$W/exit.txt")"
grep -E '\[decomp\] (MISMATCH|first call|.*swapped)|CRASH|\[jit\]' "$W/log.txt" | sort -u | head -40
