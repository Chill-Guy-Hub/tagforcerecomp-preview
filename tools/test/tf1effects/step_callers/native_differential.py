"""Ten EU small callers against original instruction words.

Native callees are controlled doubles: each returns zero or random registers and
is compared (registers, HI/LO and memory) at every call boundary and at exit.
Player records, a flag byte and a target reference are random guest memory.
No original bytes are embedded here.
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
a = p.parse_args()
RECORDS, FLAG, REF = 0x10E4EC, 0x10D0BC, 0x10C000
M = 0xFFFFFFFF
T = 0x9E6B800
# (root, bytes, callees, relocated lui targets)
ROOTS = [
    (0x9E6EB64, 48, [0x9F4E574, 0x9F4E708], set()),
    (0x9E6FA0C, 32, [0x9EB2F2C], set()),
    (0x9E7E7F8, 52, [0x9F4ABF0, 0x9F24428], set()),
    (0x9E7E82C, 56, [0x9EABC4C], {RECORDS}),
    (0x9E93AD4, 40, [0x9E91FE8], {FLAG}),
    (0x9E9C67C, 44, [0x9F243C8], set()),
    (0x9E9CDF8, 40, [0x9ED12E0], set()),
    (0x9EB3ECC, 48, [0x9E8E568, 0x9EB3E88], set()),
    (0x9ED91D4, 60, [], set()),
    (0x9F11448, 44, [0x9ED5AB0], set()),
]
SP = 0x08810000
EDGE = [0, 1, 4, 5, 6, 31, 0xFFFF, 0x80000000, M]
for root, size, callees, targets in ROOTS:
    root -= T
    callees = {c - T for c in callees}
    o = CallerOracle(a.prx, a.library, (root, size), callees, targets, native={},
                     literal_lui={(0x315F8, 1): 0x8000, (0x315F8, 3): 0x50},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xDD000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            if root == 0x9E7E82C - T:
                state[5] &= 31  # the slot index is used unchecked by the original
            records = bytearray(rng.randbytes(0x2000))
            far = bytearray(rng.randbytes(0x200))
            if rng.random() < 0.5:
                far[FLAG - 0x10D000] = 0
            refs = bytearray(rng.randbytes(0x100))
            ref = base + REF + 4 * rng.randrange(8)
            if root == 0x9ED91D4 - T:
                state[4] = ref
                kind = rng.choice([15, 15, rng.getrandbits(6)])
                struct.pack_into("<H", refs, ref - base - REF + 2, (rng.getrandbits(16) & ~0xFC0) | (kind << 6))
            regions = [(SP - 128, rng.randbytes(160)), (base + RECORDS, bytes(records)),
                       (base + 0x10D000, bytes(far)), (base + REF, bytes(refs))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "each callee runs at most once"
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                if oracle.rng.random() < 0.5:
                    out[2] = 0
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "step-caller comparisons PASS", flush=True)
    o.require_coverage()
