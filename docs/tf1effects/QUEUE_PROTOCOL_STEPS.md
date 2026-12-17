# EU queue protocol steps and property-gated slot read

Six complete callable EU roots extend the command producers. They use the
existing native queue and notification/provider contracts; no game data,
generated implementation or original instruction bytes are included.

## Identity and provenance

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`. The user's local
`libduel_eng.prx` has SHA-256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
The whole generated bodies and actual instruction streams were reviewed. Local
generated line numbers below are locators for that generation only. Structural
inventory association alone was not used as a contract. No US source is used.

| Exact ID | C++ name | Bytes / physical instructions | Local generated line | Whole-body SHA-256 |
| --- | --- | --- | --- | --- |
| `libduel_eng:09ee6cac` | `AdvanceCommand5APhase` | 156 / 39 | 160616 | `8232261174e1a6a93ea165ce68b81eb26fa0369fcaf8b7e55ba688d211a706ad` |
| `libduel_eng:09f2b03c` | `QueueCommand57ForOrdinals` | 164 / 41 | 244323 | `ddc9f7ed50d22b92a41856e38cacea2af5253aadb3332a598eef53130e6f2d8b` |
| `libduel_eng:09f2e868` | `QueueCommand3FFromCoordinate11` | 164 / 41 | 248519 | `e5010a185d30ecf08abe188107554b6ea5eb922452268c0873dc219e83ff46a9` |
| `libduel_eng:09f2f9b0` | `QueueCommand3FForZoneFKey` | 152 / 38 | 249778 | `2634afb488c34075d0a17a3fa59f37c8c7b1564b4367c32c918bb8257daffda0` |
| `libduel_eng:09f306bc` | `QueueCommand3BAfterProperty` | 180 / 45 | 250817 | `d6cf9e098c3108bbb63cb02cb8f38cb339aa514b8ffaa879857ce2ffc960721f` |
| `libduel_eng:09f4a9d4` | `ReadSlotUnknown0CAfterProperty` | 192 / 48 | 283249 | `d5fe07baf454bb1bf4af426ab5b9ed65053c2b7c6a2229e8efd05d9244951a34` |

Exactly six new registrations use plain `libduel_eng`, relocating addresses
from the EU base `09E6B800`. No secondary entrypoints are present in these
bodies. All six save ra at +12 in a16-byte guest frame; the ordinal loop and
protocol3B producer additionally save s0..s2 at +0/+4/+8; the two protocol3F
producers and the slot reader save s0/s1 at +4/+8. Padding remains unchanged.
Actual guest save words, stack effects, native return sites, full volatile
residues and saved-register ABI are retained, using the existing shared helpers.
The earlier ten command producers are not counted again.

## AdvanceCommand5APhase — 09EE6CAC

Read the full shared phase word at module+10CF88 into arg1. Phase126 reads
context.byte2, passes its low owner bit as arg0 to original `09F2BDF8` at return
site `09EE6D30`, then returns0. Other arguments and scratch r2=full byte remain
live at that boundary. The original callee produces protocol54 from its shared
word; this caller does not duplicate its implementation or infer completion
from a queue result.

Phase127 reads context.byte2's owner bit, seeds r2 with protocol5A's header and
emits `(header,1,0,0)` through the native queue at `09EE6D1C`, then returns126.
Phase128 makes no call and returns127, with r3=128. Every other phase makes no
call and returns0, also with r3=128. No shared-phase write is introduced. In
particular, phase128 is not an alias for an unconditional "still busy" result.
Only phases126/127 dereference the context; other phases accept a null context
because the original branch-likely slots do not read it.

Four physical words are CFG-dead from the real entry: +3C, +54, +78 and +8C.
The first and third follow unconditional branch+delay pairs and have no incoming
branch target; the second follows the owner1 branch+delay; the fourth follows
the completion branch+delay. They are not secondary entries. The oracle walks
the actual original words, follows both outcomes of nonconstant branches,
respects branch-likely delay slots and constant branches, and asserts this exact
set. It reports35/39 executed, never a fabricated39/39 or silent exclusion.

## QueueCommand57ForOrdinals — 09F2B03C

Read unknown full count111CB4 once, set saved index=count-1 with unsigned32-bit
wrap, and visit it while signed index>=0, decrementing after every submission.
Each iteration calls `09EB3020(index+1)` TWICE, at `09F2B06C` and `09F2B080`.
The first result's byte1 bit5 supplies the low key bit, saved in s0 before the
second call. The second result's halfword2 bits6..13 supplies the EIGHT-bit
serial part; shift it left1 and add the saved bit. Do not combine the two calls,
cache their returned pointer, reread the first bit after the second call, or
confuse this compact9-bit physical key with the context's separate serial field.

Seed r2 with header57, using the full owner word's nonzero test, and emit
`(header,13,key,0)` at `09F2B0BC`. Keep queue residues and the final loop register
values; there is no Boolean return normalization. The initial zero/negative
count paths retain incoming r2 and count-derived scratch state. Original count
`80000000` wraps the first index to `7FFFFFFF` and would iterate billions of
times with valid providers; no artificial cap or early return is added. Tests
bound actual loops to small counts and signed-negative cases that terminate;
they do not claim a completed billions-call execution.

The first draft masked this serial part to six bits. A full-boundary original
MIPS comparison exposed a packet mismatch; the mask was corrected to eight
bits before integration. The retained regression uses full16-bit descriptor
halfwords, making that lost-high-bits counterexample reproducible.

## QueueCommand3FFromCoordinate11 — 09F2E868

Save original owner and arg2, call original coordinate resolver09F42E1C with
`(owner,11,original_arg1,residual_arg3)` at `09F2E88C`. Its nonnull returned
record is a native precondition. Read byte1 and halfword2 freshly; derive the
same9-bit physical key as above. Submit protocol3F at `09F2E8EC`:

- arg0=3F without a bit15 owner header;
- arg1=`((key & 3FF)<<6) | 16 | (original_owner&1)`;
- arg2=`1A | descriptor_bit5 | ((original_arg2==0)<<6)`;
- arg3=0.

r2 retains the packed arg2 and r3 the zero-flag contribution at queue entry.
Afterward call notification09F15694 at `09F2E8F8` with `(36,0)` and the native
queue's CURRENT residual args2/3. Do not zero those residuals, skip notification
because the queue was full, or replace its return with success. Original owner
is masked for packing only, never substituted with the resolver's clobbered
owner argument. The actual Allegrex EXT at original+60 extracts bit31 from the
already shifted byte; it is executed by the24KF instruction oracle.

## QueueCommand3FForZoneFKey — 09F2F9B0

Call the original ZoneF UID search09F4A814 at `09F2F9CC`. Its signed-negative
return normalizes this caller to0 and skips all later work. Any nonnegative
result is only a success gate: read the card halfword from fixed module table
`110458 + 4*ORIGINAL_raw_UID`, with32-bit wrapping arithmetic. It is not indexed
by the found list position and has no owner stride. Pass `card & 1FFF` to the
original property import+FC1C8 at `09F2F9F0`; keep full raw halfword r2 and
rawUID*4 r3 at entry.

Property nonzero selects coordinate12, zero selects13. Submit `(3F,
((UID&3FF)<<6)|1E|(original_owner&1), (coordinate<<1)|(original_owner&1), 0)`
at `09F2FA30`, then return1 regardless of native queue suppression/result.
r3 retains the packed first word and r2 the packed second word at queue entry.
The fixture deliberately places matching UIDs at DIFFERENT list positions and
uses distinct metadata halfwords, so incorrectly using the found index cannot
pass. Full-width owner/UID and wrapping aliases are tested within mapped memory;
these raw counterexamples do not imply that arbitrary UIDs are legal traffic.

## ReadSlotUnknown0CAfterProperty — 09F4A9D4

Save the original full owner and raw slot. Call effective-ID resolver09F4ABF0
at `09F4A9F0`, then property import+FC1F0 on its FULL returned ID at `09F4A9F8`.
A zero property returns0. Otherwise call the effective-ID resolver AGAIN with
the original owner/slot at `09F4AA0C`; its result may have changed across the
property call. Set r3=5292. If the second ID is5292, retain the signed slot<5
comparison in r1; slots>=5 return0. Negative slots pass this signed gate. Then
call original source-link lookup09F45B50 at `09F4AA38`; low16(result)==FFFF
returns0, even when upper bits differ. Other results continue. No card name or
meaning for the special ID is inferred.

For success read exactly the low HALFWORD at field-slot+0C:
`10E51C + 4012*(owner&1) + 20*raw_slot + 0C`. Retain HI=0, LO=owner stride,
r3=player-relative slot+0C base before slot stride, r4=owner stride, and the
other residues from the final provider. A typed14-byte view preserves access
width; the unknown field is not renamed as an effective ID or Boolean. Failure
paths preserve their actual intermediate scratch state and return0. No new
pointer, slot-range or wrapping guard is introduced.

## QueueCommand3BAfterProperty — 09F306BC

Save arg2, slot and full owner in s0/s1/s2. Query effective ID at `09F306E0`
then the same FULL-ID property import at `09F306E8`. Zero returns the property
result0. If original arg2 is nonzero, seed r2 with owner header3B and submit
`(header,low16(slot),1,0)` at `09F3071C`. Otherwise call09F4A9D4 with the
original owner/slot at `09F3072C`; zero skips submission and retains its zero
result/effects. Nonzero seeds r2 with header3B and submits mode0 at `09F30758`.
The packet uses full owner nonzero, not owner&1. The native queue owns the final
result and memory effects on both successful producer paths.

## Reproducible gates and boundaries

Build a test library from the real headers and independently written C++:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/command_steps/native_driver.cpp \
  decomp/libduel_eng/command_producers.cpp -o /tmp/queue-steps.so
python3 tools/test/tf1effects/command_steps/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/queue-steps.so --cases 4096
python3 tools/test/tf1effects/command_steps/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/queue-steps.so --cases 4096 \
  --native-helpers
```

