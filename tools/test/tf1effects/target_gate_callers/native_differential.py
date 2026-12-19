"""Five EU callers of the shared may-target predicate against original
instruction words.

Only the predicate boundary is controlled: it checks that it receives
(reference, player, zone) and returns zero or a random value plus random
registers. Player records, the target-override words and the reference are
random guest memory with the fields each caller reads set to zero or random.
No original bytes are embedded here.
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
PREDICATE = 0x9F538AC - 0x9E6B800
RECORDS, SPECIAL, REF, STRIDE = 0x10E4EC, 0x10C5A0, 0x10C000, 0xFAC
SP = 0x08810000
M = 0xFFFFFFFF
EDGE = [0, 1, 4, 5, 6, 31, 0xFF, 0x80000000, M]
# (root, bytes, slot must stay below 32)
ROOTS = [(0x9EBD33C, 116, False), (0x9EB9DF0, 136, False), (0x9EC4464, 136, True),
         (0x9ED42F0, 116, False), (0x9ED6998, 140, False)]
for root, size, bounded in ROOTS:
    root -= 0x9E6B800
    o = CallerOracle(a.prx, a.library, (root, size), {PREDICATE},
                     {RECORDS, SPECIAL, SPECIAL + 8, SPECIAL + 0x1C}, native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xD9000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            ref = base + REF + 4 * rng.randrange(8)
            state[4] = ref
            state[5] = rng.choice([0, 1, 0, 1, rng.getrandbits(32), EDGE[rng.randrange(len(EDGE))]])
            state[6] = rng.choice([0, 1, 2, 3, 4, 5, 6, rng.getrandbits(5), EDGE[rng.randrange(len(EDGE))]])
            if bounded:
                state[6] &= 31
            refbytes = bytearray(rng.randbytes(0x40))
            player = rng.getrandbits(1)
            kind = rng.choice([18, 15, rng.getrandbits(6)])
            header = (rng.getrandbits(16) & ~0xFC1) | (kind << 6) | player
            struct.pack_into("<H", refbytes, ref - base - REF + 2, header)
            if rng.random() < 0.5:
                struct.pack_into("<I", refbytes, ref - base - REF + 20, 0)
            records = bytearray(rng.randbytes(0x2000))
            for side in (0, 1):
                for slot in range(32):
                    if rng.random() < 0.4:
                        struct.pack_into("<H", records, 0x30 + side * STRIDE + slot * 20,
                                         rng.getrandbits(16) & 0xE000)
            special = bytearray(rng.randbytes(0x40))
            overridden = rng.choice([player, 1 - player, rng.getrandbits(32)])
            struct.pack_into("<I", special, 0, overridden)
            if rng.random() < 0.3:
                struct.pack_into("<I", special, 8, 0)
            regions = [(SP - 128, rng.randbytes(160)), (base + RECORDS, bytes(records)),
                       (base + SPECIAL, bytes(special)), (base + REF, bytes(refbytes))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "caller must ask the predicate at most once"
                assert before[4] == ref, (hex(before[4]), hex(ref))
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                if oracle.rng.random() < 0.5:
                    out[2] = 0
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "target-gate caller comparisons PASS", flush=True)
    o.require_coverage()
