"""Ten EU reference gates against original instruction words.

Player records, request globals and a reference/table block are random guest
memory steered to both sides of each comparison; native callees are controlled
doubles entered at most once, compared (registers, HI/LO, memory) at the boundary
and at exit. No original bytes are embedded here.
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
GLOBALS, RECORDS, BLOCK = 0x111C00, 0x10E4EC, 0x113000
M = 0xFFFFFFFF
ID_LISTS = [6575, 6407, 5354, 6540, 5729, 5727, 5617, 5379, 100, 0]
# (root, bytes, callee, relocated lui targets, kind)
ROOTS = [
    (0x9E9B5D4, 108, 0x9F2DD6C, {GLOBALS + 0xE0, GLOBALS + 0xE4, GLOBALS + 0xDC, GLOBALS + 0xC8}, "run"),
    (0x9EBD3B0, 120, 0x9F4E708, {GLOBALS + 0x60, RECORDS + 0x38}, "query"),
    (0x9EC763C, 120, None, set(), "tier"),
    (0x9EC99F8, 100, None, {RECORDS}, "occupied"),
    (0x9ECAA10, 108, 0x9EC7CD8, set(), "gate"),
    (0x9ECD70C, 104, 0x9EBCB40, set(), "table"),
    (0x9ED7018, 100, 0x9ED2DF0, set(), "count"),
    (0x9ED7EC4, 104, 0x9ED2FA4, {RECORDS + 0xC}, "hand"),
    (0x9ED805C, 100, 0x9F4DD80, {GLOBALS + 0x6C}, "phase"),
    (0x9EDAEF0, 108, 0x9F4DA90, {RECORDS + 0xC}, "sum"),
]
SP = 0x08810000
EDGE = [0, 1, 2, 4, 5, 8, 9, 35, 0xFFFF, 0x80000000, M]
for root, size, callee, targets, kind in ROOTS:
    if a.only and root != a.only:
        continue
    root -= T
    o = CallerOracle(a.prx, a.library, (root, size), {callee - T} if callee else set(), targets,
                     native={}, cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xEE000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            glob = bytearray(rng.randbytes(0x400))
            records = bytearray(rng.randbytes(0x2400))
            block = bytearray(rng.randbytes(0x200))
            ref = base + BLOCK + 4 * rng.randrange(8)
            at = ref - base - BLOCK
            if kind == "run":
                state[4] = rng.choice([8, 9, 8 | 0x10000, 9 | 0x30000, rng.getrandbits(32)])
            if kind in ("tier", "gate", "occupied", "count", "hand", "phase", "sum", "query"):
                header = rng.getrandbits(16)
                header = (header & ~0xFC0) | (rng.choice([5, 35, 22, rng.getrandbits(6)]) << 6)
                header = (header & ~0x3000) | (rng.choice([0, 1, 1, 2, 3]) << 12)
                block[at:at + 2] = struct.pack("<H", rng.choice(ID_LISTS) if rng.random() < 0.7 else rng.getrandbits(16))
                block[at + 2:at + 4] = struct.pack("<H", header)
                if kind in ("tier", "gate", "occupied", "count", "hand", "phase", "sum"):
                    state[4] = ref
            if kind == "query":
                state[5] = rng.choice([0, 1, 2, 3])
                state[6] = rng.randrange(-2, 20) & M
                glob[0x60:0x64] = rng.choice([0, 1]).to_bytes(4, "little")
                for player in (0, 1):
                    for slot in range(-2, 20):
                        pos = player * 0xFAC + 0x38 + slot * 20
                        if 0 <= pos < len(records) - 4 and rng.random() < 0.4:
                            records[pos:pos + 2] = bytes(2)
            if kind == "occupied":
                state[5] = rng.choice([0, 1, rng.getrandbits(32)])
                if rng.random() < 0.6:
                    state[5] = block[at + 2] & 1
                state[6] = rng.randrange(-2, 8) & M
                for player in (0, 1):
                    for slot in range(-2, 8):
                        pos = player * 0xFAC + 0x30 + slot * 20
                        if 0 <= pos < len(records) - 4 and rng.random() < 0.4:
                            records[pos:pos + 2] = bytes(2)
            if kind in ("hand", "sum"):
                for player in (0, 1):
                    records[player * 0xFAC + 0xC:player * 0xFAC + 0x10] = rng.choice([0, 0, 1, 3, 0x7FFFFFFF, M]).to_bytes(4, "little")
            if kind == "phase":
                glob[0x6C:0x70] = rng.choice([2, 2, 1, 5]).to_bytes(4, "little")
            if kind == "table":
                state[4] = ref
                state[5] = rng.randrange(0, 20)
                state[6] = rng.getrandbits(5)
            if kind == "count":
                block[at + 4:at + 6] = struct.pack("<H", rng.getrandbits(16))
            regions = [(SP - 128, rng.randbytes(160)), (base + GLOBALS, bytes(glob)),
                       (base + RECORDS, bytes(records)), (base + BLOCK, bytes(block))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "each callee runs at most once"
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                if oracle.rng.random() < 0.5:
                    out[2] = 0
                if kind in ("hand", "phase", "sum"):
                    out[2] = oracle.rng.choice([0, 1, 2, M, 0x80000000, 0x7FFFFFFF])
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "reference-gate comparisons PASS", flush=True)
    o.require_coverage()
