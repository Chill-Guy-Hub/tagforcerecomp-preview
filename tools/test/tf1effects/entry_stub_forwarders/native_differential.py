"""Primary entry stubs of 10 EU functions against original instruction words.

Only the primary (first) stub of each root is compared: the root size ends at the
first secondary entry. The shared step each stub jumps to is a controlled double
that is entered exactly once; registers (including HI/LO) are compared at that
boundary and at exit. No original bytes are embedded here.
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
# (root, primary-stub bytes, shared step)
ROOTS = [
    (0x9EA7340, 8, 0x9EA6850),
    (0x9EA78C4, 8, 0x9EA772C),
    (0x9EA79F4, 8, 0x9EA78D4),
    (0x9EA7B24, 8, 0x9EA7A04),
    (0x9EA7B94, 8, 0x9EA7A04),
    (0x9EA82A4, 8, 0x9EA6D54),
    (0x9EA84C8, 8, 0x9EA6C0C),
    (0x9EA8B80, 12, 0x9EA8A90),
    (0x9EAA910, 8, 0x9EAA640),
    (0x9EAAA28, 8, 0x9EAA508),
]
SP = 0x08810000
EDGE = [0, 1, 2, 3, 0xFFFF, 0x80000000, 0xFFFFFFFF]
for root, size, callee in ROOTS:
    root -= T
    o = CallerOracle(a.prx, a.library, (root, size), {callee - T}, set(), native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xFF000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:12] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(8)]
            regions = [(SP - 128, rng.randbytes(160))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "each callee runs at most once"
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "entry-stub comparisons PASS", flush=True)
    o.require_coverage()
