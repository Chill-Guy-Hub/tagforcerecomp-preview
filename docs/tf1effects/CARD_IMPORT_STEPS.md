# Ten mid-size card-import steps

Complete primary functions from the exact-ID inventory (64–124 bytes): steps that read a card id from a hand entry, a field
slot or a reference and ask a libehsys import (or a native step) about it, plus two small enqueue/resolve steps. Base is
`09E6B800`; plain `libduel_eng` swaps relocate calls and data for every module copy. Imports are called with
`callNidKeepRegs`, the argument registers exactly as the originals leave them. Imports without a name in `ehsys.h` are
named after their NID (`Import<NID>`); no card or effect semantics are inferred.

| EU root | Offset | Bytes | Replacement | Behaviour |
| --- | --- | --- | --- | --- |
| 09E727A0 | 6FA0 | 88 | HandCardIsImportValue | selector (arg 1) = 11: hand entry (arg 2) of player arg 0, card id asked of import `98E07D26`, true when it returns 22 |
| 09E7E78C | 12F8C | 108 | SlotCardImportDistance | slot (arg 0, arg 1) card 6110: 20000; else 10000 minus import `747753B8` of the card id |
| 09E9A2D4 | 2EAD4 | 116 | RequestHandImportGateA | arg 0 ≠ request record word, selector 11: import `0A67ED6C` of the hand card, 2048 when nonzero |
| 09E9A348 | 2EB48 | 116 | RequestHandMonsterGate | same with `CardIsMonster` (`E5738C32`) |
| 09EDC98C | 7118C | 116 | ReferenceCardIsMonster | reference kind 22 and mode 14: `CardIsMonster` of the hand-table card named by its halfword at +20 |
| 09F635F8 | F7DF8 | 64 | ClaimOffsetFlag | byte at arg 0 + import `A64E402F` + 204: when zero set to 1 and return 1, else 0 |
| 09EB321C | 47A1C | 116 | EnqueueCommand23Once | guard word `09F7BC54` zero: set it, store 1 (2 for the local player) at `09F7D474`, enqueue command 0x23 (bit 15 when arg 0 ≠ 0) |
| 09EB9F60 | 4E760 | 104 | ResolvedKeyMatchesReference | `09F45FEC(arg 1, arg 2, 0)` low half = 0xFFFF or the key built from reference byte 2: 1, else 0 |
| 09EC3C2C | 5842C | 112 | EffectiveCardMatchesHalfword | slot halfword at +8 nonzero and `09F4ABF0(player, slot)` equals the halfword at arg 0 |
| 09EC5798 | 59F98 | 124 | SlotStepReturnsZero | player (arg 1) ≠ the reference's player bit, slot holds a card: `09F537D8` returns 0 |

Return sites, scratch registers, HI/LO and r1 left by the originals are reproduced.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/card_import_steps/native_driver.cpp decomp/libduel_eng/card_import_steps.cpp -o /tmp/card_import_steps.so
python3 tools/test/tf1effects/card_import_steps/native_differential.py --prx /private/local/libduel_eng.prx --library /tmp/card_import_steps.so
```

Oracle: EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; original instructions under
Unicorn with random registers (edge values in the argument lanes) and random guest memory (player records, request record,
a reference block; values steered to both sides of every comparison), two module bases, 4,096 comparisons per root. The
test driver supplies controlled doubles for `callNidKeepRegs` that report each import to the oracle as a boundary at its
stub offset; native callees are doubles entered at most once. Registers (including HI/LO) and memory are compared at every
boundary and at exit; all instruction offsets of every root are visited. This proves the argument/forwarding contract, not
what the imports do. The run was repeated with undefined-behavior trap instrumentation (1,024 per root) and a deliberate
constant change was detected. Pointer arguments and indices are bounded to the mapped test region.
