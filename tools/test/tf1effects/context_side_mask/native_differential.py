"""Whole EU context-side mask against original MIPS; optional native decoder.

The controlled decoder additionally exercises raw returned owner bytes. Native
mode uses original inline/overflow-ring decoding and its real owner0/1 outputs.
"""

from pathlib import Path
import argparse, random, struct, sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
parser.add_argument("--native-decoder", action="store_true")
args = parser.parse_args()
ROOT, DECODE, QUERY = 0xDDB88, 0xA30AC, 0xFC150
CONTEXT, SP, RING = 0x08801000, 0x08810000, 0x10CE78
# Fixtures list every compared original ID, plus exact/unmasked miss cases.
CARDS = [
    6410,
    5766,
    6524,
    6271,
    5428,
    6825,
    6042,
    5449,
    5207,
    5202,
    5196,
    5193,
    4923,
    4794,
    6805,
    6033,
    5522,
    5519,
    5141,
    4774,
    6661,
    6577,
    6542,
    6492,
    5907,
    5757,
    5673,
    5649,
    5648,
    5189,
    5118,
    4842,
    6544,
    5371,
    5360,
    5430,
    4965,
    6644,
    5629,
    5606,
    5351,
    5256,
    5181,
    4985,
    6811,
    6763,
    6756,
    6745,
    6744,
    6722,
    6674,
    6659,
    6615,
    6521,
    6516,
    6515,
    6513,
    6511,
    6481,
    6468,
    6456,
    6439,
    6431,
    6348,
    6308,
    6293,
    6273,
    6272,
    6266,
    6244,
    6213,
    6205,
    6176,
    6135,
    6129,
    6071,
    6050,
    6037,
    6028,
    6026,
    6024,
    5993,
    5957,
    5908,
    5880,
    5845,
    5820,
    5800,
    5796,
    5775,
    5732,
    5711,
    5706,
    5688,
    5681,
    5680,
    5654,
    5515,
    5494,
    5485,
    5482,
    5367,
    5366,
    5359,
    5354,
    5330,
    5313,
    5287,
    5259,
    5190,
    5109,
    5002,
    4989,
    4966,
    4953,
    4756,
    4434,
    4408,
    4205,
    4108,
    4348,
    0,
    65535,
    6544 | 8192,
]
oracle = CallerOracle(
    args.prx,
    args.library,
    (ROOT, 1804),
    {QUERY} if args.native_decoder else {DECODE, QUERY},
    {0x10C9E0},
    {DECODE: 108} if args.native_decoder else {},
)


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    if off == DECODE:
        assert state[4] == CONTEXT and state[5] == n
        result = [0, 1, 2, 255][(index + n) % 4] | (
            [14, 13, 0, 255][(index // 7 + n) % 4] << 8
        )
        result |= x.rng.getrandbits(16) << 16
    else:
        assert off == QUERY
        result = [0, 1, 0xFFFFFFFF, 0x80000000][(index // len(CARDS)) % 4]
    if index >= 2048 and index & 256 and off == DECODE:
        # The changed card and count apply to later reads; stop/repeat decisions are
        # not based on a snapshot. All backing storage remains allocated.
        x.write(CONTEXT, struct.pack("<H", CARDS[(index + n * 7) % len(CARDS)]))
        x.write(CONTEXT + 2, bytes([(index + n) & 1, ((index + n) % 4) << 4]))
        x.write(CONTEXT + 6, bytes([n + 1 if index & 32 else 7]))
    for j in range(1, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x09F49388)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        card = CARDS[index % len(CARDS)]
        group = (index // len(CARDS)) % 4
        context = bytearray(rng.randbytes(24))
        struct.pack_into("<H", context, 0, card)
        context[2] = (index // 17) & 1
        context[3] = group << 4
        context[6] = [0, 1, 5, 6, 7][(index // 11) % 5]
        if index % 1024 == 1023:
            context[6] = 255
        for j in range(5):
            struct.pack_into(
                "<H",
                context,
                8 + j * 2,
                ((14 if (index + j) % 3 else 13) << 1) | ((index + j) & 1),
            )
        if card == 5766:
            struct.pack_into("<H", context, 12, [0, 2, 0x102, 65535][group])
        struct.pack_into("<H", context, 18, index & 127)
        context[21] = (index // len(CARDS) // 4) & 255
        ring = bytearray(rng.randbytes(256))
        for j in range(128):
            struct.pack_into(
                "<H",
                ring,
                j * 2,
                ((14 if (index + j) % 3 else 13) << 1) | ((index + j) & 1),
            )
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[4], state[29], state[31] = 0, CONTEXT, SP, STOP
        oracle.compare(
            base,
            index,
            state,
            [
                (CONTEXT, bytes(context)),
                (base + RING, bytes(ring)),
                (SP - 64, rng.randbytes(96)),
            ],
            controlled,
        )
        if index < 2048 and card in (
            6544,
            6644,
            6811,
            6805,
            4842,
            4348,
            0,
            65535,
            6544 | 8192,
        ):
            from unicorn.mips_const import UC_MIPS_REG_V0

            accumulated = 0
            for ordinal in range(context[6]):
                if args.native_decoder:
                    packed = (
                        context[8 + ordinal * 2]
                        if ordinal < 5
                        else ring[((index & 127) + ordinal - 5) % 128 * 2]
                    )
                    target_owner, zone = packed & 1, (packed >> 1) & 15
                else:
                    target_owner = [0, 1, 2, 255][(index + ordinal) % 4]
                    zone = [14, 13, 0, 255][(index // 7 + ordinal) % 4]
                if zone == 14:
                    accumulated |= 1 if target_owner == (context[2] & 1) else 2
            expected = {6544: 3, 6644: 2, 6811: 1, 6805: 0}.get(card, accumulated)
            assert oracle.cpu.reg_read(UC_MIPS_REG_V0) == expected, (
                index,
                card,
                expected,
            )

    print(
        hex(base),
        args.cases,
        "context-mask cases passed; native decoder",
        args.native_decoder,
        flush=True,
    )
oracle.require_coverage()