The same corpus is run with `-O1 -fsanitize=undefined
-fsanitize-undefined-trap-on-error`. Deterministic fixtures compare all34 integer
registers, full call ordering/state, stack bytes and declared guest regions
before every boundary and after return, at both EU and09000000 bases. Volatile
registers/HI/LO are clobbered independently, callee-saved registers obey the
native ABI, and ordinal calls return different records/mutate the earlier one.
Native modes execute real queue216 bytes, mirror104, phase finisher48, ordinal
lookup100, ZoneF lookup116, notification388 and the original192-byte slot leaf
where used. Providers/effective IDs, property imports, source links and bounded
notification send remain controlled. Native notification is called with fixed
code36, so its special23/4/3 owner-adjustment instructions are unvisited; exact
dependency offsets are printed instead of claiming full provider semantics.

Null is exercised only where the original skips the dereference. Metadata and
slot raw-index counterexamples use mapped prefixes/wrapping aliases. Tests do
not silently legitimize arbitrary pointers. Counts, queue modes/capacity,
notification suppression/append/send paths, mirror boundaries, both owners,
full signed returns, high-bit IDs, low16 sentinels and nonboolean forces are
covered within these bounded fixtures. Coverage is not general database,
transport, complete-duel or nested-lifetime proof. The [33-swap vanilla replay](BATCH03_RUNTIME_CHECKPOINT.md#thirty-three-swap-replay-supplement)
finishes with identical captures and unchanged original saves but reaches none
of these six functions. No in-game verification is claimed for them; no purity
or verifier regions are declared. The official Windows session gate still
stops at missing MSYS2.

The additional `--mutate-providers --cases 1024` corpus changes the captured
count during ordinal calls, writes unknown0C at effective-ID/property/source-link
providers, and changes raw-UID metadata during controlled ZoneF lookup. It
asserts that the loop retains its initial count and that slot/metadata reads
occur after their providers. Normative phase returns, ordinal ordering, packed
ZoneF packets and the slot-reader result are also checked separately from the
full native register/memory comparison. The mutation corpus is run both
normally and with UBSan traps, without counting it as new functions.

Completed results: 49,152 primary original-instruction comparisons pass across
six roots/two bases, as do the same49,152 UBSan comparisons. All248 reachable
root offsets execute; the four additional physical phase words are proven
CFG-dead as listed above. The native-mode run passes49,152 comparisons:40,960 configure original
helpers for five caller roots, while8,192 repeat the controlled leaf-root
fixture. These are comparison cases, not native callee invocation counts. Queue54/54, mirror26/26, finisher12/12, ordinal lookup25/25, ZoneF
lookup29/29 and the called original slot leaf48/48 offsets execute. Notification
visits93/97: +168/+16C/+170/+174 are the fixed-code-inapplicable adjustment
paths, not omitted caller instructions. The original slot leaf is also tested
as its own root with48/48 execution.

Both normal and UBSan provider-mutation runs pass12,288 additional comparisons
each. The earlier ten-producer regression passes7,680 comparisons and all303
root offsets in the expanded library. Strict-warning host/MinGW compilation,
source-specific official static check and the final mirror build pass. Named
constant cleanup leaves both test-library binaries byte-identical to their
tested versions. These are bounded contract proofs, with runtime and Windows
gate limitations stated separately above.
