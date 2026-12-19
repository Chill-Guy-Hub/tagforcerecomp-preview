# EU context threshold and query chains

Ten complete primary EU roots use existing native provider contracts without
assigning card-effect meanings from registration tables. Each original body and
all native instruction words were read. No secondary entrypoints occur in these
bodies. The EU base is09E6B800; plain module registrations and named local call
offsets support relocated copies. The private exact-ID inventory remains2488.

| EU root | Offset | Bytes / instructions | Replacement |
| --- | --- | --- | --- |
| 09ED98D0 | 6E0D0 | 100 / 25 | QueryFieldEffectOrHandBelow4 |
| 09EDBDFC | 705FC | 100 / 25 | DispatchAfterSerialMode1 |
| 09EDE230 | 72A30 | 100 / 25 | AnyOppositeSlotPredicate |
| 09EDF2A0 | 73AA0 | 100 / 25 | Event6CountReachesPayloadThreshold |
| 09EDF648 | 73E48 | 100 / 25 | DeckReachesWrappedQueryPlus1 |
| 09F1419C | A899C | 100 / 25 | RequestForCoordinate14 |
| 09ECE8D0 | 630D0 | 104 / 26 | SelectSideAfterCountAndPredicate |
| 09EDBEE4 | 706E4 | 104 / 26 | CountAtLeast2AfterContextAndOwnerGates |
| 09EDC008 | 70808 | 104 / 26 | DispatchAfterContextAndOwnerGates |
| 09EE07F0 | 74FF0 | 104 / 26 | QueryOppositeMode7AfterOwnerPair |

## Turn-dependent field predicate or hand bound

`09ED98D0(context)` loads the full turn-player word at 111C60 and compares it with
the low owner bit from source byte 2. Equality reads the card halfword in the
original branch-likely delay slot, extracts source bits1..5 as position and
calls09F465C0 with `(owner,position,card)`. Preserve that provider's full result,
source shift residue in r2, owner in r3 and residual args3..7.

On inequality, do not call the provider or load that card halfword. Select the
owner record with stride4012, preserve multiply HI/LO and stride r3, and return
whether its unsigned hand-count word at 0C is below 4. A turn word such asFFFFFFFF
does not become side1 through masking. A negative-looking hand-count word is
large under this unsigned comparison and does not satisfy the bound.

## Serial query then dispatch

`09EDBDFC(context,value)` calls09ED2DCC with `(owner,1,nineBitSerial,0,1)`.
Source comes from byte 2; serial comes from halfword4 bits6..14, not card ID.
Keep the shifted halfword intermediate in r2 and source byte in r3 at entry to
the query. Saved s0=value/s1=context survive provider clobbers. Zero returns0;
any nonzero result, including signed negatives, calls09ED3010 with the original
context/value and returns that provider's complete result.

## Five opposite-side slot predicates

`09EDE230(context)` checks slots0 through4 by calling09F4E2C4 with
`(1-currentContextOwner,slot)`. The owner is reread immediately before **each**
call and is masked to one bit before subtraction. Stop at the first positive
or negative nonzero result and return1. Five zero results return0.

s0 is the live slot index and advances only on a zero result; s1 holds context.
r1 records the loop bound. The original owner load is in a branch-likely delay
slot, so the final failed condition at index5 does not read context again or
replace the last provider's r3 residue. The readable C++ loop preserves those
observable differences while leaving provider residual args2..7 unchanged.

## Event6 and a fresh payload threshold

`09EDF2A0(context)` decodes event from packed-source bits6..11. Other events
return0 and make no call. Event6 calls09F24428 with `(owner,card,0)`, then reads
payload byte 22 **after** the provider. Bits2..3 select a threshold0..3. Return
whether the full signed provider result is at least that threshold. Negative
results therefore reject even when the threshold is zero. Keep the final
threshold in r3. A cached pre-call payload would produce different behavior.

## Wrapped query bound versus deck count

`09EDF648(context)` calls09F54D0C with owner/card and the original live remaining
arguments. In particular arg2 is not zeroed as in the count-query variants.
After the call, reread owner, compute queryResult+1 with 32-bit wrap into arg0,
and compare the selected record's unsigned deck-count word at 10 against that
wrapped value. Return1 iff the deck count reaches it. Preserve native HI/LO,
stride r3, provider scratch effects and frame-restored s0/RA.

QueryFFFFFFFF produces a bound of 0; every unsigned deck count reaches it. A
signed-negative query other thanFFFFFFFF generally produces a large unsigned
bound. Neither signed saturation nor a widened mathematical addition is correct.
The fixture varies record counts independently and mutates them at the provider.

## Coordinate14 follow-up

`09F1419C(context)` reads halfword20, masks its 9-bit physical key and calls the
original locator09F4A214. Extract the high byte of its low halfword as coordinate
index; set arg2=14 regardless of the next branch. Only index14 calls09F0E80C
with `(context,coordinateOwner,14,freshNineBitKey)`. Reread halfword20 after the
locator for that last argument, rather than forwarding the original key.

The native Allegrex EXT at 09F141C4 has source/destination r3, position 8 and width 8.
The test uses the 24KF interpreter model. FFFFFFFF has coordinate255, so it skips
the follow-up without early result normalization. Both paths ultimately return1.
s0 stores the guest key address at context+20 and s1 the context itself.

## Selected-side count and predicate status

