"""Ten whole EU compact gates against a local, hash-gated original PRX.

Controlled providers mutate context ownership and effect links at boundaries.
Native mode runs the actual protocol25/26 producers, queue/mirror and card6775
query; unrelated provider semantics remain explicitly controlled.
"""

import argparse
import random
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF, UC_MIPS_REG_V0

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=2048)
parser.add_argument("--native-helpers", action="store_true")
args = parser.parse_args()
ROOTS = [
    (0xB37A0, 48),
    (0xD8E90, 68),
    (0xA0060, 72),
    (0xB026C, 72),
    (0xF4010, 72),
    (0xF53F0, 72),
    (0xF4A04, 76),
    (0x28960, 80),
    (0x6E618, 80),
    (0x74870, 80),
]
TRUE, FALSE, REMOVE, QUERY, REQUEST, NEXT, CARDQUERY = (
    0xAF24C,
    0xACEFC,
    0xD8AE0,
    0x9FF5C,
    0xB88B4,
    0x7B748,
    0xE1AB8,
)
AMOUNT, MODE2, DEFAULT, PREVIOUS, PROPERTY = 0xBD2B0, 0xBD2E8, 0x267E8, 0xDCC04, 0xFC1C8
QUEUE, MIRROR, CARDCOUNT = 0xCD700, 0xF7468, 0xE193C
CONTEXT, OTHER, SP = 0x08801000, 0x08801100, 0x08810000
RECORDS, EFFECTS, FLAGS, METADATA = 0x10E4EC, 0x110C58, 0x110444, 0x110458
MODEBYTE, OWNERBYTE = 0x10D0BA, 0x10D0A4
MODE, QUEUECOUNT, QUEUEDATA = 0x10C088, 0x10D8C8, 0x10D0C8
MIRRORMODE, MIRRORCOUNT, MIRRORBUFFER = 0x112804, 0x112808, 0x11280C
TARGETS = {
    FLAGS,
    RECORDS,
    RECORDS + 16,
    MODEBYTE,
    OWNERBYTE,
    MODE,
    QUEUECOUNT,
    QUEUEDATA,
    QUEUEDATA + 2,
    QUEUEDATA + 4,
    QUEUEDATA + 6,
    QUEUEDATA - 8,
    MIRRORMODE,
    MIRRORCOUNT,
    MIRRORBUFFER,
}
VALUES = [0, 1, 2, 3, 4, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
OWNERS = [0, 1, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
blob = Path(args.prx).read_bytes()

for root, size in ROOTS:
    words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + root)
    external = {(w & 0x3FFFFFF) << 2 for w in words if w >> 26 == 3}
    native = {}
    if args.native_helpers:
        if root in (0xF4A04, 0x28960):
            native[AMOUNT if root == 0xF4A04 else MODE2] = 56 if root == 0xF4A04 else 80
            native[QUEUE], native[MIRROR] = 216, 104
        if root == 0xF53F0:
            native[CARDQUERY] = 72
            external.add(CARDCOUNT)
    external -= native.keys()
    literal = {}
    if AMOUNT in native:
        literal[(AMOUNT, 0)] = 1
    if MODE2 in native:
        literal[(MODE2, 3)] = 1
    o = CallerOracle(
        args.prx,
        args.library,
        (root, size),
        external,
        TARGETS,
        native=native,
        literal_lui=literal,
        relocation_pairs={(0xD8E90, 12): [6]} if root == 0xD8E90 else {},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(args.cases):
            rng = random.Random(0xC0A60000 + root * 17 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            owner = OWNERS[case % 6]
            state[4], state[5], state[6] = (
                owner,
                VALUES[(case // 6) % len(VALUES)],
                VALUES[(case // 60) % len(VALUES)],
            )
            flags = (case // 6) % 4 | (rng.getrandbits(30) << 2)
            field_half = [0, 1, 0xFFFF, 0x8000][(case // 24) % 4]
            event = (case // 6) % 64
            key = [0, 1, 255, 256, 511, 512, 0xFFFF][(case // 384) % 7]
            length = (case // 6) % 6
            regions = [
                (SP - 128, rng.randbytes(160)),
                (CONTEXT, rng.randbytes(24)),
                (OTHER, rng.randbytes(24)),
                (0x08803FF0, rng.randbytes(0x4110)),
                (base + 0x10C080, rng.randbytes(0x1040)),
                (base + 0x10D0C0, rng.randbytes(0x900)),
                (base + RECORDS - 32, rng.randbytes(0x4600)),
            ]

            def patch(address, value, fmt="I"):
                """Set exactly one declared fixture field, preserving all other bytes."""
                width = struct.calcsize("<" + fmt)
                for j, (start, data) in enumerate(regions):
                    if start <= address <= start + len(data) - width:
                        buf = bytearray(data)
                        struct.pack_into("<" + fmt, buf, address - start, value)
                        regions[j] = start, bytes(buf)
                        return
                raise AssertionError(hex(address))

            patch(base + FLAGS, flags)
            patch(CONTEXT + 12, field_half, "H")
            patch(CONTEXT + 2, ((rng.getrandbits(16) & 0xF03F) | (event << 6)), "H")
            patch(CONTEXT + 20, key, "H")
            patch(
                CONTEXT + 2,
                (rng.getrandbits(16) & 0xF03E) | (event << 6) | (case & 1),
                "H",
            )
            patch(OTHER + 2, ((case // 6) & 1), "B")
            patch(CONTEXT + 10, 1 if length else 0, "H")
            for i in range(1, 7):
                patch(base + EFFECTS + i * 8 + 6, i + 1 if i < length else 0, "H")
            for side in range(2):
                patch(
                    base + RECORDS + side * 4012 + 16,
                    VALUES[(case // 24 + side) % len(VALUES)],
                )
            patch(base + MODEBYTE, (case // 6) % 256, "B")
            patch(base + OWNERBYTE, case % 256, "B")
            metadata = rng.getrandbits(16)
            patch(base + METADATA + (key & 511) * 4, metadata, "H")
            patch(base + MODE, (case // 24) % 4)
            patch(
                base + QUEUECOUNT, [0, 1, 254, 255, 256, 0xFFFFFFFF][(case // 96) % 6]
            )
            patch(base + MIRRORMODE, (case // 48) % 2)
            patch(base + MIRRORCOUNT, [0, 1, 2046, 2047, 0xFFFFFFFF][(case // 192) % 5])
            patch(base + MIRRORBUFFER, 0x08804000)
            if root in (0xD8E90, 0xF4010, 0xF4A04, 0x74870):
                state[4] = CONTEXT
            if root == 0xF4010 and flags & 1:
                state[4] = 0  # real branch-likely skips read
            if root == 0x6E618:
                state[4] = CONTEXT
                state[5] = 0 if (case // 12) % 3 == 0 else OTHER
                if not state[5]:
                    state[4] = 0  # neither pointer is read

            def controlled(oracle, off, before):
                """Callee ABI clobbers plus fresh-context/link mutation counterexamples."""
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                out = before[:]
                for j in [1, *range(2, 16), 24, 25, 32, 33]:
                    out[j] = oracle.rng.getrandbits(32)
                result = VALUES[(case // 6 + n) % len(VALUES)]
                if off == REMOVE:
                    index = before[4]
                    assert 1 <= index <= length
                    # Clearing the node destroys its next field. Correct caller
                    # already captured next in s0 before entering the callee.
                    oracle.write(base + EFFECTS + index * 8, bytes(8))
                    oracle.write(CONTEXT + 10, b"\0\0")
                if off == AMOUNT and n == 0:
                    value = oracle.read(CONTEXT + 2, 1)[0] ^ 1
                    oracle.write(CONTEXT + 2, bytes([value]))
                if off == CARDCOUNT:
                    result = (
                        [0, 1, 0xFFFFFFFF, 0x80000000][(case // 6) % 4]
                        if n == 0
                        else [0, 0xFFFFFFFF, 1, 0x80000000][(case // 24) % 4]
                    )
                out[2] = result
                marker = base + RECORDS - 32
                oracle.store_word(marker, oracle.word(marker) + off)
                return out

            o.compare(base, case, state, regions, controlled)
            result = o.cpu.reg_read(UC_MIPS_REG_V0) & 0xFFFFFFFF
            trace = o.trace
            if root == 0xD8E90:
                assert [row[1][4] for row in trace if row[0] == REMOVE] == list(
                    range(1, length + 1)
                )
            elif root == 0xF4A04:
                calls = [row for row in trace if row[0] == AMOUNT]
                assert len(calls) == 2 and all(row[1][5] == 3000 for row in calls)
                # Controlled first provider flips owner; second then targets
                # the SAME low owner as the first, proving a fresh reread.
                first = case & 1
                expected_second = 1 - first if args.native_helpers else first
                assert [row[1][4] for row in calls] == [first, expected_second]
                assert result == 0
            elif root == 0x74870:
                calls = [row for row in trace if row[0] == PROPERTY]
                assert len(calls) == int(event == 8)
                if calls:
                    assert calls[0][1][4] == metadata & 8191
            elif root == 0x6E618:
                assert result in (0, 1)
        print(
            hex(root),
            hex(base),
            args.cases,
            "compact gate cases PASS; native helpers",
            args.native_helpers,
            flush=True,
        )
    o.require_coverage()
