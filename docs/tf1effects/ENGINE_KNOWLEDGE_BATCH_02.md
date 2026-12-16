# EU engine knowledge batch 02

This contribution adds exactly 100 complete EU libduel_eng function starts.
The replacements implement context predicates, saved-pair delegation,
descriptor queries, owner/LP/count thresholds and bounded zone scans. It
retains original guest layouts, relocation, argument/call order, signedness,
32-bit wraparound, integer/HI/LO residues and the documented failure paths.
There are no aliases, interior-entry registrations or partially counted bodies.

Baseline is master 69e8f8238a18ddbef639320647192ebee91c2bbc. The single module
claim is [#135](https://github.com/SLADJANDROO/tagforce-decomp/issues/135).
Individual documents identify every function and original-body hash, its input
bounds, native return sites, unresolved callee contracts and reproduction
commands. Original game bytes, generated code and private archives stay local.

## Exact validation scope

| Contract group | Functions | Host vectors | Original-MIPS executions | Instruction offsets |
|---|---:|---:|---:|---:|
| [remaining_leaf](REMAINING_LEAF_PREDICATES.md) | 5 | 81,920 | 40,960 | 255 |
| [early_count_gates](EARLY_CONTEXT_COUNT_GATES.md) | 3 | 24,576 | 12,288 | 64 |
| [early_filter_gates](EARLY_CONTEXT_FILTER_GATES.md) | 6 | 49,152 | 24,576 | 156 |
| [early_query_chains](EARLY_CONTEXT_QUERY_CHAINS.md) | 6 | 49,152 | 24,576 | 170 |
| [early_life_gates](EARLY_CONTEXT_LIFE_GATES.md) | 5 | 40,960 | 20,480 | 160 |
| [early_descriptor_queries](EARLY_CONTEXT_DESCRIPTOR_QUERIES.md) | 10 | 40,960 | 40,960 | 249 |
| [source_zone_gates](SOURCE_ZONE_QUERY_GATES.md) | 15 | 122,880 | 61,440 | 293 |
| [late_owner_gates](LATE_OWNER_QUERY_GATES.md) | 9 | 73,728 | 36,864 | 184 |
| [context_selection](CONTEXT_SELECTION_QUERY_GATES.md) | 15 | 122,880 | 61,440 | 362 |
| [selection_threshold](SELECTION_THRESHOLD_QUERY_GATES.md) | 15 | 122,880 | 61,440 | 402 |
| [zone_scan](ZONE_SCAN_QUERY_GATES.md) | 11 | 90,112 | 45,056 | 341 |
| **Total** | **100** | **819,200** | **430,080** | **2,636** |

The host vectors passed again under undefined-behavior trap instrumentation.
Repeated runs after fixture extensions and shared-bridge extraction are not
additional unique function counts or inflated totals in this table. Original
source and original-MIPS oracles are separate. Instruction tests execute the
locally supplied, hash-checked EU PRX under Unicorn at the EU base and a
relocated 09000000 base; they assert complete instruction-offset visitation.
Coverage supports the bounded contract and is not a proof of all game states.

Full integer registers, HI/LO, native calls/arguments, guest frames and context
mutations are compared as documented. Real dependency modes execute the
complete original occupied counter and/or source-zone gate. The source-zone
suite also compares the new nested C++ gate against its original. Remaining
helpers use controlled doubles. The last 41 callbacks additionally mutate LP,
hand/deck counts, unknownF8 and flags inside callees, observe those fields at
native boundaries and restore full module data between host original/C++ runs.

Shared CallbackFrame and PairQueryFrame helpers apply only to their verified
16/32-byte prologues. The native host adapter is shared rather than duplicated.
Typed guest fields retain asserted widths and offsets. Unknown fields and
numeric card filters receive no guessed game-effect interpretation.

## Build and runtime limits

Strict GCC and MinGW compilation passed, as did the official scanner with
100 new starts. A full MinGW game executable built in an isolated Linux
mirror. Existing baseline compatibility overlays in that mirror remove a
duplicate PushMatrixStack declaration and duplicate draw fields, use the
SetCurrentMatrix34 name and disable duplicate matrix registrations. Those
overlays are outside this contribution. This is not an unmodified official
Windows build claim.

The official `tfdecomp.py check --session sessao_20261214_232837` stops at its
Windows C:\msys64 requirement on this Linux host. The separate Wine replay
uses copied saves and the plain game. Actual callback comparison is unverified;
registrations without purity/regions are skipped by the engine verifier.
The contribution remains draft while the required runtime coverage is absent.

Recorded tools were Python 3.13.13, GCC 15.2.1, MinGW GCC 14.2.1, Unicorn 2.1.2
and Wine 10.20 Staging. Each test script's deterministic seeds and local-input
requirements are documented alongside its exact command.

The combined 100-swap plain-game Wine replay `sessao_20261214_232837`
completed through capture frame 11257 with no mismatch/crash reported. Its
final BMP was byte-identical to the original-only reference and real save-file
hashes were unchanged. No new callback was reached in this recording. This
is compatibility evidence and adds no in-game callback differential coverage.

## Additional execution observation after merge

A separate isolated vanilla Story duel against Hiro was entered with ordinary
controller inputs in recording `sessao_20261216_084930`. At frame 6663, two
batch callbacks were reached: `SourceGateOtherZone10Positive` and
`SourceZoneAdjustedCountNonpositive`. The game continued to player turn two
and was closed normally through the existing controller protocol at frame
7564. Original save hashes remained unchanged. This was a partial duel, with
no mods or memory writes by the controller. These two effectful registrations
have no purity/regions declaration, so the engine did not compare their
results with the originals. This adds execution coverage for two callbacks,
not runtime equivalence. The earlier 232837 replay's zero-hit result remains
unchanged.

The controller's button activity was not captured in that session's `.inputs`
file, which is empty. The private evidence therefore preserves the actual
acknowledged TF_CTL commands and frame numbers; an empty input file must not
be represented as a replay of the duel.
