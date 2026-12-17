"""Full EU physical-key locator, including native exit scratch state and memory.

Counts0..5 are bounded allocated fixtures, not a proof of arbitrary corrupt
count safety. No callees are modeled: the whole leaf executes as original MIPS.
"""

from pathlib import Path
import argparse
import random
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_MIPS_REG_V0

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
args = parser.parse_args()
RECORDS, BATTLE, STRIDE = 0x10E4EC, 0x10C5A0, 4012
ZONES = [(0x14, 0x710), (0x1C, 0xA80), (0x10, 0x3A0), (0x18, 0x620), (0xC, 0x120)]
oracle = CallerOracle(
    args.prx,
    args.library,
    (0xDEA14, 912),
    set(),
    {RECORDS, BATTLE, BATTLE + 4, BATTLE + 28, BATTLE + 32},
    # Annulled branch slots select each second battle owner/position load.
    relocation_pairs={(0xDEA14, 203): [207], (0xDEA14, 209): [213]},
    # FFFF0000 is the native battle-coordinate tag, not a relocated address.
    literal_lui={(0xDEA14, 219): 65535},
)


def descriptor(card, key, noise=0):
    return (
        (noise & ~(8191 | (1 << 13) | (255 << 22)))
        | (card & 8191)
        | ((key & 1) << 13)
        | (((key >> 1) & 255) << 22)
    )


def store(buffer, offset, value):
    struct.pack_into("<I", buffer, offset, value & 0xFFFFFFFF)


def unexpected(*args):
    raise AssertionError("The locator is a leaf; no call boundary expected")


rng = random.Random(0xDEA14)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        records = bytearray(rng.randbytes(0x2000))
        battle = bytearray(rng.randbytes(236))
        key = [0, 1, 258, 511, 512, 0x80000000, 0xFFFFFFFF][(index // 14) % 7]
        for owner in range(2):
            at = owner * STRIDE
            for slot in range(11):
                store(
                    records,
                    at + 48 + slot * 20,
                    descriptor(
                        0 if rng.randrange(3) == 0 else rng.randrange(1, 8192),
                        rng.randrange(512),
                        rng.getrandbits(32),
                    ),
                )
            for count, entries in ZONES:
                store(records, at + count, rng.randrange(6))
                for j in range(5):
                    store(
                        records,
                        at + entries + j * 4,
                        descriptor(
                            rng.randrange(8192), rng.randrange(512), rng.getrandbits(32)
                        ),
                    )
        for snapshot in range(2):
            store(
                battle,
                196 + snapshot * 20,
                descriptor(
                    rng.randrange(8192), rng.randrange(512), rng.getrandbits(32)
                ),
            )
        target = index % 14
        owner = target & 1
        if key < 512:
            if target < 2:
                store(
                    records,
                    owner * STRIDE + 48 + ((index // 2) % 11) * 20,
                    descriptor(4348, key),
                )
            elif target < 12:
                count, entries = ZONES[(target - 2) // 2]
                j = (index // 14) % 5
                store(records, owner * STRIDE + count, j + 1)
                store(
                    records,
                    owner * STRIDE + entries + j * 4,
                    descriptor(index % 8192, key),
                )
            else:
                store(battle, 196 + owner * 20, descriptor(0, key))
        if index < 6:
            records = bytearray(0x2000)
            battle = bytearray(236)
            if index < 2:
                key = 0
                store(battle, 0, 0xABCDEF01)
                store(battle, 4, 0xFFFFFFFF)
                store(battle, 28, 0x12345678)
                store(battle, 32, 0x80000003)
                if index == 1:
                    store(battle, 196, descriptor(0, 1))
            else:
                key = 511
                if index == 2:  # Other-owner GY precedes the first owner's Hand.
                    store(records, 0xC, 1)
                    store(records, 0x120, descriptor(0, key))
                    store(records, STRIDE + 0x14, 1)
                    store(records, STRIDE + 0x710, descriptor(0, key))
                elif index == 3:  # Per-owner Extra precedes the next owner's GY.
                    store(records, 0x18, 1)
                    store(records, 0x620, descriptor(0, key))
                    store(records, STRIDE + 0x14, 1)
                    store(records, STRIDE + 0x710, descriptor(0, key))
                elif index == 4:
                    store(records, STRIDE + 48 + 10 * 20, descriptor(4348, key))
                    store(records, 0x14, 1)
                    store(records, 0x710, descriptor(0, key))
                else:
                    store(records, 48, descriptor(0, key))
                    store(records, 0x14, 1)
                    store(records, 0x710, descriptor(0, key))
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[4], state[29], state[31] = 0, key, 0x08810000, STOP
        regions = [
            (base + RECORDS, bytes(records)),
            (base + BATTLE, bytes(battle)),
            (0x0880FFC0, rng.randbytes(96)),
        ]
        oracle.compare(base, index, state, regions, unexpected)
        # Independent expected counterexamples, in addition to the instruction oracle.
        expected = [0xFFFF7801, 0xFFFF03FF, 0xE01, 0xC00, 0xA01, 0xE00]
        if index < 6:
            # The common helper compares every result register before this point;
            # use its last original run's saved result for specification assertions.
            assert oracle.cpu.reg_read(UC_MIPS_REG_V0) == expected[index]
    print(hex(base), args.cases, "complete physical-key leaf cases passed", flush=True)
oracle.require_coverage()
