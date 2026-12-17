"""Whole EU queue steps versus original MIPS, including explicit CFG-dead words.

No instruction bytes are embedded. Provider doubles return fresh/mutated records;
--native-helpers runs actual queue, ordinal lookup, ZoneF lookup, notification
and the new leaf's original body within their documented bounded fixtures.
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
parser.add_argument(
    "--mutate-providers",
    action="store_true",
    help="Mutate data at controlled providers to prove fresh reads",
)
args = parser.parse_args()
ROOTS = [
    (0x7B4AC, 156),
    (0xBF83C, 164),
    (0xC3068, 164),
    (0xC41B0, 152),
    (0xC4EBC, 180),
    (0xDF1D4, 192),
]
QUEUE, MIRROR, FINISH, ORDINAL, COORDINATE = 0xCD700, 0xF7468, 0xC05F8, 0x47820, 0xD761C
NOTIFY, FIND, PROPERTY, VALID, EFFECTIVE, LEAF, LINK = (
    0xA9E94,
    0xDF014,
    0xFC1C8,
    0xFC1F0,
    0xDF3F0,
    0xDF1D4,
    0xDA350,
)
SEND = 0xEFA80
SP, CONTEXT, RECORDS = 0x08810000, 0x08801000, 0x08802000
FIELD, METADATA = 0x10E51C, 0x110458
PHASE, COUNT, SIDE = 0x10CF88, 0x111CB4, 0x111C60
MODE, QUEUE_COUNT, QUEUE_DATA = 0x10C088, 0x10D8C8, 0x10D0C8
MIRROR_MODE, MIRROR_COUNT, MIRROR_BUFFER = 0x112804, 0x112808, 0x11280C
ORDINAL_COUNT, ORDINAL_DATA, ORDINAL_TABLE = 0x10D8E8, 0x10D8EC, 0x10E0EC
BASERECORD = 0x10E4EC
VALUES = [0, 1, 2, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
OWNERS = [0, 1, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
UIDS = [0, 1, 63, 127, 1023, 0x40000000, 0x80000000, 0xFFFFFFFF]
blob = Path(args.prx).read_bytes()


def signed(v):
    """Signed interpretation of one guest word."""
    return v - (0x100000000 if v & 0x80000000 else 0)


def static_reachable(root, size):
    """Traverse actual root words, respecting constant branches and delay slots.

    All conditional register branches take both possible outcomes. JAL returns
    to pc+8; the only indirect exit is JR ra. Reject unfamiliar control flow.
    """
    words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + root)
    todo, seen = [0], set()
    while todo:
        pc = todo.pop()
        if pc in seen:
            continue
        assert 0 <= pc < size
        seen.add(pc)
        w = words[pc // 4]
        op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        if op == 0 and w & 63 == 8:
            assert rs == 31
            seen.add(pc + 4)
        elif op in (2, 3):
            seen.add(pc + 4)
            todo.append(pc + 8 if op == 3 else ((w & 0x3FFFFFF) << 2) - root)
        elif op in (1, 4, 5, 6, 7, 20, 21, 22, 23):
            target = pc + 4 + 4 * struct.unpack("<h", struct.pack("<H", w & 65535))[0]
            always = op in (4, 20) and rs == rt
            never = op in (5, 21) and rs == rt
            if not never:
                seen.add(pc + 4)
                todo.append(target)
            if not always:
                if op not in (20, 21, 22, 23):
                    seen.add(pc + 4)
                todo.append(pc + 8)
        else:
            todo.append(pc + 4)
    return seen


def relocation_targets(bodies):
    """Read reviewed LUI/load pairs from these exact local original bodies."""
    targets = set()
    for start, size in bodies:
        words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + start)
        for j, w in enumerate(words):
            if w >> 26 != 15:
                continue
            reg = (w >> 16) & 31
            for low in words[j + 1 :]:
                if (
                    low >> 26 in (9, 32, 35, 36, 37, 40, 41, 43)
                    and (low >> 21) & 31 == reg
                ):
                    targets.add(
                        ((w & 65535) << 16)
                        + signed((low & 65535) | (0xFFFF0000 if low & 0x8000 else 0))
                    )
                    break
            else:
                raise AssertionError((hex(start), j, "unpaired LUI"))
    return targets


for root, size in ROOTS:
    words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + root)
    externals = {(w & 0x3FFFFFF) << 2 for w in words if w >> 26 == 3}
    native = {}
    if args.native_helpers:
        if root != LEAF:
            native[QUEUE], native[MIRROR] = 216, 104
        if root == 0x7B4AC:
            native[FINISH] = 48
        if root == 0xBF83C:
            native[ORDINAL] = 100
        if root == 0xC3068:
            native[NOTIFY] = 388
            externals.add(SEND)
        if root == 0xC41B0:
            native[FIND] = 116
        if root == 0xC4EBC:
            native[LEAF] = 192
            externals.update((EFFECTIVE, VALID, LINK))
    externals -= native.keys()
    oracle = CallerOracle(
        args.prx,
        args.library,
        (root, size),
        externals,
        relocation_targets([(root, size), *native.items()]),
        native=native,
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    dead = set(range(0, size, 4)) - static_reachable(root, size)
    assert dead == ({0x3C, 0x54, 0x78, 0x8C} if root == 0x7B4AC else set())
    for base in (0x09E6B800, 0x09000000):
        for case in range(args.cases):
            rng = random.Random(root * 31 + case + 0x57205A)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            owner = state[4] = OWNERS[case % 6]
            slot = state[5] = [0, 1, 4, 5, 10, 0xFFFFFFFF, 0x40000000][(case // 6) % 7]
            state[6] = VALUES[(case // 6) % len(VALUES)]
            uid = UIDS[(case // 6) % 8]
            if root == 0xC41B0:
                state[5] = uid
            phase = [126, 127, 128, 0, 125, 129, 0xFFFFFFFF, 0x80000000][
                (case // 6) % 8
            ]
            if root == 0x7B4AC:
                state[4] = CONTEXT if phase in (126, 127) else 0
            count = [0, 1, 2, 5, 0xFFFFFFFF, 0x80000001][(case // 6) % 6]
            regions = [
                (SP - 160, rng.randbytes(192)),
                (CONTEXT, rng.randbytes(24)),
                (RECORDS, rng.randbytes(512)),
                (0x08803FF0, rng.randbytes(0x4110)),
                (base + 0x10C080, rng.randbytes(0x1020)),
                (base + 0x10D0C0, rng.randbytes(0x1200)),
                (base + 0x10E4AC, rng.randbytes(0x3200)),
                (base + 0x111C40, rng.randbytes(0x100)),
                (base + MIRROR_MODE, bytes(16)),
            ]

            def patch(address, value, fmt="I"):
                """Change only a declared guest fixture region."""
                width = struct.calcsize("<" + fmt)
                for j, (start, data) in enumerate(regions):
                    if start <= address <= start + len(data) - width:
                        buf = bytearray(data)
                        struct.pack_into("<" + fmt, buf, address - start, value)
                        regions[j] = start, bytes(buf)
                        return
                raise AssertionError(hex(address))

            patch(base + PHASE, phase)
            patch(base + COUNT, count)
            patch(base + MODE, (case // 96) % 4)
            patch(base + MODE + 4, (case // 96 + 1) % 4)
            patch(
                base + QUEUE_COUNT, [0, 1, 254, 255, 256, 0xFFFFFFFF][(case // 12) % 6]
            )
            patch(base + MIRROR_MODE, (case // 48) % 2)
            patch(base + MIRROR_COUNT, [0, 1, 2046, 2047, 0xFFFFFFFF][(case // 48) % 5])
            patch(base + MIRROR_BUFFER, 0x08804000)
            patch(base + 0x111C58, rng.getrandbits(32))
            patch(base + SIDE, case & 1)
            patch(base + 0x111C7C, (case // 6) % 2)
            # Native notification code36 cannot enter the23/4/3 owner override;
            # compare its suppression, append and bounded send paths explicitly.
            patch(base + 0x10CFB4, (case // 12) % 2)
            patch(base + 0x10CFA8, (case // 24) % 2)
            patch(base + 0x10CFB0, [0, 1, 31, 32, 0xFFFFFFFF][(case // 48) % 5])
            patch(base + 0x10CFAC, rng.getrandbits(32))
            lookup_count = [0, 1, 2, 5][(case // 36) % 4]
            patch(base + ORDINAL_COUNT, lookup_count)
            for k in range(6):
                patch(base + ORDINAL_TABLE + k * 2, ((6 - k) & 255) << 8, "H")
                patch(base + ORDINAL_DATA + k * 4, rng.getrandbits(32))
            for side in range(2):
                patch(base + BASERECORD + side * 4012 + 28, 3)
                for k in range(3):
                    # UID0/1/63 and changed positions; other raw UIDs must fail
                    # actual native lookup even when a controlled gate accepts.
                    key = [63, 0, 1][k]
                    packed = ((key & 1) << 13) | ((key >> 1) << 22) | 0x123
                    patch(base + BASERECORD + side * 4012 + 2688 + k * 4, packed)
            metadata_half = rng.getrandbits(16)
            patch((base + METADATA + uid * 4) & 0xFFFFFFFF, metadata_half, "H")
            slot_address = (base + FIELD + (owner & 1) * 4012 + slot * 20) & 0xFFFFFFFF
            patch(slot_address + 12, [0, 1, 0xFFFF, 0x8000][(case // 84) % 4], "H")
            initial_half = next(
                struct.unpack_from("<H", data, slot_address + 12 - start)[0]
                for start, data in regions
                if start <= slot_address + 12 <= start + len(data) - 2
            )

            def controlled(o, off, before):
                """Fresh pointers, full signed results and deliberate volatile clobbers."""
                n = o.counts.get(off, 0)
                o.counts[off] = n + 1
                after = before[:]
                for j in [1, *range(2, 16), 24, 25, 32, 33]:
                    after[j] = o.rng.getrandbits(32)
                result = VALUES[(case // 6) % len(VALUES)]
                if off in (ORDINAL, COORDINATE):
                    # Successive ordinal calls return different records; the
                    # second call mutates the first record after its bit read.
                    result = RECORDS + 16 * (n % 8)
                    if off == ORDINAL and n & 1:
                        o.write(RECORDS + 16 * ((n - 1) % 8) + 1, b"\xff")
                elif off == FIND:
                    result = [0, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF][(case // 6) % 5]
                elif off == EFFECTIVE:
                    result = (
                        5292
                        if (case // 42 + n) % 3 == 0
                        else [0, 1, 0xFFFFFFFF, 5292][(case // 6 + n) % 4]
                    )
                elif off == VALID:
                    result = [0, 1, 2, 0xFFFFFFFF][(case // 48) % 4]
                elif off == LINK:
                    result = [0, 1, 0xFFFF, 0x1FFFF, 0xFFFF0001][(case // 168) % 5]
                elif off == LEAF:
                    result = [0, 1, 0xFFFF, 0x80000000][(case // 168) % 4]
                if args.mutate_providers:
                    if off == ORDINAL:
                        o.store_word(base + COUNT, 0x80000000)
                    elif off in (EFFECTIVE, VALID, LINK):
                        o.write(
                            slot_address + 12,
                            struct.pack("<H", (case * 17 + off + n) & 65535),
                        )
                    elif off == FIND:
                        o.write(
                            (base + METADATA + uid * 4) & 0xFFFFFFFF,
                            struct.pack("<H", 0xC100 | (case & 255)),
                        )
                after[2] = result
                marker = base + 0x111D30
                o.store_word(marker, o.word(marker) + off)
                return after

            oracle.compare(base, case, state, regions, controlled)
            # Normative checks use the wire contract independently of C++
            # implementation/register-residue expressions.
            result = oracle.cpu.reg_read(UC_MIPS_REG_V0) & 0xFFFFFFFF
            packets = [tuple(row[1][4:8]) for row in oracle.trace if row[0] == QUEUE]
            if root == 0x7B4AC:
                assert result == (126 if phase == 127 else 127 if phase == 128 else 0)
                assert oracle.word(base + PHASE) == phase
            elif root == 0xC41B0:
                found = (
                    uid in (0, 1, 63)
                    if args.native_helpers
                    else signed(
                        [0, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF][(case // 6) % 5]
                    )
                    >= 0
                )
                zone = 12 if VALUES[(case // 6) % len(VALUES)] else 13
                expected = (
                    [
                        (
                            0x3F,
                            ((uid & 1023) << 6) | 30 | (owner & 1),
                            (zone << 1) | (owner & 1),
                            0,
                        )
                    ]
                    if found
                    else []
                )
                assert packets == expected, (hex(root), case, packets, expected)
                assert result == int(found)
                properties = [row for row in oracle.trace if row[0] == PROPERTY]
                assert len(properties) == int(found)
                if found:
                    assert (
                        properties[0][1][4]
                        == (
                            (0xC100 | (case & 255))
                            if args.mutate_providers and not args.native_helpers
                            else metadata_half
                        )
                        & 8191
                    )
            elif root == LEAF:
                second = (
                    5292
                    if (case // 42 + 1) % 3 == 0
                    else [0, 1, 0xFFFFFFFF, 5292][(case // 6 + 1) % 4]
                )
                accepted = [0, 1, 2, 0xFFFFFFFF][(case // 48) % 4] != 0
                link = [0, 1, 0xFFFF, 0x1FFFF, 0xFFFF0001][(case // 168) % 5]
                accepted = accepted and (
                    second != 5292 or (signed(slot) < 5 and link & 65535 != 65535)
                )
                observed_half = (
                    struct.unpack("<H", oracle.read(slot_address + 12, 2))[0]
                    if args.mutate_providers
                    else initial_half
                )
                assert result == (observed_half if accepted else 0), (
                    hex(root),
                    case,
                    result,
                    accepted,
                    initial_half,
                )
            elif root == 0xBF83C:
                ordinals = [row[1][4] for row in oracle.trace if row[0] == ORDINAL]
                expected = [
                    n
                    for n in range(max(signed((count - 1) & 0xFFFFFFFF) + 1, 0), 0, -1)
                    for _ in range(2)
                ]
                assert ordinals == expected
                assert len(packets) == len(expected) // 2
                assert all(
                    row[0] == (0x57 | (0x8000 if owner else 0))
                    and row[1] == 13
                    and row[3] == 0
                    for row in packets
                )

        print(
            hex(root),
            hex(base),
            args.cases,
            "whole queue-step cases PASS; native helpers",
            args.native_helpers,
            flush=True,
        )
    visited = oracle.visited[root]
    missing = set(range(0, size, 4)) - visited
    print(
        hex(root),
        len(visited),
        "of",
        size // 4,
        "root offsets; missing",
        [hex(v) for v in sorted(missing)],
        "CFG-dead",
        [hex(v) for v in sorted(dead)],
        flush=True,
    )
    assert missing == dead
    for off, length in native.items():
        print(
            "dependency",
            hex(off),
            len(oracle.visited[off]),
            "of",
            length // 4,
            "offsets; missing",
            [hex(v) for v in sorted(set(range(0, length, 4)) - oracle.visited[off])],
            flush=True,
        )
