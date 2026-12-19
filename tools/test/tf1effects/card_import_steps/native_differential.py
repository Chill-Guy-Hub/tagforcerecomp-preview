"""Ten EU card-import steps against original instruction words.

Player records, request globals and a reference block are random guest memory
steered to both sides of each comparison. Imports and native callees are
controlled doubles entered at most once; registers (including HI/LO) and memory
are compared at the boundary and at exit. No original bytes are embedded here.
"""

import argparse, random, struct, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--prx", required=True)
p.add_argument("--library", required=True)
p.add_argument("--cases", type=int, default=2048)
p.add_argument("--only", type=lambda v: int(v, 0))
a = p.parse_args()
T = 0x9E6B800
TABLE, GLOBALS, RECORDS, BLOCK = 0x10C000, 0x111C00, 0x10E4EC, 0x113000
ONCE, LOCAL, REQUEST, START = 0x110454, 0x10C084, GLOBALS + 0x100, GLOBALS + 0x74
M = 0xFFFFFFFF
# (root, bytes, callee, relocated lui targets, kind)
ROOTS = [
    (0x9E727A0, 88, 0x9F678F0, {RECORDS}, "hand"),
    (0x9E7E78C, 108, 0x9F67920, {RECORDS}, "slot"),
    (0x9E9A2D4, 116, 0x9F67970, {REQUEST, RECORDS}, "gate"),
    (0x9E9A348, 116, 0x9F67950, {REQUEST, RECORDS}, "gate"),
    (0x9EDC98C, 116, 0x9F67950, {RECORDS}, "ref"),
    (0x9F635F8, 64, 0x9F67278, set(), "flag"),
    (0x9EB321C, 116, 0x9F38F00, {ONCE, LOCAL, START}, "once"),
    (0x9EB9F60, 104, 0x9F45FEC, set(), "key"),
    (0x9EC3C2C, 112, 0x9F4ABF0, {RECORDS + 0x38}, "eff"),
    (0x9EC5798, 124, 0x9F537D8, {RECORDS}, "step"),
]
SP = 0x08810000
EDGE = [0, 1, 2, 4, 5, 11, 22, 0xFFFF, 0x80000000, M]
for root, size, callee, targets, kind in ROOTS:
    if a.only and root != a.only:
        continue
    root -= T
    o = CallerOracle(a.prx, a.library, (root, size), {callee - T}, targets, native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xDD000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            table = bytearray(rng.randbytes(0x800))
            glob = bytearray(rng.randbytes(0x400))
            records = bytearray(rng.randbytes(0x3000))
            block = bytearray(rng.randbytes(0x400))
            ref = base + BLOCK + 4 * rng.randrange(8)
            if kind in ("hand", "gate"):
                state[5] = rng.choice([11, 11, rng.getrandbits(32)])
                state[6] = rng.randrange(0, 64)
                state[4] = rng.choice([0, 1, 2, 3])
                if kind == "gate":
                    glob[0x100:0x104] = (state[4] if rng.random() < 0.3 else rng.getrandbits(32)).to_bytes(4, "little")
            if kind == "slot":
                state[4] = rng.choice([0, 1, 2, 3])
                state[5] = rng.randrange(-2, 20) & M
                for player in (0, 1):
                    for slot in range(-2, 20):
                        if rng.random() < 0.4:
                            at = player * 0xFAC + 0x30 + slot * 20 + 0
                            if 0 <= at < len(records) - 4:
                                records[at:at + 2] = struct.pack("<H", (rng.getrandbits(3) << 13) | 6110)
            if kind == "ref":
                state[4] = ref
                header = (rng.choice([22, 22, rng.getrandbits(6)]) << 6) | rng.getrandbits(6)
                block[ref - base - BLOCK + 2:ref - base - BLOCK + 4] = struct.pack("<H", header)
                block[ref - base - BLOCK + 22] = (rng.choice([14, 14, rng.getrandbits(4)]) << 3) | rng.getrandbits(3)
                block[ref - base - BLOCK + 20:ref - base - BLOCK + 22] = struct.pack("<H", rng.getrandbits(16))
            if kind == "flag":
                state[4] = ref
                for i in range(0, 0x300):
                    if rng.random() < 0.5:
                        block[i] = 0
            if kind == "once":
                state[4] = rng.choice([0, 1, 2, 5, rng.getrandbits(32)])
                records[ONCE - RECORDS:ONCE - RECORDS + 4] = rng.choice([0, 0, 3]).to_bytes(4, "little")
                table[LOCAL - TABLE:LOCAL - TABLE + 4] = (state[4] if rng.random() < 0.4 else rng.getrandbits(32)).to_bytes(4, "little")
            if kind == "key":
                state[4] = ref
                state[5], state[6] = rng.getrandbits(32), rng.getrandbits(32)
            if kind == "eff":
                state[4] = ref
                state[5] = rng.choice([0, 1, 2, 3])
                state[6] = rng.randrange(-2, 20) & M
                for player in (0, 1):
                    for slot in range(-2, 20):
                        at = player * 0xFAC + 0x38 + slot * 20
                        if 0 <= at < len(records) - 4 and rng.random() < 0.3:
                            records[at:at + 2] = bytes(2)
            if kind == "step":
                state[4] = ref
                state[5] = rng.choice([0, 1, rng.getrandbits(32)])
                state[6] = rng.randrange(-2, 20) & M
                block[ref - base - BLOCK + 2] = rng.getrandbits(8)
                for player in (0, 1):
                    for slot in range(-2, 20):
                        at = player * 0xFAC + 0x30 + slot * 20
                        if 0 <= at < len(records) - 4 and rng.random() < 0.3:
                            records[at:at + 2] = bytes(2)
            regions = [(SP - 128, rng.randbytes(160)), (base + TABLE, bytes(table)),
                       (base + GLOBALS, bytes(glob)), (base + RECORDS, bytes(records)),
                       (base + BLOCK, bytes(block))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "each callee runs at most once"
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                if oracle.rng.random() < 0.5:
                    out[2] = 0
                if kind == "hand":
                    out[2] = oracle.rng.choice([22, 22, 0, 5])
                if kind == "slot":
                    out[2] = oracle.rng.choice([0, 1, 9999, 10000, 20001])
                if kind == "flag":
                    out[2] = oracle.rng.randrange(0, 0x40)
                if kind == "key":
                    byte = block[ref - base - BLOCK + 2]
                    key = (byte & 1) | (((byte >> 1) & 0x1F) << 8)
                    out[2] = oracle.rng.choice([0xFFFF, key, key | 0x10000, oracle.rng.getrandbits(32), 0xFFFF | 0x20000])
                if kind == "eff":
                    stored = struct.unpack("<H", block[ref - base - BLOCK:ref - base - BLOCK + 2])[0]
                    out[2] = oracle.rng.choice([stored, stored | 0x10000, oracle.rng.getrandbits(32)])
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "card-import comparisons PASS", flush=True)
    o.require_coverage()
