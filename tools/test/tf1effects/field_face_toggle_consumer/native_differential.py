"""Full EU field-face consumer, preserving native boundaries and all registers.

The optional native-helpers mode executes the original publisher, notification
wait wrapper and field-bit writer. Actual UI callback/readiness and cleanup/key
helpers stay explicit controlled endpoints. It is not game-runtime proof.
"""

from pathlib import Path
import argparse
import random
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
parser.add_argument("--native-helpers", action="store_true")
parser.add_argument("--native-cleanup", action="store_true")
args = parser.parse_args()
ROOT, PUBLISH, WAIT, WRITE, CLEANUP, ADD = (
    0xD11FC,
    0xF7588,
    0xF75D0,
    0xD8044,
    0xD9730,
    0x48688,
)
CALLBACK, READINESS = 0x1000, 0xFBD50
PACKET, BUSY, PHASE, RECORDS, LAST, SERIAL, SIDE, PUBLISH_DATA = (
    0x10D0C0,
    0x10D8CC,
    0x10D8D0,
    0x10E4EC,
    0x10C5C4,
    0x111C5C,
    0x10C084,
    0x112810,
)
REMOVE, REMOVE_REF = 0xD8AE0, 0xD8ED4
POOL = RECORDS + 10092
SP = 0x08810000
native = {PUBLISH: 72, WAIT: 52, WRITE: 148} if args.native_helpers else {}
external = (
    {CALLBACK, READINESS, CLEANUP, ADD}
    if args.native_helpers
    else {PUBLISH, WAIT, WRITE, CLEANUP, ADD}
)
if args.native_cleanup:
    native[CLEANUP] = 424
    external.discard(CLEANUP)
    external.update({REMOVE, REMOVE_REF})
