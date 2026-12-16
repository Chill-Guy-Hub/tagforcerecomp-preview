# EU native action-queue pump

`PumpNativeActionQueue` replaces complete EU start 09F3987C, offsetCE07C,
600 bytes, original base 09E6B800. There are no cataloged secondary entries.
Baseline master is78b90c914c9601839991c0b3309b3bbbb610ad5f. This is the
native staged consumer of eight-byte pending packets, not a new queue API,
private retry worker, transport acknowledgement or card-effect implementation.

## Guest storage and native boundaries

| Module offset | Verified use |
|---|---|
| 10D0C0 | Active eight-byte packet; both words remain opaque. |
| 10D0C8 | First pending packet; consecutive packets have stride 8. |
| 10D8C8 | Pending-count word. |
| 10D8CC | Active/busy word, tested for zero/nonzero. |
| 10D8D0 | Consumer phase, reset after promotion. |
| 10D8D4 | Unknown auxiliary word, also reset after promotion. |
| 10C9D0 | Byte flags; bit 2 selects alternate path with nonzero transport, bit 3 permits completion. |
| 111C7C | Full-word transport condition, tested for zero/nonzero. |
| 111CF4 | Pump stage word. |
| 10C088 | Mode word; decimal3 enables a native secondary-queue call on an empty completed main queue. |

A typed two-word packet asserts size 8. Queue state asserts 16-byte size with
busy/consumer-phase/unknown0C at +4/+8/+12. No host pointers or speculative
card/owner/event fields are introduced. The producer's separately verified
unsigned admission bound is256 packets; this consumer does not add a corrupt
count check or claim that arbitrary counts have allocated storage.

| Callee offset | Caller use |
|---|---|
| F75D0 | Busy query, first argument zero. |
| CDF90 | Alternate pump; result passes through unchanged. |
| F7650 | Existing native byte-copy wrapper; size always8 here. |
| EFA80 | Transport boundary with `(7,FFFFFFFF,activeAddress,8)`. |
| CD8C4 | Native command dispatcher. |
| 48178 | Process native secondary queue with argument zero. |

The +48178 callee is not rewritten. Its original body checks a separate queue,
reads a packet, forwards its four halfwords through another native insertion
entry and pops it. This caller only establishes the mode/busy conditions for
calling it with zero; no public mode setter or completion receipt is inferred.
The large dispatcher and its secondary entrypoints remain native-owned.

## One invocation and fallthrough

Always call F75D0(0) first. Any nonzero result returns one before dequeue or
stage changes. With nonzero transport and flags-bit 2 set, call CDF90 and
return its full native result, including zero/negative words. Otherwise read
the initial stage exactly once to choose the following path:

| Initial stage | Behavior |
|---|---|
| 0, Fetch | Empty pending queue returns zero. Otherwise promote one packet, compact, reset consumer fields, increment fresh stage and fall through to dispatch. |
| 1, Dispatch | Dispatch the active command, then inspect fresh busy state. Busy returns one; not busy increments fresh stage and falls through to completion. |
| 2, Complete | Apply completion handshake without dispatching again. |
| Any other word | Return zero without fetching or dispatching. |

Stage increments reload the word **after** native calls and wrap modulo2^32.
Fallthrough is control flow, not a loop that rereads the new stage to select
another branch. Even if a callee changes stage to FFFFFFFF or another value,
fetch still proceeds to dispatch and successful dispatch still proceeds to
completion in this invocation. Do not redispatch according to that new word.

## Promotion and compaction

Copy the first pending packet into active storage before decrementing the
pending count. Reload count after the copy, subtract one modulo2^32 and store
it. Starting with shift index zero, compare that index unsigned with a freshly
loaded count before each iteration. Copy pending[index+1] to pending[index],
then increment the index. Native calls can change count; retaining one host
loop bound would alter the contract. A normal256-packet queue executes the
first promotion plus all 255 shift copies. The unused final bytes are retained.

Set flags-bit 3 while preserving other bits, then store busy=1. Reload transport.
If nonzero, issue the native transport call, reload flags after it and clear
bit 3 while preserving its other changes. Reset consumer phase and unknown
auxiliary word, then increment the fresh stage and call the dispatcher. The
caller does not interpret packet content, implement network delivery, replace
native consumer callbacks or assign printed card IDs to physical identity.

## Completion and return values

Bit 3 **set** permits completion. When clear, retain the current stage and
return one without resetting or redispatching. When set, reset the stage to
zero first. A nonzero fresh pending count then returns one, without fetching
another packet in this invocation. For an empty queue, inspect the full mode
word. Mode other than3 returns zero. Mode 3 with nonzero busy returns zero;
mode 3 with zero busy calls +48178(0), preserves its effects and returns one
regardless of that callee's return word.

Thus zero/one are not universal delivery or emptiness acknowledgements.
Alternate-path results are not normalized. Busy retries may redispatch an
active consumer at stage 1, while a stage 2 handshake retry never redispatches.
Native queue/phase ownership, packet order and producer/consumer boundaries
are preserved; no external phase clearing or retry loop is added.

