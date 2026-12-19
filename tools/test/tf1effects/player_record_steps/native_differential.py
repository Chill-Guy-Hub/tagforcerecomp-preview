"""Ten EU mid-size steps against original instruction words.

Player records, the request record, two flag bytes and hand entries are random
guest memory; native callees are controlled doubles that are entered at most once,
return random registers (half the time zero in r2) and are compared (registers,
HI/LO and memory) at the boundary and at exit. No original bytes are embedded.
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
p.add_argument("--only", type=lambda v: int(v, 0), help="run one root, e.g. 0x9E94100")
a = p.parse_args()
T = 0x9E6B800
RECORDS, REQUEST, FLAGS = 0x10E4EC, 0x111D00, 0x10D000
M = 0xFFFFFFFF
# (root, bytes, callees, relocated lui targets, argument kind)
ROOTS = [
    (0x9E72740, 88, [0x9F4C490], {RECORDS + 0xC}, "any"),
    (0x9E6DECC, 96, [0x9F4C704], {RECORDS}, "any"),
    (0x9E7E5C8, 80, [], {RECORDS + 0x40}, "slot"),
    (0x9E7E940, 72, [0x9F55818], {RECORDS}, "hand"),
    (0x9E972F4, 116, [], {REQUEST, RECORDS}, "request"),
    (0x9E975F0, 100, [0x9F5153C], {REQUEST, REQUEST + 0xE}, "request"),
    (0x9E94100, 96, [0x9E91FE8], {FLAGS + 0xBA, FLAGS + 0xA4}, "any"),
    (0x9E99478, 76, [0x9E99404], set(), "any"),
    (0x9E994C4, 120, [0x9E99404], set(), "any"),
    (0x9E99588, 84, [0x9E99404], set(), "any"),
]
SP = 0x08810000
EDGE = [0, 1, 2, 4, 5, 7, 8, 0xFFFF, 0x80000000, M]
for root, size, callees, targets, kind in ROOTS:
    if a.only and root != a.only:
        continue
    root -= T
    targets = {t for t in targets}
    o = CallerOracle(a.prx, a.library, (root, size), {c - T for c in callees}, targets, native={},
                     cpu_model=UC_CPU_MIPS32_24KF)
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xCC000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            if case % 3 == 0:
                state[4:9] = [EDGE[(case // 3 + 3 * j) % len(EDGE)] for j in range(5)]
            if kind == "slot":
                state[5] = rng.choice([M - 3, M, 0, 1, 2, 3, 4, 5, 6, 30])
            elif kind == "hand":
                state[5] = rng.randrange(0, 64)
            elif kind == "request":
                state[4] = rng.choice([0, 1, 2, 3])
                state[5] = rng.randrange(-3, 5) & M
                state[6] = rng.randrange(-3, 5) & M
            records = bytearray(rng.randbytes(0x2400))
            for player in (0, 1):
                head = player * 0xFAC
                records[head + 0xC:head + 0x10] = rng.choice([0, 1, 5, 6, 7, 8, rng.getrandbits(32)]).to_bytes(4, "little")
                records[head:head + 4] = rng.choice([0, 499, 500, 501, 1000, 1500, 2500, 0x7FFFFFFF, 0x80000000, rng.getrandbits(32)]).to_bytes(4, "little")
                for slot in range(-4, 40):
                    if rng.random() < 0.3:
                        at = head + 0x30 + slot * 20
                        if 0 <= at < len(records) - 20:
                            records[at:at + 2] = bytes(2)  # an empty slot
            req = bytearray(rng.randbytes(0x100))
            if kind == "request" and rng.random() < 0.6:
                req[0:4] = (state[4]).to_bytes(4, "little")
            far = bytearray(rng.randbytes(0x200))
            if root == 0x9E94100 - T and rng.random() < 0.5:
                far[0xBA] &= ~2
            regions = [(SP - 128, rng.randbytes(160)), (base + RECORDS, bytes(records)),
                       (base + REQUEST, bytes(req)), (base + FLAGS, bytes(far))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                assert n == 0, "each callee runs at most once"
                out = before[:]
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                if oracle.rng.random() < 0.5:
                    out[2] = 0
                if root == 0x9E6DECC - T:
                    out[2] = oracle.rng.choice([0, 1, 2, 3, 5, 0x100000, 0x7FFFFFFF])
                return out

            o.compare(base, case, state, regions, controlled)
    print(hex(root), a.cases * 2, "player-record comparisons PASS", flush=True)
    o.require_coverage()
