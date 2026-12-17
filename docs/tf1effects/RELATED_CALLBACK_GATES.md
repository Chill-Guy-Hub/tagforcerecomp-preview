# Related EU callback gates

These ten whole callable roots extend the metadata and player-record gates.
The reviewed baseline includes upstream master8E26B59. Local EU PRX SHA-256
is `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Every generated body and actual instruction stream was reviewed locally.
Original artifacts remain in the private evidence directory.

| Exact function ID | Local generated line | Whole-body SHA-256 |
| --- | --- | --- |
| `libduel_eng:09ee0158` | 151994 | `82725614ae26355b1c6d27e3e01fae1ec54d20478fcbddcd3d93ee60459c81df` |
| `libduel_eng:09ef81bc` | 181834 | `571ce605444d5aeeb98cabf04530be7ca971ded911a5158811b3bd13f87143dd` |
| `libduel_eng:09f1d508` | 227913 | `88b7ccfd9df21d9d8353ee553a11d75ec4feee2407d25e548c248a67445398cc` |
| `libduel_eng:09e99750` | 62308 | `2b0f15b73eafcca1a31e4586ac8a1af86bb2a3deeac0dba2552f473a07b7b26a` |
| `libduel_eng:09eb481c` | 95744 | `daffdb1f6770e77794a537fd1ae2b9c29427ceadb1c8353c10a767f6ff8eeeb6` |
| `libduel_eng:09f0087c` | 192155 | `df51baf60df97a244e9e68bab73226fbfaef9db3c9e4d09c363610da77fc3b33` |
| `libduel_eng:09f014b8` | 193130 | `6634f8b573afde340f3d0afa38a21780212e299dd0a366cc55a4f2a18bfc1ad2` |
| `libduel_eng:09f607c4` | 310891 | `8c9a5739fa7573db70ad00a4db3b3b2189aebb8047db740a8aa64c823babb19a` |
| `libduel_eng:09ee15b4` | 153669 | `5d37e970353159c4fc04cabacaebe3b3bffa52a2a19a4cf076a0923b00d7bc81` |
| `libduel_eng:09f2efe8` | 249080 | `983bbf25110d2ec69fe037f9690be948d222623eea24107d2919f5439222e51c` |

## ABI and memory contracts

The plain module name activates each real start for every relocated copy. All
frames use the existing16-byte CallbackFrame layout. Serial-query callback
09F0087C saves s0 at+8. Coordinate wrapper09F2EFE8 saves s0/s1 at+4/+8.
Other roots save ra only at+12. Incoming padding and saved words retain native
behavior. Calls use original return sites and full residual registers.

The metadata callback reads event bits6..11, the halfword key at context+20
masked to9bits, and the card halfword from module110458+4*key. It forwards
card&1FFF to property+FC160 with the raw halfword in r2 and key*4 in r3.
Other events return0 with extracted event in r3. Module data and return sites
relocate from EU base09E6B800.

Card5312 callback requires source-byte bits4..7 clear before it reads previous
context.byte2. It passes the previous owner bit and the FULL halfword4 shifted
right1, preserving raw halfword r2 and full previous source byte r3 at entry.
Its final return is0. A nonselected branch makes no previous-pointer read.

The two opposite-deck callbacks deliberately expose distinct argument rules.
09F1D508 updates arg0 to wrapped1-originalOwner, addresses through its low bit,
and calls coordinate13 with that full updated owner. 09E99750 selects the
same opposite record while retaining original arg0 for request7, with zero
args2/3. Both retain incoming r2 on empty-deck exits and preserve the original
stride in HI/LO and empty-path arg1.

Preparation wrapper09EB481C copies arg0 into r9 before lookup. It then uses
LIVE r9 from the completed lookup. A missing row or zero row+8 returnsFFFFFFFF.
With a present slot it sets r3=1, r2 to the relocated LUI upper residue, arg0 to
live r9 and module10CFA0=1 before preparation. After return it sets10CFA0=0
and r3 to the relocated upper residue, retaining the callee's full r2. Tests
change r9 in lookup and change the flag during preparation to exercise both
requirements. The flag is not restored to an earlier nonzero value.

Serial-query callback09F0087C supplies the context owner and halfword4 bits6..14
with mode1. Its r2 retains original halfword4<<17 and r3 the source byte. A
nonzero query result, including signed-negative values, calls Finish with a
fresh context owner. The final result is0. Query mutation tests flip ownership
between calls. Guest pointers remain32-bit addresses.

Hand callback09F014B8 computes wrapped7-oppositeHandCount and passes r2=7,
r3=the original count, arg0=opposite owner and arg1=the difference. LP callback
09F607C4 wraps LP+1 before arithmetic right shift1. The test uses signed Python
floor division as an independent expected value. This covers7FFFFFFF becoming
80000000 and FFFFFFFF wrapping to0. Both callbacks finally return0.

State callback09EE15B4 supplies owner in arg2 and tests player-state bit16.
A set bit returns0. A clear bit passes r2=0 and the owner stride in r3/HI/LO
to the original continuation, retaining its full return and clobbers.

Coordinate wrapper09F2EFE8 leaves incoming r2 intact for signed-negative index.
For other indices it resolves coordinate11, then forwards its guest address
with the original full owner, Boolean nonzero flag, destination14 and args4=1,
arg5=0. Other residual registers and the second callee return are retained.

## Individual implementation contracts

### queryPropertyFC160ForEvent8

Query the original property only for event8. Use the context's masked9-bit metadata key and exact card halfword, preserving the property's full result.

### dispatchCard5312Field4

Card5312 with source-byte bits4..7 clear forwards halfword4>>1 to the previous context's owner. Only that selected path reads previous. Return0.

### requestOppositeCoordinate13

Select the opposite record via1-fullOwner and pass that full wrapped owner to coordinate13 only when its deck count is nonzero. Empty path retains r2.

### request7WhenOppositeDeckNonempty

Test the opposite deck while retaining ORIGINAL full arg0 for request7. It receives zero args2/3. The stride remains in HI/LO and empty-path arg1.

### prepareWhenRegistrySlot1Exists

Require row+8, then bracket preparation with preparing=1 and0. The dispatch argument comes from LIVE r9 after lookup. Missing row/slot returnsFFFFFFFF. The final flag always becomes0, including a nonzero previous flag value.

### finishAfterSerialQuery

Query the current context's9-bit serial with mode1. Positive or negative nonzero return triggers Finish with a FRESH context owner. Return0 always.

### requestOppositeHandDifference7

Request the wrapped difference7-oppositeHandCount. Preserve full unsigned subtraction and native stride residues, with r2=7 at the boundary. Return0.

### queueOppositeLifeArithmeticHalf

Add1 to opposite LP with32-bit wrap, then apply the original arithmetic right shift to the signed word. The full signed half reaches protocol26. Saturation/packet behavior remain owned by that original callee. Return0.

### dispatchWhenOwnerStateBit16Clear

Reject owner-state bit16, otherwise call Next67910 with original context and arg1. Arg2 becomes the low owner bit. Rejection returns0.

### requestDestination14FromCoordinate11

Signed-negative coordinate index preserves incoming r2 and makes no call. Other indices resolve coordinate11 then request destination14, forwarding the returned guest address and normalized arg2 plus fixed args4=1/arg5=0.

## Reproducible validation

Compile the real C++17 headers and this unit with strict warnings using the
shared native_caller_driver adapter. Run the independent oracle against the
user's own hash-gated PRX at both EU and09000000 bases.

```sh
python3 tools/test/tf1effects/related_callback_gates/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /path/to/normal.so --cases 4096
python3 tools/test/tf1effects/related_callback_gates/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /path/to/normal.so --cases 4096 \
  --native-helpers
