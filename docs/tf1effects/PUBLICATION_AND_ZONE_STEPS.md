# Ten EU publication and zone-traversal steps

Complete primary functions from the exact-ID inventory. Contracts come from whole
EU bodies and native instructions, not from card registrations. Base is `09E6B800`;
plain `libduel_eng` swaps relocate calls and data for every module copy. Seven
roots are publication steps; three are live-count coordinate traversals.

| EU root | Offset | Bytes | Replacement | Command / coordinate |
| --- | --- | --- | --- | --- |
| 09F4103C | D583C | 104 | AdvancePublication01 | 1 |
| 09F419FC | D61FC | 112 | AdvancePublication3A | 58 |
| 09F41C8C | D648C | 112 | AdvancePublication3C | 60 |
| 09F416E8 | D5EE8 | 120 | AdvancePublication42 | 66 |
| 09F379C4 | CC1C4 | 124 | AdvancePublication45 | 69 |
| 09F417F4 | D5FF4 | 124 | AdvancePublication2F | 47 |
| 09F41B04 | D6304 | 124 | AdvancePublication3B | 59 |
| 09F18C2C | AD42C | 116 | VisitExtraDeckCoordinates | 12 |
| 09F1B848 | B0048 | 116 | VisitGraveyardCoordinates | 14 |
| 09F1DE5C | B265C | 116 | VisitCoordinate15Entries | 15 |

Command numbers are the values the originals load into the publish/poll argument
register. No gameplay meaning is inferred from them.

## Publication steps

Each root calls the shared publish function `09F62D88` and poll function `09F62DD0`
through its own real return sites. The live counter at `10D8D0` decides the phase:

- Counter zero: load only the payload lanes the original loads, publish once, fill
  the lanes it did not load with zero, then increment the counter with 32-bit wrap.
- Counter nonzero: skip the publish.
- Code 45 always polls in the same invocation, even straight after a publish, and
  keeps its distinct scratch state (r2 = upper module address, r3 = new counter).
  Every other root polls only on a later call and returns with r3 = upper address
  and argument 0 = the new counter.
- A zero poll result clears the word at `10D8CC` (`unknown10D8CC`; purpose not
  established). Poll's r2 and all other effects are preserved.

Payload forms come from the packet at `10D0C0` (halfwords header, first, second):

| Form | Roots | Lanes after the command |
| --- | --- | --- |
| None | 01 | none read; polling keeps incoming args 1..7 |
| Owner | 3A, 3C | header & 0x8000, plus zero fill |
| OwnerFirst | 42 | owner bit and first halfword, zero fill of arg 3 |
| OwnerPair | 45, 2F | owner bit, first and second halfwords |
| OwnerReversedPair | 3B | owner bit with first and second swapped (packet halves only) |

## Coordinate traversals

Each root walks the owner's player record (stride selected by `owner & 1`) and calls
`09F240B4(owner, coordinate, index)` once per entry. The count is read again from
the record on every iteration, unsigned, so a provider that grows or shrinks the
zone changes the remaining work. Coordinate 12 reads the extra-deck count, 14 the
graveyard count and 15 the banished count. A zero count returns without a call and
preserves r2. The caller's argument registers are not reused to reselect the side.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/publication_and_zone_steps/native_driver.cpp \
  decomp/libduel_eng/publication_and_zone_steps.cpp -o /tmp/publication-zone.so
python3 tools/test/tf1effects/publication_and_zone_steps/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/publication-zone.so
# add --native-helpers to run the real publish and poll bodies for the seven publication roots
```

The oracle requires the EU PRX SHA256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` and runs the
original instructions under Unicorn with randomized registers and memory. With
controlled publish/poll/coordinate providers, each root is compared on 4,096
cases (2,048 per mode) covering signed and wrapping counter values, both owners,
all payload forms and provider-driven count changes; every original instruction
offset of the ten roots is visited. With `--native-helpers`, the real publish
body visits all of its instructions and the real poll body 11 of 13 (offsets
0x18 and 0x1c are not reached); the three traversals are not part of that mode.

## Limits

- Controlled providers prove the bounded contract of each root, not the whole
  transport behind publish and poll.
- No recorded session reaches these ten functions in a vanilla replay, so no
  runtime parity is claimed. Effectful swaps declare no purity or regions.
- `unknown10D8CC` and the command numbers are unexplained and left unnamed.
