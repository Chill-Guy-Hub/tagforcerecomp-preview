# Eight short EU context steps

These are complete primary functions from the private exact-ID inventory.
Structural card registrations selected candidates; they do not establish effect
semantics. Contracts below come from whole EU bodies and native instructions.
No secondary entries were found in these eight bodies. Base is09E6B800; plain
`libduel_eng` swaps relocate their calls and data for every module copy.

| EU root | Offset | Bytes / instructions | Replacement |
| --- | --- | --- | --- |
| 09F35FA4 | CA7A4 | 88 / 22 | DispatchZeroedContextForOwner |
| 09E87240 | 1BA40 | 92 / 23 | DispatchAfterCardCountAtLeast2 |
| 09F0B9FC | A01FC | 92 / 23 | QueueCommand36ForDifferentCoordinateOwner |
| 09F12C58 | A7458 | 92 / 23 | DispatchAfterSerialQueryAtLeast3 |
| 09EF1DDC | 865DC | 96 / 24 | FinishAfterSourceStepUnlessSerialBit2 |
| 09F1A1C4 | AE9C4 | 96 / 24 | RequestThreeOppositeCoordinates |
| 09ED4084 | 68884 | 100 / 25 | TestOwnerRecord0CAfterPredicate |
| 09ED7904 | 6C104 | 100 / 25 | QueryThenTestSourceHighBits45 |

## Temporary context dispatch

`09F35FA4(owner,value)` allocates 48 guest bytes, saving RA at 12. Its temporary
24-byte context starts at 24. Clear the complete context when its guest address
is nonzero, replace source-byte bit0 with `owner&1`, and call09F36054 with
`(guestContext,fullOwner,fullValue)`. Argument3 receives the pre-update source
byte; on ordinary valid guest stacks this is zero. Retain the native scratch
r2/r3 values at the call and return the full dispatcher result.

The local context is genuinely zero initialized, unlike the notification local
in the amount-request pair. The two lifetimes must not share a zeroing helper.
The implementation uses a typed24-byte layout and an explicit48-byte frame with
RA offset 12, forwarding only a guest address. The original address-zero branch
is retained; the fixture uses mapped valid PSP stacks and does not claim coverage
of a wrapped stack placing this context at address zero.

## Card count threshold

`09E87240(context,value)` saves both inputs, reads the source owner byte and card
halfword, and calls09F24428 with `(owner&1,card,0)`. Compare its full signed result
with 2. A result below 2, including negatives, returns0. Otherwise call09E8141C
with the original context and saved value and retain that full result. Only the
admitted branch reloads arg0 with the context. r1 retains the signed comparison.

## Physical coordinate forwarding

`09F0B9FC(context)` loads the halfword at 20, masks its9-bit physical key, and calls
the original physical-key locator09F4A214. Its result has an8-bit owner and an8-bit
coordinate index. Preserve both bytes and reread the context source byte after
the locator. Only a different owner byte calls09F2CCE4 with
`(context,coordinateOwner,coordinateIndex,freshCard,5,freshContextOwner)`.
Return0 on both paths. Full locator failure values are not normalized early:
FFFFFFFF becomes owner 255/index255 and remains a potential forwarding request.
The context key, physical coordinate and card identity remain distinct fields.

The Allegrex EXT at 09F0BA20 is decoded as source r2, destination r6, position 8,
width 8. It extracts the already halfword-masked locator result. The host test
executes the original word using the 24KF CPU model.

## Serial query threshold

`09F12C58(context,value)` reads the full card halfword and serial-flags halfword.
The query09F46A38 receives `(nineBitSerial,card)`. The native shifted serial word
remains in r2 at the call. Signed results below 3, including negative values,
return1. Other results dispatch09F0FB30 with the original context/value and
preserve its result. No predicate meaning is inferred from this numeric bound.

## Source step and finish