`09ECE8D0(context)` selects side=`sourceOwner XOR sourceHighBit6`. Call09ED2F9C
with the original context and that side. The original byte/bit0/bit6 residues
remain in r2/r3; s0 holds the selected side. Signed results below 2 returnFFFFFFFF.
Otherwise call09F43D74 with the selected side as arg0 and the live residual
arguments from the first provider. Nonzero returns1, zero returnsFFFFFFFF.

The return is an admission status, not the selected side. The full source-high
bit6 input varies independently in the final fixture; deriving source bytes only
from the event would silently leave that inversion lane untested.

## Ordered context/owner gates and count

`09EDBEE4(context,...)` first calls09ED3010 with all original arguments. Zero
returns0. Nonzero rereads source owner and calls09F44114 with `(owner,owner)`.
Zero again returns0. Nonzero rereads source/card and calls09F24428 with
`(freshOwner,freshCard,0)`. Return whether this final full signed result is at
least2. Each provider can mutate the context used by the next step. Negative
gate results are nonzero admissions; a negative final count is a rejection.

## Ordered context/owner gates and dispatch

`09EDC008(context,value)` uses the same first two gates and fresh owner read.
Either rejection returns0. The admitted path calls09ED3250 with the original
saved context/value and returns its **full** result without boolean conversion.
Saved s0=value/s1=context and exact native return sites survive every provider.
The input arguments to the first gate remain live, including higher arguments.

## Current/opposite-owner query and mode 7

`09EE07F0(context)` calls09F44114 with `(currentOwner,1-currentOwner)`, seeding
r2=1 and retaining the full initial source byte in r3. Zero returns1 immediately.
Nonzero rereads the owner after the provider, calls09F4F4BC with
`(1-freshOwner,7)`, and returns2 for any nonzero result, otherwise1. Preserve all
other residual arguments and provider clobbers. The second opposite owner must
not be computed from the initial cached source byte.

## ABI, source evidence and reproducible checks

All ten roots reserve16 guest bytes, save RA at 12, and save the exact required
s-register range below it. Typed views establish source/card/serial/key/payload
widths and player count offsets12/16. Pointer arguments remain guest addresses;
no host pointer escapes. Native calls preserve relocated return sites and all
unmodified residual registers. Purity/regions are not declared for these effectful
chains. Automatic runtime VERIFY eligibility is therefore not claimed.

Local provenance retains the original roba.zip PRX registration associations,
whole generated source locators/body hashes, original instruction ranges and
upstream baseline. Structural associations selected candidates only; they were
not copied as function semantics. No original bytes or generated C are published.

Reproduce from the checkout with a local EU PRX:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/context_threshold_chains/native_driver.cpp \
  decomp/libduel_eng/context_threshold_chains.cpp -o /tmp/context-thresholds.so
python3 tools/test/tf1effects/context_threshold_chains/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/context-thresholds.so --cases 4096
```

The shared harness hash-gates the PRX. Providers are controlled boundaries, not
native queue/policy graph execution. The deterministic fixture covers two module
bases, all 64 event values, both owners, independent source-high inversion,
serial/key boundaries, signed/wrapped thresholds, early rejection prefixes,
first-positive and all-zero five-slot routes, fresh key/owner/payload/record
mutations and caller-saved clobbers. It compares all GPR/HI/LO, full callee-entry
memory/register traces and final declared memory. Output classes are checked in
addition to instruction visits. Repeat the build with
`-O1 -fsanitize=undefined -fsanitize-undefined-trap-on-error` for the trap run.
Runtime/build results and limitations must be recorded separately from these
bounded original-instruction checks before publication.


## Executed validation and remaining gates

The final normal run passed 81,920 comparisons (4,096 per root per module base),
and the undefined-behavior trap run passed the same 81,920 cases. All 254 original
root instruction offsets were visited. The ten-root 512-case pilots are additional
diagnostics, not added to the principal count. A focused `--mutate-card --cases
1024` run adds 2,048 comparisons for the three-provider count root and was repeated
under the trap build: card halfwords change at each boundary, proving the last
query receives the fresh card. The default fixture separately mutates keys,
source bytes, payload thresholds and deck counts. Record values and source-high
inversion lanes vary independently from provider outcomes.

Strict host/MinGW object compilation and the full Linux/MinGW mirror executable
build passed against baseline 5442a5d. The mirror was synchronized to this
independent master-based branch; source files belonging only to pending PR241
were removed from that private build mirror. No shared production helper changed
in this batch, so unrelated prior test suites were not repeated.

The official static scan finds exactly ten new real starts. The actual plain-game
session `sessao_20261217_162011` reports ten swaps active with VERIFY on. Its145
acknowledged ordinary input/read commands matched reference frames; all 14 BMP
captures were byte-identical to the preceding checkpoint; normal quit was
acknowledged at frame 7564. Mods were absent, no MISMATCH/crash was reported, and
the three original save hashes were unchanged. **Zero new roots were reached.**
Therefore no new runtime parity or eligible comparison is claimed. The run
binary SHA256 was `9b57645a99428465a950f3aa4a8b2e4b91bc8a06a94243f2665d7f2848f4aa1c`.

The official `check --session sessao_20261217_162011` could not build because its
required `C:\msys64` was unavailable. The separate Linux compatibility replay is
not that gate's PASS. Keep the contribution draft until required runtime gates
are met. These functions do not complete the module or the 2488-ID integration.
