"""Ten EU request gates against original instruction words.

Request globals, the player records and a reference/table block are random guest
memory steered to both sides of each comparison; native callees are controlled
doubles entered at most once, compared (registers, HI/LO, memory) at the boundary
and at exit. No original bytes are embedded here.
"""

import argparse, random, sys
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
TABLE, LAST, GLOBALS, RECORDS, BLOCK = 0x10C000, 0x10C5A0, 0x111C00, 0x10E4EC, 0x113000
M = 0xFFFFFFFF
REQ = [GLOBALS + 0xC0, GLOBALS + 0xF0, GLOBALS + 0xCC, GLOBALS + 0xC8, GLOBALS + 0xD8]
# (root, bytes, callee, relocated lui targets, argument kind)
ROOTS = [
    (0x9E9C76C, 108, 0x9E80034, {TABLE + 0x88, *REQ}, "table"),
    (0x9E9C7D8, 108, 0x9E80034, {TABLE + 0x88, *REQ}, "table"),
    (0x9E9DBEC, 92, 0x9F38F00, {GLOBALS + 0x9C, GLOBALS + 0xA0, LAST + 0x18}, "any"),
    (0x9E9E8B4, 96, 0x9F5153C, {LAST, LAST + 0x1C}, "sum5"),
    (0x9E9F2B8, 128, 0x9F4E708, {LAST, LAST + 0x1C}, "sum5"),
    (0x9EABD00, 108, 0x9F4E708, {GLOBALS + 0x60, GLOBALS + 0x98}, "turn"),
    (0x9EABD6C, 88, 0x9F4AAF8, {GLOBALS + 0x60, GLOBALS + 0x94}, "turn11"),
    (0x9EB4514, 80, 0x9EB4368, {GLOBALS + 0xCC, GLOBALS + 0xC8}, "any"),
    (0x9EB9A90, 68, 0x9EB4778, set(), "block"),
    (0x9E87338, 112, 0x9EB4C80, {RECORDS + 0x3C}, "ref"),
]
SP = 0x08810000
EDGE = [0, 1, 2, 4, 5, 10, 11, 0xFFFF, 0x80000000, M]
for root, size, callee, targets, kind in ROOTS:
    if a.only and root != a.only:
        continue
    root -= T
    o = CallerOracle(a.prx, a.library, (root, size), {callee - T}, targets, native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xBB000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            table = bytearray(rng.randbytes(0x800))
            glob = bytearray(rng.randbytes(0x400))
            records = bytearray(rng.randbytes(0x2400))
            block = bytearray(rng.randbytes(0x200))
            if kind == "table":
                state[4] = rng.randrange(0, 32)
                for i in range(32):
                    table[0x88 + 4 * i:0x8C + 4 * i] = rng.choice([0, 1, 1, 2]).to_bytes(4, "little")
            if kind in ("sum5", "turn", "turn11"):
                state[5] = rng.randrange(-3, 6) & M
                state[6] = rng.randrange(-3, 6) & M
                if kind == "turn11":
                    state[5] = rng.randrange(-8, 12) & M
                state[4] = rng.choice([0, 1, 2])
                turn = rng.choice([0, 1, 2])
                target = {"sum5": LAST - TABLE, "turn": 0x60, "turn11": 0x60}[kind]
                if kind == "sum5":
                    last = rng.choice([state[4], rng.choice([0, 1, 2])])
                    table[0x5A0:0x5A4] = last.to_bytes(4, "little")
                    table[0x5BC:0x5C0] = rng.choice([(state[5] + state[6]) & M, rng.getrandbits(32)]).to_bytes(4, "little")
                else:
                    glob[0x60:0x64] = (state[4] if rng.random() < 0.6 else turn).to_bytes(4, "little")
                    if kind == "turn":
                        glob[0x98:0x9C] = rng.choice([(state[5] + state[6]) & M, rng.getrandbits(32)]).to_bytes(4, "little")
                    else:
                        glob[0x94:0x98] = ((state[4] ^ int.from_bytes(glob[0x60:0x64], "little")) if rng.random() < 0.6 else rng.getrandbits(32)).to_bytes(4, "little")
            if kind == "any" and root == 0x9E9DBEC - T:
                if rng.random() < 0.5:
                    table[0x5B8:0x5BC] = bytes(4)
            if kind == "any" and root == 0x9EB4514 - T:
                glob[0xCC:0xD0] = rng.choice([0, 1, 7]).to_bytes(4, "little")
                glob[0xC8:0xCC] = rng.choice([0, 1, 3]).to_bytes(4, "little")
            if kind in ("block", "ref"):
                state[4] = base + BLOCK + 4 * rng.randrange(8)
                state[5] = rng.randrange(0, 20)
                state[6] = rng.getrandbits(5) if kind == "block" else state[6]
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
                if root == 0x9E87338 - T:
                    out[2] = oracle.rng.choice([0, 1, 0x7FFFFFFF, 0x80000000, M])
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "request-gate comparisons PASS", flush=True)
    o.require_coverage()
