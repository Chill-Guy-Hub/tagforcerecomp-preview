# Context-side mask (EU)

`libduel_eng:09f49388` (`+DDB88`, 1804 bytes/451 instructions) is
`BuildContextSideMask`. It computes an accumulated two-bit result, then applies
literal card-ID overrides. This is not a physical key, target count, summon
method or generalized event-subject contract.

## Target accumulation and live reads

The argument is a readable 24-byte effect context. Save s0/s1/s2/ra in the
original16-byte guest frame, retain the context in s2, and initialize ordinal
and mask to zero. Reload unsigned context byte6 before each iteration. For every
current ordinal, call native `+A30AC(context,ordinal)`, preserving the other six
argument registers and the original relocated return address.

Only returned zone byte14 contributes. Compare the returned **full low byte**
with current context-owner bit0: equality adds bit0, inequality adds bit1.
OR accumulates sides; repeated targets do not increment a counter. Native
`+A30AC` returns owners0/1, but the caller's comparison itself does not mask
that low byte further. Returned bits16..31 do not affect either byte.

Reload owner and target count after native calls. A callee can change which
owner is relative, shorten/extend iteration, change the eventual ID and alter
later conditional fields. Native ordinal/count arithmetic reaches255 in the
bounded fixtures. No target-count snapshot or early exit when mask reaches3
is introduced. The native decoder uses five inline references and then its
original overflow ring; that decoding stays in the callee.

## Exact ID behavior

After collecting targets, reload the **full unsigned card halfword**, without
masking it to13 bits. The implementation groups the 120 compared native IDs
into readable literal sets. These sets encode observed contracts, with no
inferred card classes or names:

| Family | Behavior |
| --- | --- |
| `kOneIds` / `kTwoIds` / `kThreeIds` / `kZeroIds` | Replace the accumulated result with1/2/3/0. |
| `kGroupTwoIds` (6825,6042,5449,5207,5202,5196,5193,4923) | Add bit0 iff context byte3 bits4..5 equal2. |
| `kGroupOneIds` (6524,6271,5428) | Add bit0 iff that group equals1. |
| 5766 | Add bit0 iff the full halfword at context+12 equals2. |
| 4794 | Compare byte21 bit1 with current owner; add bit0 when equal, bit1 otherwise. |
| 6410 | Group2 keeps the accumulator without another call. Otherwise call imported `+FC150` with the full word at context+20. Any nonzero result replaces the mask with1; zero keeps it. |
| 4842 and unlisted IDs | Keep the accumulated result. |

Conditional additions preserve an existing bit1; they do not normalize the
result to Boolean. An unlisted ID with high bits set is not made equivalent
to its masked descriptor ID. Every literal set is directly visible in the C++
for review; no general card-effect dictionary or generated dispatch switch is
introduced.

## ABI and effects

Native decoder and payload-query calls retain their call order, exact return
sites and full argument residues. The final r3 distinction is preserved:
ordinary ID matches retain the compared ID, unmatched IDs retain4108, card4794
retains its selected payload bit, and6410 retains group/query clobbers. r4,
HI/LO and all other caller-saved clobbers likewise remain observable. The save
frame restores actual guest s0/s1/s2/ra values and sp on all exits. The caller
writes only its frame, while native callees keep ownership of their effects.
Neither purity nor verification memory regions are declared.

## Evidence and validation

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`.
Whole local generated EU body: `gen/libduel_eng.c:281392`, SHA-256
`c8f77b72c62fd9bff502ca9a6ef00e44e6364f363562da00c63acc9f5f2748ed`.
EU PRX SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Historical private report: `NATIVE_STATE_QUERY_HELPERS.md`, section136,
SHA-256 `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
Its36 original cases cover selected contracts, not all ID families. The current
review reads the complete generated body and actual original instruction stream.
No original game bytes, generated game implementation or evidence archive is
published.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/context_side_mask/native_driver.cpp \
  decomp/libduel_eng/context_side_mask.cpp -o /tmp/context-mask.so
python3 tools/test/tf1effects/context_side_mask/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/context-mask.so
# Repeat with --native-decoder and with an undefined-behavior trap build.
```

Each mode compares 8,192 deterministic cases at EU and `09000000` relocation
bases, including all34 GPR/HI/LO words, every declared memory region and all
native boundary traces. All451 root instruction offsets are visited. The fixture
explicitly includes every120 compared ID plus unlisted/unmasked counterexamples,
all four groups, both source owners, duplicate/mixed sides, zones13/14/other,
counts0/1/5/6/7/255, overflow-ring wrapping and changed context fields
between calls. Independent expected-mask assertions supplement the MIPS oracle
for constant overrides and preserved-mask families; they are not a substitute
for comparing the original implementation.

Controlled-decoder mode additionally tests raw owner bytes2/255 and ignored
high return bits. Those are bounded callee controls, not claimed native-decoder
outputs. Native-decoder mode executes24/27 original decoder instruction offsets;
its signed-negative overflow-index correction at +2C/+30/+34 is unvisited because
this caller supplies nonnegative ordinals and a halfword overflow start. Actual
payload-query results remain controlled, so no card-database or gameplay proof
is asserted.

The36 historical cases were freshly rerun against the original, then against
the new C++ with actual original decoder instructions. Both pass, including the
sixth-target overflow path. The whole controlled corpus passes undefined-behavior
traps and strict host/MinGW compilation. Static validation and the Linux/Wine
build with documented private baseline overlays pass. The official Windows
session check still stops at missing `C:\msys64`. The preceding vanilla replay
did not include this new swap; no new in-game reach or engine differential
verification is claimed. Dependency coverage does not count as another new swap.
