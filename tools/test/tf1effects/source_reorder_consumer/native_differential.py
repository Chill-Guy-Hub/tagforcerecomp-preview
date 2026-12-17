"""Whole EU command29 caller: full-key lookup, native residues and metadata ring.

Optional native helpers execute original lookup/publish/wait bodies. Rotation
remains a controlled bounded array operation; no allocator/gameplay is proved.
"""

from pathlib import Path
import argparse, random, struct, sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
parser.add_argument("--native-helpers", action="store_true")
args = parser.parse_args()
ROOT, FG, FB, FH, RG, RB, PUBLISH, WAIT = (
    0xD1D80,
    0xDEFA0,
    0xDF014,
    0xDF088,
    0xE91C0,
    0xE92B4,
    0xF7588,
    0xF75D0,
)
CALLBACK, READY = 0x1000, 0xFBD50
PACKET, PHASE, BUSY, RECORDS, CURSOR, RING, DATA = (
    0x10D0C0,
    0x10D8D0,
    0x10D8CC,
    0x10E4EC,
    0x10CE74,
    0x10CE78,
    0x112810,
)
SP = 0x08810000
native = (
    {FG: 116, FB: 116, FH: 116, PUBLISH: 72, WAIT: 52} if args.native_helpers else {}
)
external = (
    {RG, RB, CALLBACK, READY}
    if args.native_helpers
    else {FG, FB, FH, RG, RB, PUBLISH, WAIT}
)
oracle = CallerOracle(
    args.prx,
    args.library,
    (ROOT, 700),
    external,
    {
        PACKET,
        PACKET + 2,
        PACKET + 4,
        PACKET + 6,
        PHASE,
        BUSY,
        RECORDS,
        RECORDS + 20,
        RECORDS + 28,
        CURSOR,
        RING,
        DATA,
        DATA + 4,
        DATA + 8,
        DATA + 12,
        DATA + 16,
    },
    native,
)
ZONES = {FG: (20, 0x710), FB: (28, 0xA80), FH: (12, 0x120)}


def key(v):
    return ((v >> 13) & 1) | (((v >> 22) & 255) << 1)


def descriptor(k):
    return 4348 | ((k & 1) << 13) | (((k >> 1) & 255) << 22)


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    result = x.rng.getrandbits(32)
    if off in (FG, FB, FH):
        owner, k = state[4:6]
        assert owner in (0, 1)
        count_off, arr = ZONES[off]
        base = x.base + RECORDS + owner * 4012
        values = [x.word(base + arr + 4 * j) for j in range(x.word(base + count_off))]
        result = next((i for i, v in enumerate(values) if key(v) == k), 0xFFFFFFFF)
    elif off in (RG, RB):
        owner, k = state[4:6]
        assert owner in (0, 1)
        count_off, arr = ZONES[FG if off == RG else FB]
        base = x.base + RECORDS + owner * 4012
        values = [x.word(base + arr + 4 * j) for j in range(x.word(base + count_off))]
        found = next(
            (i for i in reversed(range(len(values))) if key(values[i]) == k), None
        )
        if found is not None:
            # Controlled doubles model counted order, not native scratch/residue
            # semantics. Original archived tests cover native rotations separately.
            values.append(values.pop(found))
            for i, v in enumerate(values):
                x.store_word(base + arr + 4 * i, v)
    elif off in (WAIT, READY):
        assert state[4] in (22, 23)
        result = 0 if index < 384 else [0, 1, 0xFFFFFFFF][(index // 17) % 3]
    else:
        assert off in (PUBLISH, CALLBACK) and state[4] in (22, 23)
    if index >= 512 and index & 128:
        x.store_word(x.base + PHASE, [0, 3, 0xFFFFFFFF, 17][(index + n) % 4])
        x.store_word(x.base + CURSOR, (index + n) & 127)
        x.write(x.base + PACKET, struct.pack("<4H", 0xFFFF, 65535, 65535, 65535))
        x.write(SP - 4, struct.pack("<H", index ^ n))
    for j in range(1, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x09F3D580)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        owner = (index // 8) & 1
        zone = [11, 13, 14, 15, 0, 12, 16, 255, 65535][index % 9]
        rank = [0, 5, 6, 65535][(index // 16) % 4]
        phase = [0, 1, 2, 3, 0xFFFFFFFF][(index // 64) % 5]
        if index < 384:
            phase = index // 64
        records = bytearray(rng.randbytes(10240))
        count = [0, 1, 2, 5][(index // 4) % 4]
        keys = [0, 1, 255, 256, 511]
        for player in (0, 1):
            for count_off, arr in ZONES.values():
                struct.pack_into("<I", records, player * 4012 + count_off, count)
                for j in range(count):
                    struct.pack_into(
                        "<I", records, player * 4012 + arr + 4 * j, descriptor(keys[j])
                    )
        source_key = [0, 1, 255, 256, 511, 512, 65535][(index // 9) % 7]
        cursor = [0, 1, 126, 127][(index // 11) % 4]
        packet = struct.pack("<4H", (owner << 15) | 0x29, zone, source_key, rank)
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[29], state[31] = 0, SP, STOP
        regions = [
            (base + PACKET, packet),
            (base + PHASE, struct.pack("<I", phase)),
            (base + BUSY, struct.pack("<I", 1)),
            (base + RECORDS, bytes(records)),
            (base + CURSOR, struct.pack("<I", cursor) + rng.randbytes(256)),
            (base + DATA, struct.pack("<I", base + CALLBACK) + rng.randbytes(16)),
            (SP - 128, rng.randbytes(160)),
        ]
        oracle.compare(base, index, state, regions, controlled)
        if index < 384:
            assert oracle.word(base + PHASE) == (
                phase + 1 if phase in (0, 1) else phase
            ), index
            assert oracle.word(base + BUSY) == (0 if phase == 2 else 1), index
            expected_cursor = (cursor + 1) & 127 if phase == 1 and rank >= 6 else cursor
            assert oracle.word(base + CURSOR) == expected_cursor, index
            if phase == 1 and rank >= 6:
                metadata = (records[0x1F6D + 4 * (source_key & 511)] >> 5) & 3
                expected = (
                    owner
                    | ((zone & 15) << 1)
                    | ((source_key & 511) << 5)
                    | (metadata << 14)
                )
                actual = struct.unpack("<H", oracle.read(base + RING + cursor * 2, 2))[
                    0
                ]
                assert actual == expected, (index, actual, expected)
    print(
        hex(base),
        args.cases,
        "source reorder cases passed; native helpers",
        args.native_helpers,
        flush=True,
    )
oracle.require_coverage()