## ABI, relocation and failure domain

Preserve the 16-byte guest frame, saved s0 at +8 and ra at +12. The first
promotion sees the original s0; the shift counter is installed only after
that call. Guest saved bytes persist, and restoration reads guest memory.
Retain r2/r3 residues, all residual arguments at every native boundary, HI/LO
and exact relocated return sites. The shared `callAt` and `upperAddress`
helpers preserve caller return-site and signed-low LUI residues.

One original relocation spans a backedge: the branch-likely delay-slot LUI at
+CE184 supplies the ADDIU at +CE14C. The fixture explicitly pairs these words
and validates the reconstructed target10D0C0; a forward-only LUI search is
insufficient. Both EU and relocated bases execute the whole original root.
No instruction or secondary entry is silently omitted to obtain coverage.

Fixtures allocate counts0/1/2/5/8/255/256. Adversarial copy mutations keep
readable counts bounded; they exclude a zero post-first-copy count that would
wrap the original decrement into an unallocated huge fetch loop. Invalid
oversized fetch counts, arbitrary transport internals, reentrant insertion,
UI timing and concurrent access are not established. Word/byte widths and
unsigned comparisons remain native; no additional pointer or capacity guard
is invented. Registrations have no purity/regions claim for unknown callees.

## Evidence and reproduction

Private historical report:
`roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND_QUEUE_LIFECYCLE.md`, lines 33–62,
SHA-256 bb2cf7e8090d4d4871bfc999eef843d7c5afb319ee41715c9957d1b365abacc2.
The current local generated body starts at line 262140 of `gen/libduel_eng.c`;
extracted-body SHA-256
4fce8da2d2b3feb5b9b3062bbf21015f8a9ce3afaae700c8ca6e7758fca1cde0.
Original PRX SHA-256
6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Only independent C++ and fixtures are public; no archive, original instruction
bytes, generated game code or private plugin implementation is committed.

With Unicorn installed, from the source root:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/native_action_queue_pump/native_driver.cpp \
  decomp/libduel_eng/native_action_queue_pump.cpp -o /tmp/pump.so
python3 tools/test/tf1effects/native_action_queue_pump/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/pump.so
python3 tools/test/tf1effects/native_action_queue_pump/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/pump.so --native-copy
```

SeedCE07C, 2048 vectors at each of bases09E6B800 and09000000, give4096
comparisons per mode, all 150 root instruction offsets visited. Controlled mode
also passes under undefined-behavior traps. Compare every GPR/HI/LO, native
call-entry state, the complete relevant module/queue storage with sentinels,
transport/stage block and guest frames. Include all stages, signed/large
words, global busy, alternate return values, both handshake states, mode 3
busy and nonbusy completion, all 255 full-queue shifts, transport calls,
callee clobbers and mutations of counts, flags, stages, busy and packet bytes.

The `--native-copy` mode executes the actual original F7650 wrapper (both
instructions visited), leaving its memcpy import controlled. This is a
separate dependency mode, not another new function or a libc implementation.

The private lifecycle scenarios were freshly rerun with the original pump,
then with **214 direct invocations of the new C++ pump** and original native
producer/dispatcher/consumers. Bounded scenarios cover two-command FIFO order,
Deck and Hand shuffles, busy retries, full256 compaction, handshake hold,
physical-record replacement, identical packets and mixed insertion paths.
UI/copy/notification endpoints retain the archived controls. Promotion
observation for C++ is attached to its actual copy ABI, not falsely reported
as execution of the original caller instruction. Additional outer-frame
entries in that archive still call the original pump internally and are not
counted as new-C++ integration evidence. These private results supplement the
public reproducible whole-caller tests; they are not in-game proof.

Full game build, official Windows session gate and actual gameplay coverage
must be reported separately. Neither full instruction coverage nor a bounded
native graph proves all transport, dispatcher or gameplay semantics.

At the eight-function checkpoint, strict GCC/MinGW compilation, static scan,
all three caller/copy modes and the private Linux mirror game build passed.
The mirror retains the documented baseline header/matrix overlays. The official
`check --session sessao_20261214_232837` stops at missing `C:\msys64` on this
host; it is not reported as a successful official Windows gate.

An isolated eight-swap vanilla Story duel against Hiro repeated145 ordinary
controller/read commands with exact frame alignment. The new pump was reached,
as were the three native byte/publication wrappers. All 14 BMP captures matched
the earlier 100-swap session byte for byte; no mismatch/crash was reported,
normal quit was acknowledged at frame 7564 and original save hashes were
unchanged. Session log: `sessao_20261216_095610`. The effectful registrations
have no purity/regions declaration, so the engine did not perform per-callback
differential comparisons. This is partial-duel execution/compatibility evidence,
not full gameplay or transport equivalence.
