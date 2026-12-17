# Engine knowledge batch03 runtime checkpoints

## Sixteen-swap checkpoint

Private vanilla session `sessao_20261216_232038` runs the sixteen new batch03
swaps on the `78b90c914c9601839991c0b3309b3bbbb610ad5f` baseline. The executable
SHA-256 is `ee93eeb2c7670307c724afc73281f0735d9338102b991f5dd332bc4ca2e1e0d9`.
The Linux/Wine mirror uses the previously documented private baseline build
compatibility overlays. No mod/plugin is loaded.

The existing native TF_CTL protocol replays the145 acknowledged ordinary
button/read commands of the earlier Story/Hiro duel. This is the actual command
log, not the empty `.inputs` file. Only `ping`, `step`, `hold`, `shot`, `peek` and `quit` protocol commands
are used. Every command completes at the same frame as the reference;
all14 BMP captures are byte-identical. Quit is acknowledged normally at7564.
Both launcher/controller exit0; there is no pending command. Three original
save-file hashes remain unchanged; the run uses its isolated save copy.

| New swap reached | Verification scope |
| --- | --- |
| `CopyBytesThroughNative` | Execution/compatibility only |
| `ClearBytesThroughNative` | Execution/compatibility only |
| `PublishArgumentsAndInvokeCallback` | Execution/compatibility only |
| `PumpNativeActionQueue` | Execution/compatibility only |
| `DispatchNativeAction` | Execution/compatibility only |
| `LocatePhysicalCardKey` | Reached with matching verify selector; eligible pure/r2 comparison, no mismatch reported. Successful comparison count is not logged. |

The other ten enabled new swaps are not reached: `BuildContextSideMask`,
`SubmitDeferredCommandEnvelope`, `ReceiveDeferredCommandEnvelope`,
`ConsumeFieldFaceToggleCommand`, `BuildNativeSummonAction`,
`HasEligiblePendingNotification`, `AdvanceBanishedReturnPhase`,
`ApplyResolverSetupCounters`, `CheckSourceFrameAdmission`, and
`ConsumeSourceReorderCommand29`. Their host/original-instruction tests remain
separate evidence, without invented in-game coverage.

The run reports no `MISMATCH` or `CRASH`. Effectful swaps without purity or
memory-region annotations are skipped by the engine comparator; their reached
messages are not comparison passes. This is a partial Story duel checkpoint,
not full-duel equivalence, all-branch gameplay coverage or proof of arbitrary
native callback/provider semantics.

The official static check, with an isolated configuration rooted at this branch,
finds2836 tree swaps and16 new compared with the site. The official Windows
`check --session` gate still fails at missing `C:\msys64`; the portable replay
above does not relabel that unavailable gate as passing. Original game bytes,
save data, captures, generated code and private command/evidence archives are
not included in the public patch.

## Seventeen-swap replay supplement

Private vanilla session `sessao_20261216_234629` enables all seventeen batch03
swaps. The executable actually replayed has SHA-256
`b9a6181fa37fed471013216e918975aee075550c85a32487cfadb0e7f3e3a882`.
The same 145 ordinary commands finish at the reference frames, all fourteen
BMP captures are byte-identical, and normal quit is acknowledged at frame 7564.
There is no pending command or remaining game process. The three original
save-file hashes remain unchanged. No plugin is loaded and no mismatch or crash
is reported. This uses the same private baseline compatibility overlays.

The six reached swaps and their comparison limits are exactly those in the
table above. `ReceiveAndDispatchDeferredCommand` is not reached; the other ten
unreached swaps remain unreached too. Its original-instruction corpus and
bounded native-graph tests provide separate evidence, not in-game coverage.
The source-specific official static check finds 2837 tree swaps and seventeen
new swaps. The final mirror rebuild passes; the official Windows session gate
still stops at missing `C:\msys64`.

## Twenty-seven-swap replay supplement

