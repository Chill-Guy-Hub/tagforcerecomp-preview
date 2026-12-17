"""Whole EU deferred receive/dispatch caller against local original MIPS.

Every native boundary is explicit and bounded; imports/providers are controlled.
The optional accounting mode executes the original accounting body instead.
"""

from pathlib import Path
import argparse, random, struct, sys, hashlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP, PRX_SHA256
from unicorn.mips_const import UC_MIPS_REG_V0

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
parser.add_argument("--native-account", action="store_true")
args = parser.parse_args()
ROOT, SIZE, TABLE = 0xEFB1C, 2380, 0x10A5D0
READ, READY, POLL, ACCOUNT, COPY, QUERY, SETUP, ADMIT = (
    0xF69F8,
    0xF68A4,
    0xF0468,
    0xEF910,
    0xF7650,
    0xFC150,
    0x486FC,
    0x65BF0,
)
BASE_DATA, FLAGS, STAGING, INDEX, COUNT, SIDE, MODES = (
    0x10C000,
    0x10C9D0,
    0x10C6D0,
    0x10CE64,
    0x10CE60,
    0x10C084,
    0x10C088,
)
SP = 0x08810000
blob = Path(args.prx).read_bytes()
assert hashlib.sha256(blob).hexdigest() == PRX_SHA256
words = struct.unpack_from("<595I", blob, 96 + ROOT)
external = {(word & 0x3FFFFFF) << 2 for word in words if word >> 26 == 3}
sh = struct.unpack_from("<I", blob, 32)[0]
for i in range(struct.unpack_from("<H", blob, 48)[0]):
    sec = struct.unpack_from("<10I", blob, sh + 40 * i)
    if sec[1] != 8 and sec[3] <= TABLE and TABLE + 128 <= sec[3] + sec[5]:
        entries = struct.unpack_from("<32I", blob, sec[4] + TABLE - sec[3])
        break
else:
    raise AssertionError("No original deferred command table")
# Every LUI denotes a module global or the common context-array base.
# Explicit pairs are resolved from actual original loads/stores, not guessed
# by names; the broad data region supplies all declared guest globals.
targets = {
    0x10C6D2,
    0x10C6D4,
    0x10E4EC,
    0x10C9D0,
    0x10C6D0,
    0x111C80,
    0x10A5D0,
    0x10C084,
    0x10C088,
    0x10D0A4,
    0x10CE64,
    0x10D070,
    0x10D074,
    0x10C9E0,
    0x111CD8,
    0x10D068,
    0x111CF8,
    0x111D1C,
    0x10C9D1,
    0x10C9DD,
    0x10C9DE,
    0x10C9DF,
    0x10CF88,
    0x10CE60,
    0x10CFB0,
}
targets |= {STAGING + i for i in range(0, 14, 2)}
native = {ACCOUNT: 368} if args.native_account else {}
if native:
    external.remove(ACCOUNT)
