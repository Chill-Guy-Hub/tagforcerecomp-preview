#!/bin/sh
# Stage an isolated Linux validation environment next to a freshly built TagForceRecomp ELF.
#
#   tools/linux/stage_env.sh [--from DIR] [--env DIR] [--build DIR]
#
# --from  a working Linux install to reuse (default: $TF_LINUX_SRC): it supplies tcc/ (TinyCC built
#         for Linux), include/, jogo/ (installed game data, linked read-only) and gen/ (translated
#         modules). Nothing in it is modified.
# --env   where the isolated environment is created (default: gen/linux-env, ignored by git).
# --build the CMake build directory holding TagForceRecomp (default: build/linux-elf).
#
# Game data and translated code are never committed: gen/ and jogo/ are ignored by git.
set -eu
cd "$(dirname "$0")/../.."
ROOT=$(pwd)
FROM="${TF_LINUX_SRC:-}"; ENVD="$ROOT/gen/linux-env"; BUILD="$ROOT/build/linux-elf"
while [ $# -gt 0 ]; do
  case "$1" in
    --from) FROM="$2"; shift 2;; --env) ENVD="$2"; shift 2;; --build) BUILD="$2"; shift 2;;
    *) echo "unknown option $1"; exit 2;;
  esac
done
[ -n "$FROM" ] || { echo "set --from DIR (or TF_LINUX_SRC) to a working Linux install"; exit 2; }
for need in TagForceRecomp; do [ -x "$BUILD/$need" ] || { echo "missing $BUILD/$need (cmake --build $BUILD)"; exit 1; }; done
for need in tcc/libtcc.so tcc/include include/psp_rt.h gen/modulos.tsv jogo/PSP_GAME; do
  [ -e "$FROM/$need" ] || { echo "missing $FROM/$need"; exit 1; }
done
mkdir -p "$ENVD"
# The exe always comes from this tree's build; everything else is reused from --from.
cp -f "$BUILD/TagForceRecomp" "$ENVD/TagForceRecomp"
rm -rf "$ENVD/tcc" "$ENVD/include" "$ENVD/tools"
cp -r "$FROM/tcc" "$ENVD/tcc"
cp -r "$BUILD/include" "$ENVD/include" 2>/dev/null || cp -r "$FROM/include" "$ENVD/include"
[ -d "$BUILD/tools" ] && cp -r "$BUILD/tools" "$ENVD/tools"
mkdir -p "$ENVD/gen"
# Translated modules are inputs only; the JIT object cache is private to this environment.
for f in "$FROM"/gen/*.c "$FROM"/gen/modulos.tsv "$FROM"/gen/nids_hle.tsv "$FROM"/gen/module_index.cpp "$FROM"/gen/translated.stamp "$FROM"/gen/translator_version.txt; do
  [ -e "$f" ] && cp -f "$f" "$ENVD/gen/"
done
rm -f "$ENVD/jogo"; ln -s "$FROM/jogo" "$ENVD/jogo"
echo "environment ready: $ENVD"
