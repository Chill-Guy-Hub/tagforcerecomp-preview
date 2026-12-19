"""Seven EU mass-action wrappers (mode-two and context-building forms) against
original instruction words.

Only the callee boundary is controlled: it checks the four words it is given
(and the zeroed stack context where one is built) and returns random registers.
No original bytes are embedded here.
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
ROUTINE, MODE_TWO = 0xC9D80, 0xCA0C0
RECORDS, SLOTS, STRIDE, SLOT_BYTES = 0x10E4EC, 0x10E51C, 0xFAC, 20
M = 0xFFFFFFFF
HAND, DECK_TOP, GRAVEYARD, BANISHED = 0x0B, 0x0D, 0x0E, 0x0F
SP = 0x08810000
CONTEXT = SP - 48 + 24


def bit(side, slot):
    return 1 << ((slot + (side << 4)) & 31)


def ctx_bytes(first, flag):
    return first.to_bytes(2, "little") + bytes([flag & 1]) + bytes(21)


# (root, bytes, callee, relocated, expected(s, memory) -> (arg4, mask, dest, flags) or probe tuple, context bytes or None)
ROOTS = [
    (0xCA170, 60, MODE_TWO, lambda s, m: (s[4], bit(s[5], s[6]), s[6], s[7]), None),
    (0xCA0CC, 96, ROUTINE, lambda s, m: (CONTEXT, s[6], GRAVEYARD, 2), lambda s: ctx_bytes(s[5] & 0xFFFF, s[4])),
    (0xCA2FC, 124, ROUTINE, lambda s, m: (CONTEXT, bit(s[4], s[5]), BANISHED, s[6]), lambda s: ctx_bytes(0, s[4])),
    (0xCA578, 132, ROUTINE, lambda s, m: (CONTEXT, bit(s[4], s[5]), HAND, 0), lambda s: ctx_bytes(s[7] & 0xFFFF, s[4] ^ s[6])),
    (0xCA69C, 132, ROUTINE, lambda s, m: (CONTEXT, bit(s[4], s[5]), DECK_TOP, 0), lambda s: ctx_bytes(s[7] & 0xFFFF, s[4] ^ s[6])),
    (0xCA8C8, 132, ROUTINE, lambda s, m: (CONTEXT, bit(s[4], s[5]), GRAVEYARD, 0), lambda s: ctx_bytes(s[7] & 0xFFFF, s[4] ^ s[6])),
    (0xCA720, 132, ROUTINE, None, None),
]
for root, size, callee, words, context in ROOTS:
    deck_flag = root == 0xCA720
    o = CallerOracle(
        a.prx, a.library, (root, size), {callee}, {RECORDS} if deck_flag else set(), native={},
        literal_lui={(root, 23): 0x4} if deck_flag else None, cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xD8000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [[0, 1, 10, 11, 15, 16, 0xFF, 0xFFFF, 0x80000000, M][(case // 3 + 3 * j) % 10] for j in range(5)]
            records = bytearray(rng.randbytes(0x2000))
            if deck_flag:
                state[6] &= 31
                state[5] = rng.choice([0, 1, rng.getrandbits(32), state[5]])
            regions = [(SP - 128, rng.randbytes(160)), (base + RECORDS, bytes(records))]
            if deck_flag:
                side, slot = state[5], state[6]
                halfword = int.from_bytes(records[SLOTS - RECORDS + (side & 1) * STRIDE + slot * SLOT_BYTES:][:2], "little")
                expected = (state[4], bit(side, slot), DECK_TOP, 0 if ((halfword >> 13) & 1) != side else 0x40000)
            else:
                expected = words(state, records)

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "wrapper must call its callee exactly once"
                assert list(before[4:8]) == list(expected), (before[4:8], expected)
                if context is not None:
                    assert oracle.read(CONTEXT, 24) == context(state), oracle.read(CONTEXT, 24)
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "mass-action context wrapper comparisons PASS", flush=True)
    o.require_coverage()