python3 tools/test/tf1effects/related_callback_gates/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /path/to/normal.so --cases 1024 \
  --field-matrix
```

The ordinary and field-matrix corpora also run with UBSan traps. Every case
compares all34 GPR/HI/LO words, exact native boundary order/state, declared
memory regions and guest stack. The field matrix uses distinct LP/hand/deck
values. Providers mutate ownership, preparation state and caller-saved r9.
Signed negative indices, full owner words, arithmetic wrapping, metadata key
bounds, all64 event values and row/slot absence paths are exercised.

The native-helper option selects only the serial-query and LP roots. Their
original finish/protocol26 bodies run with original queue and mirror code.
Other provider/registry/database behavior has a controlled bounded contract.
Null and invalid inputs are tested only within the original caller's defined
access domain. No pointer guard or artificial loop bound is introduced.
The first pilot exposed a correlated card/event fixture that missed five
reachable instructions. The fixture lanes were decoupled before final runs.
All root offsets must execute in the final corpus. There are no secondary
entrypoints or excluded physical root instructions in this group.

The ordinary and UBSan corpora each pass81,920 comparisons and visit all209
root instruction offsets. The optimized native-helper run passes16,384 cases
for its two configured roots, visiting original finish12/12, protocol26 14/14,
queue54/54 and mirror26/26 offsets. Field-matrix normal and UBSan runs each
pass8,192 additional cases. Strict-warning host/MinGW compilation, the final
upstream mirror build and official static check pass with2973 tree swaps and53
new swaps.

Vanilla session `sessao_20261217_112638` completes145 acknowledged ordinary
commands at the reference frames. Its14 BMP captures match the43-swap
reference, original save hashes remain unchanged and quit is acknowledged at
frame7564. Launcher and controller exit0. The seven reached swaps match the
previous checkpoint. These ten roots remain unreached in the partial duel.
The executable SHA-256 is `809e962e7355a1ef4c390dc0e3591c812074ff5b9f5207a3f897669439c68237`.
The official Windows session gate still stops at missing MSYS2. Original bytes, generated game C and
private archives remain outside the public patch.
