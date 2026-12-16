"""Whole EU action constructor, including EXT, aliasing and native-locator mode.

Only the documented caller is replaced. Slot/card queries and submission are
controlled; optional original locator code executes as a real dependency.
"""

from pathlib import Path
import argparse, random, struct, sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
parser.add_argument("--native-locator", action="store_true")
args = parser.parse_args()
SLOT, CARD, LOCATE, SUBMIT = 0xE2D00, 0xE0F04, 0xDEA14, 0x213DC
ACTION, RECORDS, BATTLE, STRIDE = 0x10D0A4, 0x10E4EC, 0x10C5A0, 4012
SP, SOURCE = 0x08810000, 0x08801000
ZONE_DATA = [(0x14, 0x710), (0x1C, 0xA80), (0x10, 0x3A0), (0x18, 0x620), (0xC, 0x120)]
native = {LOCATE: 912} if args.native_locator else {}
external = {SLOT, CARD, SUBMIT} if args.native_locator else {SLOT, CARD, LOCATE, SUBMIT}
oracle = CallerOracle(
    args.prx,
    args.library,
    (0x219D8, 524),
    external,
    {
        ACTION,
        ACTION + 2,
        ACTION + 4,
        ACTION + 6,
        ACTION + 8,
        ACTION + 9,
        ACTION + 23,
        RECORDS,
        BATTLE,
        BATTLE + 4,
        BATTLE + 28,
        BATTLE + 32,
    },
    native,
    relocation_pairs={(LOCATE, 203): [207], (LOCATE, 209): [213]},
    literal_lui={(0x219D8, 66): 0xFF80, (0x219D8, 84): 0xFFFF, (LOCATE, 219): 0xFFFF},
    cpu_model=UC_CPU_MIPS32_24KF,
)


def descriptor(card, key):
    return (card & 8191) | ((key & 1) << 13) | (((key >> 1) & 255) << 22)


def slot_for(index):
    return [0xFFFFFFFF, 0x80000000, 0, 4, 15, 16, 0x7FFFFFFF][index % 7]


def controlled(x, off, state):
    index = x.index
    result = x.rng.getrandbits(32)
    if off == SLOT:
        result = slot_for(index)
        if result < 0x80000000 and index & 32:
            x.write(x.base + ACTION, x.rng.randbytes(28))
    elif off == CARD:
        assert state[4] == 4957
        result = [0, 1, 2, 0xFFFFFFFF][(index // 7) % 4]
        if index & 64:
            x.write(x.base + ACTION, x.rng.randbytes(28))
            x.write(
                state[19],
                struct.pack(
                    "<I",
                    descriptor(
                        [0, 4348, 8191][(index // 11) % 3],
                        [0, 1, 258, 511][(index // 13) % 4],
                    ),
                ),
            )
    elif off == LOCATE:
        assert state[4] <= 511
        result = [0xE00, 0xE01, 0x12340E01, 0xD00, 0x1000, 0xFFFF0000, 0xFFFF0E01][
            (index // 11) % 7
        ]
    elif off == SUBMIT:
        x.write(x.base + ACTION + 24, x.rng.randbytes(4))
        result = [0, 1, 0xFFFFFFFF, 0x80000000, x.rng.getrandbits(32)][
            (index // 13) % 5
        ]
    for j in range(2, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x219D8)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        key = [0, 1, 258, 511][(index // 11) % 4]
        records = bytearray(rng.randbytes(0x2000))
        battle = bytearray(236)
        for owner in range(2):
            for slot in range(11):
                struct.pack_into("<I", records, owner * STRIDE + 48 + 20 * slot, 0)
            for count, entries in ZONE_DATA:
                struct.pack_into("<I", records, owner * STRIDE + count, 0)
        place = (index // 17) % 8
        owner = (index // 19) & 1
        if place < 5:
            count, entries = ZONE_DATA[place]
            struct.pack_into("<I", records, owner * STRIDE + count, 1)
            struct.pack_into(
                "<I", records, owner * STRIDE + entries, descriptor(4348, key)
            )
        elif place == 5:
            struct.pack_into(
                "<I", records, owner * STRIDE + 48 + 20 * 4, descriptor(4348, key)
            )
        elif place == 6:
            struct.pack_into("<I", battle, 196, descriptor(0, key))
            struct.pack_into("<I", battle, 28, 14)
        action = rng.randbytes(64)
        source = struct.pack(
            "<I", descriptor([0, 4348, 8191][(index // 23) % 3], key)
        ) + rng.randbytes(28)
        state = [rng.getrandbits(32) for _ in range(34)]
        boundary = [0, 1, 3, 4, 0xFFFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
        state[0], state[29], state[31] = 0, SP, STOP
        state[4] = boundary[(index // 5) % 8]
        state[6] = boundary[(index // 7) % 8]
        state[7] = boundary[(index // 11) % 8]
        state[8] = boundary[(index // 13) % 8]
        choices = [
            SOURCE,
            base + ACTION,
            base + ACTION + 2,
            base + ACTION + 4,
            base + ACTION + 6,
            base + ACTION + 8,
            base + ACTION + 20,
            base + ACTION + 24,
            SP - 28,
        ]
        state[5] = choices[(index // 7) % len(choices)]
        if slot_for(index) >= 0x80000000 and index & 16:
            state[5] = 0 if index & 8 else 0xFFFFFFFF
        regions = [
            (base + ACTION - 16, action),
            (SOURCE, source),
            (base + RECORDS, bytes(records)),
            (base + BATTLE, bytes(battle)),
            (SP - 64, rng.randbytes(128)),
        ]
        oracle.compare(base, index, state, regions, controlled)
        if slot_for(index) >= 0x80000000:
            assert oracle.read(base + ACTION - 16, 64) == action
            assert not any(t[0] in (CARD, LOCATE, SUBMIT) for t in oracle.trace)
        else:
            assert sum(t[0] == SUBMIT for t in oracle.trace) == 1
    print(
        hex(base),
        args.cases,
        "complete constructor cases passed; native locator",
        args.native_locator,
        flush=True,
    )
oracle.require_coverage()