Private vanilla session `sessao_20261217_000521` enables all 27 new swaps.
The executable SHA-256 is
`c7d6543c7a0499cb4afd65454091ca96d58a19c43194ca021e1e910944f82cca`.
All 145 ordinary commands complete at the reference frames and all fourteen
BMP captures are byte-identical to the seventeen-swap reference above. Normal
quit is acknowledged at frame 7564; launcher and controller exit0, no command
is pending, and the original three save hashes remain unchanged. No plugin
is loaded; there is no reported mismatch or crash. The same private baseline
compatibility overlays are used for the Linux/Wine mirror build.

The six earlier callbacks are reached again, plus
`QueuePlayerStateBit1Change`. This seventh reached swap is effectful and has
no declared verifier regions: its execution is compatibility evidence, not an
engine differential comparison pass. The other nine new producers are
unreached, as are the eleven earlier unreached functions. The only eligible
engine comparison remains `LocatePhysicalCardKey` (pure/r2, matching verify
selector, no mismatch reported, success count unlogged).

The source-specific official static check finds 2847 tree swaps and 27 new.
The final mirror build passes. Official `check --session
sessao_20261217_000521` still stops at missing `C:\msys64`; it is not reported
as passing. Full caller/native-helper tests of the producers are documented
[separately](COMMAND_PRODUCERS.md). This partial Story duel does not prove
full-duel or arbitrary-provider equivalence.

## Thirty-three-swap replay supplement

Private vanilla session `sessao_20261217_002423` enables all 33 new swaps.
The executable actually replayed has SHA-256
`f50dd178684b225e7bbfff3abb4638cd0d2d944444aee794d9b5a9e52851aefd`.
The same 145 ordinary commands complete at the reference frames and all
fourteen BMP captures are byte-identical to the 27-swap reference. Normal quit
is acknowledged at frame 7564; launcher and controller exit0, no command is
pending, and the original three save hashes remain unchanged. No plugin is
loaded; there is no reported mismatch or crash. The same private baseline
compatibility overlays are used for the Linux/Wine mirror build.

The seven reached swaps are the same as in the 27-swap replay. None of the
six new queue steps/slot reader is reached. They and the twenty earlier
unreached swaps remain without gameplay execution proof. Only
`LocatePhysicalCardKey` is eligible for the pure/r2 engine comparison (matching
verify selector, no mismatch reported, success count unlogged); the other six
reached effectful callbacks have execution/compatibility evidence only.

The final mirror build and source-specific official static check pass, finding
2853 tree swaps and 33 new. Official `check --session
sessao_20261217_002423` still stops at missing `C:\msys64` and is not reported
as passing. [Whole queue-step tests](QUEUE_PROTOCOL_STEPS.md) are separate
evidence; this partial Story duel does not prove complete-duel equivalence.

## Forty-three-swap checkpoint

Session `sessao_20261217_111319` on the updated upstream merge completes145 ordinary commands at the previous frames, with14 byte-identical BMP captures and normal quit at7564. Original saves remain unchanged. The same seven functions are reached. The ten compact gates remain unreached. Their180 root instruction offsets pass independent original-MIPS tests. The official Windows session gate still stops at missing MSYS2. Detailed contracts and test scope are in [COMPACT_CALLBACK_GATES.md](COMPACT_CALLBACK_GATES.md).

## Fifty-three-swap checkpoint

Session `sessao_20261217_112638` completes145 acknowledged commands at the
reference frames and14 captures match the43-swap reference byte for byte.
Normal quit is acknowledged at7564, both processes exit0 and original save
hashes remain unchanged. The same seven swaps execute. Only the locator has
an eligible pure/r2 engine comparison, with no mismatch reported and success
count unlogged. The other six reached effectful swaps provide execution
evidence. Forty-six enabled new functions remain unreached.

The final upstream mirror build and static scanner pass, reporting2973 tree
swaps and53 new. The official Windows session check still stops at missing
MSYS2. [Related callback contracts](RELATED_CALLBACK_GATES.md) document the
latest ten roots, their independent instruction tests and provider boundaries.
