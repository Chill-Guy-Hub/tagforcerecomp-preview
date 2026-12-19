# EU callback query batch (claims 89–95)

Independent original ULES-00600 EU instruction review. Original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. This is a shared batch reference, not a claim that every group is already merged. Each PR contains exactly the ten entries for its claim; the shared helper, test harness and this document are byte-identical across the seven branches. No original binary, generated code or US implementation code is included.

## Shared contracts and historical provenance

The common `callback_query_helpers.h` reuses the existing `effect_context.h`, `kDuelTurnPlayer`, `kDuelPhase`, and `kPlayerRecordStride`. It distinguishes signed thresholds from nonzero tests, preserves the raw source byte in r2 at the native call boundary where observed, and uses a 16-byte guest frame for non-tail native calls. Tail wrappers preserve stack depth at the controlled endpoint. Native callees remain the policy boundaries; a wrapper's numeric criterion is not evidence that the underlying rule has been fully reconstructed. Offset-based names are intentional when a more specific semantic name has not been established. Owner is the low bit of context byte +2, not the entire byte. Callback addresses are guest module-relative addresses relocated with `x.addr`, never host function pointers.

The private independent archive's `research/registration_records_tf1_eu.csv` was reopened. Counting individual slot/secondary-handler cells matching these module offsets gives 412 historical callback registrations associated with 65 distinct entries (repeated registrations are not independent semantic proofs). The other five entries are in the historical function-evidence inventory but not directly in those registration cells. Original instruction comparisons establish the wrapper contracts below; they do not prove every historical association's full card-effect semantics.

