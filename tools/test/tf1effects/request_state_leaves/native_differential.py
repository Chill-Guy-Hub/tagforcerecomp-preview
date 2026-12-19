"""Ten EU request-state leaves against original instruction words.

Only native callees are controlled: each checks the words it is given and
returns random registers. Request record, state block, phase word and context
pointer are random guest memory. No original bytes are embedded here.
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
STATE, RECORD, PHASE, POINTER = 0x111CBC, 0x111D00, 0x10C084, 0x10CE6C
CONTINUE, COMMIT, FLAGS, RANGE = 0x2DB44, 0x267A0, 0x2F8B0, 0x2183C
M = 0xFFFFFFFF
TARGETS = {STATE + 4 * k for k in range(14)} | {RECORD, RECORD + 4, RECORD + 0xC, RECORD + 0xE, PHASE, POINTER}
# (root, bytes, callee or None)
ROOTS = [
    (0x2DC04, 36, CONTINUE), (0x30EC8, 52, None), (0x30F34, 56, None), (0x315C0, 56, None),
    (0x31810, 56, COMMIT), (0x31848, 56, COMMIT), (0x2FA00, 32, FLAGS), (0x2FC7C, 60, RANGE),
    (0x2EAA4, 48, None), (0x7C508, 56, None),
]
SP = 0x08810000
EDGE = [0, 1, 9, 11, 13, 0xFFFF, 0x10000, 0x80000000, M]
for root, size, callee in ROOTS:
    o = CallerOracle(a.prx, a.library, (root, size), {callee} if callee else set(), TARGETS,
                     native={}, cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xDB000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            block = bytearray(rng.randbytes(0x200))
            if rng.random() < 0.5:  # armed word 0 only half of the time
                struct.pack_into("<I", block, STATE + 4 - 0x111C00, 0)
            if rng.random() < 0.3:
                state[4] = struct.unpack_from("<I", block, RECORD - 0x111C00)[0]
            far = bytearray(rng.randbytes(0x1000))
            object_address = base + 0x10D000
            struct.pack_into("<I", far, POINTER - 0x10C000, object_address)
            if root == 0x7C508:
                state[4] = rng.choice([0, 1, rng.getrandbits(32)])
                state[5] = rng.choice([11, 11, rng.getrandbits(32)])
            if root == 0x2EAA4:
                state[5] = rng.choice([11, 11, rng.getrandbits(32)])
            regions = [(SP - 128, rng.randbytes(160)), (base + 0x111C00, bytes(block)),
                       (base + 0x10C000, bytes(far)), (object_address, rng.randbytes(16))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "function must call its callee exactly once"
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "request-state leaf comparisons PASS", flush=True)
    o.require_coverage()
