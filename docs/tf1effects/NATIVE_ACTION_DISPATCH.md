# Native action dispatcher (EU)

`libduel_eng:09f390c4` (`+CD8C4`, 1740 bytes/435 instructions) is
`DispatchNativeAction`. This is the whole callable dispatcher, including its
unhandled-command exit. Its103 native consumer calls are not103 new swaps.

## Routing and effects

Save ra at +12 in the original16-byte guest frame, replace r4 with1, then store1
at module+111CAC. This write precedes reading the active packet. The dispatcher
does not reset that word at exit; a consumer may change it and that change is
retained. The name `kDispatchEntered` describes this observed write, not a
proven lifetime/locking protocol.

Read the active packet header as an unsigned halfword at +10D0C0 and mask it to
**12 bits**. Bits12..15, including owner bit15, do not select a different route.
The immutable original104-word table at +10A21C maps command0 to the unhandled
exit and commands1..103 to103 distinct consumer starts. The C++ expresses those
verified relations with named `fn::Consumer::CommandXX` constants and a typed
route array, without assigning speculative effect meanings.

At every valid consumer boundary, r3 is the original internal route address,
r4 is the relocated table base, and r5..r11 retain incoming argument residues.
The original incoming r2 also survives until the consumer acts. Each route has
an exact native return site. There is one consumer call per invocation, without
redispatch when the consumer changes the active packet. Preserve its full r2,
r3, HI/LO and other clobbers and all memory effects. In particular, do not
normalize its result or impose a caller-owned busy/phase transition.

Command0 and masked commands104..4095 clear the full busy word at +10D8CC.
They leave phase, packet and incoming r2 unchanged. r3 retains the original
relocated LUI upper-half residue for that store. Command0 retains r4=table base;
out-of-range commands retain r4=1. The entry store +111CAC=1 still occurs.
These exits are not a Boolean return API.

Restore actual guest ra and sp from the save frame on all exits. The first
consumer's native branch-delay restore and the other routes' common restore
are equivalent at every observable boundary. The original internal jump-table
entry implementations remain generated; only the real primary start is
registered. Neither purity nor verification memory regions are declared.

## Original route review

All104 original table rows and all435 instruction words were reviewed. Every
nonzero route is a native JAL, its delay NOP, and an unconditional branch to
the common restore/return path. The first route restores ra in its branch delay
slot; subsequent routes restore at the common epilogue. The whole prefix and
unhandled exit are retained in the contract above. Tests load and validate
those actual patterns from the local original PRX, then compare every route.
No generated game implementation or original instruction/table bytes are
embedded in public source or tests.

## Evidence and reproducible validation

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`.
Whole local generated shared body: `gen/libduel_eng.c:261416`, SHA-256
`81e13b12840cf0799a055fb313318d553c08564a533af8b28464ccac6e72db4c`.
Original104-word table SHA-256:
`3b87ce066204e6dea8e45d6cb5d0041186c3558278480fb974ac6faa94801cdb`.
EU PRX SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Historical private report: `NATIVE_COMMAND_QUEUE_LIFECYCLE.md`, SHA-256
`bb2cf7e8090d4d4871bfc999eef843d7c5afb319ee41715c9957d1b365abacc2`.
The dispatcher is reviewed separately from enqueue, promotion, consumer phases
and transport/provider behavior.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/native_action_dispatch/native_driver.cpp \
  decomp/libduel_eng/native_action_dispatch.cpp -o /tmp/action-dispatch.so
python3 tools/test/tf1effects/native_action_dispatch/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/action-dispatch.so
# Repeat using a UBSan trap build.
```

The whole caller corpus compares16,384 cases: every4096 masked opcode for both
owners at EU and `09000000` relocation bases. Higher header bits vary as well.
All435 root instruction offsets, all104 original table destinations and all103
consumer boundaries are visited. Compare all34 GPR/HI/LO words, every declared
memory region and the full native entry traces. Controlled consumers vary
all caller-saved clobbers, return0/1/FFFFFFFF/80000000, change busy/phase/packet/
entry-flag data and write the frame's unused bytes. Independent assertions
cover unchanged r2 on invalid opcodes, entry-flag persistence and consumer result
preservation. The same corpus passes undefined-behavior traps and strict warnings.
These controlled boundaries do not prove all103 native consumer implementations.

Separately, the archived original queue lifecycle suite was freshly rerun, then
run with the new C++ replacing only the dispatcher entry. It makes186 new C++
dispatcher invocations with actual original queue producer, pump, consumer,
RNG and descriptor-copy bodies. Native UI/provider endpoints retain the
archival controls. The assertions include busy retries, original physical keys,
count compaction, phase ordering and mixed insertion. Observers are attached to
the real consumer instructions in each native CPU, without fabricated original
C++ caller-PC hits. The only observed COP1 bodies are descriptor copy/swap
leaves that load scratch before use; final FPR state is not compared by this
bounded adapter. No complete gameplay or unrestricted callback proof is inferred.

Strict host/MinGW compilation and the Linux/Wine build with documented private
baseline overlays pass. The official static checker reports2836 tree swaps,
16 new relative to the live site. Its global configuration had been changed to
another checkout; the authoritative check uses an isolated configuration pointing
to this branch, leaving the global configuration unchanged. The official Windows
session gate still stops at missing `C:\msys64`, and is not reported as passing.

The [sixteen-swap vanilla replay checkpoint](BATCH03_RUNTIME_CHECKPOINT.md)
reaches this dispatcher, reproduces145 ordinary command frames and14 captures,
and reports no mismatch/crash. This effectful swap has no verifier regions, so
that run proves execution/compatibility, not an engine differential comparison
of this dispatcher. Its original-instruction corpus is the separate ABI proof.
