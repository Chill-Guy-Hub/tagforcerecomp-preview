"""Ten EU command producers against hash-gated local original instructions.

Controlled predicates prove each bounded producer ABI. --native-helpers also
runs the actual queue, queue mirror, slot setter and player bit getter; provider
and effect-list semantics beyond these boundaries remain controlled.
"""

import argparse
import random
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=2048)
parser.add_argument("--native-helpers", action="store_true")
parser.add_argument(
    "--boundary-matrix",
    action="store_true",
    help="Decouple owner/queue/mirror boundaries; use at least 1728 cases",
)
args = parser.parse_args()
# Actual whole function starts and sizes; no secondary entries in this group.
ROOTS = [
    (0xBD210, 88),
    (0xBD2E8, 80),
    (0xBD338, 80),
    (0xC0528, 112),
    (0xC0B88, 176),
    (0xC14E4, 156),
    (0xC15C4, 136),
    (0xC16C8, 124),
    (0xC1744, 152),
    (0xC17DC, 108),
]
QUEUE, MIRROR, GET_BIT, SET_BIT = 0xCD700, 0xF7468, 0xEA4DC, 0xD8044
QUERY_DEFAULT, QUERY36, SOURCE, EFFECT, KIND, FIND = (
    0xEA504,
    0xE7FD8,
    0xDA1DC,
    0xDADC0,
    0xDAF9C,
    0xDAE78,
)
SP, FIELD, STRIDE = 0x08810000, 0x10E51C, 4012
SLOT_FLAGS = FIELD + 16
PLAYER_BIT = 0x10E608
MODE, QUEUE_COUNT, QUEUE_DATA = 0x10C088, 0x10D8C8, 0x10D0C8
MIRROR_MODE, MIRROR_COUNT, MIRROR_BUFFER = 0x112804, 0x112808, 0x11280C
TARGETS = {
    SLOT_FLAGS,
    PLAYER_BIT,
    MODE,
    QUEUE_COUNT,
    QUEUE_DATA,
    QUEUE_DATA + 2,
    QUEUE_DATA + 4,
    QUEUE_DATA + 6,
    QUEUE_DATA - 8,
    MIRROR_MODE,
    MIRROR_COUNT,
    MIRROR_BUFFER,
}
VALUES = [
    0,
    1,
    2,
    0xFFFF,
    0x10000,
    0x10001,
    0x7FFFFFFF,
    0x80000000,
    0xFFFFFFFF,
    0xFFFF0001,
    0xFF00,
    0x100,
]
OWNERS = [0, 1, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
RESULTS = [0, 1, 2, 0x100, 0xFFFFFFFF, 0x80000000]
blob = Path(args.prx).read_bytes()


def signed(value):
    """Interpret a full guest word without Python's unlimited-width sign rules."""
    return value - 0x100000000 if value & 0x80000000 else value


def packet_expectation(root, state, predicate, default, actual_bit):
    """Independent packet contract, separate from register-residue comparison."""
    owner, value, third, fourth, fifth, sixth = state[4:10]
    h = lambda op, side=owner: op | (0x8000 if side else 0)
    if root == 0xBD210:
        return (
            (0x30, value & 0xFFFF, 1, 0)
            if signed(owner) < 0
            else (h(0x30), value & 0xFFFF, 0, 0)
        )
    if root in (0xBD2E8, 0xBD338):
        if not value:
            return None
        amount = 0xFFFF if signed(value) >= 65536 else value & 0xFFFF
        return h(0x25), amount, 2 if root == 0xBD2E8 else 3, 0
    if root == 0xC0528:
        request = value or default
        return None if request == actual_bit else (h(0x52), request & 0xFFFF, 0, 0)
    if root == 0xC0B88:
        return (
            None
            if fourth == actual_bit
            else (h(0x2A), value & 0xFFFF, third & 0xFFFF, fourth & 0xFFFF)
        )
    if root == 0xC14E4:
        return (
            None
            if predicate
            else (h(0x36, value), (third & 255) | ((fifth & 255) << 8), fourth, sixth)
        )
    if not predicate:
        return None
    if root == 0xC15C4:
        return h(0x37), (value & 255) | 0xA00, third & 0xFFFF, fourth & 0xFFFF
    if root == 0xC16C8:
        return h(0x37), (value & 255) | 0x100, third & 0xFFFF, fourth & 0xFFFF
    if root == 0xC1744:
        return (
            h(0x37),
            (value & 255) | ((fourth & 255) << 8),
            third & 0xFFFF,
            (fifth & 255) | 0x100,
        )
    assert root == 0xC17DC
    return h(0x38), (value & 255) | ((predicate & 255) << 8), 0, 0


for root, size in ROOTS:
    words = struct.unpack_from("<" + "I" * (size // 4), blob, 96 + root)
    calls = {(word & 0x3FFFFFF) << 2 for word in words if word >> 26 == 3}
    native = {}
    if args.native_helpers:
        native[QUEUE], native[MIRROR] = 216, 104
        if root == 0xC0528:
            native[GET_BIT] = 40
        if root == 0xC0B88:
            native[SET_BIT] = 148
    oracle = CallerOracle(
        args.prx,
        args.library,
        (root, size),
        calls - native.keys(),
        TARGETS,
        native=native,
        literal_lui={(root, 3): 1} if root in (0xBD2E8, 0xBD338) else {},
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    # Native queue entry is observed at the real PC. This is separate from
    # the oracle's controlled-import trace and also checks raw full-width args.
    queue_calls = {True: [], False: []}
    capture = oracle.capture

    def observed_capture(off, state):
        capture(off, state)
        if off == QUEUE:
            queue_calls[oracle.cpp].append(tuple(state[4:8]))

    oracle.capture = observed_capture

    for base in (0x09E6B800, 0x09000000):
        for case in range(args.cases):
            rng = random.Random(0xC0250000 + root * 19 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            for j in range(6):
                state[4 + j] = VALUES[
                    (case // (len(VALUES) ** (j % 2)) + j * 3) % len(VALUES)
                ]
            state[4] = OWNERS[case % len(OWNERS)]
            if case >= 512:
                for j in range(4, 12):
                    state[j] = rng.getrandbits(32)
                state[4] = OWNERS[case % len(OWNERS)]
            if root == 0xC0B88:
                # Explicit mapped prefix and 32-bit wrapping alias; these raw
                # slot tests are not assertions about legal game traffic.
                state[5] = [0, 1, 10, 0xFFFFFFFF, 0x40000000][case % 5]
                state[6] = [0, 1, 31, 32, 63, 0xFFFFFFFF][(case // 5) % 6]
                state[7] = [0, 1, 2, 0xFFFFFFFF][(case // 30) % 4]
            predicate = RESULTS[(case // 6) % len(RESULTS)]
            default = RESULTS[(case // 36) % len(RESULTS)]
            bit_value = (case // 216) & 1
            if args.boundary_matrix:
                state[4] = OWNERS[(case // 288) % 6]
                predicate = RESULTS[(case // 288) % 6]
                if root == 0xC0528:
                    state[5] = VALUES[case % 12]
                    default = RESULTS[(case // 12) % 6]
                    bit_value = (case // 72) & 1
            regions = [
                (SP - 128, rng.randbytes(160)),
                (base + FIELD - 64, rng.randbytes(0x2100)),
                (base + MODE - 8, rng.randbytes(32)),
                (base + QUEUE_DATA - 8, rng.randbytes(0x820)),
                (base + MIRROR_MODE, bytes(16)),
                (0x08801FF0, rng.randbytes(0x4110)),
            ]
            queue_count = [0, 1, 255, 256, 257, 0xFFFFFFFF][(case // 6) % 6]
            mode = [0, 1, 2, 3][(case // 36) % 4]
            mirror_enabled = (case // 144) % 2
            if args.boundary_matrix:
                queue_count = [0, 1, 255, 256, 257, 0xFFFFFFFF][case % 6]
                mode = (case // 6) % 4
                mirror_enabled = (case // 24) % 2

            def patch(address, value):
                for j, (start, data) in enumerate(regions):
                    if start <= address <= start + len(data) - 4:
                        buf = bytearray(data)
                        struct.pack_into("<I", buf, address - start, value)
                        regions[j] = start, bytes(buf)
                        return
                raise AssertionError(hex(address))

            patch(base + MODE, mode)
            patch(base + QUEUE_COUNT, queue_count)
            patch(base + MIRROR_MODE, mirror_enabled)
            patch(
                base + MIRROR_COUNT,
                [0, 1, 2046, 2047, 2048, 0xFFFFFFFF][(case // 12) % 6],
            )
            if args.boundary_matrix:
                patch(
                    base + MIRROR_COUNT,
                    [0, 1, 2046, 2047, 2048, 0xFFFFFFFF][(case // 48) % 6],
                )
            patch(base + MIRROR_BUFFER, 0x08802000)
            patch(base + PLAYER_BIT + (state[4] & 1) * STRIDE, bit_value << 1)
            if root == 0xC0B88:
                slot_address = (
                    base + SLOT_FLAGS + (state[4] & 1) * STRIDE + state[5] * 20
                ) & 0xFFFFFFFF
                patch(slot_address, bit_value << (state[6] & 31))

            def controlled(o, off, before):
                after = before[:]
                # Every caller-saved integer register and HI/LO can change;
                # saved registers and SP/RA obey the original native ABI.
                for j in [1, *range(2, 16), 24, 25, 32, 33]:
                    after[j] = o.rng.getrandbits(32)
                after[2] = (
                    default
                    if off == QUERY_DEFAULT
                    else bit_value if off == GET_BIT else predicate
                )
                # Visible side effect at each boundary, compared before later
                # calls as well as on return; no synthetic game transport.
                marker = base + FIELD - 64
                o.store_word(marker, o.word(marker) + off)
                return after

            queue_calls = {True: [], False: []}
            oracle.compare(base, case, state, regions, controlled)
            expected = packet_expectation(root, state, predicate, default, bit_value)
            expected_calls = [] if expected is None else [expected]
            # Native dependency callback also executes the actual queue entry.
            assert queue_calls[False] == expected_calls * (
                2 if args.native_helpers else 1
            ), (
                hex(root),
                case,
                "native packet",
                queue_calls[False],
                expected_calls,
            )
            # CallerOracle captures native imports in the MIPS side. In C++
            # fresh dependency mode the entry capture identifies itself MIPS;
            # full traces/outputs are compared by CallerOracle separately.
            if not args.native_helpers:
                assert queue_calls[True] == expected_calls
        print(
            hex(root),
            hex(base),
            args.cases,
            "producer cases PASS",
            "native helpers",
            args.native_helpers,
            flush=True,
        )
    oracle.require_coverage()
