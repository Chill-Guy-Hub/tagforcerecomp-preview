# Ten EU constant and global-access leaves

Complete primary functions from the exact-ID inventory. None calls another function. Six
return a constant, two read one module global and two touch a small global block. Base is
`09E6B800`; plain `libduel_eng` swaps relocate data addresses for every module copy. The
purpose of the globals is not established, so they carry offset-based `unknown` names.

| EU root | Offset | Bytes | Replacement | Behavior |
| --- | --- | --- | --- | --- |
| 09E6B800 | 0 | 8 | AlwaysFalseStubA | returns 0 |
| 09EECC10 | 81410 | 8 | AlwaysFalseStubB | returns 0 |
| 09E72798 | 6F98 | 8 | AlwaysTrueStubA | returns 1 |
| 09E830AC | 178AC | 8 | AlwaysTrueStubB | returns 1 |
| 09E9822C | 2CA2C | 8 | AlwaysTrueStubC | returns 1 |
| 09EB18A0 | 460A0 | 8 | AlwaysTrueStubD | returns 1 |
| 09E99AB4 | 2E2B4 | 12 | ReadUnknownHalfword111D1E | returns the unsigned halfword at module offset 0x111D1E |
| 09F17920 | AC120 | 12 | ReadUnknownWord10CF8C | returns the 32-bit word at 0x10CF8C |
| 09E9CDAC | 315AC | 20 | ClearUnknownBlock111CC0 | zeroes the words at 0x111CC0 and 0x111CD0; r3 keeps the upper half of the last store address |
| 09E9C6A8 | 30EA8 | 32 | ReadUnknown00IfUnknown04 | returns the word at 0x111CC0 if the word at 0x111CC4 is nonzero, else 0 |

The constant stubs are real function starts at distinct addresses (a stub at the module
base among them); each is registered once and their intent (for example disabled hooks) is
not claimed. Only r2 (and r3 for the block clear) is written; all other registers and memory
are untouched.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/constant_and_global_leaves/native_driver.cpp \
  decomp/libduel_eng/constant_and_global_leaves.cpp -o /tmp/leaves.so
python3 tools/test/tf1effects/constant_and_global_leaves/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/leaves.so
```

The oracle requires the EU PRX SHA256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` and runs the original
instructions under Unicorn with random registers and random module memory (including zero
and all-ones gate words) at two module bases, comparing registers and memory in full. Each
root is compared on 1,024 cases (512 per base) with all instruction offsets visited; the run
was repeated with undefined-behavior trap instrumentation.

## Runtime evidence and limits

Isolated native Linux replays (not the official Windows gate) of four recorded duel sessions
(`sessao_20261214_231419`, `232837`, `234557`, `224858`) with these swaps compiled in
reached four of the ten: AlwaysFalseStubA, AlwaysTrueStubD, ClearUnknownBlock111CC0 and
ReadUnknown00IfUnknown04. Their final-frame captures were byte-identical to the same replays
with all swaps off. In those replays the title swaps and the `libduel_draw` swaps were
excluded (the former change the title menu on purpose; the latter crash duel sessions on this
Linux build for a reason not yet isolated). Capture equality shows the reached calls did not
change the displayed result; it is not a per-call comparison, because these swaps declare no
purity or regions and so `TF_DECOMP_VERIFY` does not check them. The other six were not reached.
The globals are unexplained.
