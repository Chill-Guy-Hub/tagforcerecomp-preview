# EU deferred-command envelope callers

These independent implementations replace complete EU starts 09F620AC
(offset F68AC, 332 bytes) and 09F621F8 (F69F8, 188 bytes), at original module
base 09E6B800. Both are proposed descriptive names, not recovered symbols.
There are no interior entries in the catalog or original caller bodies.
Provider storage, selector side effects and submission completion remain
native. These callers do not implement a private command queue.

## Submission: SubmitDeferredCommandEnvelope

Inputs are a guest byte pointer and unsigned byte length. The 288-byte guest
frame saves s0/s1/s2/s3/ra at +12/+16/+20/+24/+28. Its last 256 bytes are a
staging envelope, cleared through the original native memset boundary. The
first settings pointer is saved before the second settings/start-request
query; that second result is unused. Classification reads the input's first
halfword even for length zero. No null or length guard exists in the original.

| Staging offset | Width | Meaning verified in this caller |
|---|---|---|
| 0..3 | 4 bytes | Cleared, omitted from submission pointer. |
| 4 | byte | Type 6. |
| 5 | byte | Low byte of classification result. |
| 6 | byte | Route mask, initially zero. |
| 7 | byte | Low byte of QueryFC8F8. |
| 8 | byte | Low byte of QueryFC8A0. |
| 9 | byte | Previous sequence byte from module+112280. |
| 10..11 | 2 bytes | Cleared. |
| 12 | word | Original input length. |
| 16 onward | bytes | Input copied through native memcpy. |

Routing uses the **sign-extended low classification byte**, not the full
classification result. Route zero sets mask 15. Route one reads the signed
byte at module+111D38, stores the low byte of `1 << (slot & 31)` and queries
FC8A0. Exact full-word equality with the sign-extended slot returns zero
immediately: no common queries, sequence increment, payload copy or submit.
Otherwise common submission continues. Route two queries FC8F8, XORs its
full result with one, and passes that to native MapRoute. The returned word
multiplied by 396 modulo 2^32 indexes the **previously saved** settings base.
The halfword at record+296 supplies the low-five-bit shift count for the
mask. Unknown signed route values retain the cleared mask. These values do
not establish card ownership, network capacity, acknowledgement or delivery.

The common path queries FC8F8 then FC8A0, writes the old sequence, increments
the module byte modulo 256, copies the payload, and calls Submit with staging
address+4 and original length+12 modulo 2^32. It returns one regardless of
the submit result. It does not roll back the sequence on submission failure.
The staging payload holds 240 bytes; the original enforces no bound. Tests
bound actual copies to 0..240 without claiming arbitrary-length safety.

## Reception: ReceiveDeferredCommandEnvelope

The 16-byte guest frame saves s0/s1/ra at +4/+8/+12; s1 retains the original
output pointer. Read provider indices zero through three in order, copying
**260 bytes each** to module+111E40+260*index. This is the snapshot count of
this caller, not proof of provider queue capacity. Test provider pointers
are spaced **256 bytes**, with extra allocated bytes: copying 260 intentionally
includes the next provider's first word rather than truncating the native copy.

Call the native selector only after all four snapshots. Signed-negative
selector results return zero after all prior effects. The native conditional
branch annuls its shift on failure; r3 remains the selector's residual value.
For a nonnegative result, select the 260-byte snapshot without adding an index
range check, copy it to active storage at module+111D30, then load selected
length+12 and copy selected payload+16 to the saved output pointer. **Reload
selected length after payload copy** for the return value. The active copy,
payload copy and selector can mutate memory; cached lengths would change this
contract. Positive indices in tests are allocated zero through three. No
out-of-contract pointer validity or output capacity is asserted.

## Native boundaries and ABI

All call targets are named module-relative constants. Imported calls use the
module's exact native thunks, retaining native return-site addresses, remaining
argument registers and call ordering. The doubles clobber r2..r15 and HI/LO
but obey native preservation of s0..s3 and sp. Both callers restore saved
registers from persistent guest frame bytes, not host-only copies. The settings
record view asserts 396-byte size and a halfword at +296; staging and snapshot
views separately assert their different 256/260-byte sizes and payload offsets.

