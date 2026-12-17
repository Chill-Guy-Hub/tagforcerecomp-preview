# Deferred-command receive and dispatch (EU)

`libduel_eng:09f5b31c` (`+EFB1C`, 2380 bytes/595 instructions) is
`ReceiveAndDispatchDeferredCommand`. It implements the whole32-command
receiver, including blocked, empty-read, invalid-command and frame paths.
Protocol command numbers here are not Lua operations or notification codes.

## Receive and fallback contract

Save s0/ra in the original16-byte guest frame. Protocol byte +10C9D0 bit0
returns1 immediately, before touching the receive buffer. Otherwise clear only
the command halfword at +10C6D0, then call native receiver +F69F8 with that buffer.
A zero receive result queries +F68A4. When nonzero, additionally query +F0468:
its zero result returns1; all other empty-read paths store1 at +111C80 and
return0. These are native polling decisions, not a transport-success guarantee.

A **nonzero** receive result invokes accounting +EF910(command,0), then reloads
the command halfword. No signed-positive-only check is added. Real accounting
preserves the full received-length residue in r2, which command19 uses later.
The original immutable32-word table at +10A5D0 has31 distinct destinations.
Commands>=32 and commands04/05 issue native +EF8DC(1,0,0,0), mark +111C80=1,
and return0. Command01 only marks/returns0. Other handled commands return1.
A nonzero reply result does not redefine these caller-owned results.

## Focused command handlers

All staged scalar reads are unsigned halfwords from payload +10C6D2. Multiword
arguments combine explicit low/high halfwords, retaining two-byte alignment.
Native calls keep the audited call order, exact relocated return sites and all
eight residual arguments. In particular, command02 retains residual r5 at its
status3 reply instead of silently replacing it with zero.

| Command(s), hexadecimal | Verified behavior |
| --- | --- |
| `00,06` | Return1 without frame restoration or phase clearing. |
| `02` | Set protocol bit0, issue status3 with residual r5, then reload full side +10C084 and selected mode +10C088[side]. Invoke +45BC0 only for zero mode. |
| `03,17,08,0D/10` | Set protocol byte0 bit0/1/3/5 respectively, preserving other bits. |
| `07` | Pass four staged halfwords to native action enqueue +CD870. |
| `09` | Pass notification halfword and reconstructed32-bit payload to +A9E94. |
| `0A` | Selector0/1/2 invokes its distinct native operation; other values are ignored. |
| `0B` | Replace pending count +10CFB0 and read six-byte code/low/high records into code bytes +10CFB8 and payload words +10CFD8. |
| `0C` | Clear frame index and +10D070/+10D074, set protocol bit4, then perform0B's list replacement. |
| `0E,11` | Store full side XOR1 at +111CD8, pass three halfwords plus3 to +314B8, store1 at +10D068, then set protocol bit5. Return sites differ. |
| `0F` | Store staged frame index, clear +10D070, set +10D074=1 and protocol bit4. |
| `12` | Copy24 bytes from payload+2 to the staged frame index without publishing that index. |
| `13` | Publish the full staged index at +10CE64 without copying. |
| `14` | Pass two reconstructed32-bit words and two halfwords to +49BB0. |
| `15,16` | Copy28 payload bytes to action record +10D0A4; only15 then invokes +215B8. |
| `18` | Copy/publish frame, perform preparation/admission described below. |
| `19` | Clear frame phase and conditionally restore24/48 bytes as described below. |
| `1A` | Publish/copy indexed24-byte frame, clear protocol byte14, then set protocol byte1 bit2. |
| `1B` | Set protocol byte1 bit3 before copying24 payload bytes to the fresh current frame index. |
| `1C` | Publish/copy indexed24-byte frame, clear protocol byte13, then set protocol byte1 bit4. |
| `1D` | Set protocol byte1 bit5 before copying24 payload bytes to the fresh current frame index. |
| `1E` | Pass full side, staged halfword, payload+2 and8 to +2DC28; then store1 at +111CF8. |
| `1F` | Copy16 payload bytes to +111D1C, then set protocol byte1 bit1. |

Unmapped words retain `unknown` names in the C++; no gameplay meaning is inferred
from their offsets or command association. All frame addressing is unsigned
32-bit `frameBase + index*24`, with frame base +10CCE0. The native consumer adds
no index/count/length guards. Tests distinguish bounded allocated fixtures from
coherent valid traffic; no universal corrupt-input safety is claimed.

For list replacement, the code byte is written before reading the current row's
high payload halfword. Duplicate rows, full16-bit inputs and low-byte code
truncation remain native behavior. Counts are not silently capped or normalized.
The typed six-byte wire row and24-byte effect-context layouts have static asserts.

