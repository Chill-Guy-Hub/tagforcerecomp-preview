# Source-frame admission (EU)

`libduel_eng:09ed13f0` (`+65BF0`, 756 bytes/189 instructions) is
`CheckSourceFrameAdmission`. It examines a readable 24-byte effect context.
This name describes admission only; it does not establish an effect predicate,
a summon method, an event subject or observer ownership.

## Decisions and rereads

1. Context byte4 bit1 rejects before any call. The original 16-byte guest save
   frame is nevertheless written, saving s0 at +8 and ra at +12.
2. Call `+49808` with the original context and residual arguments. It resolves a
   registration through `+48D74`, then tests whether its +4 callback is nonnull.
   This is callback existence, not callback execution or board-slot occupancy.
   A zero result rejects. The original full result word is tested for nonzero.
3. Reload byte4 bit2. If set, call imported category query `+FC108` with the
   freshly read card ID. Category2/3 permits group zero or card6409. Other
   categories require both group zero and membership in the 21-ID set below.
4. Query `+FC108` again with a fresh card ID, even when it was just queried.
   A final result outside2/3/4 admits immediately. Otherwise the six final
   exception IDs admit; group2 also admits. Remaining cases compare the full
   nine-bit context signature with the source descriptor's physical key.

The initial rejection bit is not rechecked after a callee changes it. Context
card, group, flags, source position and signature can change at each boundary;
none is cached across a native call. The first and second category queries can
therefore return different values for different card IDs in the same call.

The first-stage zero-group set is exactly:
`5740,6515,6134,5951,5904,4818,5099,4830,5396,4657,4664,4078,6355,6219,6159,5794,5298,5170,4675,4355,5104`.
The final exception set is exactly `6616,4658,6063,5614,5389,5231`.
These are literal native ID sets, with no inferred card-class explanation.

## Raw source comparison and ABI

Owner is context byte2 bit0; position is bits1..5. The descriptor address is
`playerRecords + owner*4012 + 48 + position*20`. No position<11 guard exists:
positions11..31 read later allocated record bytes. No card-ID-nonzero guard
exists either. The comparison uses `(halfword(context+4)>>6)&511` against
`decodeDuelCardUid(descriptor)`, retaining bit8; comparison with only eight bits
would admit a false match. These raw reads are preserved, without asserting
safety for an unmapped context or record.

The function returns zero or one in r2, restores s0/ra from guest memory and
restores sp. Its own writes are only the save frame. Calls remain native and
can have their own effects. Boundary traces preserve return addresses and all
eight argument registers, including the first gate's untouched arguments and
category-query r2/r3 residues. Final scratch r3..r6 and HI/LO on the signature
path match the original; other caller-saved residues remain native. No purity
or memory-region verification annotation is declared.

## Evidence and reproducible validation

Baseline: `78b90c914c9601839991c0b3309b3bbbb610ad5f`.
Local generated EU body: `gen/libduel_eng.c:132514`, extracted body SHA-256
`3bdfa15ddfc6d38762e34e07ba8ef25ee3255468df50e0ab4f1e1305de417be9`.
The local EU PRX SHA-256 is
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Historical private report: `NATIVE_RESOLVER_COMMAND_REPLAY.md`, lines79–99,
SHA-256 `21c310c90d30885440c18146e48bf878bf5c64f29b7cc9618feb43e904541df2`.
Its earlier bounded checks did not cover every ID branch. The current review
uses the whole generated body and the actual EU instruction stream. No game
bytes, generated implementation or private archive is included in this patch.

From the source root, compile and run the independent caller oracle:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/source_frame_admission/native_driver.cpp \
  decomp/libduel_eng/source_frame_admission.cpp -o /tmp/source-admission.so
python3 tools/test/tf1effects/source_frame_admission/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/source-admission.so
python3 tools/test/tf1effects/source_frame_admission/native_differential.py \
  --prx /private/path/libduel_eng.prx --library /tmp/source-admission.so --native-gate
```

Each mode compares 8,192 deterministic cases at EU and `09000000` relocation
bases: all34 GPR/HI/LO words, every declared memory region and every external
call boundary. All189 root instruction offsets are visited. The native-gate
mode also visits all13 gate instructions, while registration lookup and category
remain controlled boundaries. This does not prove arbitrary native callback
behavior or real card-database results. The controlled corpus also passes with
undefined-behavior traps and strict warnings. Independent expected-result and
query-count assertions cover 384 explicit card/group/category fixtures per
base. Additional cases mutate context fields and clobber caller-saved registers
at each boundary, test negative/full-word category values, raw positions0..31,
zero-ID descriptors and ninth-key-bit counterexamples.

Separately, 66 historical admission assertions were freshly run against the
original instructions, then against the new C++ with actual original registration
gate/lookup helpers and the archival controlled category import. These are
bounded integration tests, not in-game verification or new dependency swaps.

Strict host and MinGW compilation and the official static checker pass. The
Linux/Wine build uses the documented private baseline compatibility overlays.
The official Windows session gate cannot run here because `C:\msys64` is
unavailable. The preceding ten-swap vanilla replay did not include this new
function; no in-game execution or engine differential result is claimed for it.
