"""Ten EU mass-action wrappers against original instruction words.

Only the mass-action routine boundary is controlled: it checks the four words it
is given (and, for two roots, that a context halfword is cleared) and returns
random registers. No original bytes are embedded here.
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
ROUTINE = 0xC9D80
M = 0xFFFFFFFF
HAND, DECK_TOP, GRAVEYARD, BANISHED = 0x0B, 0x0D, 0x0E, 0x0F


def bit(s):
    return 1 << ((s[6] + (s[5] << 4)) & 31)


# (root offset, bytes, kind, expected routine words or None, context halfword cleared?)
ROOTS = [
    (0xCA528, 12, "tail", lambda s: (s[4], s[5], BANISHED, s[6]), False),
    (0xCA5FC, 12, "tail", lambda s: (s[4], s[5], HAND, 0), False),
    (0xCA690, 12, "tail", lambda s: (s[4], s[5], DECK_TOP, 0), False),
    (0xCAA34, 12, "tail", lambda s: (s[4], s[5], GRAVEYARD, 0), False),
    (0xCA990, 64, "probe", lambda s: (s[4], bit(s), GRAVEYARD, s[7]), False),
    (0xCAA40, 64, "mask", lambda s: (s[4], s[5], GRAVEYARD, 0), True),
    (0xCA9D0, 100, "probe", lambda s: (s[4], bit(s), GRAVEYARD, 0), True),
    (0xCAA80, 80, "probe", lambda s: (s[4], bit(s), s[8], 0 if s[5] == s[7] else 0x40000), False),
    (0xCA2A8, 84, "bounded", lambda s: (s[4], bit(s), GRAVEYARD, 10), False),
    (0xCA7FC, 88, "temp", lambda s: (None, s[5], GRAVEYARD, 0x1000), False),
]
SP = 0x08810000
EDGE = [0, 1, 10, 11, 15, 16, 0xFF, 0xFFFF, 0x80000000, M]
for root, size, kind, words, cleared in ROOTS:
    o = CallerOracle(
        a.prx, a.library, (root, size), {ROUTINE}, set(), native={},
        literal_lui={(0xCAA80, 9): 0x4},  # the 0x40000 flag is a literal, not an address
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xD6000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            if kind == "probe" and case % 2 == 0:
                state[7] = state[5]  # the side comparison of the destination variant
            context = base + 0x111C00 + 2 * rng.randrange(0x80)
            if cleared or kind == "mask":
                state[4] = context
            contents = rng.randbytes(0x200)
            regions = [(SP - 128, rng.randbytes(160)), (base + 0x111C00, contents)]
            expected = words(state)

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "wrapper must call the routine exactly once"
                assert expected is not None, "routine must not be called"
                _, mask, destination, flags = expected
                assert before[5:8] == [mask, destination, flags], (before[4:8], expected)
                if kind == "temp":
                    assert before[4] == SP - 48 + 24, before[4]
                    assert oracle.read(before[4], 24) == bytes([0, 0, state[4] & 1] + [0] * 21)
                else:
                    assert before[4] == expected[0], (before[4], expected)
                if cleared:
                    assert oracle.read(state[4], 2) == b"\0\0", "first halfword must be cleared"
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            if kind == "bounded" and not (state[6] ^ 0x80000000) < (11 ^ 0x80000000):
                expected = None  # signed slot >= 11 is rejected without a call
            o.compare(base, case, state, regions, controlled)
            if expected is None:
                assert o.counts.get(ROUTINE, 0) == 0
    print(hex(root), a.cases * 2, "mass-action wrapper comparisons PASS", flush=True)
    o.require_coverage()
