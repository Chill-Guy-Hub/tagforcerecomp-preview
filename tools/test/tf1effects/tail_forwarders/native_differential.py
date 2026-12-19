"""Ten EU tail forwarders against original instruction words.

Only the callee boundary is controlled: it checks the eight argument registers
it is given and returns random registers. No original bytes are embedded here.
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
M = 0xFFFFFFFF


def same(s):
    return list(s[4:12])


def with5(value):
    return lambda s: [s[4], value, *s[6:12]]


# (root, bytes, callee, expected r4..r11)
ROOTS = [
    (0x9E7E5C0, 8, 0x9F5A224, same),
    (0x9EAA77C, 8, 0x9EAA640, with5(5119)),
    (0x9EAE3CC, 8, 0x9EAD110, with5(0)),
    (0x9EB49C8, 8, 0x9EB49D0, lambda s: [s[4], s[5], M, *s[7:12]]),
    (0x9F2B990, 24, 0x9F2B0E0, lambda s: [s[4], 11, s[5], s[6], s[7], s[9], s[10], s[11]]),
    (0x9F2BCEC, 24, 0x9F2CCB4, lambda s: [s[4], 11, s[5], s[6], s[7], s[9], s[10], s[11]]),
    (0x9F2F308, 16, 0x9F2E9CC, lambda s: [s[4], s[5], s[6], 14, 0, 0, s[10], s[11]]),
    (0x9F623E8, 12, 0x9F4BAE0, lambda s: [s[4], BASE[0] + 0x112284, *s[6:12]]),
    (0x9F625E4, 8, 0x9E73DAC, same),
    (0x9F62BDC, 8, 0x9E715EC, same),
]
SP = 0x08810000
BASE = [0]
EDGE = [0, 1, 11, 0xFFFF, 0x80000000, M]
for root, size, callee, words in ROOTS:
    root -= 0x9E6B800
    callee -= 0x9E6B800
    o = CallerOracle(a.prx, a.library, (root, size), {callee}, {0x112284}, native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        BASE[0] = base
        for case in range(a.cases):
            rng = random.Random(0xDC000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:12] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(8)]
            regions = [(SP - 128, rng.randbytes(160))]
            expected = words(state)

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "forwarder must call its callee exactly once"
                assert before[4:12] == expected, ([hex(v) for v in before[4:12]], [hex(v) for v in expected])
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "forwarder comparisons PASS", flush=True)
    o.require_coverage()
