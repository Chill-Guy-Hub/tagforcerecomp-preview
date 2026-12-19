# Ten mid-size request gates

Complete primary functions from the exact-ID inventory (68–128 bytes): steps that record or enqueue a request, or accept a
placement against the request globals. Base is `09E6B800`; plain `libduel_eng` swaps relocate calls and data for every
module copy. Request globals and shared steps keep neutral names (addresses in constants); no card or effect semantics are
inferred.

| EU root | Offset | Bytes | Replacement | Behaviour |
| --- | --- | --- | --- | --- |
| 09E9C76C | 30F6C | 108 | RecordKindEightRequest | table word `09F77888[arg0]` = 1: step `09E80034`; else request globals (kind 8, arg 2, 0, 0, arg 0) |
| 09E9C7D8 | 30FD8 | 108 | RecordKindTenRequest | same with kind 10 |
| 09E9DBEC | 323EC | 92 | EnqueueFlaggedCommand1B | marks `09F7D49C`/`09F7D4A0`; when gate word `09F77DB8` is nonzero enqueues (0x1B, bit 15 when arg 0 ≠ 0; low16(arg 1); 1; 1) through `09F38F00` |
| 09E9E8B4 | 330B4 | 96 | RequestCheckAgainstLastPlayer | arg 0 ≠ `09F77DA0` and arg 1 + arg 2 < 5: placement step `09F5153C`; 2048 when nonzero |
| 09E9F2B8 | 33AB8 | 128 | RequestPlacementUnlessLast | slot < 5, query `09F4E708` nonzero, and not (arg 0 = `09F77DA0` and slot = `09F77DBC`): 2048 |
| 09EABD00 | 40500 | 108 | TurnPlayerPlacementUnlessLast | slot < 5, arg 0 = turn player, query `09F4E708` nonzero, slot ≠ `09F7D498`: 2048 |
| 09EABD6C | 4056C | 88 | TurnPlayerXorSelectionAccepted | arg 1 + arg 2 < 11 and arg 0 = turn player XOR `09F7D494`: resolver `09F4AAF8` nonzero gives 2048 |
| 09EB4514 | 48D14 | 80 | DrainWhilePending | word `09F7D4CC` set: step `09EB4368`, clears the word when `09F7D4C8` is 0, returns 1; else 0 |
| 09EB9A90 | 4E290 | 68 | BitClearThenRevalidate | bit (arg 2) of halfword at arg 0 + 8 + 2·arg 1 set: 0; else `09EB4778` |
| 09E87338 | 1BB38 | 112 | OwnerQueryAtLeastLink | reference byte 2 (player bit 0, index bits 1..5): `09EB4C80` result ≥ the slot's linked word (unsigned) |

Return sites, scratch registers, HI/LO and r1 left by the originals are reproduced.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/request_gate_steps/native_driver.cpp decomp/libduel_eng/request_gate_steps.cpp -o /tmp/request_gate_steps.so
python3 tools/test/tf1effects/request_gate_steps/native_differential.py --prx /private/local/libduel_eng.prx --library /tmp/request_gate_steps.so
```

Oracle: EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; original instructions under
Unicorn with random registers (edge values in the argument lanes) and random guest memory (table, request globals, player
records, a reference block; values steered to both sides of every comparison), two module bases, 4,096 comparisons per root.
Native callees are controlled doubles entered at most once; registers (including HI/LO) and memory are compared at every
boundary and at exit; all instruction offsets of every root are visited. The run was repeated with undefined-behavior trap
instrumentation (1,024 per root) and a deliberate constant change was detected. Pointer arguments and slot indices are
bounded to the mapped test region, as the originals index without a bound check.
