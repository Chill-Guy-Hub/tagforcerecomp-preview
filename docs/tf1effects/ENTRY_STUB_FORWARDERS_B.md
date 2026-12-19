# Primary entry stubs (last five)

Primary entries of five EU functions that consist of consecutive 8-byte stubs: each stub loads a constant request code
(argument 1 unless noted) and tail-calls a shared step. Base is `09E6B800`; plain `libduel_eng` swaps relocate calls for
every module copy.

**Scope and the open point.** Generated hooks fire at the primary address only (`if (e_ == primary) HOOK(...)`), so each
swap replaces the primary stub; the secondary stubs of the same function (reached by direct calls to their own addresses)
keep running the generated code, which is correct but not replaced. Hook granularity for secondary entries is still an open
point in `docs/DECOMP.md`; this PR does not decide it and the reviewers may prefer to hold these until it is settled.

| EU root | Replacement | Primary stub |
| --- | --- | --- |
| 09EAAB88 | ForwardCode5200ToStepA508 | forwardCode: step A508, args 5200 |
| 09EAB264 | ForwardCode4481ToStepB154 | forwardCode: step B154, args 4481 |
| 09EAB56C | ForwardCode5453ToStepA508 | forwardCode: step A508, args 5453 |
| 09EABA28 | ForwardInvertedCode4967ToStepB830 | forwardInvertedFirst: step B830, args 4967 |
| 09EABC24 | ForwardCode4738ToStepA508 | forwardCode: step A508, args 4738 |

Shared steps keep neutral names (`StepXXXX`, EU offset) because their purpose is not established; the constant codes are
not interpreted. Scratch registers and HI/LO left by the originals are reproduced.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/entry_stub_forwarders_b/native_driver.cpp decomp/libduel_eng/entry_stub_forwarders_b.cpp -o /tmp/entry_stub_forwarders_b.so
python3 tools/test/tf1effects/entry_stub_forwarders_b/native_differential.py --prx /private/local/libduel_eng.prx --library /tmp/entry_stub_forwarders_b.so
```

Oracle: EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; original instructions under
Unicorn, random registers (edge values in argument lanes), two module bases, 4,096 comparisons per root, registers
(including HI/LO) and memory compared at the shared-step boundary and at exit, all primary-stub instructions visited. The
root size ends at the first secondary entry. The run was repeated with undefined-behavior trap instrumentation and a
deliberate constant change was detected.
