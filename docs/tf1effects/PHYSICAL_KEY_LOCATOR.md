# EU physical-key locator

`LocatePhysicalCardKey` replaces complete EU function 09F4A214, offsetDEA14,
912 bytes, original base 09E6B800. No secondary entries are present. Baseline
master is78b90c914c9601839991c0b3309b3bbbb610ad5f. This descriptive name does
not promise globally unique, live, owned or authenticated card identity.

## Key and exact search order

Input r4 is a full32-bit word. Each four-byte descriptor supplies a nine-bit
physical key: descriptor-word bit 13 plus twice word bits 22..29. Compare that
key with the **full input**, without masking the input to nine bits. Thus
FFFFFFFF does not alias key 511. Printed card ID, context serial, owner and
physical key remain distinct.

Search in four passes, stopping at the first match:

1. Owner 0 field slots0..10, then owner 1 field slots0..10. Skip descriptors
   whose low 13-bit card ID is zero.
2. Owner 0 Graveyard, Banished, Deck, Extra Deck; then owner 1 in that same order.
   Each counted array is scanned from index zero to its cached count.
3. Owner 0 Hand, then owner 1 Hand. Hands are **after both owners' four other
   arrays**, not part of an owner-by-owner five-zone pass.
4. Battle snapshot 0, then battle snapshot 1.

The private historical table alone is insufficient to infer the owner/pass
nesting. Explicit tests put the same key in owner 0 Hand and owner 1 Graveyard:
owner 1 Graveyard wins. Owner 0 Extra Deck likewise precedes owner 1 Graveyard.
Any nonempty field match precedes every off-field match, including later-owner
field positions. No host collection, sorting or deduplication changes this order.

| Count offset in player record | Entries offset | Position code, decimal |
|---|---|---|
| 14 | 710 | 14, Graveyard |
| 1C | A80 | 15, Banished |
| 10 | 3A0 | 13, Deck |
| 18 | 620 | 12, Extra Deck |
| 0C | 120 | 11, Hand, searched in its separate pass |

Offsets in the first two columns are hex. Player records begin at module+10E4EC,
stride 4012; field descriptors begin at record+30, stride 20; counted entries
have stride 4. Existing typed descriptor and zone-storage helpers are reused.
Counts are loaded once for each array, as in the original leaf, rather than
reloaded during its loop or clamped to invented capacities.

## Results and empty-descriptor counterexamples

A field hit returns `(slot << 8) | owner`. An array hit returns the low 16 bits
of index in the high halfword, position code in the next byte and owner in the
low byte. A complete miss returns **0x1000**, distinct from a successful location.

The nonzero-card-ID rule belongs only to the field pass. Counted off-field
entries do not independently reject card ID zero. A zero-ID field descriptor
with matching key is skipped; the same descriptor in a counted Graveyard entry
can match. Neither IDs nor field validity may be generalized across passes.

Battle lookup state begins at module+10C5A0. Owner words are at +0/+4,
position words at +1C/+20, descriptors at +C4/+D8. The typed snapshot view
asserts offsets28/196, 20-byte snapshot stride and total size 236. A snapshot
hit returns `FFFF0000 | ((position & FF) << 8) | (owner & FF)` and replaces
r4 with the **full saved owner word**, not just its packed low byte. Snapshots
have no nonzero-card-ID guard. An empty snapshot can match key zero; cleared
battle state returns FFFF0000 in that case, not the miss sentinel. The fixture
also verifies unmasked owner words such as ABCDEF01/FFFFFFFF and high position
bits. This is native packing behavior, not a guarantee of valid game coordinates.

## Native state and purity

This is a leaf: no native callees, guest stack frame, memory stores or floating
point operations. Source code uses ordinary local C++ loops. Separate exit
helpers commit the native path's final r1/r2/r3/r5..r10 and HI/LO once; guest
registers are not used as the search's host loop counters. All other registers
remain untouched, except the documented snapshot-hit r4 replacement. HI/LO
retain the final masked-owner multiplication by4012; snapshot/miss exits follow
the complete Hand pass and retain owner 1's product.

The `pure` declaration means no guest-memory effects and permits the engine's
r2 comparison. It does not claim that the function is independent of game
state, that volatile register residues are part of a public C API, or that
runtime verification compares every scratch register. Standalone instruction
tests compare every GPR/HI/LO as well as unchanged memory. The native leaf has
no pointer input; its module-owned counts/storage must still be readable.
Tests allocate counts0..5 and do not establish corrupt oversized-count safety,
concurrent mutation, stale-key authenticity or complete array capacities.

## Evidence and reproduction

Private historical source:
`roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 63–90,
SHA-256 e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d.
The current local generated body starts at line 282575 of `gen/libduel_eng.c`;
extracted-body SHA-256
0652bf25447f33778652db7764c31eaabe9682439c2f7aa6710e7302cdb4878e.
The original PRX oracle must match SHA-256
6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Original bytes, generated game code and private archives are not published.

With Unicorn installed, from the source root:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/physical_key_locator/native_driver.cpp \
  decomp/libduel_eng/physical_key_locator.cpp -o /tmp/locator.so
python3 tools/test/tf1effects/physical_key_locator/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/locator.so
```

SeedDEA14 drives4096 vectors per base at09E6B800/09000000, **8192 full-leaf
comparisons**, all 228 original instruction offsets visited. The same8192 pass
with undefined-behavior traps. Compare all GPR/HI/LO, complete two-player
record storage with sentinels, the full snapshot view and unchanged guest
stack bytes. Cases cover both owners/every field position, all five arrays,
zero/nonzero counts, zero-ID differences, first-match precedence, duplicate
keys across passes, both snapshots, miss and full-word key boundaries. Six
additional specification assertions check exact counterexample results,
independently of the instruction oracle's expected registers.

The relocation fixture explicitly pairs the annulled second-owner/position
LUI branches with their actual loads. It also declares the FFFF0000 tag's
literal LUI, which must not be relocated as a module address. No original
instruction or failing branch is omitted to achieve coverage.

The archived131 original locator assertions were freshly rerun, then the same
assertions were run against the new C++ leaf at the unrelocated test base.
Both passed; the adapter verifies no memory changes. Those private archive
assertions supplement the public reproducible PRX harness and do not replace
its two-base full-register comparisons.

Strict GCC/MinGW compilation, static scanner and the nine-function private
Linux mirror game build passed. The mirror retains the documented baseline
header/matrix overlays. Actual in-game comparison and the official Windows
session gate must be reported separately; instruction coverage alone is not
a whole-game correctness claim.

In isolated vanilla session`sessao_20261216_155408`, the nine-swap Story-duel
run reached this leaf with `TF_DECOMP_VERIFY=1` and a matching verify-only
selector. Its truthful `pure` declaration made the engine compare r2 with the
original; no mismatch was reported. The engine does not log the comparison
count, so none is claimed. All 145 controller/read commands retained their
frames, all 14 BMP captures matched the earlier session, normal quit occurred
at frame 7564 and original save hashes were unchanged. This establishes only
the reached r2 comparisons and partial-duel compatibility; the standalone
harness supplies the separate all-register/two-base evidence. Effectful
registrations in that run were executed without engine comparison.
