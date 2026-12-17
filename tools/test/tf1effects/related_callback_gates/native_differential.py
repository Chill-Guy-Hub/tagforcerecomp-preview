"""Whole EU related callback gates against hash-gated original instructions.

Providers mutate ownership, preparation state and caller-saved registers.
Native mode configures real protocol26/finish and queue dependencies for two
roots. Other providers have controlled bounded contracts.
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
p.add_argument("--cases", type=int, default=2048)
p.add_argument("--native-helpers", action="store_true")
p.add_argument(
    "--field-matrix",
    action="store_true",
    help="Use independent LP/hand/deck values for four record-reading roots",
)
a = p.parse_args()
ROOTS = [
    (0x74958, 80),
    (0x8C9BC, 80),
    (0xB1D08, 80),
    (0x2DF50, 84),
    (0x4901C, 84),
    (0x9507C, 84),
    (0x95CB8, 84),
    (0xF4FC4, 84),
    (0x75DB4, 88),
    (0xC37E8, 88),
]
PROPERTY, REQUEST, COORD13, REQUEST7, LOOKUP, PREPARE = (
    0xFC160,
    0xBE1CC,
    0xB88B4,
    0x2DC04,
    0x48D74,
    0x49070,
)
QUERY, FINISH, HAND, AMOUNT, NEXT, COORD, DEST = (
    0xC310C,
    0xC05F8,
    0xBEBFC,
    0xBD2B0,
    0x67910,
    0xD761C,
    0xC31CC,
)
QUEUE, MIRROR = 0xCD700, 0xF7468
CTX, PREV, ROW, SP = 0x08801000, 0x08801100, 0x08801200, 0x08810000
RECORDS, METADATA, FLAG = 0x10E4EC, 0x110458, 0x10CFA0
TARGETS = {
    RECORDS,
    RECORDS + 12,
    RECORDS + 16,
    RECORDS + 0x11C,
    FLAG,
    0x111C58,
    0x10C088,
    0x10D8C8,
    0x10D0C8,
    0x10D0CA,
    0x10D0CC,
    0x10D0CE,
    0x10D0C0,
    0x112804,
    0x112808,
    0x11280C,
}
VALUES = [
    0,
    1,
    2,
    7,
    8,
    0xFFFF,
    0x10000,
    0x7FFFFFFE,
    0x7FFFFFFF,
    0x80000000,
    0xFFFFFFFE,
    0xFFFFFFFF,
]
OWNERS = [0, 1, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
blob = Path(a.prx).read_bytes()
for root, size in ROOTS:
    if a.field_matrix and root not in (0xB1D08, 0x2DF50, 0x95CB8, 0xF4FC4):
        continue
    if a.native_helpers and root not in (0x9507C, 0xF4FC4):
        continue
    words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + root)
    external = {(w & 0x3FFFFFF) << 2 for w in words if w >> 26 == 3}
    native = {}
    if a.native_helpers and root in (0x9507C, 0xF4FC4):
        native[FINISH if root == 0x9507C else AMOUNT] = 48 if root == 0x9507C else 56
        native[QUEUE], native[MIRROR] = 216, 104
    o = CallerOracle(
        a.prx,
        a.library,
        (root, size),
        external - native.keys(),
        TARGETS,
        native=native,
        literal_lui={(AMOUNT, 0): 1} if AMOUNT in native else {},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xCA110000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            owner = OWNERS[case % 6]
            index = VALUES[(case // 6) % len(VALUES)]
            flag = VALUES[(case // 72) % len(VALUES)]
            state[4], state[5], state[6] = owner, index, flag
            if root not in (0xB1D08, 0x2DF50, 0xC37E8):
                state[4] = CTX
            if root == 0x8C9BC:
                state[5] = PREV
            event = (case // 6) % 64
            key = [0, 1, 255, 256, 511, 512, 0xFFFF][(case // 384) % 7]
            source = (rng.getrandbits(16) & 0xF03E) | (event << 6) | (case & 1)
            card = [0, 5312, 5313, 0xFFFF][(case // 384) % 4]
            half = rng.getrandbits(16)
            regions = [
                (SP - 128, rng.randbytes(160)),
                (CTX, rng.randbytes(24)),
                (PREV, rng.randbytes(24)),
                (ROW, rng.randbytes(16)),
                (base + 0x10C000, rng.randbytes(0x7000)),
                (0x08803FF0, rng.randbytes(0x4110)),
            ]

            def patch(address, value, fmt="I"):
                width = struct.calcsize("<" + fmt)
                for j, (start, data) in enumerate(regions):
                    if start <= address <= start + len(data) - width:
                        buf = bytearray(data)
                        struct.pack_into("<" + fmt, buf, address - start, value)
                        regions[j] = start, bytes(buf)
                        return
                raise AssertionError(hex(address))

            patch(CTX, card, "H")
            patch(CTX + 2, source, "H")
            patch(CTX + 4, half, "H")
            patch(CTX + 20, key, "H")
            patch(PREV + 2, case % 256, "B")
            patch(ROW + 8, VALUES[(case // 18) % len(VALUES)])
            record_fields = {}
            for side in range(2):
                for field_index, off in enumerate((0, 12, 16)):
                    value_index = case // 24 + side + off
                    if a.field_matrix:
                        value_index = case // 6 + side * 2 + field_index * 3
                    value = VALUES[value_index % len(VALUES)]
                    record_fields[side, off] = value
                    patch(base + RECORDS + side * 4012 + off, value)
                patch(base + RECORDS + side * 4012 + 0x11C, rng.getrandbits(32))
            metadata = rng.getrandbits(16)
            patch(base + METADATA + (key & 511) * 4, metadata, "H")
            original_flag = VALUES[(case // 36) % len(VALUES)]
            patch(base + FLAG, original_flag)
            patch(base + 0x111C58, rng.getrandbits(32))
            patch(base + 0x10C088, (case // 24) % 4)
            patch(base + 0x10D8C8, [0, 1, 255, 256, 0xFFFFFFFF][(case // 96) % 5])
            patch(base + 0x112804, (case // 48) % 2)
            patch(base + 0x112808, [0, 2046, 2047, 0xFFFFFFFF][(case // 192) % 4])
            patch(base + 0x11280C, 0x08804000)

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                out = before[:]
                for j in [1, *range(2, 16), 24, 25, 32, 33]:
                    out[j] = oracle.rng.getrandbits(32)
                result = VALUES[(case // 6 + n) % len(VALUES)]
                if off == LOOKUP:
                    result = 0 if (case // 6) % 3 == 0 else ROW
                    out[9] = PREV
                elif off == PREPARE:
                    assert oracle.word(base + FLAG) == 1
                    assert before[4] == PREV
                    oracle.store_word(base + FLAG, 0xFFFFFFFF)
                elif off == QUERY:
                    oracle.write(CTX + 2, bytes([oracle.read(CTX + 2, 1)[0] ^ 1]))
                elif off == COORD:
                    result = PREV
                out[2] = result
                marker = base + 0x112900
                oracle.store_word(marker, oracle.word(marker) + off)
                return out

            o.compare(base, case, state, regions, controlled)
            result = o.cpu.reg_read(UC_MIPS_REG_V0) & 0xFFFFFFFF
            if root in (0x8C9BC, 0x9507C, 0x95CB8, 0xF4FC4):
                assert result == 0
            if root == 0x74958:
                calls = [r for r in o.trace if r[0] == PROPERTY]
                assert len(calls) == int(event == 8)
                if calls:
                    assert calls[0][1][4] == metadata & 8191
            if root == 0x4901C:
                calls = [r for r in o.trace if r[0] == PREPARE]
                assert o.word(base + FLAG) == (0 if calls else original_flag)
                if not calls:
                    assert result == 0xFFFFFFFF
            if root == 0xC37E8 and index & 0x80000000:
                assert not o.trace and result == state[2]
            if root == 0xF4FC4:
                opposite = 1 - (case & 1)
                adjusted = (record_fields[opposite, 0] + 1) & 0xFFFFFFFF
                signed_word = (
                    adjusted if adjusted < 0x80000000 else adjusted - 0x100000000
                )
                expected_half = (signed_word // 2) & 0xFFFFFFFF
                calls = [row for row in o.trace if row[0] == AMOUNT]
                assert len(calls) == 1
                assert calls[0][1][2] == adjusted
                assert calls[0][1][4:6] == (opposite, expected_half)
            if root == 0x95CB8:
                opposite = 1 - (case & 1)
                calls = [row for row in o.trace if row[0] == HAND]
                assert len(calls) == 1
                assert calls[0][1][4:6] == (
                    opposite,
                    (7 - record_fields[opposite, 12]) & 0xFFFFFFFF,
                )

        print(
            hex(root),
            hex(base),
            a.cases,
            "related gates PASS; native mode",
            a.native_helpers,
            flush=True,
        )
    o.require_coverage()
