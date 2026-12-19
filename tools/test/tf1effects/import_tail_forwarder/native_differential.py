"""EU 8-byte tail jump to an import against original instruction words.

The import stub is a controlled double entered exactly once; registers (including
HI/LO) are compared at that boundary and at exit. No original bytes are embedded.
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
T, ROOT, IMPORT, SP = 0x9E6B800, 0x9F620A4, 0x9F671B8, 0x08810000
o = CallerOracle(a.prx, a.library, (ROOT - T, 8), {IMPORT - T}, set(), native={},
                 cpu_model=UC_CPU_MIPS32_24KF)
for base in (0x09E6B800, 0x09000000):
    for case in range(a.cases):
        rng = random.Random(0xAA000000 + case)
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[29], state[31] = 0, SP, STOP
        regions = [(SP - 128, rng.randbytes(160))]

        def controlled(oracle, off, before):
            n = oracle.counts.get(off, 0)
            oracle.counts[off] = n + 1
            assert n == 0, "the import runs at most once"
            out = before[:]
            for r in (1, *range(2, 16), 24, 25, 32, 33):
                out[r] = oracle.rng.getrandbits(32)
            return out

        o.compare(base, case, state, regions, controlled)
print(hex(ROOT - T), a.cases * 2, "import-forwarder comparisons PASS", flush=True)
o.require_coverage()
