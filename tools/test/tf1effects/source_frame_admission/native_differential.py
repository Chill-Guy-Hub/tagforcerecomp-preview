"""Whole EU source-frame admission: all registers, call boundaries and memory.

The fixture reads the user's exact EU PRX locally; no game code is embedded.
Optional native registration gate retains its real null/+4-pointer semantics,
with the registration lookup and imported category query controlled explicitly.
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
parser.add_argument("--native-gate", action="store_true")
args = parser.parse_args()
ROOT, GATE, LOOKUP, CATEGORY = 0x65BF0, 0x49808, 0x48D74, 0xFC108
CONTEXT, SP, REGISTRATION = 0x08801000, 0x08810000, 0x08802000
RECORDS, STRIDE = 0x10E4EC, 4012
FIRST = [
    5740,
    6515,
    6134,
    5951,
    5904,
    4818,
    5099,
    4830,
    5396,
    4657,
    4664,
    4078,
    6355,
    6219,
    6159,
    5794,
    5298,
    5170,
    4675,
    4355,
    5104,
]
FINAL = [6616, 4658, 6063, 5614, 5389, 5231]
CARDS = FIRST + FINAL + [6409, 0, 8191, 65535, 4348]
CATEGORIES = [0, 2, 3, 4, 0xFFFFFFFF, 0x80000000]
oracle = CallerOracle(
    args.prx,
    args.library,
    (ROOT, 756),
    {LOOKUP, CATEGORY} if args.native_gate else {GATE, CATEGORY},
    {RECORDS},
    {GATE: 52} if args.native_gate else {},
)


def packed_descriptor(key):
    return ((key & 1) << 13) | (((key >> 1) & 255) << 22)


def parameters(index):
    # First 384 cases form explicit card/group/category sweeps without mutations.
    if index < 128:
        return CARDS[index % 32], (index // 32) % 4, 4, 0, 0, True
    if index < 256:
        return CARDS[index % 32], (index // 32) % 4, 0, 2, 2, True
    if index < 384:
        return CARDS[index % 32], (index // 32) % 4, 4, 2, 3, True
    rng = random.Random(0x65BF0 + index)
    return (
        rng.choice(CARDS),
        rng.randrange(4),
        rng.choice([0, 2, 4, 6]),
        rng.choice(CATEGORIES),
        rng.choice(CATEGORIES),
        index % 7 != 0,
    )


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    card, group, flags, first, final, exists = parameters(index)
    if off == CATEGORY:
        result = first if not n and flags & 4 else final
    elif off == LOOKUP:
        result = REGISTRATION if exists else 0
    else:
        assert off == GATE
        result = [1, 0xFFFFFFFF, 0x80000000][index % 3] if exists else 0
    # Deterministic writes independently vary flags, card, group, position and
    # signature between queries, including newly setting the early reject bit.
    if index >= 384 and index & 128:
        fresh_card = CARDS[(index // 3 + n * 7) % len(CARDS)]
        x.write(CONTEXT, struct.pack("<H", fresh_card))
        x.write(
            CONTEXT + 2, bytes([(index + n * 11) & 255, ((group + n + 1) % 4) << 4])
        )
        signature = (index * 7 + n) & 511
        x.write(CONTEXT + 4, struct.pack("<H", (signature << 6) | 6))
    for j in range(1, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x09ED13F0)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        card, group, flags, first, final, exists = parameters(index)
        context = bytearray(rng.randbytes(24))
        struct.pack_into("<H", context, 0, card)
        source = (index * 37) & 255
        context[2], context[3] = source, group << 4 | (index & 15)
        key = [0, 1, 255, 256, 511][index % 5]
        struct.pack_into("<H", context, 4, (key << 6) | flags | (index & 0x20))
        records = bytearray(rng.randbytes(8192))
        address = (source & 1) * STRIDE + 48 + ((source >> 1) & 31) * 20
        field_key = key if index & 1 else key ^ 256
        # All field descriptors have ID zero. Native compares key regardless.
        struct.pack_into("<I", records, address, packed_descriptor(field_key))
        registration = bytearray(rng.randbytes(24))
        struct.pack_into(
            "<I", registration, 4, 0 if index >= 384 and index % 11 == 0 else 0x80000000
        )
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[4], state[29], state[31] = 0, CONTEXT, SP, STOP
        regions = [
            (CONTEXT, bytes(context)),
            (REGISTRATION, bytes(registration)),
            (base + RECORDS, bytes(records)),
            (SP - 64, rng.randbytes(96)),
        ]
        oracle.compare(base, index, state, regions, controlled)
        if index < 384:
            first_allowed = not flags & 4 or (
                (group == 0 or card == 6409)
                if first in (2, 3)
                else card in FIRST and group == 0
            )
            admitted = first_allowed and (
                final not in (2, 3, 4)
                or card in FINAL
                or group == 2
                or field_key == key
            )
            assert oracle.cpu.reg_read(UC_MIPS_REG_V0) == int(admitted), (
                index,
                admitted,
            )
            queries = 1 if flags & 4 else 0
            if first_allowed:
                queries += 1
            assert oracle.counts.get(CATEGORY, 0) == queries, (
                index,
                queries,
                oracle.counts,
            )
    print(
        hex(base),
        args.cases,
        "source admission cases passed; native gate",
        args.native_gate,
        flush=True,
    )
oracle.require_coverage()
