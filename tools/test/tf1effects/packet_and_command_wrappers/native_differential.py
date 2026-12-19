"""Ten EU packet and command-49 wrappers against original instruction words.

Only the callee boundary of each wrapper is controlled: it checks the four
words it is given and returns random registers. No original bytes are embedded.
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
ENQUEUE, ENDPOINT, PUBLISH = 0xCD700, 0xCD7D8, 0xF7588
L = 0xFFFF
M = 0xFFFFFFFF


def hdr(cmd, owner):
    return cmd | (0x8000 if owner else 0)


def cmd3f(s):
    bit, field = s[4] & 1, (s[5] & 0x3FF) << 6
    return (0x3F, (field | bit | 0x1E) & L, (bit | 0x5C) & L, 0)


def sel10(s):
    packed = ((s[6] & 0xF) | 0x10) | ((s[7] & 0xFF) << 8)
    return (49, 10, s[4], (s[5] & L) | (packed << 16))


# (root, bytes, callee, expected (r4..r7) or the string "same")
ROOTS = [
    (0xBD268, 36, ENQUEUE, lambda s: (hdr(0x2F, s[4]), s[5] & L, 1, 0)),
    (0xBF72C, 36, ENQUEUE, lambda s: (hdr(0x33, s[4]), 13, s[6] & L, s[5] & L)),
    (0xC4184, 44, ENQUEUE, cmd3f),
    (0xC45F0, 36, ENQUEUE, lambda s: (hdr(0x29, s[4]), s[5] & L, 0, 0)),
    (0xC4614, 36, ENQUEUE, lambda s: (hdr(0x29, s[4]), s[5] & L, 0, 0)),
    (0xC4E8C, 48, ENQUEUE, lambda s: (hdr(0x3A, s[4]), ((s[5] & 0xFF) | 0x100), s[6] & L, (s[6] >> 16) & L)),
    (0xF6AB4, 8, ENQUEUE, lambda s: tuple(s[4:8])),
    (0xF6ABC, 8, ENDPOINT, lambda s: tuple(s[4:8])),
    (0x45B48, 56, PUBLISH, sel10),
    (0x45BE8, 20, PUBLISH, lambda s: (49, 13, s[4], s[5])),
]
SP = 0x08810000
EDGE = [0, 1, 0xF, 0x10, 0xFF, 0x3FF, 0x400, 0xFFFF, 0x10000, 0x80000000, M]
for root, size, callee, words in ROOTS:
    o = CallerOracle(a.prx, a.library, (root, size), {callee}, set(), native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xDA000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            regions = [(SP - 128, rng.randbytes(160))]
            expected = list(words(state))

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "wrapper must call its callee exactly once"
                assert before[4:8] == expected, ([hex(v) for v in before[4:8]], [hex(v) for v in expected])
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "wrapper comparisons PASS", flush=True)
    o.require_coverage()
