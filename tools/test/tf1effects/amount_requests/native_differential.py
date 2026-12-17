"""Compare complete EU amount-request roots with all-register native traces.

Reads only a hash-gated local PRX; no original game bytes are embedded. Provider
boundaries use controlled results and mutate caller-saved state and stack residue.
"""

import argparse
import itertools
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--prx", required=True)
p.add_argument("--library", required=True)
p.add_argument(
    "--native-delegate",
    action="store_true",
    help="Run the original protocol25 body under the protocol24 root",
)
a = p.parse_args()
FIRST, SECOND = 0xBD4B4, 0xBE1CC
FIELD, COUNT, QUEUE, EXTRA, NOTIFY, COMMAND30, POLICY = (
    0xDADC0,
    0xE0C90,
    0xCD700,
    0xBBF38,
    0xA9E94,
    0xBD210,
    0xB8E68,
)
SP = 0x08810000
for root, size, externals in (
    (FIRST, 308, {FIELD, COUNT, QUEUE, EXTRA, NOTIFY}),
    (SECOND, 236, {COUNT, QUEUE, NOTIFY, COMMAND30, FIRST, POLICY}),
):
    if a.native_delegate and root != SECOND:
        continue
    native = {FIRST: 308} if a.native_delegate else {}
    if native:
        externals = (externals - {FIRST}) | {FIELD, EXTRA}
    o = CallerOracle(
        a.prx,
        a.library,
        (root, size),
        externals,
        set(),
        native=native,
        literal_lui={(FIRST, 39): 1, (SECOND, 15): 1},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    cases = 0
    for base, owner, amount, optional, parameter, reject in itertools.product(
        (0x09E6B800, 0x09000000),
        (0, 1, 2, 0xFFFFFFFF),
        (0, 1, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF),
        (0, 1),
        (5530, 5531, 5532),
        range(5),
    ):
        rng = random.Random(root + cases * 257)
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[29], state[31] = 0, SP, STOP
        state[4:8] = owner, amount, optional, parameter
        regions = [(SP - 128, rng.randbytes(160))]
        final_result = rng.getrandbits(32)
        nonzero = (1, 0x80000000, 0xFFFFFFFF)[cases % 3]

        def controlled(oracle, off, before):
            args = before[4:8]
            result = oracle.rng.getrandbits(32)
            if off == FIELD:
                result = (
                    0
                    if a.native_delegate
                    else (
                        nonzero if {6149: 1, 6224: 2, 6662: 3}[args[2]] == reject else 0
                    )
                )
            elif off == COUNT:
                result = (
                    0
                    if args[1] == 6340 and a.native_delegate
                    else (
                        (nonzero if reject == 4 else 0)
                        if root == FIRST
                        else (nonzero if reject else 0)
                    )
                )
            elif off in (FIRST, POLICY):
                result = final_result
            if off in (QUEUE, EXTRA):
                oracle.write(SP - 2, oracle.rng.randbytes(2))
            out = before[:]
            for r in (1, *range(2, 16), 24, 25, 32, 33):
                out[r] = oracle.rng.getrandbits(32)
            out[2] = result
            return out

        o.compare(base, cases, state, regions, controlled)
        cases += 1
    o.require_coverage()
    print(hex(root), cases, "whole-root comparisons and coverage PASS", flush=True)

print("SUITE PASS: all roots passed comparisons and required coverage", flush=True)
