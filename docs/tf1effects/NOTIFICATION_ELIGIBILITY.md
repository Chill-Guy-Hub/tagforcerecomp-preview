# Pending-notification eligibility (EU)

`libduel_eng:09f158c0` (`+AA0C0`, 1388 bytes/347 physical instructions)
is `HasEligiblePendingNotification(player,card)`. It scans notification code
bytes at +10CFB8 with a full-word count at +10CFB0. It does not read their
payload words. This helper is not universal effect admission or permission
for a custom event, and it does not dispatch an effect callback.

## Ordered decisions

The immutable EU table at +10A0F8 has34 entries and20 distinct internal code
destinations. The C++ expresses these as typed eligibility rules and literal
ID sets. Both arguments are full unsigned words, saved before native calls.
The player argument is not masked to one bit and the card is not masked to
13 bits. Selected-mode indexing therefore requires readable native storage
for the supplied player, just as the original does.

| Code(s), hexadecimal | Behavior |
| --- | --- |
| `00,0A,0C,11,1A,1C,1E`, or any code>=`22` | Skip this code and continue. |
| `01` | Return whether selected-mode word for this player equals1. False is terminal. |
| `05` | Return true if selected mode equals1, card equals6824, or player differs from the full turn word. Otherwise return false immediately. |
| `02,03,04,09,0B,10,18,19,1B,1D` | Accept exact membership in that code's independent literal ID set; otherwise continue. |
| `06` | Accept its literal bypass set, otherwise require predicate150 nonzero and predicate210 zero. Failed predicates continue. |
| `07,08` | Accept each code's independent literal bypass set, otherwise require predicate150 nonzero. Failed predicates continue. |
| `17` | Accept card4851 only when player differs from the full turn word; otherwise continue. |
| `0D,0E,0F,12,13,14,15,16,1F,20,21` | Accept immediately, regardless of card. |

Selected modes start at +10C088 with four-byte player stride. The full turn
word is +111C60. Names here describe native routing reads, not a generalized
notification-owner contract.

The literal sets are visible as `kIds02` through `kIds1D` in the implementation.
Code06's set includes5619, whereas07's does not. Code08 has its own set,
including6817. Every43 compared native ID has an explicit test fixture. No
card-effect names or database classifications are inferred from these sets.
Predicate imports remain named by their exact module offsets +FC150/+FC210.

Order is observable. For example, `[1A,12]` qualifies because1A is skipped;
`[01,12]` with selected mode0 returns false before12 is examined. Likewise,
`[05,12]` with mode0, card4348 and the same turn/player returns false. The first
C++ attempt incorrectly continued in these two terminal-false cases; original
MIPS comparison exposed the mismatch, and explicit regressions now distinguish
terminal rejection from ordinary continuation.

## Mutable state and ABI

Reload the full pending count before each index and read each subsequent code
at its native point. Predicate imports may change count, subsequent codes,
selected modes and turn. Saved player/card arguments remain fixed. Do not copy
the pending list up front, cap the count, or ignore mutation after a predicate.
Valid publication normally bounds the list at32; the consumer itself adds no
bounds guard. Tests allocate0/1/32-entry lists and bounded mutations. They do
not certify arbitrary corrupt counts or unmapped player-indexed reads.

Preserve original return sites, all eight live argument registers, the last
comparison literal before the first predicate, and the first predicate's full
result/clobbers before the second predicate. The final r3 distinction includes
dispatch-table address, player displacement, selected-mode value or6824, and
native predicate clobbers. r1, HI/LO and other caller-saved residues are retained.
Return values are normalized native zero/one. The only direct stores are the
original16-byte save frame for s0/s1/s2/ra; restore actual guest saved words and
sp on every exit. Neither purity nor verification memory regions are declared.

## Internal labels and instruction coverage

Only the real function start is registered. Twenty generated secondary-entry
wrappers correspond to original jump-table destinations, all exercised through
the root's original table. They keep their generated implementation and are
not registered as invented aliases or counted as extra functions. A bounded
aligned-JAL scan of original text finds no direct calls to these20 interior
labels. Indirect incoming edges outside this helper remain unknown and are not
claimed absent; their original code remains available.

The PRX-backed test computes a conservative control-flow reachability set from
the root **and every original table destination**, including delay slots. It
simplifies only register-equal BEQ/BNE truth, follows both edges for other
conditions, returns from external JAL boundaries, and follows all table entries
at the computed JR. This identifies328 reachable instruction offsets, all
visited. Nineteen physical offsets are outside that graph:
`10C,110,114,1B0,268,328,358,35C,360,3D8,3DC,3E0,4A4,4A8,4AC,4D8,51C,520,524`.
They are orphan blocks behind unconditional branches in this immutable-table
contract. No runtime miss is used to infer dead code. The test asserts the exact
reachable set and every table label is visited, and reports the19 omissions;
it does not claim all347 physical instructions executed.

## Evidence and reproducible validation

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`.
Whole local generated shared body: `gen/libduel_eng.c:218200`, SHA-256
`2695f663751ebf7ff50288645ee4318da1d391468e66c732b26b9f72813127ab`.
Original34-word table SHA-256:
`6687140a1aee22e795f15048b0f77d1892262c87a55f53810ba41afc0edda4a3`.
EU PRX SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Historical private report: `NATIVE_NOTIFICATION_ELIGIBILITY.md`, SHA-256
`f88c184b21a2cf0b750079ce435a5a3abff4fce1abf6cfea36bb1249852702d7`.
Review uses the complete generated body, instruction stream and original ELF
sections. Tests load original code/table bytes privately from the SHA-gated PRX;
none of those bytes or generated game implementation are published.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/notification_eligibility/native_driver.cpp \
  decomp/libduel_eng/notification_eligibility.cpp -o /tmp/notification-eligibility.so
python3 tools/test/tf1effects/notification_eligibility/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/notification-eligibility.so
```

The corpus compares8,192 deterministic cases at EU and `09000000` relocation
bases, plus eight explicit terminal-false/skip regressions. All34 GPR/HI/LO words,
external boundary traces and declared memory regions are compared. It exercises
all34 codes, every literal ID, both players, empty/full/mixed lists, invalid
bytes, full-word mode/turn/predicate values, unmasked card counterexamples and
callee mutations/clobbers. The same corpus passes undefined-behavior traps and
strict warnings. Predicate bodies remain controlled imports: no actual database
or UI timing proof is asserted. The immutable dispatch table is unchanged.

Separately,65,642 historical original calls were freshly rerun, then the same
assertions executed against65,642 new C++ calls. They exhaust all8192 descriptor
IDs for1A/19/1B/1C and both players, plus mixed-order, bounds and ABI cases.
The original run's read hooks verify no payload reads; C++ host assertions check
results, save frame, callee-saved registers and unchanged pending/payload data.
Those host assertions do not instrument every C++ memory read.

Static validation, strict host/MinGW compilation and the Linux/Wine build with
private documented baseline overlays pass. The official Windows session check
still stops at missing `C:\msys64`. The preceding vanilla replay did not include
this swap; no new in-game reach or engine differential verification is claimed.
