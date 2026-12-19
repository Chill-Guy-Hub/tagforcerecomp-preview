"""Ten EU command-49 publisher wrappers against original instruction words.

Only the publisher boundary is controlled: it checks the four packed words it is
given and returns random registers. No original bytes are embedded here.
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
PUBLISH = 0xF7588
M = 0xFFFFFFFF


def pack_low_high(low, high):
    return (low & 0xFFFF) | ((high & 0xFFFF) << 16)


# (root offset, bytes, selector, expected (word0, word1) from incoming r4..r6)
ROOTS = [
    (0x45938, 20, 1, lambda s: (s[4], 0)),
    (0x4594C, 20, 2, lambda s: (s[4], s[5])),
    (0x45A90, 20, 4, lambda s: (231, s[4])),
    (0x45AA4, 20, 5, lambda s: (s[4], s[5])),
    (0x45AB8, 32, 6, lambda s: (s[4], pack_low_high(s[5], s[6]))),
    (0x45AF8, 20, 8, lambda s: (s[4], 0)),
    (0x45B0C, 28, 9, lambda s: (s[4], 0xFF0000 | (s[5] & 0xFFFF))),
    (0x45B28, 32, 9, lambda s: (s[4], pack_low_high(s[5], s[6]))),
    (0x45BC0, 20, 11, lambda s: (0, 0)),
    (0x45BD4, 20, 12, lambda s: (s[4], 0)),
]
SP = 0x08810000
# The 0xFF0000 flag constant is a literal, not an address half.
LITERAL_LUI = {(0x45B0C, 2): 0xFF}
for root, size, selector, words in ROOTS:
    o = CallerOracle(
        a.prx, a.library, (root, size), {PUBLISH}, set(), native={},
        literal_lui=LITERAL_LUI, cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xC9000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 4 == 0:
                state[4:9] = [[0, 1, 0xFFFF, 0x10000, M, 0x80000000][(case // 4 + j) % 6] for j in range(5)]
            regions = [(SP - 128, rng.randbytes(160))]
            expected = words(state)

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "wrapper must call the publisher exactly once"
                assert before[4:8] == [49, selector, *expected], (selector, before[4:8], expected)
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "command-49 wrapper comparisons PASS", flush=True)
    o.require_coverage()
