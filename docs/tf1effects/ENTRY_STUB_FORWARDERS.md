# Primary entry stubs (first ten)

Primary entries of ten EU functions that consist of consecutive 8-byte stubs: each stub loads a constant request code
(argument 1 unless noted) and tail-calls a shared step. Base is `09E6B800`; plain `libduel_eng` swaps relocate calls for
every module copy.

**Scope and the open point.** Generated hooks fire at the primary address only (`if (e_ == primary) HOOK(...)`), so each
swap replaces the primary stub; the secondary stubs of the same function (reached by direct calls to their own addresses)
keep running the generated code, which is correct but not replaced. Hook granularity for secondary entries is still an open
point in `docs/DECOMP.md`; this PR does not decide it and the reviewers may prefer to hold these until it is settled.

| EU root | Replacement | Primary stub |
| --- | --- | --- |
| 09EA7340 | ForwardCode4559ToStep6850 | forwardCode: step 6850, args 4559 |
| 09EA78C4 | ForwardCode0ToStep772C | forwardCode: step 772C, args 0 |
| 09EA79F4 | ForwardCode5657ToStep78D4 | forwardCode: step 78D4, args 5657 |
| 09EA7B24 | ForwardCode5129ToStep7A04 | forwardCode: step 7A04, args 5129 |
| 09EA7B94 | ForwardCode5796ToStep7A04 | forwardCode: step 7A04, args 5796 |
| 09EA82A4 | ForwardCode5222ToStep6D54 | forwardCode: step 6D54, args 5222 |
| 09EA84C8 | ForwardFirstCode6066ToStep6C0C | forwardCodeAsFirst: step 6C0C, args 6066 |
| 09EA8B80 | ForwardCode4667Count3ToStep8A90 | forwardCodeAndCount: step 8A90, args 4667, 3 |
| 09EAA910 | ForwardCode5268ToStepA640 | forwardCode: step A640, args 5268 |
| 09EAAA28 | ForwardCode4559ToStepA508 | forwardCode: step A508, args 4559 |

Shared steps keep neutral names (`StepXXXX`, EU offset) because their purpose is not established; the constant codes are
not interpreted. Scratch registers and HI/LO left by the originals are reproduced.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/entry_stub_forwarders/native_driver.cpp decomp/libduel_eng/entry_stub_forwarders.cpp -o /tmp/entry_stub_forwarders.so
python3 tools/test/tf1effects/entry_stub_forwarders/native_differential.py --prx /private/local/libduel_eng.prx --library /tmp/entry_stub_forwarders.so
```

Oracle: EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; original instructions under
Unicorn, random registers (edge values in argument lanes), two module bases, 4,096 comparisons per root, registers
(including HI/LO) and memory compared at the shared-step boundary and at exit, all primary-stub instructions visited. The
root size ends at the first secondary entry. The run was repeated with undefined-behavior trap instrumentation and a
deliberate constant change was detected.
