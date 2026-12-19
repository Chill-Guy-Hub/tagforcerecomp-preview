# Ten tail forwarders

Complete primary functions from the exact-ID inventory: ten one-to-six-instruction tail forwarders. Each fixes or moves a few
argument registers and jumps to a shared native step, so that step's result and registers are the forwarder's own. The shared
steps are not part of this change and keep neutral names because their purpose is not established. Base is `09E6B800`;
plain `libduel_eng` swaps relocate calls and data for every module copy.

| EU root | Offset | Bytes | Replacement | Jump target and registers |
| --- | --- | --- | --- | --- |
| 09E7E5C0 | 12DC0 | 8 | ForwardToStep5A224 | `09F5A224`, all arguments unchanged |
| 09EAA77C | 3EF7C | 8 | QueryStepWithSelector5119 | `09EAA640`, argument 1 = 5119 |
| 09EAE3CC | 42BCC | 8 | ZeroSelectorStep | `09EAD110`, argument 1 = 0 |
| 09EB49C8 | 491C8 | 8 | AllBitsSelectorStep | `09EB49D0` (the next entry), argument 2 = 0xFFFFFFFF |
| 09F2B990 | C0190 | 24 | DualArgumentStepA | `09F2B0E0`: (arg0, 11, arg1, arg2, arg3, ...); r2 keeps the old argument 2 |
| 09F2BCEC | C04EC | 24 | DualArgumentStepB | same shape toward `09F2CCB4` |
| 09F2F308 | C3B08 | 16 | ModeFourteenStep | `09F2E9CC`: arguments 3, 4, 5 = 14, 0, 0 |
| 09F623E8 | F6BE8 | 12 | GlobalAddressStep | `09F4BAE0`, argument 1 = address of the unmapped global `09F7DA84` in this module copy |
| 09F625E4 | F6DE4 | 8 | ForwardToStep73DAC | `09E73DAC`, all arguments unchanged |
| 09F62BDC | F73DC | 8 | ForwardToStep715EC | `09E715EC`, all arguments unchanged |

All eight argument registers (r4..r11) reach the callee as in the original; r8..r11 are forwarded untouched except where a row changes them.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/tail_forwarders/native_driver.cpp decomp/libduel_eng/tail_forwarders.cpp -o /tmp/tail_forwarders.so
python3 tools/test/tf1effects/tail_forwarders/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/tail_forwarders.so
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