## Frame preparation and completion

Command18 publishes the staged index, copies24 bytes from payload+2, and saves
the selected frame pointer. Context byte4 bit1 skips both predicate and resolver
setup, but still invokes admission. Otherwise query +FC150 with the freshly
copied card. A zero result may set metadata byte bit7 when full +10C084 equals
context owner XOR byte3 bit6. Its metadata index uses the full nine-bit context
signature; it is not reduced to a card ID. Then invoke resolver setup with the
saved frame pointer and freshly loaded frame index, followed by admission.
Callees can change fields between those reads. Successful admission clears
protocol byte15 and sets byte1 bit6. Failure issues +EF8DC(25,0,0,0). Neither
path rolls back the copy, metadata write or setup effects; phase +10CF88 is not
advanced here.

Command19 always clears +10CF88, even when received length<24. At length>=24,
reload full active count +10CE60. A signed count<2 selects24 bytes at
`frameBase+24*(count-1)`; otherwise select48 at `frameBase+24*(count-2)`.
The destination is **count-derived**, not the producer's selected index.
The minimum is total receive length24, not exact payload shape: short/stale
staging bytes can therefore be copied in bounded counterexamples. This does
not assert that a real backend produces malformed traffic or coherent count0.
Normal producer shapes are26 bytes/count1 and50/count>=2. Return1 after the
copy independently of the copy result; do not invoke an effect callback or
increment resolver stage here.

## Evidence and validation

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`.
Whole local generated shared body: `gen/libduel_eng.c:304381`, SHA-256
`7356cd3fe1e04bdc76f0a4cb47d4ebdaa83745e5de62932330aa99af9245540a`.
Original32-word table SHA-256:
`05c1de180388d5c36dafe36f09cf54fa99f7da11e3ad980f98a8007622e8148e`.
EU PRX SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Historical private report: `NATIVE_RESOLVER_COMMAND_REPLAY.md`, sections89–90,
SHA-256 `21c310c90d30885440c18146e48bf878bf5c64f29b7cc9618feb43e904541df2`.
The review reads the whole body, original instruction stream and all table rows.
Original secondary-entry implementations remain generated; only the real
primary start is registered. No game bytes, generated game C or private archive
is published.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/deferred_command_dispatch/native_driver.cpp \
  decomp/libduel_eng/deferred_command_dispatch.cpp -o /tmp/deferred-dispatch.so
python3 tools/test/tf1effects/deferred_command_dispatch/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/deferred-dispatch.so
# Repeat with --native-account, and using a UBSan trap build.
```

Each mode compares8,192 deterministic cases at EU and `09000000` relocation
bases: all34 GPR/HI/LO words, every declared memory region and all native entry
traces. All595 root instruction offsets are visited. Cases cover all32 commands,
unknown commands, blocking, zero/nonzero/full-word receive results, polling,
notification counts0/1/2/32, full16-bit scalar indices, bounded copy destinations,
24/48-byte completion, signed negative/zero active-count counterexamples,
metadata's ninth bit and callee mutations. Independent assertions verify selected
returns, copies, list contents, index publication and protocol acknowledgements.
The same corpus passes undefined-behavior traps and strict host/MinGW warnings.

The native-account mode runs the actual +EF910 body, including four-bit wrap
and r2 preservation:78/92 instructions are visited. Its send/increment path at
+100..+134 is unvisited because this caller always supplies direction0. Other
provider/operation imports remain controlled; coverage does not prove arbitrary
backend, transport, metadata lifetime or card-database behavior.

Fresh archival original scenarios also pass with the new C++ replacing only
this receiver:43 invocations cover producer/envelope/accounting/completion,
length contrasts and outer ordering;50 preparation invocations use actual
original admission/gate bodies while setup, lookup/classification and transport
remain controlled. These93 invocations are separate from the caller corpus.
The first route-map draft confused1C's indexed frame acknowledgement with1F's
16-byte block copy; original execution exposed the incorrect association before
integration, and both routes now have explicit data-shape/result assertions.

The full build and source-specific official static check pass with the isolated
client configuration rooted at this branch. The official Windows session gate
still stops at missing `C:\msys64` and is not reported as passing. Neither purity
nor verifier regions are declared. Runtime reach is reported separately from
these original-instruction and bounded native-graph proofs.

The [seventeen-swap vanilla replay](BATCH03_RUNTIME_CHECKPOINT.md#seventeen-swap-replay-supplement)
finishes normally with identical captures and unchanged original saves, but
does not reach this receiver. No in-game verification is claimed for it.
