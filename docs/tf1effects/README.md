# Independent EU duel-engine research — TF1Effects

Contributor: SyrusKyury / TF1Effects. Target: ULES-00600 EU original PRX.
Original libduel_eng SHA-256: `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Catalog base: `0x09E6B800`. This is independent EU research, not adapted US GPL implementation code.
No original binary, assets, generated game code or raw disassembly are included.

## Scope and evidence

The independent research inventory associates 2,488 indexed functions with our research, including 2,463/3,348 duel-engine functions. This is **not** decompilation progress. Only 88 have reviewed historical contracts (75 historical native execution, 13 static ABI). The remaining entries are structural associations or references requiring review. Names are operational proposals, not recovered original symbols. Existing upstream names and implementations are not replaced.

- `function_inventory.csv`: 2,488 function associations.
- `proposed_functions.csv`: 88 proposed names and behavioral descriptions.
- `event_sites.csv`: 622 native event sites.
- `historical_commands.csv`: 104 historical command entries.
- `adapter_subscriptions.csv`: 123 adapter subscription references.
- `structure_inventory.csv`: 147 declarations requiring context-sensitive review.
- `historical_test_inventory.csv`: 501 historical tests/fixtures, not a claim that the tests run in Recomp.

The command catalog is historical; identical numeric commands in different protocols are not necessarily equivalent. Adapter subscription IDs are not necessarily native event IDs. Source paths and test names in these tables refer to the private research archive, not files claimed to exist in this repository. Evidence marked historical has not been rerun as part of this import.

## Reading and contributing

- [Engine map and reviewed layouts](ENGINE_MAP.md)
- [Native callback dispatch contracts and batch 03 validation](EFFECT_DISPATCH.md)
- [Native resolution and candidate storage contracts, batch 04](CANDIDATE_RESOLUTION.md)
- [Native setup keys and progress reporting, batch 05](SETUP_KEYS.md)
- [Contributor guide for humans and agents](CONTRIBUTOR_GUIDE.md)
- [Runtime validation report](RUNTIME_VALIDATION.md)
- [Initial swap quality review](INITIAL_SWAP_REVIEW.md)
- [Native feasibility matcher and reproducible test](FEASIBILITY.md)
- Search existing historical proposals: `python3 docs/tf1effects/search_contracts.py 09eb4574`

## Initial native swaps

The seven replacements introduced in PR #161 were compared independently against the EU original instructions using a limited MIPS interpreter and a test double for SwapCtx. Later runtime observations are documented separately in [RUNTIME_VALIDATION.md](RUNTIME_VALIDATION.md).

| Module offset | Original MIPS cases | Comparisons (two guest bases) |
|---|---:|---:|
| 1D54C | 8205 | 16410 |
| 47884 | 517 | 1034 |
| 48D74 | 6242 | 12484 |
| 49B6C | 193 | 386 |
| B8B58 | 1217 | 2434 |
| DEDA4 | 280 | 560 |
| E2354 | 160 | 320 |
| Total | 16814 | 33628 |

All compared returns matched. RNG seed and declared write region matched; no unexpected memory writes in the isolated fixtures. C++17 compiled with -Wall -Wextra -Werror.

## Original proposed merge gates and remaining regression work

The initial draft proposed a full upstream build, static registration checks and a vanilla replay exercising all seven swaps with no MISMATCH. PR #161 has since merged; these checks remain useful regression goals where not yet demonstrated. Repeat relevant TF3Cards/custom-card scenarios, since TF3Cards hooks the effect registry and uses the RNG and serial lookup paths. The original group-3 lookup wrapper is intentionally left native so it continues to traverse the effect-registry hook. Do not copy the isolated test-double header into decomp/. For rollback use TF_DECOMP_SKIP with the new swap names, or disable all swaps for diagnostic comparison. No changes to existing source files, registry names, core hook ordering, save files, or generated assets are intended.

Upstream US/EU crosswalk is a reference only: EXACT_LAYOUT is not a verified byte match. See the upstream project's contribution guide and US/EU provenance policy.

- [Admission context, operand persistence and stat accessors](ADMISSION_OPERANDS.md)
- [Effect admission and context scheduler](CONTEXT_SCHEDULER.md)
- [Physical descriptors and Deck storage](DECK_STORAGE.md)
- [Field, Graveyard, banished and Hand storage](ZONE_STORAGE.md)

## Published contribution documentation (December 2026)

The following index groups existing documentation by its introducing pull
request. Links refer to files in this checkout; review and merge status below
is a snapshot verified on 17 December 2026. A merged pull request does not,
by itself, establish full runtime coverage. Consult the individual reports
for their test scope, execution environment, and limitations.

### [PR #228](https://github.com/SLADJANDROO/tagforcerecomp-preview/pull/228) — merged

Merge revision: `59f242f`.

- [Context actions](CONTEXT_ACTIONS.md)

### [PR #237](https://github.com/SLADJANDROO/tagforcerecomp-preview/pull/237) — merged

Merge revision: `69e8f82`.

- [Context policy and candidate](CONTEXT_POLICY_AND_CANDIDATE.md)
- [Early context predicates](EARLY_CONTEXT_PREDICATES.md)
- [Effect entry removal](EFFECT_ENTRY_REMOVAL.md)
- [Field 4172 requests](FIELD_4172_REQUESTS.md)
- [Field candidate predicates](FIELD_CANDIDATE_PREDICATES.md)
- [Field effect cleanup](FIELD_EFFECT_CLEANUP.md)
- [Field effect list queries](FIELD_EFFECT_LIST_QUERIES.md)
- [Field operand](FIELD_OPERAND.md)
- [Selective effect removal](SELECTIVE_EFFECT_REMOVAL.md)
- [Source field keys](SOURCE_FIELD_KEYS.md)
- [Source state gates](SOURCE_STATE_GATES.md)

### [PR #238](https://github.com/SLADJANDROO/tagforcerecomp-preview/pull/238) — merged

Merge revision: `78b90c9`.

- [Context selection query gates](CONTEXT_SELECTION_QUERY_GATES.md)
- [Early context count gates](EARLY_CONTEXT_COUNT_GATES.md)
- [Early context descriptor queries](EARLY_CONTEXT_DESCRIPTOR_QUERIES.md)
- [Early context filter gates](EARLY_CONTEXT_FILTER_GATES.md)
- [Early context life gates](EARLY_CONTEXT_LIFE_GATES.md)
- [Early context query chains](EARLY_CONTEXT_QUERY_CHAINS.md)
- [Engine knowledge batch 02](ENGINE_KNOWLEDGE_BATCH_02.md)
- [Late owner query gates](LATE_OWNER_QUERY_GATES.md)
- [Remaining leaf predicates](REMAINING_LEAF_PREDICATES.md)
- [Selection threshold query gates](SELECTION_THRESHOLD_QUERY_GATES.md)
- [Source zone query gates](SOURCE_ZONE_QUERY_GATES.md)
- [Zone scan query gates](ZONE_SCAN_QUERY_GATES.md)

### [PR #240](https://github.com/SLADJANDROO/tagforcerecomp-preview/pull/240) — merged

Merge revision: `5442a5d`.

- [Batch03 runtime checkpoint](BATCH03_RUNTIME_CHECKPOINT.md)
- [Command producers](COMMAND_PRODUCERS.md)
- [Compact callback gates](COMPACT_CALLBACK_GATES.md)
- [Context side mask](CONTEXT_SIDE_MASK.md)
- [Deferred command dispatch](DEFERRED_COMMAND_DISPATCH.md)
- [Deferred envelopes](DEFERRED_ENVELOPES.md)
- [Field face toggle consumer](FIELD_FACE_TOGGLE_CONSUMER.md)
- [Native action dispatch](NATIVE_ACTION_DISPATCH.md)
- [Native action queue pump](NATIVE_ACTION_QUEUE_PUMP.md)
- [Native byte forwarders](NATIVE_BYTE_FORWARDERS.md)
- [Native summon constructor](NATIVE_SUMMON_CONSTRUCTOR.md)
- [Notification eligibility](NOTIFICATION_ELIGIBILITY.md)
- [Phased banished return](PHASED_BANISHED_RETURN.md)
- [Physical key locator](PHYSICAL_KEY_LOCATOR.md)
- [Queue protocol steps](QUEUE_PROTOCOL_STEPS.md)
- [Related callback gates](RELATED_CALLBACK_GATES.md)
- [Resolver setup counters](RESOLVER_SETUP_COUNTERS.md)
- [Source frame admission](SOURCE_FRAME_ADMISSION.md)
- [Source reorder consumer](SOURCE_REORDER_CONSUMER.md)

### [PR #241](https://github.com/SLADJANDROO/tagforcerecomp-preview/pull/241) — open draft

- [Amount requests](AMOUNT_REQUESTS.md)
- [Engine knowledge batch 04](ENGINE_KNOWLEDGE_BATCH_04.md)
- [Short context steps](SHORT_CONTEXT_STEPS.md)

PR #240 also updated the batch 02 summary listed under PR #238.
This index does not add new functions, duplicate the private research archive,
or assert that the documented tests have been rerun at the current revision.
