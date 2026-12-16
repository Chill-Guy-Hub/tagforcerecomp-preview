"""Whole EU action dispatcher, every low12-bit opcode, all103 native boundaries.

Original table and route calls are read privately from the SHA-gated PRX. The
consumer bodies are controlled: these tests prove dispatcher ABI/effects, not
all103 consumers' semantics or full gameplay.
"""

from pathlib import Path
import argparse, random, struct, sys, hashlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP, PRX_SHA256
from unicorn.mips_const import UC_MIPS_REG_V0

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
args = parser.parse_args()
ROOT, SIZE, TABLE = 0xCD8C4, 1740, 0x10A21C
PACKET, BUSY, PHASE, ENTERED = 0x10D0C0, 0x10D8CC, 0x10D8D0, 0x111CAC
SP = 0x08810000
# The route inventory and original implementation use the same exact EU file.
blob = Path(args.prx).read_bytes()
assert hashlib.sha256(blob).hexdigest() == PRX_SHA256
sh = struct.unpack_from("<I", blob, 32)[0]
for i in range(struct.unpack_from("<H", blob, 48)[0]):
    sec = struct.unpack_from("<10I", blob, sh + 40 * i)
    if sec[1] != 8 and sec[3] <= TABLE and TABLE + 416 <= sec[3] + sec[5]:
        entries = struct.unpack_from("<104I", blob, sec[4] + TABLE - sec[3])
        break
else:
    raise AssertionError("No original action table")
assert entries[0] == 0xCDF7C
assert list(entries[1:]) == [0xCD90C + i * 16 for i in range(103)]
callees = []
for entry in entries[1:]:
    words = struct.unpack_from("<4I", blob, 96 + entry)
    assert words[0] >> 26 == 3 and words[1] == 0
    # Every route calls once and branches to the common restore/return path.
    assert words[2] >> 26 == 4 and (words[2] >> 16) & 1023 == 0
    target = entry + 12 + ((words[2] & 65535) - (65536 if words[2] & 32768 else 0)) * 4
    assert target in (0xCDF84, 0xCDF88)
    callees.append((words[0] & 0x3FFFFFF) << 2)
assert len(set(callees)) == 103
oracle = CallerOracle(
    args.prx, args.library, (ROOT, SIZE), set(callees), {ENTERED, PACKET, TABLE, BUSY}
)


def controlled(x, off, state):
    command = x.index & 4095
    assert 1 <= command <= 103 and off == callees[command - 1]
    assert state[1] == 1 and state[2] == x.incoming_r2
    assert state[3] == x.base + entries[command] and state[4] == x.base + TABLE
    assert state[5:12] == x.incoming_args
    assert state[29] == SP - 16 and state[31] == x.base + entries[command] + 8
    assert x.word(x.base + ENTERED) == 1
    assert not x.counts
    x.counts[off] = 1
    # A consumer owns busy/phase/packet and may change the dispatcher flag. No
    # cleanup, extra dispatch, result normalization or flag reset is permitted.
    x.store_word(x.base + ENTERED, [0, 5, 0xFFFFFFFF][command % 3])
    x.store_word(x.base + BUSY, [0, 1, 0x80000000][command % 3])
    x.store_word(x.base + PHASE, x.rng.getrandbits(32))
    x.write(x.base + PACKET, struct.pack("<4H", 0xFFFF, command, 0xBEEF, 0xCAFE))
    x.write(SP - 16, x.rng.randbytes(12))
    for j in range(1, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = [0, 1, 0xFFFFFFFF, 0x80000000][command % 4]
    return state


rng = random.Random(0x09F390C4)
for base in [0x09E6B800, 0x09000000]:
    table = struct.pack("<104I", *(base + entry for entry in entries))
    for owner in (0, 1):
        for command in range(4096):
            header = command | (((command * 7) & 7) << 12) | (owner << 15)
            packet = struct.pack("<H", header) + rng.randbytes(6)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            oracle.incoming_r2 = state[2]
            oracle.incoming_args = state[5:12]
            busy, phase, entered = [rng.getrandbits(32) for _ in range(3)]
            regions = [
                (base + TABLE, table),
                (base + PACKET, packet),
                (base + BUSY, struct.pack("<II", busy, phase)),
                (base + ENTERED, struct.pack("<I", entered)),
                (SP - 64, rng.randbytes(96)),
            ]
            oracle.compare(base, command, state, regions, controlled)
            result = oracle.cpu.reg_read(UC_MIPS_REG_V0)
            if 1 <= command <= 103:
                assert (
                    len(oracle.trace) == 1
                    and result == [0, 1, 0xFFFFFFFF, 0x80000000][command % 4]
                )
                assert oracle.word(base + ENTERED) == [0, 5, 0xFFFFFFFF][command % 3]
            else:
                assert not oracle.trace and result == state[2]
                assert (
                    oracle.word(base + BUSY) == 0 and oracle.word(base + PHASE) == phase
                )
                assert oracle.word(base + ENTERED) == 1
                assert oracle.read(base + PACKET, 8) == packet
    print(hex(base), "all4096 masked opcodes for both owners passed", flush=True)
oracle.require_coverage()
assert {entry - ROOT for entry in entries} <= oracle.visited[ROOT]
print(
    "All104 original table destinations and103 distinct consumer boundaries visited",
    flush=True,
)
