#!/bin/sh
# Run each given session twice on the Linux runtime: swaps on with TF_DECOMP_VERIFY, and swaps off,
# then compare the capture of the final frame byte for byte. Usage: run_matrix.sh SESSION...
# Env: VERIFY_ONLY (default libduel_eng.), ON_SKIP (swaps left out of the "on" run, default "libtitle.":
# the title swaps intentionally change the title menu, so title-driven sessions diverge by design),
# plus everything replay.sh reads.
set -u
cd "$(dirname "$0")/../.."
for S in "$@"; do
  LAST=$(tr ',' '\n' < "${TF_SESSION_DIRS%%:*}/$S.inputs" | grep : | tail -1 | cut -d: -f1)
  export ENDF="${ENDF:-}"; E=${ENDF:-$((LAST + 600))}
  ENDF=$E SNAPS=$E TF_DECOMP_SKIP="${ON_SKIP-libtitle.}" TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY="${VERIFY_ONLY:-libduel_eng.}" tools/linux/replay.sh "$S" _on > /dev/null 2>&1
  ENDF=$E SNAPS=$E TF_DECOMP=off tools/linux/replay.sh "$S" _off > /dev/null 2>&1
  A="gen/linux-replay/${S}_on/gen/snap_$E.bmp"; B="gen/linux-replay/${S}_off/gen/snap_$E.bmp"
  if [ -f "$A" ] && [ -f "$B" ] && cmp -s "$A" "$B"; then R=IDENTICAL; else R=DIFFERENT_OR_MISSING; fi
  echo "$S frame=$E on_exit=$(cat gen/linux-replay/${S}_on/exit.txt) off_exit=$(cat gen/linux-replay/${S}_off/exit.txt) final_capture=$R mismatches=$(grep -c 'MISMATCH' gen/linux-replay/${S}_on/log.txt)"
done
