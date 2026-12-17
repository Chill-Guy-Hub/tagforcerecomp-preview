# EU native summon-action constructor

`BuildNativeSummonAction` replaces the complete EU start 09E8D1D8, module
offset 219D8, size 524 bytes, original base 09E6B800. The catalog/body have no
secondary entries. Baseline master is 78b90c914c9601839991c0b3309b3bbbb610ad5f.
The name describes constructing the native action record. It does not claim
accepted movement, a completed Special Summon or Fusion/Ritual provenance.

## Inputs, rejection and native ownership

The five input words are destination player, guest descriptor pointer, face
word, policy word and caller flags/origin word in r4..r8. Save them before
querying native destination slot +E2D00. The exact 32-byte guest frame saves
s0..s5 at +4..+24 and ra at +28; saved input pointer/face/policy/flags/player
occupy native s3/s2/s1/s0/s5. Save the full returned slot in s4.

Any signed-negative slot returns its full negative result immediately, with
no action-record writes by this caller. The guest save frame still exists,
and native slot-query effects are not rolled back. The input pointer is not
dereferenced before this rejection, so negative-slot tests include null and
FFFFFFFF pointers without inventing a positive-path validity guarantee.

For a nonnegative slot, query +E0F04 with decimal card ID 4957. Any nonzero
full result forces saved face word to one, including negative query words in
the controlled ABI fixture. Otherwise retain the original face word. The
actual native query is preserved; no private card dictionary or reimplemented
legality filter replaces it. The historical real-helper fixture controls the
DB classification to exercise its 4957 field lookup and does not establish
4957's actual DB classification or all placement legality.

## Typed 28-byte record and write order

The action record is module+10D0A4. Typed byte/halfword views assert total
size 28, flags at +4/+6, target-count byte at +8 and the unresolved byte at
+17 hex. The header word/card/key operations retain their original widths:
byte stores to the header, word store for the card field and a halfword store
at +2 for the key. Layout and bit meanings below are verified in this caller.

| Offset/field | Native construction |
|---|---|
| Byte 0 bit 0 | Player word bit 0. |
| Byte 0 bits 1..4 | Low four bits of the full returned slot. |
| Byte 0 bit 5 | Saved face word bit 0, possibly forced by the query. |
| Byte 0 bits 6..7 | Saved policy word low two bits. |
| Word 0 bits 8..20 | Source descriptor low 13-bit card ID. |
| Word 0 bits 21..22 | Cleared by the native card-word mask. |
| Halfword +2 bits 7..15 | Source descriptor's full nine-bit physical key. |
| Halfword +4 | Caller word low 16 bits OR 0004; possibly OR 0020 later. |
| Halfword +6 | Caller word high 16 bits, the native origin input. |
| Byte +8 | Target count zeroed. |
| Byte +9 | Unresolved byte zeroed, before the byte +8 store. |
| Byte +17 hex / +23 decimal | Preserve high five bits, set low three to 3; no further state/category meaning is assigned. |

Other record bytes are left alone by construction. The separate submission
callee may change them. Origin and policy fields do not by themselves prove
a summon method, source zone, ownership or completed movement.

First write the four header fields, retaining the native intermediate header
bytes in the residual argument registers. Zero bytes +9 then +8. **Only then**
read the source card halfword and store its masked ID into word 0. Read source
physical-key fields **after** that word store, and merge the key into the high
halfword. Update byte +17's low bits and the caller-word halfwords.

Do not snapshot the descriptor before those writes. Readable aliases of the
output record observe earlier writes to their own bytes. The fixture includes
source pointers at action offsets 0/2/4/6/8/20/24 and at the guest saved-s0 word,
as well as ordinary independent storage. This preserves the original read/write
contract without asserting that such aliases are ordinary gameplay inputs or
adding arbitrary pointer restrictions. Positive-path sources are allocated,
aligned for the original halfword loads and readable for four descriptor bytes.
The +2/+6 aliases explicitly exercise two-byte alignment without assuming
word alignment of the source.

## Locator and submission

Pass the physical key extracted from the newly built action halfword to the
native +DEA14 locator. This constructor does not use a separately cached
source key. Retain the entire high-halfword shift in r2, caller flags high
halfword in r3 and the original intermediate header bytes in residual r5..r8
at that boundary. The original locator is independently rewritten and tested;
its pure result remains distinct from card ID or the destination player bit.

