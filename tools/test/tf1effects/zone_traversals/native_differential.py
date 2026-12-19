"""Whole EU graveyard/deck coordinate visitors against original instruction words.

A controlled coordinate provider records its arguments and resizes the live zone
count. No original bytes are embedded in this test.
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
COORD = 0xB88B4
RECORDS = 0x10E4EC
# (root offset, bytes, coordinate, count field offset, opposite side, index limit)
ROOTS = [
    (0xB4398, 116, 14, 20, False, 0),
    (0xB4F9C, 116, 14, 20, False, 0),
    (0xB0368, 120, 14, 20, True, 0),
    (0xACE7C, 128, 13, 16, False, 5),
    (0xADD30, 132, 13, 16, True, 5),
    (0xB1C88, 128, 13, 16, False, 3),
]
SP = 0x08810000
VALUES = [0, 1, 2, 3, 4, 5, 6, 7, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
for root, size, coordinate, field, opposite, limit in ROOTS:
    o = CallerOracle(
        a.prx,
        a.library,
        (root, size),
        {COORD},
        {RECORDS, RECORDS + 4012, RECORDS + field, RECORDS + 4012 + field},
        native={},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xB7000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            argument = VALUES[case % len(VALUES)] if case % 3 else rng.getrandbits(32)
            state[4] = argument
            owner = (1 - argument) & 0xFFFFFFFF if opposite else argument
            count = VALUES[(case // 11) % len(VALUES)]
            module = bytearray(rng.randbytes(0x7000))
            for side in range(2):
                struct.pack_into(
                    "<I",
                    module,
                    RECORDS + side * 4012 + field - 0x10C000,
                    count if side == (owner & 1) else 5,
                )
            regions = [(SP - 128, rng.randbytes(160)), (base + 0x10C000, bytes(module))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert before[4:7] == [owner, coordinate, n]
                assert n < 64, 'runaway traversal'
                out = before[:]
                strategy = (case + root) % 3 if case % 5 else 0
                new_count = count
                if count > 7 or strategy == 1:
                    new_count = 0
                elif strategy == 2:
                    new_count = 3   # fixed: a count growing with every call never ends the loop
                oracle.store_word(base + RECORDS + (owner & 1) * 4012 + field, new_count)
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
            calls = sum(1 for row in o.trace if row[0] == COORD)
            if count == 0:
                assert calls == 0
            if limit:
                assert calls <= limit
    print(hex(root), a.cases * 2, "zone visitor comparisons PASS", flush=True)
    o.require_coverage()
