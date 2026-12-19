"""Five EU field-reference effect gates against original instruction words.

Only the shared effect predicate is controlled: it checks that it receives the
reference unchanged and returns zero or a random value plus random registers.
Player records, slots and the reference are random guest memory in which the
fields each gate reads are set to zero or random per case. No original bytes
are embedded here.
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
PREDICATE = 0x9ED3010 - 0x9E6B800
RECORDS, SLOTS, STRIDE, SLOT_BYTES = 0x10E4EC, 0x10E51C, 0xFAC, 20
M = 0xFFFFFFFF
SP = 0x08810000
REF = 0x10C000
# (root, size, relocated lui targets)
ROOTS = [
    (0x9EDF1E0 - 0x9E6B800, 108, {SLOTS + 6}),
    (0x9EE13CC - 0x9E6B800, 112, {SLOTS + 0xC}),
    (0x9EDC144 - 0x9E6B800, 120, {SLOTS + 0x10}),
    (0x9EDA2AC - 0x9E6B800, 132, {RECORDS + 0x10}),
    (0x9EE2450 - 0x9E6B800, 140, {SLOTS + 6, RECORDS + 0x11C}),
]


def put(buf, offset, fmt, value):
    struct.pack_into(fmt, buf, offset - RECORDS, value)


for root, size, targets in ROOTS:
    o = CallerOracle(a.prx, a.library, (root, size), {PREDICATE}, targets, native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xD7000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            ref = base + REF + 4 * rng.randrange(8)
            state[4] = ref
            coordinate = rng.getrandbits(8)
            side, slot = coordinate & 1, (coordinate >> 1) & 0x1F
            refbytes = bytearray(rng.randbytes(0x40))
            refbytes[ref - base - REF + 2] = coordinate
            records = bytearray(rng.randbytes(0x2000))
            choose = lambda: 0 if rng.random() < 0.5 else rng.getrandbits(32)
            for who in (0, 1):
                head = RECORDS + who * STRIDE
                put(records, head + 0x10, "<I", choose())
                put(records, head + 0x11C, "<I", rng.getrandbits(32) & ~(1 << 19) if rng.random() < 0.5 else rng.getrandbits(32) | (1 << 19))
                for s in range(32):
                    entry = SLOTS + who * STRIDE + s * SLOT_BYTES
                    put(records, entry + 6, "<H", 0 if rng.random() < 0.5 else rng.getrandbits(16))
                    put(records, entry + 0xC, "<I", choose())
                    flags = rng.getrandbits(32) & ~0xC00000
                    if rng.random() < 0.5:
                        flags |= rng.getrandbits(2) << 22
                    put(records, entry + 0x10, "<I", flags)
            regions = [(SP - 128, rng.randbytes(160)), (base + RECORDS, bytes(records)),
                       (base + REF, bytes(refbytes))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "gate must ask the predicate at most once"
                assert before[4] == ref, (hex(before[4]), hex(ref))
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                if oracle.rng.random() < 0.5:
                    out[2] = 0
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "field-reference gate comparisons PASS", flush=True)
    o.require_coverage()
