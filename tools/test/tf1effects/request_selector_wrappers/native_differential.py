"""Twenty EU request-selector wrappers against original instruction words.

Only the request recorder boundary is controlled: it checks the four words it is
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
RECORDER = 0x2DC04
M = 0xFFFFFFFF
L = 0xFFFF


def two(s):
    return (s[5] & L, s[6] & L)


# (root offset, bytes, selector, expected (arg0, halfword0, halfword1) from the incoming registers)
ROOTS = [
    (0x2DEC4, 16, 4, lambda s: (s[4], 0, s[5] & L)),
    (0x2DED4, 20, 5, lambda s: (s[4], *two(s))),
    (0x2DEE8, 16, 6, lambda s: (s[4], s[5] & L, 0)),
    (0x2DEF8, 20, 6, lambda s: (s[4], *two(s))),
    (0x2DF1C, 32, 8, lambda s: (s[4], s[5], ((s[6] & 0xFF) << 8 | (s[7] & 0xFF)) & L)),
    (0x2DF3C, 20, 9, lambda s: (s[4], *two(s))),
    (0x2E010, 20, 14, lambda s: (s[4], *two(s))),
    (0x2DFA4, 16, 15, lambda s: (s[4], s[5] & L, 0)),
    (0x2DFB4, 20, 15, lambda s: (s[4], *two(s))),
    (0x2DFC8, 20, 16, lambda s: (s[4], *two(s))),
    (0x2E000, 16, 10, lambda s: (s[4], s[5] & L, 0)),
    (0x2DFDC, 36, 11, lambda s: (s[4], s[5] & L, (s[6] & 0xFF) | (s[7] & 0xFF) << 8)),
    (0x2E024, 20, 12, lambda s: (s[4], *two(s))),
    (0x2E0A0, 36, 18, lambda s: (s[4], s[5] & L, (s[6] & 0xFF) | (s[7] & 0xFF) << 8)),
    (0x2E0C4, 16, 19, lambda s: (s[4], s[5] & L, 0)),
    (0x2E0D4, 24, 19, lambda s: (s[4], s[5] & L, (s[6] - 1) & L)),
    (0x2E0EC, 20, 20, lambda s: (s[4], *two(s))),
    # the live turn-player word replaces argument 0 (read from module memory)
    (0x2E088, 24, 17, lambda s: (TURN_WORD[0], s[4] & L, 0)),
    # recorded only for a nonzero argument 1
    (0x2DD3C, 40, 1, lambda s: None if s[5] == 0 else (s[4], s[5] & L, 128)),
    (0x2DE14, 56, 2, lambda s: (s[4], s[5] & L, 0x20 | (1 if s[6] else 0) | (8 if s[7] else 0))),
]
TURN = 0x111C60
TURN_WORD = [0]
SP = 0x08810000
EDGE = [0, 1, 0xFF, 0x100, 0xFFFF, 0x10000, 0x80000000, M]
for root, size, selector, words in ROOTS:
    o = CallerOracle(
        a.prx, a.library, (root, size), {RECORDER}, {TURN} if root == 0x2E088 else set(), native={},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xD5000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            memory = rng.randbytes(0x200)
            regions = [(SP - 128, rng.randbytes(160)), (base + 0x111C00, memory)]
            TURN_WORD[0] = int.from_bytes(memory[TURN - 0x111C00 : TURN - 0x111C00 + 4], "little")
            expected = words(state)

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "wrapper must call the recorder exactly once"
                assert expected is not None, "recorder must not be called"
                arg0, half0, half1 = expected
                assert before[4:8] == [arg0, selector, half0, half1], (
                    selector, before[4:8], expected)
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
            if expected is None:
                assert o.counts.get(RECORDER, 0) == 0
    print(hex(root), a.cases * 2, "request-selector wrapper comparisons PASS", flush=True)
    o.require_coverage()
