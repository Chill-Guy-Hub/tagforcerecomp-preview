# Engine knowledge batch03: sixteen-swap runtime checkpoint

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
