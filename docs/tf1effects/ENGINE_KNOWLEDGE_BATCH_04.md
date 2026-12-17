# EU engine knowledge batch04: ten request/context steps

This contribution contains exactly ten complete primary EU function starts:
two [amount requests](AMOUNT_REQUESTS.md) and eight
[short context steps](SHORT_CONTEXT_STEPS.md). Claim135 uses the upstream
module big-job workflow; the exact active set has ten IDs. PR240 was merged as
5442a5d before this contribution was submitted; those53 functions are excluded.

## Host and instruction checks

- Amount pair:3,360 all-register original-instruction comparisons, repeated
  under undefined-behavior trap instrumentation. All136 root instructions visited.
- Short context steps:65,536 comparisons, repeated under the same trap build.
  All189 root instructions visited. Predicate/record lanes vary independently.
- Pair native-delegate mode:1,680 additional comparisons with the actual
  original protocol25 body under protocol24. All59 root instructions visited;
  dependency67/77 visited, with exact missing offsets in AMOUNT_REQUESTS.md.
- Shared frame regressions:81,920 prior related-callback cases,49,152 queue-step
  cases and81,920 command-producer cases passed after the template change.
- Strict host and MinGW compilation passed. The complete Linux/MinGW mirror
  build passed against real upstream headers. The final official static scan
  found2,983 swaps in the tree and exactly ten new real starts after PR240 merged.

The principal new-root count is68,896 normal comparisons and68,896 sanitizer
repeats, not their sum treated as unique coverage.325 root instruction offsets
were visited. Providers remain bounded controlled doubles except the explicitly
configured protocol25 dependency. No full native effect-policy graph or complete
duel behavior is inferred from host instruction coverage.

## Vanilla compatibility runs and limits

The amount pair was first tested alongside the53 PR240 swaps in a55-swap build:
145 acknowledged ordinary input/read commands, matching frames,14 byte-identical
BMP captures and a normal quit at frame7564. Seven existing swaps were reached;
neither amount root was reached. Only the existing locator was pure/r2 eligible.
That binary SHA is recorded in AMOUNT_REQUESTS.md.

After PR240 merged, the official scanner selected **only the ten new swaps**.
The final isolated vanilla replay used those ten, with VERIFY on. The log reports
exactly `10 swap(s) active (verify on)`. Session:
`sessao_20261217_160631`. All145 ordinary commands matched the prior frames,
all14 BMP captures were byte-identical to the55-swap checkpoint, and quit was
acknowledged at frame7564. Mods were absent; no MISMATCH or crash was reported.
All three original save hashes were unchanged. The actual run binary SHA256 was
`dc476b84ef88a3ca4b2713677fcecc0257ea5508066bc6364e109c22add24850`.

**Zero of the ten new roots were reached.** Their effectful registrations do not
declare purity or regions, and no new eligible runtime comparison was observed.
This is compatibility evidence, not in-game parity for the new functions. The
private audit directory name `runtime63` is historical; it is not the swap count.
The official Windows session gate still requires unavailable `C:\msys64`.
The separate Linux mirror build/replay does not constitute that gate's PASS.
Keep this contribution draft with these limits until the missing gates are met.

## Provenance and reproducibility

Both unit documents provide complete per-root contracts, boundaries, scratch
register obligations, field widths and reproduction commands. Tests hash-gate
the user's EU PRX and load instructions locally. Original bytes, generated C,
raw disassembly, private evidence archives, executables and saves stay private.
Private ledger entries retain exact source locators, hashes, commands and logs.
The whole2488-ID knowledge inventory remains the denominator; these ten do not
complete the module or the overall integration.

## Post-submission test-reporting hardening (17 December 2026)

The historical execution counts above describe the original validation runs,
not a new run at the current PR head. Subsequent commits changed the test
runner's reporting and execution safeguards, not the C++ implementation:

- `a59c4bd` rejects optimized Python execution, which would disable assertions
  used as test gates.
- `ef77e71` reports a successful root only after its required coverage check.
- `af89460` rejects a non-positive case count and distinguishes completed
  comparisons from completed coverage. The final suite-success marker is
  emitted only after all root gates return successfully.

The changes were checked with Python syntax checks and isolated simulations
of success, missing coverage and invalid case counts. Those simulations
exercise reporting and argument validation only. The native differential
suites, sanitizer builds, full application build and vanilla replay have not
been rerun for these reporting-only commits. Their historical results must
not be presented as fresh PR-head execution results.

For subsequent evidence records, keep the tested revision, test scope,
case count, observed coverage and execution environment together. Report
untested or unreachable paths separately; never equate a successful
comparison count, a successful compatibility replay or the absence of a
runtime error with complete behavioral coverage.
