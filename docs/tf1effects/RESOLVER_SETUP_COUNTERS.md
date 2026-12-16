# EU resolver setup flags and counters

`ApplyResolverSetupCounters` replaces the complete EU function 09EB3EFC,
module offset 486FC, size 488 bytes, original base 09E6B800. The catalog and
local whole body have no secondary entries. This name describes verified
numeric setup writes, not a recovered symbol, card type or public event API.
Baseline master is 78b90c914c9601839991c0b3309b3bbbb610ad5f.

## Admission and calls

The first argument points to an effect context. The second is an opaque word
used only in a signed-positive test on the class-23 side-decision path. Save
both in native s1/s0, preserving a 16-byte guest frame with saved s0/s1/ra at
+4/+8/+12. Compare the **full word** at module+10C084 with context-byte2 bit 0
XOR context-byte3 bit 6. A mismatch performs no query or setup write and leaves
incoming r2 unchanged; the original argument/comparison residues still change.
No synthetic success/failure Boolean is returned.

Admitted callers query native classification thunk +FC0F0 using the context
card halfword. If the full result is 23, take the class-23 path. Otherwise
query classification **again**, reloading the current card halfword, and take
the class-22 path only if that second full result is 22. Imports may change
context and global data or return different results; caching either the first
classification or the initial context would change the original contract.

All key and classification numbers below are decimal:

| Path | Original setup writes and subsequent gates |
|---|---|
| First classification 23 | Write key 58=1 through +48574. |
| Class23 and fresh context-byte3 bits 4..5 zero | Add one to key 33 through +48688; query category +FC108 with freshly loaded card. |
| Above, full category result one, relevant side differs | Add one to key 34. |
| First classification not23, second classification22 | Write key 57=1. |
| Class22 and fresh group zero | Add one to key 31. |
| Above, fresh full turn word +111C60 equals fresh +10C084 XOR1 | Query category with freshly loaded card. |
| Above and full category result five | Add one to key 32. |

Nonzero context groups stop after setting the seen flag. Other classification
and category words, including negative values, follow their original early
returns. Keys57/58 are packed bits 3/4 at module+10C380. Keys31..34 are words
at module+10C2AC+4*key. Existing native helper ownership is preserved: this
caller does not directly replace those writes or add a new raw-key API.

## Class-23 side decision and precedence

After category one, begin with a false decision. A signed-positive second
argument allows reading the previous 24-byte context's source byte, at current
pointer-22. If its owner bit differs from the current context owner bit, the
decision is immediately true; skip the later card and code checks.

Otherwise, card id4804 compares the full turn word at +111C60 with the current
owner bit, producing a Boolean difference. Other card ids leave the decision
false at this point. Then the current six-bit context code is inspected.
Codes31,32,33 override that decision using context-byte21 bit 1 XOR current
owner bit; other codes retain it. These are numeric codes, not newly assigned
public gameplay events. Card4804 is a verified exception; no card-name meaning
is inferred. A positive argument alone does not justify an unbounded previous
context walk: the original reads exactly the previous source byte here.

All these fields are loaded **after** prior native calls. The original does
not promise immutable context storage, two-valued global words, idempotence,
rollback, a once-per-turn update or unique invocation ownership. Repeating an
admitted group-zero observation adds again. Native counter arithmetic wraps
modulo 2^32, including FFFFFFFF→0. Setting the seen flag does not suppress a
later increment.

## Return state, layout and failure boundaries

Result r2 is the final native residual: unchanged input on admission failure,
a classification/category result on some paths, or the result left by the
last native key helper on others. In particular, do not normalize it to one.
Native setup-key write leaves r2 alone; native increment reads the old key,
writes old+1 and leaves the old read result. Controlled-callee tests also vary
those results to prove the caller does not invent an acknowledgement.

Retain r3/r4/r5/r6 comparison residues, all remaining arguments at native call
boundaries, HI/LO and exact relocated return sites. Restore s0/s1/ra from the
guest frame bytes. The shared `callAt` helper retains all eight argument
registers; the separate module-local import thunks and real native key helpers
are named constants. The context views already assert the 24-byte layout,
card/source widths and payload byte offsets. Neither purity nor regions are
claimed for these arbitrary external queries and native writes.

The original always reads context bytes 2/3 before admission; the card halfword
is read only after admission. The previous-context byte is read only after
category one with a signed-positive second argument. Tests allocate aligned
current/previous contexts; no null-pointer handling, arbitrary pointer validity,
new size check or out-of-domain native key behavior is introduced.

## Evidence and reproducible comparisons

Private historical report:
`roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md`,
lines 7–46, SHA-256
324fe70b9972387c2e87e0dfe82a24b6c9d93dca9cea20c8422694314d9e675a.
The current local generated body starts at line 94964 of `gen/libduel_eng.c`;
its extracted-body SHA-256 is
163535f1a06c6ede5193822496a1604f91a867839828fbd49579f3c45b0ccb16.
The actual PRX oracle is SHA-256
6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Archive files, original instructions, generated bodies and private test outputs
are not published. Only independent C++ and the operator-supplied PRX harness
are committed.

With Unicorn installed, from the source root:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/resolver_setup_counters/native_driver.cpp \
  decomp/libduel_eng/resolver_setup_counters.cpp -o /tmp/resolver.so
python3 tools/test/tf1effects/resolver_setup_counters/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/resolver.so
python3 tools/test/tf1effects/resolver_setup_counters/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/resolver.so --native-keys
```

Seed 486FC, 4096 vectors at each of bases09E6B800 and09000000, produce 8192
caller comparisons per mode. Both modes visit all 122 root instruction offsets.
Compare every GPR/HI/LO, each native entry's state and memory, full relevant
setup globals, current/previous contexts and nested guest frames. Cases vary
both owners, flip bits, all groups and six-bit codes, signed second-word
boundaries, differing first/second classification results, category values,
card4804, payload-side precedence, callee clobbers and callback mutations of
context/global data. Native counters start at zero/one/INT_MAX/INT_MIN/UINT_MAX.
The controlled mode is repeated with undefined-behavior traps.

The `--native-keys` mode executes original +48508,+48574,+48688 bodies, leaving
only classification/category imports controlled. Observed dependency coverage
is 11/27 read instructions, 27/51 write instructions and15/15 increment
instructions. The fixture prints every missing dependency offset; unreachable
clear-bit, negative-key and other packed-read branches are **not** silently
counted as visited. Only keys31..34,57,58 belong to this caller's tested domain.
Those helpers are already integrated and are not counted as new functions.
A fresh rerun of the private historical test also passed47 original-only
scenarios, including repeat-call and wrap counterexamples; that is separate
from the new C++ comparisons.

These are bounded caller/native-key results. Real database semantics, full
resolver/admission integration, actual in-game entrypoint coverage and the
official Windows recorded-session gate are separate requirements. No runtime
or full-game equivalence is inferred from host instruction coverage.

The seven-function and subsequent eight-function private Linux mirror game
builds succeeded, alongside strict GCC/MinGW compilation and the static scanner.
The same documented baseline-only overlays remain necessary. The official
Windows session gate still stops at missing MSYS2 on this host. The eight-swap
vanilla partial-duel run retained matching captures and unchanged original
saves, but **did not reach this resolver function**. No in-game resolver
verification or Windows-gate success is claimed.