oracle = CallerOracle(
    args.prx,
    args.library,
    (ROOT, SIZE),
    external,
    targets,
    native,
    literal_lui={(ACCOUNT, 66): 0xFFF8, (ACCOUNT, 79): 0xFFF8} if native else {},
)


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    result = x.rng.getrandbits(32)
    if off == READ:
        assert state[4] == x.base + STAGING
        x.write(state[4], x.packet)
        result = x.read_length
    elif off == COPY:
        assert state[6] in (16, 24, 28, 48)
        assert x.base + BASE_DATA <= state[4] < x.base + 0x112000, (
            index,
            x.cpp,
            [hex(v) for v in state[4:7]],
            hex(state[31]),
            x.read(x.base + STAGING, 8).hex(),
            hex(x.word(x.base + TABLE + (index % 34) * 4)),
            [hex(t[0]) for t in x.trace],
        )
        assert x.base + BASE_DATA <= state[5] < x.base + 0x112000
        x.write(state[4], x.read(state[5], state[6]))
        result = state[4]
    elif off == ACCOUNT:
        assert state[5] == 0
        result = state[
            2
        ]  # Real accounting preserves the receiver's full length residue.
    elif off == READY:
        result = [0, 1, 0xFFFFFFFF][(index // 32) % 3]
    elif off == POLL:
        result = [0, 1, 0xFFFFFFFF][(index // 96) % 3]
    elif off in (QUERY, ADMIT):
        result = [0, 1, 0xFFFFFFFF][(index // 32) % 3]
    if index >= 2048 and index & 128:
        x.store_word(x.base + SIDE, (index + n) & 1)
        x.store_word(x.base + INDEX, (index + n) % 4)
        if off == ACCOUNT:
            x.write(
                x.base + STAGING, struct.pack("<H", [0, 3, 8, 16, 23, 32][index % 6])
            )
        if off in (QUERY, SETUP):
            address = x.base + 0x10CCE0 + (index % 4) * 24
            x.write(address + 2, bytes([(index + n) & 1, ((index + n) % 4) << 4]))
    for j in range(1, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x09F5B31C)
for base in [0x09E6B800, 0x09000000]:
    table = struct.pack("<32I", *(base + entry for entry in entries))
    for index in range(args.cases):
        command = index % 34
        data = bytearray(rng.randbytes(0x6000))
        data[FLAGS - BASE_DATA] = (index & 0xFE) | (1 if index % 29 == 0 else 0)
        struct.pack_into("<I", data, INDEX - BASE_DATA, index % 4)
        struct.pack_into(
            "<I", data, COUNT - BASE_DATA, [0xFFFFFFFF, 0, 1, 2, 5][(index // 34) % 5]
        )
        struct.pack_into("<I", data, SIDE - BASE_DATA, (index // 7) & 1)
        struct.pack_into(
            "<II", data, MODES - BASE_DATA, *([0, 1] if index & 32 else [1, 0])
        )
        packet = bytearray(rng.randbytes(260))
        struct.pack_into("<H", packet, 0, command)
        if command in (15, 18, 19, 24, 26, 28):
            struct.pack_into("<H", packet, 2, index % 4)
        if command in (15, 19):
            struct.pack_into("<H", packet, 2, [0, 1, 3, 65535][(index // 34) % 4])
        if command in (11, 12):
            struct.pack_into("<H", packet, 2, [0, 1, 2, 32][(index // 34) % 4])
        if command == 10:
            struct.pack_into("<H", packet, 2, [0, 1, 2, 3, 65535][(index // 34) % 5])
        # The copied context covers both owners, admission flags and full key bits.
        if command == 24:
            struct.pack_into("<H", packet, 4, 4348)
            packet[6] = (index // 34) & 1
            packet[7] = ((index // 68) % 4) << 4
            struct.pack_into(
                "<H",
                packet,
                8,
                (((index // 34) & 511) << 6) | ([0, 2, 4, 6][(index // 102) % 4]),
            )
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[29], state[31] = 0, SP, STOP
        oracle.packet = bytes(packet)
        oracle.read_length = [0, 1, 23, 24, 26, 50, 0xFFFFFFFF, 0x80000000][
            (index // 34) % 8
        ]
        oracle.compare(
            base,
            index,
            state,
            [
                (base + TABLE, table),
                (base + BASE_DATA, bytes(data)),
                (SP - 64, rng.randbytes(96)),
            ],
            controlled,
        )
        if index < 2048:
            blocked = data[FLAGS - BASE_DATA] & 1
            result = oracle.cpu.reg_read(UC_MIPS_REG_V0)
            if blocked:
                assert result == 1 and not oracle.trace
                assert oracle.read(base + STAGING, 2) == bytes(
                    data[STAGING - BASE_DATA : STAGING - BASE_DATA + 2]
                )
            elif not oracle.read_length:
                expected = 1 if (index // 32) % 3 != 0 and (index // 96) % 3 == 0 else 0
                assert result == expected, (index, result, expected)
                if not expected:
                    assert oracle.word(base + 0x111C80) == 1
            elif command in (1, 4, 5, 32, 33):
                assert result == 0 and oracle.word(base + 0x111C80) == 1, index
            elif command == 25:
                assert result == 1 and oracle.word(base + 0x10CF88) == 0
                if oracle.read_length < 24:
                    assert oracle.counts.get(COPY, 0) == 0
                else:
                    count = struct.unpack_from("<I", data, COUNT - BASE_DATA)[0]
                    signed = count - (1 << 32) if count & (1 << 31) else count
                    amount = 24 if signed < 2 else 48
                    relative = (count - (1 if signed < 2 else 2)) & 0xFFFFFFFF
                    destination = (base + 0x10CCE0 + relative * 24) & 0xFFFFFFFF
                    assert oracle.read(destination, amount) == bytes(
                        packet[2 : 2 + amount]
                    ), index
            elif command in (26, 28):
                assert result == 1 and oracle.word(base + INDEX) == index % 4
                assert oracle.read(
                    base + FLAGS + (14 if command == 26 else 13), 1
                ) == bytes(1)
                assert oracle.read(base + FLAGS + 1, 1)[0] & (
                    4 if command == 26 else 16
                )
            elif command in (11, 12):
                rows = struct.unpack_from("<H", packet, 2)[0]
                assert result == 1 and oracle.word(base + 0x10CFB0) == rows
                for row_index in range(rows):
                    code, low, high = struct.unpack_from(
                        "<3H", packet, 4 + row_index * 6
                    )
                    assert oracle.read(base + 0x10CFB8 + row_index, 1)[0] == code & 255
                    assert oracle.word(base + 0x10CFD8 + row_index * 4) == low | (
                        high << 16
                    )
            elif command in (15, 19):
                assert (
                    result == 1
                    and oracle.word(base + INDEX)
                    == struct.unpack_from("<H", packet, 2)[0]
                )
            elif command == 31:
                assert result == 1 and oracle.read(base + 0x111D1C, 16) == bytes(
                    packet[2:18]
                )

    print(
        hex(base),
        args.cases,
        "deferred dispatcher cases passed; native account",
        args.native_account,
        flush=True,
    )
oracle.require_coverage()
