# Ten mid-size player-record and request steps

Complete primary functions from the exact-ID inventory (72–120 bytes). They read the player records (`09F79CEC`, stride
`0xFAC`), the first word and a halfword of the request record at `09F7D500`, two flag bytes at `09F788A4`/`09F788BA` or build
request flags for the recorder `09E99404`. Base is `09E6B800`; plain `libduel_eng` swaps relocate calls and data for every
module copy. Shared steps keep neutral names; no card or effect semantics are inferred.

| EU root | Offset | Bytes | Replacement | Behaviour |
| --- | --- | --- | --- | --- |
| 09E6DECC | 26CC | 96 | FieldCountBelowLifePoints | 500 × `CountActiveFieldCardsWithId(4908)` below the player's life points (signed) |
| 09E72740 | 6F40 | 88 | HandFullOrRequestIsZero | hand count ≥ 7 gives 1; else `CountOtherActiveFieldCardsWithId(player, 4999, -1) == 0` |
| 09E7E5C8 | 12DC8 | 80 | FaceDownSlotScore | slot state bit 7 set: 0; else 1 + (slot < 5, signed) |
| 09E7E940 | 13140 | 72 | HandUidStep | decodes the 9-bit UID of hand entry (arg 1) and tail-calls `09F55818` with (arg 0, UID, record offset, arg 3) |
| 09E94100 | 28900 | 96 | ClearBitOrCommit | bit 1 of byte `09F788BA` set: clears bits 6..7 of byte `09F788A4`, returns 1; else runs `09E91FE8` |
| 09E972F4 | 2BAF4 | 116 | RequestSlotOccupied | argument 0 equals the request record word and arg 1 + arg 2 < 5: 2048 when that slot holds a card, else 0 |
| 09E975F0 | 2BDF0 | 100 | RequestPlacementAccepted | same gate; asks `09F5153C` (1 − player, request halfword at `09F7D50E`, player, slot); 2048 when nonzero |
| 09E99478 | 2DC78 | 76 | RequestWithTwoFlags | arg 1 nonzero: flags bit 0 (arg 2 ≠ 0), bit 1 (arg 3 ≠ 0); records (arg 0, 1, low16(arg 1), flags) |
| 09E994C4 | 2DCC4 | 120 | RequestWithFourFlags | as above with bit 0 for arg 2 = 1, bit 1 for arg 3 ≠ 0, bit 2 for arg 2 = 8, bit 3 for arg 2 = 7 |
| 09E99588 | 2DD88 | 84 | RequestWithKindFlags | kind flags only (arg 2 = 1, 8, 7) plus bit 4; tail-calls the recorder with selector 2 |

Return sites, scratch registers, the signed-multiply HI/LO and r1 left by the originals are reproduced. The field-card slot
helper in `duel_data.h` is not used because it does not relocate for other module copies; the new code addresses the slots
through the relocated record base. That helper may deserve its own review.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/player_record_steps/native_driver.cpp decomp/libduel_eng/player_record_steps.cpp -o /tmp/player_record_steps.so
python3 tools/test/tf1effects/player_record_steps/native_differential.py --prx /private/local/libduel_eng.prx --library /tmp/player_record_steps.so
```

Oracle: EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; original instructions under
Unicorn with random registers (edge values in the argument lanes) and random guest memory (player records, request record,
flag bytes; hand counts, life points and slot ids are steered to hit both sides of every comparison), two module bases, 4,096
comparisons per root. Native callees are controlled doubles entered at most once; registers (including HI/LO) and memory
are compared at every boundary and at exit; all instruction offsets of every root are visited. The run was repeated with
undefined-behavior trap instrumentation (1,024 per root) and a deliberate constant change was detected. Slot arguments are
bounded to the mapped test region, as the originals index without a bound check.