oracle = CallerOracle(
    args.prx,
    args.library,
    (ROOT, 876),
    external,
    {
        PACKET,
        PACKET + 2,
        PACKET + 4,
        PACKET + 6,
        BUSY,
        PHASE,
        RECORDS,
        RECORDS + 58,
        RECORDS + 64,
        LAST,
        SERIAL,
        SIDE,
        PUBLISH_DATA,
        PUBLISH_DATA + 4,
        PUBLISH_DATA + 8,
        PUBLISH_DATA + 12,
        PUBLISH_DATA + 16,
        POOL,
    },
    native,
)


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    result = x.rng.getrandbits(32)
    if off in (WAIT, READINESS):
        assert state[4] in (71, 26, 67)
        result = [0, 0, 1, 0x80000000][(index // 128) % 4]
    elif off == WRITE:
        owner, position, bit, value = state[4:8]
        assert owner in (0, 1) and position <= 31 and bit in (1, 19)
        address = x.base + RECORDS + owner * 4012 + position * 20 + 64
        old = x.word(address)
        mask = 1 << (bit & 31)
        x.store_word(address, old | mask if value else old & ~mask)
    elif off in (PUBLISH, CALLBACK):
        assert state[4] in (71, 26, 67)
    elif off == ADD:
        assert state[4:6] == [28, 1]
        address = x.base + 0x10C2AC + 28 * 4
        x.store_word(address, x.word(address) + 1)
    elif off == REMOVE:
        assert state[4] == 1
        x.write(x.base + POOL + 8, bytes(8))
        for owner in (0, 1):
            for slot in range(32):
                address = x.base + RECORDS + owner * 4012 + 48 + slot * 20 + 10
                x.write(address, bytes(2))
    elif off == REMOVE_REF:
        assert state[6] == 1
    else:
        assert off == CLEANUP and state[4] in (0, 1) and state[5] <= 31
    if index & 512:
        # Mutation after calls proves fields, phase, side and guest locals are
        # reloaded at their actual native points. Saved packet scalars stay saved.
        owner = (index // 17) & 1
        position = (index // 7) % 32
        address = x.base + RECORDS + owner * 4012 + position * 20 + 48
        x.write(
            address + 6,
            struct.pack("<HH", (index + n) & 65535, (index * 3 + n) & 65535),
        )
        x.store_word(x.base + PHASE, [0, 3, 0xFFFFFFFF, 17][(index + n) % 4])
        x.store_word(x.base + SIDE, (index + n) % 3)
        x.store_word(SP - 64 + 56, 8 if index & 16 else 0)
        x.store_word(SP - 64 + 60, (index + n) ^ 1)
    for j in range(1, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x09F3C9FC)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        owner = (index // 16) & 1
        position = [0, 2, 4, 5, 10, 31][(index // 32) % 6]
        flags = index % 16
        phase = [0, 1, 2, 3, 4, 0xFFFFFFFF][(index // 192) % 6]
        if index < 384:
            phase = index // 64
            position = [0, 4][(index // 32) & 1]
        records = bytearray(rng.randbytes(8192))
        field = owner * 4012 + position * 20 + 48
        card = 0 if index % 29 == 0 else [1, 6550, 8191][index % 3]
        struct.pack_into("<H", records, field, card | 0xE000)
        struct.pack_into(
            "<HH",
            records,
            field + 6,
            index & 65535,
            [0, 1, 2, 65535][(index // 48) % 4],
        )
        if args.native_cleanup:
            for player in (0, 1):
                for slot in range(32):
                    struct.pack_into(
                        "<H", records, player * 4012 + 48 + slot * 20 + 10, 0
                    )
            struct.pack_into("<H", records, field + 10, 1)
        packet = struct.pack(
            "<4H", (owner << 15) | (index & 32767), position, index ^ 65535, flags
        )
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[29], state[31] = 0, SP, STOP
        regions = [
            (base + PACKET, packet),
            (base + RECORDS, bytes(records)),
            (base + BUSY, struct.pack("<II", 1, phase)),
            (base + SIDE, struct.pack("<I", owner if index & 32 else owner ^ 1)),
            (base + LAST, rng.randbytes(4)),
            (
                base + SERIAL,
                struct.pack(
                    "<I", [0, 65535, 0x7FFFFFFF, 0xFFFFFFFF][(index // 24) % 4]
                ),
            ),
            (base + 0x10C2AC + 28 * 4, struct.pack("<I", 0xFFFFFFFF)),
            (base + POOL, bytes(10) + bytes([3, 0]) + bytes(4)),
            (
                base + PUBLISH_DATA,
                struct.pack("<I", base + CALLBACK) + rng.randbytes(16),
            ),
            (SP - 128, rng.randbytes(160)),
        ]
        oracle.compare(base, index, state, regions, controlled)
        if index < 384:
            # Independent result/memory expectations for the six phase sweeps.
            # These fixtures have no boundary mutation and their waits complete.
            expected_phase = phase + 1 if card and phase in (0, 1, 2) else phase
            assert oracle.word(base + PHASE) == expected_phase, index
            expected_busy = 0 if not card or phase == 3 else 1
            assert oracle.word(base + BUSY) == expected_busy, index
            old_face = struct.unpack_from("<H", records, field + 8)[0]
            expected_face = (
                int(old_face == 0)
                if card and phase == 2 and not flags & 8
                else old_face
            )
            actual_face = struct.unpack(
                "<H", oracle.read(base + RECORDS + field + 8, 2)
            )[0]
            assert actual_face == expected_face, (index, actual_face, expected_face)
            publishes = 0
            if card and phase == 0:
                publishes = int(bool(flags & 1)) + int(bool(flags & 4))
            elif card and phase == 1:
                publishes = 1
            elif card and phase == 2:
                publishes = int(bool(flags & 4))
            assert (
                oracle.counts.get(CALLBACK if args.native_helpers else PUBLISH, 0)
                == publishes
            ), index

    print(
        hex(base),
        args.cases,
        "face-toggle cases passed; native helpers",
        args.native_helpers,
        "native cleanup",
        args.native_cleanup,
        flush=True,
    )
oracle.require_coverage()
