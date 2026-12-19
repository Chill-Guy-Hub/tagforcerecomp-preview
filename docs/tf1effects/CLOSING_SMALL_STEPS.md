# Three small steps

Complete primary functions from the exact-ID inventory. Base is `09E6B800`; plain `libduel_eng` swaps relocate calls and
data for every module copy.

| EU root | Offset | Bytes | Replacement | Behaviour |
| --- | --- | --- | --- | --- |
| 09E7E864 | 13064 | 40 | CalculatedDefenseMinusAttack | runs the field-statistics calculator `09F56DA8` with its output buffer at +20 of a 64-byte frame (return address kept at +12) and returns the defense word (+0x18) minus the attack word (+0x14) |
| 09F178E4 | AC0E4 | 60 | RequestAcceptedFlag | passes the optional pointer at `09F7866C` plus arguments 0..2 to `09F17138`; returns 2048 when its result is nonzero, else 0 |
| 09EB1380 | 45B80 | 64 | PublishCommand49Selector10Nibbles | tail-calls the command publisher `09F62D88` with (49, 10, argument 0, word1); word1 = low16(argument 1) \| (((argument 3 & 0xFF) << 8) \| ((argument 4 & 0xF) << 4) \| (argument 2 & 0xF)) << 16 |

The calculator's output layout is the one used by `ReadCalculatedAttack`/`ReadCalculatedDefense`; the meaning of the
request in `09F17138` and of the packed bytes in the publisher word is not settled, so names stay descriptive.
Return sites, scratch registers and HI/LO left by the originals are reproduced.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/closing_small_steps/native_driver.cpp decomp/libduel_eng/closing_small_steps.cpp -o /tmp/closing_small_steps.so
python3 tools/test/tf1effects/closing_small_steps/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/closing_small_steps.so
```

The oracle requires the EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`, runs the
original instructions under Unicorn with random registers (edge values in the argument lanes) and random guest memory at
two module bases, and compares registers (including HI/LO) and memory at the callee boundary and at exit. Native callees
are controlled doubles. Each root runs 4,096 comparisons with all instruction offsets visited; the run was repeated with
undefined-behavior trap instrumentation (1,024 per root) and a deliberate constant change was detected.

## Not covered

The sweep of functions under 64 bytes leaves two kinds out: 15 functions with secondary entry points (hook granularity
for secondary entries is still open in `docs/DECOMP.md`) and `09F620A4`, a tail jump to a PSP import.
