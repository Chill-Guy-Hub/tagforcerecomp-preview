"""EU resolver setup caller; optional real native setup-key dependency graph."""

from pathlib import Path
import argparse
import random
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
parser.add_argument("--native-keys", action="store_true")
args = parser.parse_args()
CLASSIFY, CATEGORY, WRITE, ADD = 0xFC0F0, 0xFC108, 0x48574, 0x48688
CONTEXT, SP = 0x08801018, 0x08810000
native = {0x48508: 108, WRITE: 204, ADD: 60} if args.native_keys else {}
# Exact catalog sizes: read 108 bytes, write 204 bytes, add 60 bytes.
external = (
    {CLASSIFY, CATEGORY} if args.native_keys else {CLASSIFY, CATEGORY, WRITE, ADD}
)
oracle = CallerOracle(
    args.prx,
    args.library,
    (0x486FC, 488),
    external,
    {0x10C084, 0x111C60, 0x10C2AC, 0x10C380},
    native,
)


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    result = x.rng.getrandbits(32)
    if off == CLASSIFY:
        result = (
            [23, 22, 0, 0xFFFFFFFF][index % 4]
            if not n
            else [22, 23, 0, 0x80000000][(index // 4) % 4]
        )
    elif off == CATEGORY:
        result = [1, 5, 0, 0xFFFFFFFF][(index // 19) % 4]
    elif off == WRITE:
        assert state[4] in (57, 58) and state[5] == 1
        address = x.base + 0x10C380
        x.store_word(address, x.word(address) | (1 << (state[4] - 54)))
    elif off == ADD:
        assert state[4] in (31, 32, 33, 34) and state[5] == 1
        address = x.base + 0x10C2AC + state[4] * 4
        x.store_word(address, x.word(address) + 1)
    # All external boundaries may change later reads. Keep their guest regions
    # allocated, while varying full-word globals and every context decision.
    if index & 128:
        card = 4804 if index & 32 else 4348
        owner = (index >> 2) & 1
        code = (index // 64) % 64
        group = (index // 7) % 4
        packed = (code << 6) | owner | (group << 12)
        x.write(CONTEXT, struct.pack("<HH", card, packed))
        x.write(CONTEXT + 21, bytes([((index >> 3) & 1) << 1]))
        x.write(CONTEXT - 22, bytes([(index >> 4) & 1]))
        x.store_word(x.base + 0x10C084, (index >> 7) & 1)
        x.store_word(x.base + 0x111C60, (index >> 8) & 1)
    for j in range(2, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x486FC)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        context = bytearray(rng.randbytes(48))
        owner = (index >> 2) & 1
        flip = (index >> 3) & 1
        code = (index // 64) % 64
        group = (index // 11) % 4
        card = 4804 if index & 32 else 4348
        struct.pack_into(
            "<HH", context, 24, card, (code << 6) | owner | (group << 12) | (flip << 14)
        )
        context[2] = (index >> 4) & 1
        context[45] = ((index >> 5) & 1) << 1
        data = bytearray(rng.randbytes(0x400))
        for key in range(31, 35):
            struct.pack_into(
                "<I",
                data,
                0x2AC + key * 4,
                [0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF][(index // (key - 30)) % 5],
            )
        source_side = (owner ^ flip) if index % 5 else (owner ^ flip) ^ 1
        turn = owner ^ ((index >> 6) & 1)
        struct.pack_into("<I", data, 0x84, source_side)
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[4], state[5], state[29], state[31] = (
            0,
            CONTEXT,
            [0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF][(index // 5) % 5],
            SP,
            STOP,
        )
        regions = [
            (base + 0x10C000, bytes(data)),
            (base + 0x111C60, struct.pack("<I", turn)),
            (CONTEXT - 24, bytes(context)),
            (SP - 64, rng.randbytes(96)),
        ]
        oracle.compare(base, index, state, regions, controlled)
    print(
        hex(base),
        args.cases,
        "resolver caller cases passed; native keys",
        args.native_keys,
        flush=True,
    )
oracle.require_coverage()
