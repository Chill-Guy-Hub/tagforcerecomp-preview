"""Three EU small steps against original instruction words.

Native callees are controlled doubles: each is called exactly once, receives the
checked registers and returns random registers; registers (including HI/LO) and
memory are compared at the callee boundary and at exit. The statistics double
also writes random bytes into its output buffer. No original bytes are embedded.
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
a = p.parse_args()
T = 0x9E6B800
GLOBALS = 0x10CE00  # module-relative page holding the optional pointer at +0x6C
# (root, bytes, callee)
ROOTS = [(0x9E7E864, 40, 0x9F56DA8), (0x9F178E4, 60, 0x9F17138), (0x9EB1380, 64, 0x9F62D88)]
SP = 0x08810000
EDGE = [0, 1, 4, 5, 15, 16, 0xFFFF, 0x10000, 0x80000000, 0xFFFFFFFF]
for root, size, callee in ROOTS:
    root -= T
    o = CallerOracle(a.prx, a.library, (root, size), {callee - T}, {0x10CE6C} if root == 0x9F178E4 - T else set(), native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xEE000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:12] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(8)]
            far = bytearray(rng.randbytes(0x200))
            if root == 0x9F178E4 - T and rng.random() < 0.5:
                far[0x6C:0x70] = bytes(4)
            regions = [(SP - 128, rng.randbytes(160)), (base + GLOBALS, bytes(far))]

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
    print(hex(root), a.cases * 2, "closing-step comparisons PASS", flush=True)
    o.require_coverage()
