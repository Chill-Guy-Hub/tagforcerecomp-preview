# Linux validation environment (local, not part of swap pull requests)

Native Linux replays of recorded sessions, with swaps on or off.

```sh
./build.sh elf -j 8                                   # builds swaps in (-D TF_LINUX_DECOMP=OFF to omit)
tools/linux/stage_env.sh --from /path/to/working/linux/install   # tcc/, include/, gen/, jogo/ reused read-only
export TF_SESSION_DIRS=/path/to/dir/with/sessao_*.inputs
tools/linux/replay.sh sessao_YYYYMMDD_HHMMSS _tag     # one replay in gen/linux-replay/
ON_SKIP="libtitle.,libduel_draw." tools/linux/run_matrix.sh SESSION...   # swaps on+verify vs off
```

Known limits (checked 2026-12-19):
- Title swaps deliberately add "Exit to Desktop", so title-driven sessions diverge unless `libtitle.` is skipped.
- With all `libduel_draw` swaps on, duel sessions 232837 and 234557 crash in BOOT `RequestFlagSet` (index far out of range); not caused by libduel_eng swaps. Unisolated; skipped in the matrix.
- Capture equality and zero `TF_DECOMP_VERIFY` mismatches only cover functions the session reaches (see `[decomp] first call of ...`). This is not the official Windows gate.
