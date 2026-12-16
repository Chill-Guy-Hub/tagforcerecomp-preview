# Command29 source reorder consumer (EU)

`libduel_eng:09f3d580` (`+D1D80`, 700 bytes/175 instructions) is
`ConsumeSourceReorderCommand29`. The dispatcher branch is command `0x29`;
this is source reordering, with no inferred destroy/banish operation.

## Packet and phases

The active eight-byte packet at +10D0C0 has four unsigned halfwords:
header, zone, physical key and rank. Header bit15 selects owner0/1. All four
values are saved before native calls. Phase is the full word at +10D8D0 and
busy is at +10D8CC. Each invocation executes a single phase, without fallthrough.

Phase0 checks zone14 (GY) or15 (banished). It saves that owner's count minus
one with unsigned wrap, then performs the full-key forward lookup. If the result
differs from the saved last index, call the native backward-search rotation and
publish `(22,owner,zone,key)`. A missing key therefore can notify: this caller
is not a sufficient source-validity gate. Empty count0 and missing result
`FFFFFFFF` compare equal and skip rotation. Reload the current phase after any
calls and increment it. Other zones advance without a source lookup.

Phase1 waits for notification22. Any nonzero result holds. Rank>=6 records a
reference in the metadata ring described below; rank<6 skips it. Zone11 then
queries the native Hand index using the full packet key; other zones use index0.
Publish `(23,owner,zone_low8 | (index_low8<<8),zone==13)`, then increment the fresh
phase word. A missing Hand key produces index byte255, without rejecting the
packet. Zone13 comparison uses the full zone halfword; low-byte equality alone
is not enough. Rank>=6 is a native internal threshold, not a legality assertion
about how many cards an effect can select.

Phase2 waits for notification23. Any nonzero result holds; zero clears busy and
leaves phase unchanged. Unknown phases leave both busy/phase unchanged and
retain incoming r2. All other exits preserve their native residual result,
including lookup, rotation, notification and wait clobbers. No Boolean result
or additional validation is introduced.

## Packed ring and guest frame

The original frame is48 bytes, saving s0..s3 at +12..+24 and ra at +28. The
halfword at +44 is initialized through byte/halfword stores: owner1 bit, zone4
bits and key9 bits fill bits0..13. Metadata supplies bits14..15 from bits5..6
of `playerRecords + 1F6D + 4*(key&511)`, independently of packet owner. Raw
key512 therefore aliases key0 only for this metadata index/packing; source
lookup still receives the full key and can miss.

The full raw cursor at +10CE74 indexes the ring at +10CE78 with two-byte stride.
After the store, reload cursor, increment and mask to127. There is no initial
cursor bounds guard. Fixtures use allocated cursor0/1/126/127, including127→0;
they do not assert safety for arbitrary corrupt cursor words. Guest frame bytes
outside the original stores remain untouched. Frame cleanup restores actual
saved guest register words, including mutations by native callees.

Calls use module-relative targets, exact relocated return sites and all eight
residual argument registers. Count is saved before lookup; phase, cursor and
metadata are read at their original points. Packet changes during a call do
not replace the already saved scalar arguments. Neither purity nor verification
memory regions are declared. Native rotations and callbacks retain ownership
of their effects; their implementations are not duplicated by this consumer.

## Evidence and reproducible tests

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`.
Whole local generated body: `gen/libduel_eng.c:266466`, SHA-256
`c285b694f7cf96a57bfc88986ba0c2d55aa642e80f4bdc6d82fcf4706fc0627d`.
EU PRX SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Historical private report `NATIVE_COMMAND29_SOURCE_REORDER.md`, sections192–195,
SHA-256 `c6ff6d410d5c7797bbaf4f920fddd1f9a99333be1fdcd4388c63b7e577f675c7`.
The earlier24 consumer scenarios did not cover the Hand branch or every raw
zone/rank value. The current review covers the whole body and instruction stream.
No original game bytes, generated code or private archives are published.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/source_reorder_consumer/native_driver.cpp \
  decomp/libduel_eng/source_reorder_consumer.cpp -o /tmp/source-reorder.so
python3 tools/test/tf1effects/source_reorder_consumer/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/source-reorder.so
# Repeat with --native-helpers, and a UBSan trap build.
```

Each mode compares 8,192 deterministic cases at EU and `09000000` relocation
bases, including all34 GPR/HI/LO words, every declared memory region and all
native boundary traces. All175 root instruction offsets are visited. Cases
include both owners, all three phases/unknown phases, full keys0/1/255/256/511/
512/65535, counts0/1/2/5, missing/last sources, ranks0/5/6/65535, raw zones and
cursor wrap, plus callee mutations and live-register clobber variation.
384 explicit fixtures per base independently assert phase, busy, cursor and
packed metadata words. Native-helper mode executes all29 instructions of each
of the three source lookups, all18 publisher instructions and11/13 wait-wrapper
instructions. Invalid wait-code exits +18/+1C are unvisited because this caller
only uses valid codes22/23. Rotation and UI endpoints remain controlled in
these public differential fixtures; they prove the bounded caller contract.

Separately, 24 archived consumer scenarios were freshly run against the original,
then against the new C++ root with actual original lookup/rotation/copy helpers:
120 new C++ invocations include initial reorder, busy/ready phase1 and busy/ready
phase2. GY order, banished sidecar metadata, counts and ring words are asserted.
Native notification/readiness endpoints stay controlled. Original descriptor
copy/swap leaves execute COP1 loads/stores; the bounded adapter verifies those
are the only executed FPU instruction bodies and each loads its scratch before
use. Its GPR/memory assertions do not compare final FPR state. No complete game,
allocator, callback lifetime or extra dependency swap is claimed.

Strict host/MinGW compilation, static validation and the Linux/Wine build with
private documented baseline overlays pass. The official Windows session check
still stops at missing `C:\msys64`. The preceding vanilla replay did not include
this new consumer; it has no claimed in-game reach or engine differential result.
