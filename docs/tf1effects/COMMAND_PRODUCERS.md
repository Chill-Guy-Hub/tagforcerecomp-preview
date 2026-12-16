# EU command producer contracts

These ten whole callable functions produce packets for the existing native
action queue (`+CD700`). They provide dependencies of the resolver frame and
its associated queue consumers; they do not implement a replacement scheduler,
transport, card database or effect registry. Command numbers describe verified
wire contracts, without unverified gameplay names.

## Identity and provenance

The baseline is `78b90c914c9601839991c0b3309b3bbbb610ad5f`. Evidence is the
user's local EU `libduel_eng.prx` (SHA-256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`),
its actual instruction stream and complete local generated bodies. The private
inventory previously associated these functions structurally or as references;
those labels did not supply their contracts. This review establishes the
bounded contracts directly from EU code. No US implementation is used.

| Exact function ID | C++ name | Bytes / instructions | Local generated line | Whole-body SHA-256 |
| --- | --- | --- | --- | --- |
| `libduel_eng:09f28a10` | `QueueCommand30WithSignedOwner` | 88 / 22 | 241480 | `8ea10ecb15a57a6936126b1565d8dfe0e6989ecbe3f7d2e259676ed8c39b6de4` |
| `libduel_eng:09f28ae8` | `QueueCommand25Mode2` | 80 / 20 | 241562 | `d70a656e7887655bb86c564471e3e973904ce74caed9920c2fd421f43fd2e172` |
| `libduel_eng:09f28b38` | `QueueCommand25Mode3` | 80 / 20 | 241591 | `14366e6fa2cc4beaaeee86cf89afc2cafc681c0fb1b15ff06dfcfe0310f28080` |
| `libduel_eng:09f2bd28` | `QueuePlayerStateBit1Change` | 112 / 28 | 245291 | `1af948b4c4f1d170a9e1f85a63a7f1d7bf8287404e18c8de5ff64e85a6078367` |
| `libduel_eng:09f2c388` | `QueueFieldSlotBitChange` | 176 / 44 | 245795 | `d8c5e04fbb12244dcf3afdab78f572c267511e2fe0bd3f65acaf5769b855e691` |
| `libduel_eng:09f2cce4` | `QueueCommand36UnlessPredicate` | 156 / 39 | 246477 | `3b1e403b58b55958ced8c84a7cee08345deb1cef2699adcab49eb48acf2dd715` |
| `libduel_eng:09f2cdc4` | `QueueCommand37ForSource` | 136 / 34 | 246547 | `cb7449d70374ea432d0eb39a777994a7da968b8cac7d5608bacbacdf9e262c27` |
| `libduel_eng:09f2cec8` | `QueueCommand37ForEffect` | 124 / 31 | 246625 | `c01c890bd1faef346f9353000ee233126903e29d09a877eeefe746b225cdcc3e` |
| `libduel_eng:09f2cf44` | `QueueCommand37ForEffectKind` | 152 / 38 | 246662 | `5be1aed899b7226cd454750d96d12a66a76135a5ddf6c1ff70853928528b889c` |
| `libduel_eng:09f2cfdc` | `QueueCommand38ForMatchingEffect` | 108 / 27 | 246706 | `587a2fc2728cc30ae19fc6163c4d7f1bd8674379b9d1baeb60b4be19d9509597` |

The generated line is a locator in the reviewed local generation, not a stable
upstream line. There are exactly ten new `SwapReg`s at real starts, registered
for plain `libduel_eng`. There are no secondary entries in these ten bodies.
Original resolver-frame and callee functions are not counted again.

## Shared ABI and packet rules

All addresses are module-relative or relocated from the EU base `09E6B800`.
A wire header uses the command number plus bit15 when the FULL owner argument
is nonzero. This is intentionally different from owner&1 used for player
record addressing. Packet consumers and queue capacity/suppression rules remain
owned by the original queue, including its non-Boolean residual return.

Arguments not explicitly changed at a native boundary retain their current
values; this includes r8..r11 and scratch r2/r3/HI/LO. Return sites are original
relocated native sites. Inputs needed after a call are saved before it.
`CallbackFrame<SavedCount, FrameBytes>` expresses the verified common save
layout: ra in the final word, followed downward by sN..s0. Its existing default
remains a 16-byte frame; the new 32-byte cases reuse the same implementation.
Only saved words are written; padding is retained and guest stack bytes persist
after return. Saved registers and ra are restored from actual guest memory,
with sp restored on all exits. Callee doubles obey the callee-saved ABI.

There are no new pointer, index, range or saturation safeguards. Raw wrapping
indices and signed comparisons retain the original behavior. Controlled
predicate fixtures with arbitrary integer arguments prove the caller boundary,
not that the underlying original provider accepts arbitrary pointers/indices.

## Individual functions

