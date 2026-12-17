# Compact EU callback gates

These ten complete functions preserve native guest frames, integer ABI residues, branch-likely reads, and original call order. Evidence comes from the local EU PRX and whole generated bodies. The private evidence directory records the reviewed instruction streams.

| Function ID | Generated line | Body SHA-256 |
| --- | --- | --- |
| `libduel_eng:09f1efa0` | 229890 | `e7c29d028b21e9850799b404d5db723ebae72eabd162e0e6bee0798b45c5ad89` |
| `libduel_eng:09f44690` | 274901 | `1c214d66878ee3c5d1a1e2dc06f8ea2e30c0ce66c6aea421b04e3effe607fbca` |
| `libduel_eng:09f0b860` | 205602 | `069c29756d22b0229e66a2e00b63909b80e9ddb04ead0df982fb25d1c476cbba` |
| `libduel_eng:09f1ba6c` | 225927 | `b8bd29a7ff1b1050a8724b5c2d4ffc94e8e85737d7a30cbfc610127086d8f7b8` |
| `libduel_eng:09f5f810` | 309688 | `1579c69fee0678f678de46aae26666ba4c86e22ed6634f96598305c628762ba7` |
| `libduel_eng:09f60bf0` | 311221 | `2d00d22a864e1a7f183adcce48749a78dd4906ec10a177b65c23aeccb319d7e4` |
| `libduel_eng:09f60204` | 310463 | `9866e3c1a4f561da42dc31fb7c7b1d47392db749ca5f713477635367eddda348` |
| `libduel_eng:09e94160` | 55383 | `8ed4be1ca07bace91e7290bca52016109236e1259246b3da86db6b01ee2c5fd4` |
| `libduel_eng:09ed9e18` | 143869 | `bf014bcb38b1bc5f57d77ca10570011f5e58a9c5222dce0b5f6dbb17d7af75fa` |
| `libduel_eng:09ee0070` | 151923 | `832cfbd9bcc2317a3d06fd53bf61bdf78058e26f934e593403a916c1557d6d4e` |

The implementation documents each entry beside its function. The effect-list traversal captures the next index before unlinking. The two protocol26 submissions reread context ownership between calls. Global mode flags use module offset110444. Event8 uses the masked nine-bit key at context+20 to index metadata. Null previous-context paths preserve the original skipped reads.

The deterministic oracle compares all GPR/HI/LO registers, guest stack, declared memory regions, and every native boundary at both EU and relocated bases. Controlled providers mutate context ownership and destroy effect links to exercise call ordering. The native-helper configuration executes original protocol25/26 producers, queue/mirror, and the card6775 query for three roots. Other provider behavior has bounded controlled coverage.

Run `tools/test/tf1effects/compact_callback_gates/native_differential.py --prx /private/path/libduel_eng.prx --library /path/to/host-library.so --cases 4096`, then the same command with `--native-helpers`. The host adapter links `decomp/libduel_eng/compact_callback_gates.cpp` with strict C++17 warnings. Repeat the ordinary corpus with UBSan traps.

The ordinary and UBSan runs each pass81,920 comparisons. The native-mode run passes81,920 comparisons, with original helpers configured for24,576 cases across three roots and57,344 repeated controlled cases across seven roots. All180 root instruction offsets execute. The earlier runtime43 session quit at frame1 and supplies no gameplay reach evidence. The latest complete gameplay checkpoint covers33 enabled swaps.

## Individual contracts

### dispatchByThirdArgument

Dispatch unchanged arguments on FULL arg2!=0, preserving the selected callee's return, volatile registers and memory effects. Native16-byte ra frame.

### removeSlotEffectChain

Remove every effect-list entry reachable from a slot's original halfword head. Capture next BEFORE unlink/clear, preserve actual s0, and do not reload the slot head or reread a node after the callee changes it. Empty list keeps r2.

### queryWhenGlobalBit1WithoutBit0

Query only when global110444 has bit1 set and bit0 clear. r3 retains the full flags word; r2=1 enters the callee. All rejected combinations return0.

### requestCoordinate13WhenDeckNonempty

Call the native coordinate13 request only for a nonzero deck count. Address through owner&1, but pass the original full owner to the request. Empty deck leaves incoming r2 and the native stride/address residues.

### dispatchWhenUnknown0CAndGlobalBit0Clear

Reject global bit0 without dereferencing context; otherwise require its unknown0C halfword and enter Next7B748 with r2 retaining that halfword. No Boolean normalization is applied to an accepted callee return.

### dispatchWhenCard6775QueryNonzero

Save both full original inputs, query native card6775 presence/count, then restore ONLY arg0/1 before Next7B748 when the full result is nonzero. A zero result returns0. Residual other arguments come from the query, not defaults.

### queueProtocol26ForBothContextOwners

Queue protocol26 amount3000 for the current context owner, then reread its owner AFTER the first call and queue for1-newOwner. Context mutation and all callee clobbers are observable. The second call enters with r2=1/r3=newOwner; this producer returns0 after both calls.

### dispatchProtocol500OrDefault

Protocol-mode byte bit1 selects the original protocol25 mode2 amount500 path; its owner comes from another byte's low bit. Return1 after that call. Otherwise keep r2=0 and delegate to the native default with original args.

### queryPreviousContextBit1ForOtherOwner

A null previous context returns0 without reading either pointer. Otherwise compare their owner bits, and only for different owners query the PREVIOUS context (arg0=arg1). Return whether the callee's bit1 is set, not its raw word.

### queryMetadataPropertyForEvent8

Event8 reads the masked9-bit physical key from context+20, resolves its metadata card halfword and queries PropertyFC1C8(card&1FFF). Other events return0. Preserve the byte/halfword widths, shifted r3 and raw-card r2; do not substitute context.cardId or normalize the property result.


## Completed checkpoint

The full upstream mirror build passes at the current master merge. The official static scanner reports2963 registered swaps and43 new swaps. Protocol26 visits13/14 dependency offsets, with saturation+10 unvisited for fixed amount3000. Protocol25 mode2 visits19/20, with saturation+1C unvisited for fixed amount500. Queue54/54, mirror26/26 and the card-query wrapper18/18 execute in their configured fixtures.

Vanilla session `sessao_20261217_111319` replays145 acknowledged ordinary commands at the reference frames. All14 BMP captures match the previous33-swap reference. Quit completes at frame7564 and both launcher/controller exit0. Original save hashes remain unchanged. The seven reached swaps match the previous checkpoint. These ten new roots remain unreached in this partial duel. The executable SHA-256 is `05c2780998bbd692c5baca2e20de3ae6e76647d00b77357c98058c57a98d3135`. The official Windows session check stops at missing MSYS2.
