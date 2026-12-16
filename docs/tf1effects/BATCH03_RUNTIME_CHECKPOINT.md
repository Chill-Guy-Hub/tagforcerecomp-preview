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
