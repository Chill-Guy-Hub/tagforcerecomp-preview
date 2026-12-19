"""Whole EU context threshold chains with mutable, bounded provider contracts.

Reads original instructions from a hash-gated local PRX. Compare every GPR,
HI/LO, callee-entry snapshot and declared memory region across two module bases.
"""

import argparse
import random
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF, UC_MIPS_REG_V0

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--prx", required=True)
p.add_argument("--library", required=True)
p.add_argument("--cases", type=int, default=4096)
p.add_argument(
    "--mutate-card",
    action="store_true",
    help="Focus the three-provider count root and mutate its card at every boundary",
)
a = p.parse_args()
ROOTS = [
    (0x6E0D0, 100),
    (0x705FC, 100),
    (0x72A30, 100),
    (0x73AA0, 100),
    (0x73E48, 100),
    (0xA899C, 100),
    (0x630D0, 104),
    (0x706E4, 104),
    (0x70808, 104),
    (0x74FF0, 104),
]
CTX, SP = 0x08801000, 0x08810000
RECORDS, TURN = 0x10E4EC, 0x111C60
VALUES = [0, 1, 2, 3, 4, 7, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
COORDINATES = [0, 0xE00, 0xE01, 0xFFFF, 0xE80, 0x80000000, 0xFFFFFFFF]
blob = Path(a.prx).read_bytes()
for root, size in ROOTS:
    if a.mutate_card and root != 0x706E4:
        continue
    words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + root)
    external = {(w & 0x3FFFFFF) << 2 for w in words if w >> 26 == 3}
    ordinal = {off: j for j, off in enumerate(sorted(external))}
    o = CallerOracle(
        a.prx,
        a.library,
        (root, size),
        external,
        {RECORDS + 12, RECORDS + 16, TURN},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    observed = set()
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xC0500000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            state[4] = CTX
            context = bytearray(rng.randbytes(24))
            event = case % 64
            owner = (case // 64) % 2
            source = (
                (event << 6)
                | ((case // 128) % 32) * 2
                | owner
                | (((case // 256) % 16) << 12)
            )
            struct.pack_into("<H", context, 0, [0, 1, 5101, 65535][case % 4])
            struct.pack_into("<H", context, 2, source)
            struct.pack_into(
                "<H", context, 4, [0, 1, 64, 0x7FC0, 0x8000, 0xFFFF][(case // 8) % 6]
            )
            struct.pack_into(
                "<H", context, 20, [0, 1, 255, 256, 511, 512, 0xFFFF][(case // 8) % 7]
            )
            module = bytearray(rng.randbytes(0x5000))
            struct.pack_into(
                "<I", module, TURN - 0x10E000, [0, 1, 2, 0xFFFFFFFF][(case // 2) % 4]
            )
            for side in range(2):
                for field in (12, 16):
                    value = VALUES[
                        (case // (4 * len(VALUES)) + side * 3 + field) % len(VALUES)
                    ]
                    struct.pack_into(
                        "<I", module, RECORDS + side * 4012 + field - 0x10E000, value
                    )
            regions = [
                (SP - 128, rng.randbytes(160)),
                (CTX, bytes(context)),
                (base + 0x10E000, bytes(module)),
            ]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                out = before[:]
                result = VALUES[(case // 4 + ordinal[off] * 3 + n) % len(VALUES)]
                if off == 0xDEA14:
                    result = COORDINATES[(case // 64) % len(COORDINATES)]
                if off == 0xE2AC4:
                    stop = (case // 64) % 6
                    assert before[5] == n
                    current_owner = oracle.read(CTX + 2, 1)[0] & 1
                    assert before[4] == 1 - current_owner
                    result = (1, 0x80000000, 0xFFFFFFFF)[case % 3] if n == stop else 0
                fresh = bytearray(oracle.read(CTX, 24))
                if a.mutate_card:
                    struct.pack_into("<H", fresh, 0, oracle.rng.getrandbits(16))
                fresh[2] ^= 1
                fresh[3] = oracle.rng.randrange(256)
                fresh[22] = (fresh[22] & ~12) | (((case // 64 // len(VALUES)) % 4) << 2)
                struct.pack_into("<H", fresh, 20, oracle.rng.getrandbits(16))
                oracle.write(CTX, bytes(fresh))
                if off == 0xE950C:
                    for side in range(2):
                        value = VALUES[
                            (case // (4 * len(VALUES)) + side * 3 + 1) % len(VALUES)
                        ]
                        oracle.store_word(base + RECORDS + side * 4012 + 16, value)
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                out[2] = result
                return out

            o.compare(base, case, state, regions, controlled)
            observed.add(o.cpu.reg_read(UC_MIPS_REG_V0) & 0xFFFFFFFF)
        print(
            hex(root),
            hex(base),
            a.cases,
            "context threshold comparisons PASS",
            flush=True,
        )
    o.require_coverage()
    required = {0, 1}
    if root == 0xA899C:
        required = {1}
    if root == 0x630D0:
        required = {1, 0xFFFFFFFF}
    if root == 0x74FF0:
        required = {1, 2}
    assert required <= observed, (hex(root), required, observed)