### QueueCommand30WithSignedOwner — 09F28A10

Two forms are separated by a signed comparison of arg0. Negative arg0 emits
`(0x30, low16(arg1), 1, 0)`, with incoming r2 preserved up to the queue call.
Nonnegative arg0 emits `(header(0x30,arg0), low16(arg1), 0, 0)` and seeds r2
with the header. The negative and nonnegative return sites are respectively
`09F28A30` and `09F28A5C`. Only ra is saved at +12 in a 16-byte frame.
The caller returns the native queue's full residual registers, not a success
Boolean. An owner such as `0x80000000` takes the negative form.

### QueueCommand25Mode2 — 09F28AE8

A zero arg1 makes no call and preserves incoming r2 and argument registers.
Otherwise compare arg1 as signed against 65536. Values at least 65536 become
65535; signed negatives instead pass through low16 truncation. Seed r2 with
`header(0x25,arg0)` and emit `(header, amount, 2, 0)` at return site `09F28B2C`.
The signed comparison also leaves r1=0/1; zero early exit preserves r1. The
16-byte frame saves only ra. `0x80000000` therefore emits amount0, while
`0xFFFFFFFF` emits65535; neither is normalized to zero or rejected.

### QueueCommand25Mode3 — 09F28B38

The same zero, signed saturation, header and residue contract as mode2 applies,
with packet mode3 and its own return site `09F28B7C`. This is a separate real
function, not an alias registration for mode2. The independently supplied
original body is executed in the differential oracle for this entry too.

### QueuePlayerStateBit1Change — 09F2BD28

Save s0=request and s1=owner in a 16-byte frame at +4/+8, ra at +12. If request
is zero, invoke original `QueryEA504` (`09F55D04`, return `09F2BD4C`) with
existing arguments and replace the saved request with its full return word.
Then call `PlayerStateBit1` (`09F55CDC`, return `09F2BD58`) with the original
full owner and fresh residual other arguments. Compare FULL request and return
word. Equality preserves the getter result and makes no queue call. Inequality
seeds r2 with `header(0x52,owner)` and emits `(header, low16(request), 0, 0)`
at return site `09F2BD84`. QueryEA504's card policy remains native and is not
replaced by the producer. A request2 is unequal to a Boolean bit0/1.

### QueueFieldSlotBitChange — 09F2C388

Save s0=request, s1=bit, s2=slot, s3=owner in a 32-byte frame at +12..+24,
ra at +28. Read the slot's 32-bit stateFlags at
`module+10E51C + 4012*(owner&1) + 20*slot + 16`, with 32-bit wrapping
arithmetic. Extract `(flags >> (bit&31))&1`, compare with the FULL requested
word, and retain r8=player-relative flags base, r9=player stride, HI=0 and
LO=player stride. Equality preserves incoming r2 and makes no calls.

Inequality first calls the original setter `09F43844` with unchanged original
arguments at return site `09F2C3F8`. The setter treats any nonzero request as
true. Only after this local mutation, seed r2 with `header(0x2A,owner)` and
emit `(header, low16(slot), low16(bit), low16(request))` at `09F2C41C`.
Requested2 therefore still calls the setter even if the existing bit is1.
No rollback occurs if the queue later suppresses the packet or is full.

### QueueCommand36UnlessPredicate — 09F2CCE4

Save s0=arg5, s1=arg3, s2=arg4, s3=arg2, s4=arg1 at +8..+24 in a
32-byte frame, ra at +28. Call original `09F537D8` with all six original
arguments at return site `09F2CD18`. A nonzero predicate returns0 without
enqueue. Zero emits `(header(0x36,arg1), low8(arg2)|(low8(arg4)<<8), arg3,
arg5)` at `09F2CD5C`. Arg3 and arg5 remain FULL words at the boundary, even
though the real queue stores halfwords. r3 holds low8(arg2), and r2 holds the
packed first word before queue entry. The producer forces r2=1 after submission,
including suppression/capacity paths; this indicates the producer path, not
transport delivery. No semantic label is assigned to the original predicate.

### QueueCommand37ForSource — 09F2CDC4

Save s0=arg3, s1=arg2, s2=arg1, s3=owner in the 32-byte +12..+24 layout.
Seed r2=low16(arg2) and call original `09F459DC` at `09F2CDFC`, forwarding
owner and slot while splitting arg2 into low8 and bits8..15 as predicate args2
and3. A zero result is returned unchanged without a packet. Nonzero emits
`(header(0x37,owner), low8(slot)|0xA00, low16(original_arg2),
low16(original_arg3))` at `09F2CE30`; r2 is the packed slot/kind word.
The original source-link traversal is not inferred from a registration.

### QueueCommand37ForEffect — 09F2CEC8

