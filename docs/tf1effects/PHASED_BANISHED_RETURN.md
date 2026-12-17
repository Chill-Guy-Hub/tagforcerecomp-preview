# EU phased Banished-return continuation

`AdvanceBanishedReturnPhase` replaces complete EU function 09F5E8E4,
module offset F30E4, with no secondary entries. Original module base is
09E6B800. This is one engine continuation step, not a private loop applying
queued card movement. Native engine queue completion remains required.

## Proven protocol and data

Read turn player at module+111C60, phase at +10CF88 and side counter at
+10CF8C. The phase/counter typed view asserts eight-byte size and counter
at +4. The callback never writes the phase word itself. The engine consumes
the returned phase and schedules the next invocation. Side passed to native
callees is the full turn XOR counter word; only record indexing masks bit zero.
Banished count is the player-record word +1C, stride 4012. Four-byte descriptors
begin at record+A80. Physical key is bit five of entry byte+1 plus twice bits
6..13 of entry halfword+2, distinct from card id or owner.

| Input phase | Native action and exact result |
|---|---|
| 128, Begin | Store counter zero, call +C08C4, return 127. |
| 127, VisitSide | If the selected pile is empty, return 125 without shuffle; otherwise follow the MoveLast path. |
| 126, MoveLast | If pile nonempty, call +C41B0(fullSide,lastPhysicalKey), return 126. If empty, call +C05F8(fullSide), return 125. |
| 125, AdvanceSide | Increment/store counter modulo 2^32. Signed nextCounter<2 returns 127. Otherwise call +C0A10 and return zero. |
| Other values | Return zero without a callee or counter store. |

An initially empty pile is skipped without shuffling. A pile that becomes
empty after movement is shuffled on the later MoveLast invocation. Do not
merge these paths. Calling MoveLast again before the native queued movement
completes emits the same physical key again; this is the original behavior.
No new cancellation, rollback, private worker or scheduler is introduced.

## ABI, residuals and failure paths

The callback ignores the original explicit context pointer. It reserves a
16-byte guest frame and saves/restores ra at +12, leaving other frame bytes
untouched. Original argument registers are overwritten only where native
loads/setups do so. Unspecified r6-r11 stay live through calls. Native return
addresses are module+F30E4-relative and set before every call.

Begin leaves r3=127, r5=128 and the original full side in r4 at the call.
r2 is the relocated high half used by the counter store. AdvanceSide leaves
new counter in r3, input phase in r5, original full side in r4 and
r1=(signed nextCounter<2). Its store occurs before either branch. The closing
callee sees r1=0 and the relocated counter-store high half in r2. Negative
signed counters and UINT_MAX wrap remain original integer behavior.

VisitSide's empty result is 125, with r3=zero count and r5=record offset;
no shuffle occurs. On MoveLast, r3 initially holds masked owner and HI/LO
hold owner*4012. Empty-pile shuffle sees r2=zero, r3=owner and r5=offset.
For physical movement, r3 contains the low physical-key bit and r2 the
shifted high component before the key is combined into r5. Preserve callee
volatile register/HI/LO residues after returning the fixed next phase.

Unsupported phase values preserve caller r1 and original HI/LO. They leave
r3=127 and r5=input phase before returning zero. The record and descriptor
allocations must be valid as in the original. Nonempty counts are not given
an invented maximum or fallback result; no out-of-contract pointer checks
change engine behavior.

## Original evidence

Baseline master for batch 03 is 78b90c914c9601839991c0b3309b3bbbb610ad5f.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Original raw instruction range is file 96+F30E4 for 324 bytes. The local
`gen/libduel_eng.c` body begins at line 308562 and has SHA-256
b2a75b84caec471e1e010b38cd0a447514362fc01068a553f46868737bade11c.

The private historical contract is
`roba.zip!docs/CODEX_HANDOFF/NATIVE_PHASED_BANISHED_PROCEDURE.md`, lines
33–53, SHA-256 878e20e21e537f6412f8c192c4667da99fd20780c24b0f85cfc796e520c6d756.
The report was freshly checked against actual EU instructions. The card-6639
registration is an exact association, not the basis for inferred effect rules.
No private plugin implementation, original bytes or generated C is published.

## Reproducible caller verification

8,192 host comparisons passed with strict warnings and again with
undefined-behavior trap instrumentation. They compare full GPRs/HI/LO,
native calls/arguments, guest stack/context and surrounding module data.
Deterministic phases include 0,125–128,UINT_MAX, both turn players, both valid
side counters, empty/nonempty piles and signed/wrapping AdvanceSide counters.
Other native callees are controlled and vary volatile clobbers and player data.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f5e8e4(CPU .c) {/,/^}/p' gen/libduel_eng.c >"$tmp/phase_original.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/phased_banished/driver.cpp decomp/libduel_eng/phased_banished_return.cpp -o "$tmp/test"
"$tmp/test"
~~~

Independent original-instruction comparison passed 4,096 executions at the
EU and 09000000 bases. All 81 instruction offsets were visited. It compares
native call-time fields, integer/HI/LO state, call order, full guest frame and
surrounding module data. Counter-store LUI/SW relocations are included.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/phased_banished/native_driver.cpp \
    decomp/libduel_eng/phased_banished_return.cpp -o /tmp/phased_banished.so
python3 tools/test/tf1effects/phased_banished/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/phased_banished.so
~~~

The private archived scenario suite was also rerun, then adapted locally to
execute the new C++ root while running the original four native callee bodies
in Unicorn. All eight complete two-player/pile scenarios and the repeated-key
counterexample passed. Native batch depth and queue command bodies execute;
imported lookups and queue completion remain modeled. These additional
scenario checks do not prove actual common-game-scheduler execution.

Strict MinGW compilation and the official static scanner passed. This
registration asserts no purity or writable regions, so in-game differential
comparison is skipped by the existing verifier. Actual runtime coverage remains
unverified. Full batch build/replay outcomes are reported separately before
submission. This function is not counted as integrated merely from local tests.

A subsequent private Linux mirror build containing this function and the two
deferred-envelope callers succeeded as `KnowledgeBatch03Checkpoint.exe`.
The same documented baseline-only overlays remain necessary. The official
session command still stops at the missing Windows MSYS2 path on this host;
this build does not establish an unmodified official-session PASS or actual
in-game execution coverage of this continuation.