After the locator returns, examine only result bits 8..15. Position code 14
adds bit 0020 to the **fresh** flags halfword at +4. The owner byte and upper
index are not authenticated here. A miss value 1000 hex, a battle fallback,
or a position derived from a snapshot is not rejected by this constructor.
For example a snapshot position byte of 14 follows the same flag path as any
other position-14 result. Do not turn this narrow test into a source validator.

Call native submission +213DC without replacing residual arguments and return
its result unchanged. Zero, one and negative submission words are not normalized
to an acknowledgement. Slot selection, its policy, full legality, transport,
queue admission and actual movement/completion remain native-owned.

## ABI, native instructions and evidence

Preserve exact native call order, return sites, guest save bytes, all relevant
GPR/HI/LO residues and native-width accesses. The caller does not clear unrelated
packet state or allocate host-owned card objects. Unknown fields remain named
by offset. There is no purity/regions declaration for the mutating caller and
its external submission boundary.

The original EXT at +21B94 extracts result bits 8..15. The oracle executes it
on Unicorn's MIPS32 24KF model; it is not replaced, skipped or interpreted by
a fixture shortcut. The FF800000 and FFFF0000 mask LUIs are declared numeric
literals, not module relocations. In native-locator mode the actual locator
body and its annulled load/LUI pairs execute at both tested bases.

Private report: `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`,
constructor section beginning at line 91, SHA-256
e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d.
The current local generated body begins at line 46622 of `gen/libduel_eng.c`;
its extracted-body SHA-256 is
9717ae5d0ad9d9c20454da3f5b1d3f0a34b8be5531541e19af0b0ddeb24090bf. The original PRX oracle is
SHA-256 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Original bytes, generated game code, archives and private plugin implementation
are excluded from public files.

## Reproduction and bounded results

With Unicorn installed, from the source root:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/native_summon_constructor/native_driver.cpp \
  decomp/libduel_eng/native_summon_constructor.cpp -o /tmp/constructor.so
python3 tools/test/tf1effects/native_summon_constructor/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/constructor.so
python3 tools/test/tf1effects/native_summon_constructor/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/constructor.so --native-locator
```

Seed 219D8 drives 4,096 cases at each base 09E6B800/09000000: 8,192 whole-caller
comparisons per mode, all 131 root instructions visited, including EXT. Controlled
mode also passes 8,192 cases with undefined-behavior traps. Compare every GPR,
HI/LO, native entry state, source buffer, output/sentinels, player/snapshot
storage and complete guest save area. Vary signed slot results, full-word
input boundaries, face query results, source/output/save-slot aliases, card
and physical-key truncation, callee clobbers and callback memory changes.
Negative-slot cases assert unchanged action bytes and absence of later calls;
positive cases assert exactly one submission boundary.

Native-locator mode executes all 228 original locator instruction offsets as
a real dependency; other boundaries remain controlled. Its use of bounded
counts does not establish arbitrary corrupt-count safety or real slot/query
semantics. Extra modes and repeated traps do not count as additional functions.

The private constructor assertions were freshly rerun with the original
constructor and then with 66 invocations of the new C++ root, using actual
native slot, field-card-query and locator bodies. Archived DB controls and
submission endpoint remain controlled. The policy-two wrapper's ABI conversion
is explicit in that adapter; its PC is not falsely marked executed. The bounded
graph executes no floating-point/coprocessor operations, which the adapter
checks without using deprecated FPR API aliases. These results supplement the
public whole-caller fixtures, not a full admission or gameplay proof.

Strict compile, full build, official Windows session gate and actual runtime
coverage are separate gates and must be reported from their actual outputs.

At the ten-function checkpoint, strict GCC/MinGW compilation, static scanner
and the private Linux mirror game build passed. An additional host run using
upstream's `-O2` aliasing defaults, without `-fno-strict-aliasing`, also passed
the same 8,192 controlled vectors, including two-byte-aligned source aliases.
Repeated compiler modes are not counted as new functions or unique cases.
The mirror retains the documented baseline header/matrix overlays. The official
Windows session command still stops at missing `C:\msys64` on this host.

The ten-swap vanilla Story-duel session `sessao_20261216_161518` repeated all
145 ordinary controller/read commands at matching frames, with all 14 BMPs
byte-identical to the earlier session and original saves unchanged. Normal
quit was acknowledged at frame 7564. It did **not** reach this constructor.
The locator was reached with pure/r2 comparison enabled and no mismatch;
byte/publication wrappers and queue pump supplied execution evidence only.
This compatibility result is not constructor runtime verification, admission
proof, full-duel equivalence or a successful official Windows session gate.