Use the same 32-byte four-register save layout, with s1=effect code. Call
`HasFieldCardEffect` (`09F465C0`, return `09F2CEF4`) with original owner, slot
and FULL code, leaving other arguments as received. Zero retains its result
and effects. Nonzero emits `(header(0x37,owner), low8(slot)|0x100,
low16(code), low16(arg3))` at `09F2CF28`. r2 holds the packed slot/kind word
at queue entry. Provider false is not followed by any local mutation.

### QueueCommand37ForEffectKind — 09F2CF44

Save s0=arg4, s1=code, s2=kind, s3=slot, s4=owner in the five-register
32-byte layout. Call `HasFieldCardEffectOfKind` (`09F4679C`, `09F2CF78`)
with original arguments. Zero exits unchanged. Nonzero emits
`(header(0x37,owner), low8(slot)|(low8(kind)<<8), low16(code),
low8(arg4)|0x100)` at `09F2CFBC`. r3 retains low8(slot); r2 retains the last
packed word at queue entry. Full kind reaches the predicate before truncation.

### QueueCommand38ForMatchingEffect — 09F2CFDC

Save s0=slot, s1=owner in a 16-byte frame. Call original `09F46678` with
unchanged arguments at `09F2CFF8`. Zero exits without a packet. A nonzero
result is packed as `low8(slot)|(low8(result)<<8)` and sent with header38 and
two zero words at `09F2D034`. r2 holds that packed word; r3 holds low8(slot).
A nonzero result256 is accepted even though its packed high byte becomes0.
The producer does not treat the returned effect-list index as a card ID.

## Reproducible verification

The test reads the user's own hash-gated PRX; no game bytes, generated C or
private evidence archives are committed. Build a standalone host library with
strict warnings, then run the test from the source checkout:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/command_producers/native_driver.cpp \
  decomp/libduel_eng/command_producers.cpp -o /tmp/producers.so
python3 tools/test/tf1effects/command_producers/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/producers.so --cases 4096
python3 tools/test/tf1effects/command_producers/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/producers.so --cases 4096 \
  --native-helpers
```

The normative sanitizer variant uses `-O1 -fsanitize=undefined
-fsanitize-undefined-trap-on-error` with the same corpus. Both EU and relocated
`09000000` module bases are tested. Each comparison includes all34 integer
registers (GPR/HI/LO), exact call order/full native boundary state, saved stack
bytes and declared guest regions before every call and on return. A separate
packet oracle asserts every emitted four-word tuple without deriving expected
values from the new C++ implementation. Deterministic fixtures cover all
branches, both owners and noncanonical full owners, signed extremes, zero and
65535/65536 boundaries, nonboolean requests, shift masking, byte/half truncation,
wrapped field-slot aliases, positive predicate values with zero low bytes, and
clobbered volatile registers. Capstone's unsupported Allegrex EXT is decoded
from its actual fields during the private instruction review; the executable
oracle uses a 24KF CPU supporting that instruction. No instruction is omitted.

`--native-helpers` executes the real original queue216 bytes, mirror104 bytes,
slot setter148 bytes and player getter40 bytes where used. Queue modes0..3,
count0/1/255/256/257/FFFFFFFF, mirror off/on, signed mirror count boundaries
0/1/2046/2047/2048/FFFFFFFF and halfword storage are compared. Negative count
and slot cases use explicitly allocated prefixes as raw counterexamples, not
claims about coherent traffic. Other providers/default policy and effect-list
predicates remain controlled. These tests do not prove arbitrary database
behavior, transport delivery, full-duel equivalence or nested scheduling.

The [27-swap vanilla replay](BATCH03_RUNTIME_CHECKPOINT.md#twenty-seven-swap-replay-supplement)
reaches `QueuePlayerStateBit1Change`; the other nine producers are not reached.
It finishes with identical captures and unchanged original saves. None of
these ten producers has purity or verifier memory regions, so execution does
not imply an engine comparison pass. The official Windows session gate remains
unavailable at missing MSYS2. Host/native test results are separate evidence.

The additional `--native-helpers --boundary-matrix --cases 1728` run decouples
full owners, queue capacities, modes and mirror counts, including the negative
count's preallocated-prefix counterexample. It also explicitly crosses zero
requests, default-query returns and player bit values. This supplements the
main corpus; dependency modes and repeated helper invocations are not new
function implementations.

The completed primary run passes 81,920 original-instruction comparisons
(4,096 per entry at each of two bases), visiting all 303 root instruction
offsets. The same 81,920 comparisons pass with UBSan traps. A further 81,920
comparisons pass with native helpers, plus 34,560 in the boundary matrix. All
supplied queue/mirror/getter/setter instruction offsets are visited (54/26/10/37
respectively). These dependency offsets are reported separately from the ten
rewritten roots. Strict-warning host and MinGW compilation, final mirror build
and source-specific official static check pass.
