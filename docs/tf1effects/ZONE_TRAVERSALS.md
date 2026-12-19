# Six EU graveyard and deck coordinate visitors

Complete primary functions from the exact-ID inventory, built on the shared live
traversal in `decomp/libduel_eng/zone_traversal.h`, which also now serves the three
visitors of the publication/zone PR. Contracts come from whole EU bodies. Base is
`09E6B800`; plain `libduel_eng` swaps relocate calls and data for every module copy.

| EU root | Offset | Bytes | Replacement | Coordinate | Zone | Side | Index cap |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 09F1FB98 | B4398 | 116 | VisitOwnGraveyardCoordinatesA | 14 | graveyard | owner | none |
| 09F2079C | B4F9C | 116 | VisitOwnGraveyardCoordinatesB | 14 | graveyard | owner | none |
| 09F1BB68 | B0368 | 120 | VisitOppositeGraveyardCoordinates | 14 | graveyard | 1 - owner | none |
| 09F1867C | ACE7C | 128 | VisitOwnDeckTopFiveCoordinates | 13 | deck | owner | 5 |
| 09F19530 | ADD30 | 132 | VisitOppositeDeckTopFiveCoordinates | 13 | deck | 1 - owner | 5 |
| 09F1D488 | B1C88 | 128 | VisitOwnDeckTopThreeCoordinates | 13 | deck | owner | 3 |

The two graveyard roots with the owner's own side are separate EU copies of identical
code at different addresses; both are real function starts.

## Contract

Each root saves s0..s2 and ra in a 16-byte frame, selects the player record with
`owner & 1` (stride 0xFAC), and calls the coordinate provider `09F240B4` once per
index with `(owner, coordinate, index)`. The zone count (graveyard +0x14, deck +0x10)
is reloaded before every iteration and compared unsigned, so a provider that changes
the count changes the remaining work. Opposite-side roots compute `1 - owner` over
the full register and pass that unmasked value to the provider; only bit 0 selects
the record. Deck roots also stop when the signed index reaches the cap (5 or 3), a
test made after the count test; the registers left by each exit path (count versus
comparison result) follow the original. A zero count calls nothing. The own-side
and opposite-side roots keep owner and index in swapped saved registers, as in the
original. No gameplay meaning of coordinates 13 and 14 is inferred.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/zone_traversals/native_driver.cpp \
  decomp/libduel_eng/zone_traversals.cpp -o /tmp/zone-traversals.so
python3 tools/test/tf1effects/zone_traversals/native_differential.py \
  --prx /private/local/libduel_eng.prx --library /tmp/zone-traversals.so
```

The oracle requires the EU PRX SHA256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` and runs the
original instructions under Unicorn with random registers and memory at two module
bases. A controlled provider checks its arguments and keeps the count fixed, zeroes
it or leaves it. Each root is compared on 2,048 cases (1,024 per base) over signed,
wrapping and large arguments and counts 0 to 7; every original instruction offset of
all six roots is visited. The run was repeated with undefined-behavior trap
instrumentation.

## Limits

The provider is a controlled double; the real coordinate function is not exercised.
No recorded vanilla session reaches these six functions, so no runtime parity is
claimed. Effectful swaps declare no purity or regions.
