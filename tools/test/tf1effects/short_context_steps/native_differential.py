"""Whole EU short context roots against hash-gated original instructions.

Controlled providers mutate context fields, later coordinate-list entries and
caller-saved registers. The complete declared memory and boundary traces match.
"""

import argparse
import random
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--prx", required=True)
p.add_argument("--library", required=True)
p.add_argument("--cases", type=int, default=4096)
a = p.parse_args()
if a.cases <= 0:
    p.error("--cases must be positive")
ROOTS = [
    (0xCA7A4, 88),
    (0x1BA40, 92),
    (0xA01FC, 92),
    (0xA7458, 92),
    (0x865DC, 96),
    (0xAE9C4, 96),
    (0x68884, 100),
    (0x6C104, 100),
]
CTX, SP = 0x08801000, 0x08810000
RECORDS, COORDINATES = 0x10E4EC, 0x111D0E
VALUES = [0, 1, 2, 3, 7, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
COORDS = [0, 1, 0x100, 0x101, 0xFFFF, 0x80000000, 0xFFFFFFFF]
blob = Path(a.prx).read_bytes()
for root, size in ROOTS:
    words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + root)
    external = {(w & 0x3FFFFFF) << 2 for w in words if w >> 26 == 3}
    o = CallerOracle(
        a.prx,
        a.library,
        (root, size),
        external,
        {RECORDS, RECORDS + 12},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(root * 31 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            owner = VALUES[case % len(VALUES)]
            state[4] = owner if root in (0xCA7A4, 0xAE9C4) else CTX
            state[5] = rng.getrandbits(32)
            context = bytearray(rng.randbytes(24))
            source = (case // len(VALUES)) % 256
            serial = [0, 1, 4, 0x40, 0x7FC0, 0x8000, 0xFFFF][(case // 32) % 7]
            key = [0, 1, 255, 256, 511, 512, 0xFFFF][(case // 64) % 7]
            struct.pack_into("<H", context, 0, [0, 1, 5101, 65535][case % 4])
            context[2] = source
            struct.pack_into("<H", context, 4, serial)
            struct.pack_into("<H", context, 20, key)
            module = bytearray(rng.randbytes(0x5000))
            for side in range(2):
                struct.pack_into(
                    "<I",
                    module,
                    RECORDS + side * 4012 + 12 - 0x10E000,
                    VALUES[(case // 100 + side * 3) % len(VALUES)],
                )
            regions = [
                (SP - 256, rng.randbytes(288)),
                (CTX, bytes(context)),
                (base + 0x10E000, bytes(module)),
            ]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                out = before[:]
                result = VALUES[(case // 10 + n) % len(VALUES)]
                if off == 0xDEA14:
                    assert before[4] == key & 511
                    result = COORDS[(case // 10) % len(COORDS)]
                if root == 0xCA7A4:
                    assert before[4:7] == [SP - 24, owner, state[5]]
                    payload = oracle.read(SP - 24, 24)
                    assert payload == bytes([0, 0, owner & 1]) + bytes(21)
                    assert before[7] == 0
                if root == 0xAE9C4:
                    assert before[4:6] == [(1 - owner) & 0xFFFFFFFF, 11]
                    assert (
                        before[6]
                        == struct.unpack(
                            "<H", oracle.read(base + COORDINATES + 2 * n, 2)
                        )[0]
                    )
                    # A later table element changes at each preceding provider.
                    if n < 2:
                        oracle.write(
                            base + COORDINATES + 2 * (n + 1),
                            struct.pack("<H", (case * 17 + n) & 65535),
                        )
                # Fresh-read adversaries; the original preserves only ABI-saved registers.
                fresh = bytearray(oracle.read(CTX, 6))
                fresh[2] ^= 1
                fresh[3] = oracle.rng.randrange(256)
                struct.pack_into("<H", fresh, 4, oracle.rng.getrandbits(16))
                oracle.write(CTX, bytes(fresh))
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                out[2] = result
                return out

            o.compare(base, case, state, regions, controlled)
            if root == 0xAE9C4:
                assert len(o.trace) == 3
        print(
            hex(root), hex(base), a.cases, "short context comparisons completed; coverage pending", flush=True
        )
    o.require_coverage()
    print(hex(root), "required root coverage PASS", flush=True)

print("SUITE PASS: all roots passed comparisons and required coverage", flush=True)