| Claim | Group | Functions | Native bytes | Instructions | Historical registrations | Distinct associated entries |
|---|---|---:|---:|---:|---:|---:|
| [#89](https://github.com/SLADJANDROO/tagforce-decomp/issues/89) | Context state predicates | 10 | 180 | 45 | 278 | 10 |
| [#90](https://github.com/SLADJANDROO/tagforce-decomp/issues/90) | State and action callbacks | 10 | 296 | 74 | 31 | 10 |
| [#91](https://github.com/SLADJANDROO/tagforce-decomp/issues/91) | Owner query predicates A | 10 | 380 | 95 | 30 | 10 |
| [#92](https://github.com/SLADJANDROO/tagforce-decomp/issues/92) | Owner query predicates B | 10 | 388 | 97 | 24 | 10 |
| [#93](https://github.com/SLADJANDROO/tagforce-decomp/issues/93) | Owner and field predicates | 10 | 376 | 94 | 15 | 10 |
| [#94](https://github.com/SLADJANDROO/tagforce-decomp/issues/94) | Callback result adapters | 10 | 360 | 90 | 29 | 10 |
| [#95](https://github.com/SLADJANDROO/tagforce-decomp/issues/95) | Native argument forwarding | 10 | 244 | 61 | 5 | 5 |
| Total | | 70 | 2224 | 556 | 412 | 65 |

## Claim 89: Context state predicates

Source: `context_state_predicates.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E76F14` | `B714` | 28 | `IsSourceOwnerNotTurnPlayer` | Compare context source byte +2 bit0 against the full relocated turn-player word; return 1 for inequality. |
| `09E77CA8` | `C4A8` | 20 | `IsDuelPhaseAtLeastTwo` | Read relocated duel phase word and test unsigned >=2. |
| `09E7865C` | `CE5C` | 28 | `IsSourceOwnerTurnPlayer` | Compare context source byte +2 bit0 against the full relocated turn-player word; return 1 for equality. |
| `09E8133C` | `15B3C` | 8 | `ReturnTrueAt15B3C` | Return constant 1 with no native calls or state writes. |
| `09EB4564` | `48D64` | 8 | `ReturnZeroAt48D64` | Return constant 0 with no native calls or state writes. |
| `09EB456C` | `48D6C` | 8 | `ReturnTwoAt48D6C` | Return constant 2 with no native calls or state writes. |
| `09ED37DC` | `67FDC` | 20 | `IsDuelPhaseNotThree` | Read relocated duel phase word and test inequality with 3. |
| `09ED5F8C` | `6A78C` | 24 | `IsContextEvent24` | Read context halfword +2; extract bits6–11 and test equality with 24. |
| `09ED6E1C` | `6B61C` | 20 | `IsDuelPhaseTwo` | Read relocated duel phase word and test equality with 2. |
| `09ED8C10` | `6D410` | 16 | `IsDuelPhaseBelowFour` | Read relocated duel phase word and test unsigned <4. |

## Claim 90: State and action callbacks

Source: `state_action_callbacks.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09EDD930` | `72130` | 28 | `IsSourceOwnerNotTurnPlayerAt72130` | Compare context source byte +2 bit0 against the full relocated turn-player word; return 1 for inequality. |
| `09EE1170` | `75970` | 20 | `IsBattleWord10C5A8Zero` | Read relocated word +10C5A8; test equality with zero. No additional gameplay meaning is asserted. |
| `09EE16D8` | `75ED8` | 40 | `AreBothDecksNonempty` | Test nonzero Deck counts at +10E4FC and +10F4A8, short-circuiting the second read when the first is zero. |
| `09EE2434` | `76C34` | 28 | `IsCombinedPlayerWord1CNonzero` | Read words +10E508 and +10F4B4; add modulo 2^32 and test the sum for nonzero. |
| `09EE9DF0` | `7E5F0` | 8 | `ReturnZeroAt7E5F0` | Return constant 0 with no native calls or state writes. |
| `09ECC0C8` | `608C8` | 40 | `RequestSourceOwnerMode10ThenOne` | In a 16-byte guest frame call +CA9D0 with (context,source byte bit0,10,residual a3), raw source byte in r2, then return 1. |
| `09EE6B6C` | `7B36C` | 36 | `QueueSourceOwnerDeckShuffleThenZero` | Call +C05F8, replace a0 with source owner bit0; raw source byte in r2. return 0 regardless of native result. |
| `09EE82E8` | `7CAE8` | 32 | `Call78168ThenZero` | Call +78168 with original arguments and incoming r2; return 0 regardless of native result. |
| `09EE9DD0` | `7E5D0` | 32 | `Call78240ThenZero` | Call +78240 with original arguments and incoming r2; return 0 regardless of native result. |
| `09EF8E84` | `8D684` | 32 | `CallC066CThenZero` | Call +C066C with original arguments and incoming r2; return 0 regardless of native result. |

## Claim 91: Owner query predicates A

Source: `owner_query_predicates_a.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E78498` | `CC98` | 40 | `IsOwnerE2354Zero` | Call +E2354, replace a0 with source owner bit0; raw source byte in r2. return 1 if result is zero, else 0. |
| `09E7B2E8` | `FAE8` | 40 | `IsOwnerE2354AtLeastThree` | Call +E2354, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result >=3, else 0. |
| `09E81370` | `15B70` | 36 | `IsContextOwner49480Positive` | Call +49480, replace a1 with source owner bit0; raw source byte in r2. return 1 if signed result >0, else 0. |
| `09E8141C` | `15C1C` | 36 | `IsOwner6FF8Nonzero` | Call +6FF8, replace a0 with source owner bit0; raw source byte in r2. return 1 if result is nonzero, else 0. |
| `09E8148C` | `15C8C` | 40 | `IsContextOwner49480Zero` | Call +49480, replace a1 with source owner bit0; raw source byte in r2. return 1 if result is zero, else 0. |
| `09E8158C` | `15D8C` | 36 | `IsOwner5DECPositive` | Call +5DEC, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result >0, else 0. |
| `09E82264` | `16A64` | 36 | `IsContextOwner677A4BelowTwo` | Call +677A4, replace a1 with source owner bit0; raw source byte in r2. return 1 if signed result <2, else 0. |
| `09E82E38` | `17638` | 36 | `IsOwner5DECNegative` | Call +5DEC, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result <0, else 0. |
| `09E853C8` | `19BC8` | 40 | `HasOwnerHandLevelAtLeastFive` | Call +EA444(source owner bit0,5,residual a2,a3), raw source byte in r2; return 1 if signed result >0, else 0. |
| `09E858A4` | `1A0A4` | 40 | `HasOwnerFieldProperty4823` | Call +E2040(source owner bit0,4823,residual a2,a3), raw source byte in r2; return 1 if signed result >0, else 0. |

## Claim 92: Owner query predicates B

Source: `owner_query_predicates_b.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E85E70` | `1A670` | 40 | `IsOwner5DECNotPositive` | Call +5DEC, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result <=0, else 0. |
| `09E85E98` | `1A698` | 40 | `IsContextOwner49480ZeroAt1A698` | Call +49480, replace a1 with source owner bit0; raw source byte in r2. return 1 if result is zero, else 0. |
| `09E872E0` | `1BAE0` | 40 | `HasOwnerTwoFaceDownSpellTraps` | Call +E3C50, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result >=2, else 0. |
| `09EBB08C` | `4F88C` | 36 | `IsOwnerE2F08Nonzero` | Call +E2F08, replace a0 with source owner bit0; raw source byte in r2. return 1 if result is nonzero, else 0. |
| `09ED33D8` | `67BD8` | 40 | `IsOwnerE345CPositive` | Call +E345C(source owner bit0,0xFFFFFFFFu,residual a2,a3), raw source byte in r2; return 1 if signed result >0, else 0. |
| `09ED3478` | `67C78` | 40 | `IsOwnerE345CNonzero` | Call +E345C(source owner bit0,0xFFFFFFFFu,residual a2,a3), raw source byte in r2; return 1 if result is nonzero, else 0. |
| `09ED4364` | `68B64` | 36 | `IsOwnerPhaseWithout13FFNonzero` | Call +D8574, replace a0 with source owner bit0; raw source byte in r2. return 1 if result is nonzero, else 0. |
| `09ED55A4` | `69DA4` | 36 | `IsContextOwner6779CNonzero` | Call +6779C, replace a1 with source owner bit0; raw source byte in r2. return 1 if result is nonzero, else 0. |
| `09ED7DAC` | `6C5AC` | 40 | `IsContextOwner677A4AtLeastTwo` | Call +677A4, replace a1 with source owner bit0; raw source byte in r2. return 1 if signed result >=2, else 0. |
| `09ED7FA0` | `6C7A0` | 40 | `IsOwnerE381CNonnegative` | Call +E381C, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result >=0, else 0. |

## Claim 93: Owner and field predicates

Source: `owner_field_predicates.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09ED84C4` | `6CCC4` | 36 | `HasOwnerGraveyardMonsters` | Call +E98CC, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result >0, else 0. |
| `09EDC540` | `70D40` | 36 | `IsContextOwner677A4Positive` | Call +677A4, replace a1 with source owner bit0; raw source byte in r2. return 1 if signed result >0, else 0. |
| `09EDD2F4` | `71AF4` | 40 | `IsOwnerE2038Criterion1Positive` | Call +E2038(source owner bit0,1,residual a2,a3), raw source byte in r2; return 1 if signed result >0, else 0. |
| `09EE00C0` | `748C0` | 36 | `HasOwnerHandMonsters` | Call +EA3BC, replace a0 with source owner bit0; raw source byte in r2. return 1 if signed result >0, else 0. |
| `09EE08A0` | `750A0` | 40 | `IsContextOwner677A4AtLeastTwoAt750A0` | Call +677A4, replace a1 with source owner bit0; raw source byte in r2. return 1 if signed result >=2, else 0. |
| `09EE1D68` | `76568` | 40 | `HasOwnerGraveyardId6567` | Call +E950C(source owner bit0,6567,residual a2,a3), raw source byte in r2; return 1 if result is nonzero, else 0. |
| `09EE2588` | `76D88` | 40 | `IsOwnerE1B00Criterion6682Positive` | Call +E1B00(source owner bit0,6682,residual a2,a3), raw source byte in r2; return 1 if signed result >0, else 0. |
| `09EDA164` | `6E964` | 32 | `HasFieldCriterion5533` | Call +E1AB8 with a0=5533, residual a1–a7 and incoming r2; return 1 if result is nonzero, else 0. |
| `09EDD3F4` | `71BF4` | 36 | `IsActiveCount5106Zero` | Call +E0F04 with a0=5106, residual a1–a7 and incoming r2; return 1 if result is zero, else 0. |
| `09EDD77C` | `71F7C` | 40 | `IsContextPackedFieldD87B8Nonzero` | In a 16-byte guest frame read halfword +4. Call +D87B8 with bits6–14 as a0, r2=halfword<<17, and residual arguments. Return 1 iff native result nonzero. |

## Claim 94: Callback result adapters

Source: `callback_result_adapters.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09ECA47C` | `5EC7C` | 40 | `Map678B8ToSignedChoice` | Call +678B8 with original arguments and incoming r2; return 0xFFFFFFFF on zero, otherwise 1. |
| `09ECB1A4` | `5F9A4` | 40 | `Map67910ToSignedChoice` | Call +67910 with original arguments and incoming r2; return 0xFFFFFFFF on zero, otherwise 1. |
| `09ED8E94` | `6D694` | 40 | `Map6D6BCToZeroOrTwo` | Call +6D6BC with original arguments and incoming r2; return 0 on zero, otherwise 2. |
| `09EDB22C` | `6FA2C` | 40 | `Map67844ToZeroOrTwo` | Call +67844 with original arguments and incoming r2; return 0 on zero, otherwise 2. |
| `09EDD7A4` | `71FA4` | 36 | `IsCallback504A0Positive` | Call +491C8 with original a0 and relocated guest callback address +504A0 in a1; residual a2–a7 and incoming r2; return 1 if signed result >0, else 0. |
| `09EDD9DC` | `721DC` | 36 | `IsCallback531F4Positive` | Call +491C8 with original a0 and relocated guest callback address +531F4 in a1; residual a2–a7 and incoming r2; return 1 if signed result >0, else 0. |
| `09EE0928` | `75128` | 36 | `IsCallback51340Positive` | Call +491C8 with original a0 and relocated guest callback address +51340 in a1; residual a2–a7 and incoming r2; return 1 if signed result >0, else 0. |
| `09EE1048` | `75848` | 40 | `IsCallback50A34AtLeastTwo` | Call +491C8 with original a0 and relocated guest callback address +50A34 in a1; residual a2–a7 and incoming r2; return 1 if signed result >=2, else 0. |
| `09F09604` | `9DE04` | 40 | `QueueOwnerC46BC31ThenZero` | Call +C46BC(source owner bit0,31,residual a2,a3), raw source byte in r2; return 0 regardless of native result. |
| `09E814B4` | `15CB4` | 12 | `ForwardOwnerTo395C` | Tail-forward to +395C with a0=source byte +2 bit0 and raw byte in r2; preserve other arguments and native result. |

## Claim 95: Native argument forwarding

Source: `native_argument_forwarding.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E85888` | `1A088` | 28 | `CountOppositeHandEffect4769` | Tail-forward to +DADC0(1-sourceOwner,11,4769,residual a3), r2=1; forward native result. |
| `09E858CC` | `1A0CC` | 16 | `ForwardOwnerCriterion5539` | Tail-forward to +6EF0(sourceOwner,5539,residual a2,a3), raw source byte in r2; forward native result. |
| `09E8686C` | `1B06C` | 16 | `ForwardOwnerAndContextId` | Tail-forward to +DFD08(sourceOwner,context ID halfword +0,residual a2,a3), raw source byte in r2; forward native result. |
| `09E99564` | `2DD64` | 36 | `Forward2DD88Mode` | Tail-forward to +2DD88 with a2 and r2 equal to 7 if original a3 is nonzero, else Boolean(original a2). Preserve original a3 and remaining arguments. |
| `09E9970C` | `2DF0C` | 16 | `Forward2DC04Mode8` | Tail-forward to +2DC04 with (original a0,8,original a1,low16(original a2)); preserve incoming r2 and residual a4–a7. |
| `09EB12D8` | `45AD8` | 32 | `ForwardHost49Mode7Packed` | Tail-forward to +F7588(49,7,original a0,low16(original a1) OR (low16(original a2)<<16)). r2 carries the shifted upper halfword; forward result. |
| `09EB5C18` | `4A418` | 20 | `InsertContextWithZeroMode` | Tail-forward to +49BB0 with (0,original a0,original a1,0), preserving residual a4–a7 and incoming r2. |
| `09ED2DCC` | `675CC` | 36 | `Forward67424Mode` | Tail-forward to +67424 with a3 and r2 equal to 7 if original a4 is nonzero, else Boolean(original a3). Retain original a4 and residual a5–a7. |
| `09ED893C` | `6D13C` | 20 | `QueryOwnerHandEffect5312` | Tail-forward to +DAFF0(sourceOwner,11,5312,residual a3), raw source byte in r2; forward native result. |
| `09EE2D6C` | `7756C` | 24 | `QueryContextZoneAndId` | Tail-forward to +DAFF0(sourceOwner,source byte bits1–5,context ID halfword +0,residual a3), r2=source byte<<26; forward native result. |

## Validation and reproduction

The final host C++17 test-double build using `-Wall -Wextra -Werror -O2` and the actual existing `effect_context.h` passed. Each entry passed 288 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), totaling 2,880 comparisons per claim and 20,160 across the seven claims. All 556 original instructions were reached. The complete run was repeated after sharing the turn-player predicate and reusing named existing layout constants, with zero observed differences in the final run. The harness verifies the original PRX SHA-256 and applies selected original HI16/LO16 relocation pairs, including guest callback pointers. It compares r2 on return, restored SP, ordered call targets, a0–a7/r2/SP at calls, and CRC32 of the duel-state/scratch fixture before calls and at return. Fixtures include raw source bits, phase word boundaries, positive and negative signed results, zero/nonzero return distinctions, word wrap in the sum of player words, and both mode-selection flags. No original bytes are distributed.

```sh
python3 tools/test/tf1effects/callback_queries/compare.py /path/to/libduel_eng.prx --group 89
python3 tools/test/tf1effects/callback_queries/compare.py /path/to/libduel_eng.prx --group all
```

Use a specific claim number (89–95) for one PR or the default auto mode for whichever groups are present. Use `--group all` only after all seven are integrated. Requires Python 3, g++, zlib development headers and the contributor's original EU PRX. The fixture header is a host test double, not a replacement for the real `duel_data.h`. Callees have controlled return values, without arbitrary register clobbering or side effects. Instruction reach is not complete path or input-domain coverage. No full guest-memory, all-register, full composition, runtime, plugin or full relocation equivalence is asserted. The real-header/full Recomp build, official full-tree registration scan and vanilla/plugin runtime replay remain pending. No automatic runtime verification flags are set.

## Reading player queries

For a source byte of `0xA5`, the owner is 1 and the opponent is 0.
At module offsets `0x15B70` and `0x15B44` both queries retain the context in
argument 0. The owner query passes 1 in argument 1 and leaves `0xA5` in r2.
The opponent query passes 0 in argument 1 and leaves 1 in r2. Both test
the signed result of the same callee at `0x49480`.

| Returned word | Positive | Nonzero | At least two |
| --- | --- | --- | --- |
| 0xFFFFFFFF | false | true | false |
| 0 | false | false | false |
| 1 | true | true | false |
| 2 | true | true | true |

At offset `0x76C34` the two player words are added modulo 2^32 before
testing the result. Inputs 1 and `0xFFFFFFFF` therefore return zero.
