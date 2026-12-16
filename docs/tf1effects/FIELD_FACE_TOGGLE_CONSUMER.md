# Native field-face toggle consumer (EU)

`libduel_eng:09f3c9fc` (`+D11FC`, 876 bytes/219 instructions) is
`ConsumeFieldFaceToggleCommand`, the native command35 consumer. The original
dispatcher owns command selection; this swap implements the whole callable
consumer, including all four phases and its unknown-phase exit.

## Packet and saved state

The active eight-byte packet is at module+10D0C0: four unsigned halfwords are
header, raw position, requested face and flags. Header bit15 selects owner0/1.
The original saves the full position, computes its 20-byte slot displacement,
reads the slot card ID masked to13 bits, and retains these values across calls.
There is no position bound guard; the bounded fixture allocates positions0..31,
without claiming arbitrary corrupt positions are safe.

Flag bits0/1/2/3 are retained respectively as begin-notification selection,
field-bit/notification selection, additional notifications, and skip-local-change.
The requested-face halfword and flag3 mask are stored as full guest stack words
at +60/+56 of the 64-byte frame. Callees can change those words, so they are read
again at their native use points. Eight saved s-registers, fp and ra occupy
+8..+44. Other frame bytes remain untouched. RAII restores the saved guest
values and original sp on every exit.

A zero masked card ID clears busy at +10D8CC immediately, irrespective of phase
or flags. It leaves phase and the incoming r2 residue unchanged. Unknown phases
also retain r2, but leave busy unchanged. Neither exit is a Boolean API.

## Four separate invocations

Phase is the full word at +10D8D0. One call executes one phase; incrementing it
does not execute the next phase during that call.

| Phase | Native behavior |
| --- | --- |
| 0 | Flag0 saves the card ID at +10C5C4 and publishes `(71,owner,card,0)`. Flag2 additionally publishes `(71,owner,card,1)`. Reload phase after publications and increment with unsigned wrap. |
| 1 | Wait for notification71. Any nonzero result holds the phase. Flag1 or flag2 invokes the native field-bit writer with `(owner,position,1,1)`. Publish notification26, then increment freshly loaded phase. |
| 2 | Wait for notification26. Any nonzero result holds. Unless the fresh saved flag3 word is nonzero, toggle slot halfword+8 by logical zero/nonzero inversion. Publish optional notification67, mark slot state bit7, and increment fresh phase. |
| 3 | Wait for notification67. Any nonzero result holds. Otherwise clear busy, leaving phase unchanged. |

For phase1 notification26, the packed second argument contains owner bit0,
position low5 in bits1..5, requested/inverted face in bit14, and slot halfword+6
bit0 in bit15. With saved flag3 nonzero, use requested face low1 and third
argument1. Otherwise bit14 is `(1 - fresh halfword+8)&1`, and third argument is
zero when flag1 is set, one otherwise. This low-bit inversion is distinct from
the zero/nonzero logical inversion actually used in phase2 for noncanonical
halfwords such as2 or65535. Fourth argument is zero in both cases.

Phase2 uncovered transitions increment the full wrapping serial at +111C5C and
store its low16 in slot halfword+4. Covered transitions call native field cleanup
`+D9730`. After that call, compare owner with the fresh full +10C084 side word;
when equal and raw position<5, increment native setup key28. For either local
transition, raw position<5 invokes field-bit19 with the fresh visibility halfword.
The skip-local-change path performs none of those local transitions/cleanup/
serial/bit19 operations, but still performs the optional end publication and
final state-bit7 store. Notification callees can change the eventual store data
and phase; those values are read again, not rolled back.

All calls use original native return sites and all eight residual argument
registers. Native r2/r3, caller-saved clobbers and HI/LO remain observable, including
busy exits. The swap declares neither purity nor verification memory regions.

## Evidence and validation

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`.
Whole local generated body: `gen/libduel_eng.c:265615`, SHA-256
`bab0d1d8826e4fa26aa141970eaf32d05b9c9c02e5b5e78cc3b9786972a1a11b`.
EU PRX SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Private historical `NATIVE_6550_BONUS_READER.md`, section5G10.202, SHA-256
`33e62de04662672e578cc13ff9b72fe6b359eb7166d93c2836430abd7381f338`,
provides the earlier cover/reveal cleanup contract, not all phase behavior.
The present review covers the complete body and actual EU instruction stream.
No original game bytes or generated implementation are published.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/field_face_toggle_consumer/native_driver.cpp \
  decomp/libduel_eng/field_face_toggle_consumer.cpp -o /tmp/face-toggle.so
python3 tools/test/tf1effects/field_face_toggle_consumer/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/face-toggle.so
# Repeat with --native-helpers, then --native-helpers --native-cleanup.
```

Each mode compares 8,192 deterministic cases at EU and `09000000` relocation
bases, including every GPR/HI/LO word, native boundary trace and declared memory
region. Every219 root instruction offset is visited. The controlled corpus also
passes undefined-behavior traps and strict warnings. Fixtures cover all flag
combinations, both owners, raw positions0/2/4/5/10/31, empty IDs, unknown phases,
noncanonical visibility halfwords, serial/counter wrap and mutations after calls.
384 explicit fixtures per base independently assert phase, busy, visibility and
notification counts; these checks supplement, rather than replace, the MIPS
comparison.

Native-helper mode executes the original publisher (18/18 instruction offsets),
wait wrapper (11/13), and field-bit writer (37/37). The wait wrapper's invalid-code
exits +18/+1C are unvisited because this caller only sends valid codes71/26/67.
The callback/readiness endpoints stay controlled. Native-cleanup mode additionally
executes original field cleanup (106/106 offsets) with a type3 entry and both-owner reference scans;
entry removal and reference-removal helpers remain controlled. It does not prove
complete allocator/unlink lifetime or unrestricted native UI behavior.

Six archived original bonus-write/cover/reveal scenarios were freshly rerun and
passed. They remain original-only integration evidence; the independent new C++
corpus provides the new-root comparisons above. No extra dependency function is
counted as a new swap. Strict host/MinGW compilation, static validation and the
Linux/Wine build with documented private baseline overlays pass. The official
Windows gate still stops at missing `C:\msys64`. The preceding vanilla replay did
not include this consumer swap; no new in-game execution or engine differential
verification is claimed for it.