`09EF1DDC(context)` rejects serial-flags bit2 and returns0. Otherwise source byte 2
supplies the low owner bit and bits1..5 position to09F35E08 with the original
context still in arg0. After the call, **reread** the serial-flags halfword. Its
bit6 reaches09F2BDF8 as arg0; retain the other residual arguments and return0.
Caching the pre-call halfword changes behavior under provider mutation.
The native EXT in the final call's delay slot extracts bit23 from the shifted
halfword, equivalent to bit6 of the newly read halfword.

## Three opposite-side coordinates

`09F1A1C4(fullOwner)` computes full wrapped `1-owner`, not a masked side. For
indices 0,1,2 read the module halfword list at 111D0E and call09F240B4 with
`(oppositeFullOwner,11,currentHalfword)`. Each read occurs immediately before
its call; providers may change later entries. The original first LUI/add pair
addresses the record base10E4EC, then uses a14370-byte load displacement. The
replacement uses a named list view while retaining the original base-plus-index
scratch r2 at call boundaries. Return the third provider's full result; r3 ends
at 0 from the native loop test. s0/s1 and RA are restored from the guest frame.

## Owner record after a predicate

`09ED4084(context)` calls09F43D74 with the initial owner bit. A zero result
returns0 without reading the owner record. A nonzero result rereads the source
owner, selects that side's4012-byte record, and returns whether its word at 0C is
nonzero. Preserve the native multiply HI/LO and stride r3, and the fresh owner in
arg0. The predicate is still native; no gameplay interpretation of it is assumed.
The record word is a32-bit load, not a byte flag.

## Source-high flag result

`09ED7904(context)` calls09ED2DCC with `(owner,1,nineBitSerial,0,1)` and preserves
the original source byte in r3 plus shifted serial word in r2 at that boundary.
Any nonzero result, including signed negatives, returns2. A zero result rereads
source byte 3 after the provider and returns1 exactly when bits4..5 are both clear,
otherwise0. It does not inspect the initial pre-call high byte on that path.

## Shared ABI and evidence scope

Except the explicit48-byte constructor frame, these roots use16-byte frames.
Saved s-register offsets follow the actual native count and RA is at 12. No host
pointers escape. Register-level differential checks compare all GPR/HI/LO,
relocated return sites, residual arguments, saved guest stack bytes and complete
callee-entry traces. Mutable context/list reads occur at their native boundaries.
None of the eight swaps claims purity or writable regions for runtime VERIFY.

The original PRX is hash gated by the shared harness. All game bytes, generated
bodies and instruction listings remain local. Per-root generated source locator,
body hash, native range and original-archive association are retained in the
private audit. Structural associations alone were not treated as contracts.

Reproduce from the source checkout:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/short_context_steps/native_driver.cpp \
  decomp/libduel_eng/short_context_steps.cpp -o /tmp/context-steps.so
python3 tools/test/tf1effects/short_context_steps/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/context-steps.so --cases 4096
```

The controlled providers vary signed thresholds, coordinate failures, card/key
bounds, owners, caller-saved clobbers and context/list mutation. Owner-record words
vary independently from predicate results to cover zero/nonzero admission outputs.
An initial fixture correlated those lanes; it was corrected before the final
runs. Repeat with `-O1 -fsanitize=undefined -fsanitize-undefined-trap-on-error`
for the trap build. Callees here are controlled boundaries, not complete native
policy/queue executions. Runtime reach and actual VERIFY comparisons must be
reported separately from these original-instruction host tests.


### Executed host results

The final normal build passed 65,536 comparisons (4,096 cases per root per module
base). The undefined-behavior trap build passed the same 65,536 comparisons.
All 189 original root instruction offsets were visited. These are eight complete
roots; no aliases or secondary labels are counted. The earlier512-case pilots
are additional diagnostics, not added to the principal comparison count.
Strict host and MinGW object compilation and the full Windows executable build
passed. Actual in-game reach remains a separate gate.
