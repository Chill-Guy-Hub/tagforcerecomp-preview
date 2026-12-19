# Ten mid-size reference gates

Complete primary functions from the exact-ID inventory (100–120 bytes): gates over a card reference (a card id and two packed
halfwords: player bit 0, kind bits 6..11, selector bits 12..13, an index in the second halfword), the player records and the
request globals. Base is `09E6B800`; plain `libduel_eng` swaps relocate calls and data for every module copy. Shared steps
keep neutral names (EU address in the constant); no card or effect semantics are inferred.

| EU root | Offset | Bytes | Replacement | Behaviour |
| --- | --- | --- | --- | --- |
| 09E9B5D4 | 2FDD4 | 108 | RunStepForKindEightOrNine | low16(arg 0) = 8 or 9: step `09F2DD6C(word 4DC, word 4E0 + word 4E4, 0, 0, 0, 0)`; always clears word `09F7D4C8` |
| 09EBD3B0 | 51BB0 | 120 | QueryThenSlotWordNonzero | `09F4E708(turn player, arg 1, arg 2)` nonzero and the slot's word at +8 is nonzero |
| 09EC763C | 5BE3C | 120 | ReferenceCardIdTier | card id 6575, 6407, 5354: 2; 6540, 5729, 5727, 5617: 1; otherwise 0 |
| 09EC99F8 | 5E1F8 | 100 | ReferencePlayerSlotOccupied | reference player bit = arg 1, arg 2 < 5 (signed), the slot holds a card |
| 09ECAA10 | 5F210 | 108 | ReferenceIdGate5379 | selector 1 with kind 5: 1; card id 5379: `09EC7CD8`; any other id: 1 |
| 09ECD70C | 61F0C | 104 | TableStepThenBitClear | `09EBCB40` nonzero and bit (arg 2) of the halfword at +12 of element (arg 1) is clear |
| 09ED7018 | 6B818 | 100 | ReferenceKindOrCount | kind 35: 1; otherwise `09ED2DF0(player bit, 1, index, 1, 0)` nonzero |
| 09ED7EC4 | 6C6C4 | 104 | OpponentHandAndStepPositive | the opponent has cards in hand and `09ED2FA4` is positive (signed) |
| 09ED805C | 6C85C | 100 | KindOrPhaseOpponentStep | kind 35 or phase 2: `09F4DD80(1 − player bit, 1, 0)` positive (signed); otherwise 0 |
| 09EDAEF0 | 6F6F0 | 108 | OpponentSumPositive | `09F4DA90(1 − player bit)` plus the opponent's hand count is positive (signed) |

Return sites, scratch registers, HI/LO and r1 left by the originals are reproduced.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/reference_gate_steps/native_driver.cpp decomp/libduel_eng/reference_gate_steps.cpp -o /tmp/reference_gate_steps.so
python3 tools/test/tf1effects/reference_gate_steps/native_differential.py --prx /private/local/libduel_eng.prx --library /tmp/reference_gate_steps.so
```

Oracle: EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; original instructions under
Unicorn with random registers (edge values in the argument lanes) and random guest memory (player records, request globals,
a reference block; ids, kinds, selectors, counts and slots steered to both sides of every comparison), two module bases,
4,096 comparisons per root. Native callees are controlled doubles entered at most once; registers (including HI/LO) and
memory are compared at every boundary and at exit; all instruction offsets of every root are visited. The run was repeated
with undefined-behavior trap instrumentation (1,024 per root) and a deliberate constant change was detected. Pointer
arguments and indices are bounded to the mapped test region, as the originals index without a bound check.
