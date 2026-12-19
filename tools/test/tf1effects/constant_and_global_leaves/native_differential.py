"""Ten EU constant and global-access leaves against original instruction words.

Each leaf calls nothing. Random registers and module memory are compared in full
against the original instructions; no original bytes are embedded here.
"""

import argparse, random, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--prx", required=True)
p.add_argument("--library", required=True)
p.add_argument("--cases", type=int, default=1024)
a = p.parse_args()
B0 = 0x09E6B800
GLOBALS = {0x111D1E, 0x10CF8C, 0x111CC0, 0x111CD0, 0x111CC4}
# (root address, bytes, relocated global addresses referenced)
ROOTS = [
    (0x09E6B800, 8, set()),
    (0x09EECC10, 8, set()),
    (0x09E72798, 8, set()),
    (0x09E830AC, 8, set()),
    (0x09E9822C, 8, set()),
    (0x09EB18A0, 8, set()),
    (0x09E99AB4, 12, {0x111D1E}),
    (0x09F17920, 12, {0x10CF8C}),
    (0x09E9CDAC, 20, {0x111CC0, 0x111CD0}),
    (0x09E9C6A8, 32, {0x111CC4, 0x111CC0}),
]
SP = 0x08810000
for address, size, targets in ROOTS:
    root = address - B0
    o = CallerOracle(a.prx, a.library, (root, size), set(), targets, native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (B0, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xE3000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            memory = bytearray(rng.randbytes(0x7000))
            if case % 3 == 0:  # exercise the zero and nonzero gate of the last leaf
                memory[0x111CC4 - 0x10C000 : 0x111CC4 - 0x10C000 + 4] = bytes(4)
            if case % 5 == 0:
                memory[0x111CC4 - 0x10C000 : 0x111CC4 - 0x10C000 + 4] = b"\xff\xff\xff\xff"
            regions = [(SP - 128, rng.randbytes(160)), (base + 0x10C000, bytes(memory))]
            o.compare(base, case, state, regions, lambda oracle, off, before: before)
    print(hex(address), a.cases * 2, "leaf comparisons PASS", flush=True)
    o.require_coverage()