| Offset | Boundary | Import NID where applicable |
|---|---|---|
| FBC90 | Settings pointer | 88B6C7F0 |
| FBCA0 | Start-request query; result unused here | 885E0882 |
| FA278 | Memset | 10F3BB61 |
| FA288 | Memcpy | AB7592FF |
| F04C8 | Classify input halfword | Native local function |
| F6CA0 | Map route | Native local function |
| FC8A0 | Unresolved query | BA0DA4DE |
| FC8F8 | Unresolved query | 906A916B |
| FC858 | Submit | 0CEF10F0 |
| FC868 | Provider pointer | 82249188 |
| F66C8 | Select snapshot | Native local function |

The selector is not replaced or treated as pure. In particular its buffer
and flag mutations must survive a negative result. No `pure` or regions
registration claims engine differential verification of imported side effects.

## Evidence and reproducible validation

Baseline master: 78b90c914c9601839991c0b3309b3bbbb610ad5f.
Private historical reference `roba.zip!docs/CODEX_HANDOFF/NATIVE_DEFERRED_COMMAND_STORAGE.md`,
lines 9–22 and its reception section, SHA-256
65f77fc9cd69ae39b3166f5538192fa84be32cacbb710650d44c58ddcdfc733f.
Original local generated function bodies start at lines 312789/312877 of
`gen/libduel_eng.c`; their extracted-body SHA-256 values are respectively
a0dd7063566300d811b4d96a7c3fa162f6a844f92729162b6a2829bf7ae93a85 and
76cefe0df54feebb1cb1de65058c27c910119791117736e92816602a578868e4.
The instruction oracle reads only the operator's original PRX with SHA-256
6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
No original bytes, generated code, archive or private implementation is
published. Historical static/algebraic reports are not instruction execution.

From the source root, with Unicorn installed and a local PRX:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/deferred_envelopes/native_driver.cpp \
  decomp/libduel_eng/deferred_envelopes.cpp -o /tmp/deferred.so
python3 tools/test/tf1effects/deferred_envelopes/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/deferred.so
```

The default seed is F68AC, with 2048 vectors per function per base, bases
09E6B800 and 09000000: **8192 original-MIPS caller comparisons**, all 83+47
instruction offsets visited. Compare all GPRs/HI/LO, native call-entry state,
settings, full relevant module data, provider memory, input/output and guest
frame bytes. Cases cover route-byte truncation/sign extension, mask truncation
and shift wrapping, sequence wrapping, early suppression, lengths 0/1/2/239/240,
reception lengths through 244, all four selected indices, three negative
selector values, both query low bits and large query residues, callee clobbers,
selector writes, shared slot/sequence/settings mutation at call boundaries and
header length mutation after each receive copy. The same 8192 comparisons
also passed with undefined-behavior traps enabled. Strict host and MinGW
compilation and the official static scanner passed (three new branch swaps).

The optional `--native-selector` mode runs the original **476-byte selector
body** as a real dependency, including its 119 instruction offsets. The C++
caller transfers fixture memory/registers to a fresh native dependency CPU;
the original caller executes that same body directly. Memcpy, memset,
comparison, provider and query imports remain controlled doubles. This mode
bounds the imported participant count to signed -1 or 0..4, and varies header
type, route, actor match, recipient mask, repeated headers and acknowledgment
flags. It does not derive actual provider capacity from the four snapshots.
The selector is only a dependency here, not a fourth new swap. The default
run passed 4096 additional receiver comparisons across the two bases, visiting
all 119 selector instruction offsets; submission vectors rerun in that mode
are not counted again as additional receiver evidence.

The full private game build also succeeded with these three new branch swaps,
using the previously documented Linux mirror overlays for baseline header and
matrix duplicates. This is separate from the official unmodified Windows
session gate: `check --session sessao_20261214_232837` stops because this Linux
host has no `C:\msys64`. No Windows-gate success is claimed.

Except for the explicitly described native-selector mode, callees are
controlled doubles. This establishes these caller contracts only;
it does not prove real network transport, arbitrary-size payload handling,
selector semantics or full gameplay equivalence. Official Windows session validation and actual in-game execution coverage of
these two functions remain unverified. A compatibility replay does not prove
that their entrypoints were reached.

The three-swap vanilla compatibility replay of recording 232837 completed
through capture frame 11257, with a byte-identical image to the earlier
100-swap replay, no reported mismatch/crash and unchanged original save
hashes. It reached **none** of these three new callbacks. It supplies no
additional caller-equivalence evidence and does not close the Windows gate.
