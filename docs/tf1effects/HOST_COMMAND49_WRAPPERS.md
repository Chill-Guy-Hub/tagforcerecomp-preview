# Ten EU command-49 publisher wrappers

Complete primary functions from the exact-ID inventory. Each is a short EU body that
sets the four argument registers and jumps (tail call) to the shared command publisher
`09F62D88`, so the publisher's result and registers are the wrapper's own. Command 49
and the selectors are opaque protocol numbers; no gameplay meaning is inferred. Base is
`09E6B800`; plain `libduel_eng` swaps relocate calls for every module copy.

| EU root | Offset | Bytes | Replacement | Selector | word0 | word1 |
| --- | --- | --- | --- | --- | --- | --- |
| 09EB1138 | 45938 | 20 | PublishCommand49Selector1 | 1 | arg0 | 0 |
| 09EB114C | 4594C | 20 | PublishCommand49Selector2 | 2 | arg0 | arg1 |
| 09EB1290 | 45A90 | 20 | PublishCommand49Selector4 | 4 | 231 | arg0 |
| 09EB12A4 | 45AA4 | 20 | PublishCommand49Selector5 | 5 | arg0 | arg1 |
| 09EB12B8 | 45AB8 | 32 | PublishCommand49Selector6 | 6 | arg0 | low16(arg1) \| low16(arg2) << 16 |
| 09EB12F8 | 45AF8 | 20 | PublishCommand49Selector8 | 8 | arg0 | 0 |
| 09EB130C | 45B0C | 28 | PublishCommand49Selector9Flagged | 9 | arg0 | 0xFF0000 \| low16(arg1) |
| 09EB1328 | 45B28 | 32 | PublishCommand49Selector9Packed | 9 | arg0 | low16(arg1) \| low16(arg2) << 16 |
| 09EB13C0 | 45BC0 | 20 | PublishCommand49Selector11 | 11 | 0 | 0 |
| 09EB13D4 | 45BD4 | 20 | PublishCommand49Selector12 | 12 | arg0 | 0 |

The two selector-9 wrappers are different real functions and are not merged. Where the
original builds the packed word in r2/r3, those scratch values stay visible to the
publisher exactly as in the original; r8..r11 and all other registers are forwarded
unchanged. A merged earlier swap covers the selector 7 form of this family.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/host_command49_wrappers/native_driver.cpp \
  decomp/libduel_eng/host_command49_wrappers.cpp -o /tmp/host49.so
python3 tools/test/tf1effects/host_command49_wrappers/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/host49.so
```

The oracle requires the EU PRX SHA256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` and runs the
original instructions under Unicorn with random registers (plus 0, 1, 0xFFFF,
0x10000, 0x80000000 and 0xFFFFFFFF in the argument lanes) at two module bases. The
publisher is a controlled double that checks the four words it receives, requires
exactly one call, and returns random registers. Each root is compared on 1,024
cases (512 per base) with all of its instruction offsets visited; the run was
repeated with undefined-behavior trap instrumentation.

## Limits

The publisher is a controlled double. No recorded vanilla session reaches these ten
functions, so no runtime parity is claimed. Effectful swaps declare no purity or regions.
