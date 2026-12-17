# EU native byte forwarding and published callback

Three real EU function starts are rewritten independently. They are distinct
bodies in the original catalog, not alternate registrations or aliases of
already integrated functions. Module base is 09E6B800; baseline master is
78b90c914c9601839991c0b3309b3bbbb610ad5f. Names describe verified caller
behavior, not recovered symbols or game-event semantics.

| Exact start | Module offset | Size | Proposed name |
|---|---|---|---|
| 09F62D88 | F7588 | 72 bytes | PublishArgumentsAndInvokeCallback |
| 09F62E44 | F7644 | 12 bytes | ClearBytesThroughNative |
| 09F62E50 | F7650 | 8 bytes | CopyBytesThroughNative |

## Published callback

`PublishArgumentsAndInvokeCallback` reserves 16 guest stack bytes and saves
ra at +12. A typed 20-byte structure at module+112810 contains a guest callback
address followed by four opaque argument words at +4/+8/+12/+16. Store the
incoming r4..r7 in those four fields, in order, then load the callback address
from the first word. The callback sees the full incoming argument register
set, r2 equal to its loaded address, ra equal to module+F75C0 and the actual
guest frame bytes. Native code uses JALR, with a no-op delay slot.

Call that guest address, allowing it to modify the structure, pointed-to
memory and volatile registers. Replace its result word with one regardless
of whether the native result was zero, negative or positive. Restore ra from
the guest frame and release the frame. Do not clear the published arguments
after the call, restore callback-owned global changes, cache a host function
pointer or invent callback failure handling. The original does not check for
null or invalid callback addresses. Tests allocate two valid target addresses,
not a claimed implementation of a null-call path.

The private inventory associates callers with field-shuffle commit, token
placement, battle-descriptor publication and hand reveal. Those structural
links do **not** make this generic publisher a particular card or Lua event.
No meaning is assigned to its four opaque words. Physical/card/owner/event
identities remain the calling code's responsibility.

## Byte wrappers

`ClearBytesThroughNative` accepts destination in r4 and byte length in r5.
Move length to r6, zero r5, and tail-forward to
the module's memset import thunk +FA278, NID 10F3BB61. In particular, keep the
original incoming ra: this wrapper creates no guest stack frame or new native
return site. The delay-slot argument move is observable at the import entry.
Its return value and volatile-register/memory effects remain native-owned.

`CopyBytesThroughNative` tail-forwards the entire incoming register set to
memcpy import thunk +FA288, NID AB7592FF. The two instructions are a jump and
no-op delay slot. Do not replace native memcpy with a host pointer operation,
add a stack frame, normalize the return word, or discard residual arguments.
These wrappers are already called by existing native functions; newly
registering their own starts does not count those callers again.

The wrappers do not enforce length, pointer validity or overlap rules. Tests
use distinct, allocated source/destination regions and lengths 0,1,2,3,4,15,16,
19,20,255,256. No arbitrary-size safety, overlapping-copy semantics or invalid
pointer behavior is inferred. Effectful imports and indirect callbacks have
no purity/regions declaration in these registrations; engine verification
cannot be inferred from execution alone.

## Evidence and reproduction

Original local `gen/libduel_eng.c` bodies begin at lines 313961, 314028 and
314035. Extracted-body SHA-256 values, in the same order as the table:

- 3b28b3b5aab90f4af15465f3f8c12330e4fdf529a61d3b08936c0da05ac999c2
- 9f5c0f58c8953e339fbff2efeca137426e8660a4a68a78b632867ec9859a2605
- eb208ae8ef94d21c8fe1bdaa9cf0944e553ae3263416d137886e5910b72ab181

The locally supplied original PRX must have SHA-256
6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Private `roba.zip!docs/CODEX_HANDOFF/NATIVE_EVENT_COVERAGE.csv` supplies only
caller associations; the new contracts are established from the complete EU
bodies and actual instruction stream, including the indirect call and both
tail jumps. No archive, instruction bytes or generated game implementation
is included in these public tests.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/native_byte_forwarders/native_driver.cpp \
  decomp/libduel_eng/native_byte_forwarders.cpp -o /tmp/forwarders.so
python3 tools/test/tf1effects/native_byte_forwarders/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/forwarders.so
```

Unicorn is required. Seed F7588 drives 2048 cases per function per base, at
09E6B800 and 09000000: 12,288 original-MIPS caller comparisons, all 18+3+2
instruction offsets visited. Compare every GPR/HI/LO, each native entry's
registers and memory snapshot, complete publication structure with sentinels,
source/destination buffers and guest frame bytes. The callback varies its
own pointer and published words after observing them. Inputs include full
word boundaries 0/1/INT_MAX/INT_MIN/UINT_MAX, two callback addresses, import
result boundaries and volatile-register clobbers. The same fixture is run
with undefined-behavior traps. Strict GCC and MinGW compile against upstream
headers; the official static scanner must recognize the three real starts.

These are controlled-callee contracts, not implementations of the callback
or libc. Full-game validation and actual entrypoint coverage are recorded
separately when executed; the module and overall knowledge integration remain
incomplete.

At the six-function branch checkpoint, strict GCC/MinGW compilation, all
12,288 instruction comparisons (also under undefined-behavior traps), the
official static scan and the private Linux mirror game build succeeded.
The mirror retains the previously documented baseline-only overlays; this
is not an unmodified Windows build or an official Windows-session PASS.

The six-swap vanilla replay of `sessao_20261214_232837` completed through frame
11257 and reached all three wrappers in this unit. Its final BMP matched the
earlier 100-swap replay byte for byte, with no reported mismatch/crash. These
are **execution hits**, not engine differential comparisons: all three lack
purity/regions declarations, so the verifier skips their effectful behavior.
The phased Banished and deferred-envelope functions were not reached.

A second isolated vanilla run repeated 145 acknowledged controller/read
commands through the Story duel against Hiro, with every command's frame
matching the earlier 100-swap run. All 14 BMP captures matched byte for byte.
All three wrappers were reached, no mismatch/crash was reported, normal quit
was acknowledged at frame 7564 and original save hashes were unchanged. The
session log is `sessao_20261216_093009`; ordinary TF_CTL commands were replayed
because the older controller session's `.inputs` file was empty. There were
no mods or controller memory writes. This is partial-duel compatibility and
execution coverage; it is not a full-duel or per-callback differential proof.
