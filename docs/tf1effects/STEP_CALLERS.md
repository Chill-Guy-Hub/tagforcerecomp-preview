# Ten small step callers

Complete primary functions from the exact-ID inventory: ten short callers that prepare a few arguments, make one or two native
calls and return or reshape the result (select between two queries, test a signed count, request an effective card id, read a
slot's card id, default a flag byte, build a packed header word, chain two steps, test a reference's kind and flag, and limit a
step to monster slots). Shared steps keep neutral names where their purpose is not established. Base is `09E6B800`; plain
`libduel_eng` swaps relocate calls and data for every module copy.

| EU root | Offset | Bytes | Replacement | Behaviour |
| --- | --- | --- | --- | --- |
| 09E6EB64 | 3364 | 48 | SelectQueryByFlag | nonzero argument 3: query `09F4E574`; zero: query `09F4E708`; result is the callee's |
| 09E6FA0C | 420C | 32 | CountIsPositive | `09EB2F2C` result > 0 (signed) |
| 09E7E7F8 | 12FF8 | 52 | RequestEffectiveCardId | effective card id of argument 0 (`09F4ABF0`), then request (arg0, 5498, id) through `09F24428` |
| 09E7E82C | 1302C | 56 | CardIdOfSlotStep | (player, slot): the slot's 13-bit card id becomes argument 0 of `09EABC4C`; r2 keeps the full halfword |
| 09E93AD4 | 282D4 | 40 | DefaultFlagThenCommit | flag byte at `09F788BC` set to 30 when zero, then `09E91FE8` |
| 09E9C67C | 30E7C | 44 | MaskedRequestResult | request (arg0, 0xFFFE, arg1) through `09F243C8`; result 8 or 0 |
| 09E9CDF8 | 315F8 | 40 | PackedHeaderStep | header = bit 0 of arg0 in bit 31, tag 0x500000, low16(arg1); tail-calls `09ED12E0` with (header, 0, 0) |
| 09EB3ECC | 486CC | 48 | ProbeThenApply | probe `09E8E568`; when nonzero apply `09EB3E88` with (26, 1), else 0 |
| 09ED91D4 | 6D9D4 | 60 | KindFifteenFlagDiffers | kind 15 and bit 5 of byte 22 differs from the player bit |
| 09F11448 | A5C48 | 44 | SlotLimitedStep | argument 2 below 5 (signed): `09ED5AB0`, else 0 |

The return site after every non-tail call, the scratch registers and HI/LO the originals leave are reproduced.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/step_callers/native_driver.cpp decomp/libduel_eng/step_callers.cpp -o /tmp/step_callers.so
python3 tools/test/tf1effects/step_callers/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/step_callers.so
```

The oracle requires the EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` and runs the
original instructions under Unicorn with random registers (plus edge values in the argument lanes) and random guest
memory in which the fields read are varied, at two module bases. Native callees are controlled doubles that check what
they receive, require the expected number of calls and return random registers; the full register state (including
HI/LO) and all listed memory are compared at every boundary and at exit. Each root runs 4,096 comparisons (2,048 per
base) with all instruction offsets visited; the run was repeated with undefined-behavior trap instrumentation (1,024
per root) and a deliberate constant change was detected.

## Limits

The callees are controlled doubles. Effectful swaps declare no purity or regions, so `TF_DECOMP_VERIFY` does not check
them per call. The official Windows session gate was not run; replay reach is reported on the pull request.
