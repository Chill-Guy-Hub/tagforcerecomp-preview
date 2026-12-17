#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if command -v python3 >/dev/null 2>&1; then
    exec python3 "$root/tools/build/build.py" "$@"
fi
if command -v python >/dev/null 2>&1; then
    exec python "$root/tools/build/build.py" "$@"
fi
echo "Python 3 is required." >&2
exit 1
