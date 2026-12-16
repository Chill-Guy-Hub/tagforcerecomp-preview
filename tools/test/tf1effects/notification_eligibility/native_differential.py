"""Whole EU notification eligibility with the original immutable dispatch table.

Tests load all original code/table bytes privately from the SHA-gated PRX. A
control-flow overapproximation explicitly reports dead blocks rather than
silently dropping them or claiming every physical instruction was executed.
"""

from pathlib import Path
import argparse, random, struct, sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=4096)
args = parser.parse_args()
ROOT, SIZE, TABLE = 0xAA0C0, 1388, 0x10A0F8
FIRST, SECOND = 0xFC150, 0xFC210
COUNT, CODES, MODES, TURN = 0x10CFB0, 0x10CFB8, 0x10C088, 0x111C60
SP = 0x08810000
CARDS = [
    5549,
    5616,
    4894,
    6278,
    6140,
    5234,
    4952,
    5856,
    5624,
    5619,
    5574,
    5490,
    5400,
    5114,
    4836,
    4813,
    4688,
    4687,
    6817,
    6542,
    6493,
    6446,
    6364,
    6360,
    5135,
    4823,
    4954,
    4946,
    4942,
    5404,
    4947,
    6825,
    6763,
    6678,
    6494,
    5557,
    4939,
    4955,
    4941,
    4940,
    4948,
    6824,
    4851,
    6092,
    4348,
    0,
    65535,
    0x10000 + 4942,
    0xFFFFFFFF,
]
oracle = CallerOracle(
    args.prx,
    args.library,
    (ROOT, SIZE),
    {FIRST, SECOND},
    {0x10C9E0, TABLE, MODES, TURN, COUNT},
)
blob = oracle.data
sh = struct.unpack_from("<I", blob, 32)[0]
for i in range(struct.unpack_from("<H", blob, 48)[0]):
    sec = struct.unpack_from("<10I", blob, sh + 40 * i)
    if sec[1] != 8 and sec[3] <= TABLE and TABLE + 136 <= sec[3] + sec[5]:
        entries = struct.unpack_from("<34I", blob, sec[4] + TABLE - sec[3])
        break
else:
    raise AssertionError("No original eligibility table")
assert all(ROOT <= target < ROOT + SIZE for target in entries)
assert len(set(entries)) == 20
words = struct.unpack_from("<347I", blob, 96 + ROOT)


def reachable_offsets():
    """Overapproximate root and all table-entry paths, including delay slots.

    Only register-equal BEQ/BNE truth is simplified; other conditions take both
    edges. JAL returns into the caller, and the sole computed JR uses every
    original table entry. No runtime noncoverage is used to infer dead code.
    """
    pending = [ROOT, *entries]
    seen = set()
    processed = set()
    while pending:
        pc = pending.pop()
        if pc in processed:
            continue
        assert ROOT <= pc < ROOT + SIZE, hex(pc)
        processed.add(pc)
        seen.add(pc)
        word = words[(pc - ROOT) // 4]
        op = word >> 26
        if op in (2, 3) or op in (4, 5, 20, 21) or op == 0 and word & 63 in (8, 9):
            seen.add(pc + 4)
            if op in (2, 3):
                pending.append(pc + 8 if op == 3 else (word & 0x3FFFFFF) << 2)
            elif op == 0:
                reg = (word >> 21) & 31
                if reg != 31:
                    assert reg == 2
                    pending.extend(entries)
            else:
                target = pc + 4 + ((word & 65535) - (65536 if word & 32768 else 0)) * 4
                same = ((word >> 21) & 31) == ((word >> 16) & 31)
                if not same or op in (4, 20):
                    pending.append(target)
                if not same or op in (5, 21):
                    pending.append(pc + 8)
        else:
            pending.append(pc + 4)
    return {pc - ROOT for pc in seen}


reachable = reachable_offsets()
dead = set(range(0, SIZE, 4)) - reachable
assert dead, "Expected original orphan blocks to be classified explicitly"


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    assert off in (FIRST, SECOND) and state[4] == CARDS[(index // 34) % len(CARDS)]
    result = [0, 1, 0xFFFFFFFF, 0x80000000][
        (index // 34 // (1 if off == FIRST else 4)) % 4
    ]
    if index >= 2048 and index & 128:
        x.store_word(x.base + COUNT, 0 if index & 32 else 7)
        x.write(x.base + CODES, bytes([26, 6, 23, 26, 18, 255, 0]))
        x.store_word(x.base + MODES + (index & 1) * 4, (index + n) % 4)
        x.store_word(x.base + TURN, [0, 1, 2, 0xFFFFFFFF][(index + n) % 4])
    for j in range(1, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0x09F158C0)
for base in [0x09E6B800, 0x09000000]:
    relocated_table = struct.pack("<34I", *(base + target for target in entries))
    for index in range(args.cases):
        owner = index & 1
        card = CARDS[(index // 34) % len(CARDS)]
        code = index % 34
        codes = [code]
        if index >= 34 * len(CARDS):
            codes = (
                [26, code, 255, 18]
                if index % 5 == 0
                else (
                    [26] * 32
                    if index % 5 == 1
                    else (
                        []
                        if index % 5 == 2
                        else (
                            [rng.randrange(256) for _ in range(32)]
                            if index % 5 == 3
                            else [code]
                        )
                    )
                )
            )
        pending = bytearray(rng.randbytes(168))
        struct.pack_into("<I", pending, 0, len(codes))
        pending[8:40] = bytes(codes) + bytes(32 - len(codes))
        mode = [0, 1, 3, 0xFFFFFFFF][(index // 17) % 4]
        turn = [0, 1, 2, 0xFFFFFFFF][(index // 19) % 4]
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[4], state[5], state[29], state[31] = 0, owner, card, SP, STOP
        oracle.compare(
            base,
            index,
            state,
            [
                (base + TABLE, relocated_table),
                (base + COUNT, bytes(pending)),
                (base + MODES, struct.pack("<II", mode, mode)),
                (base + TURN, struct.pack("<I", turn)),
                (SP - 64, rng.randbytes(96)),
            ],
            controlled,
        )
        from unicorn.mips_const import UC_MIPS_REG_V0

        if not codes or all(c in (0, 10, 12, 17, 26, 28, 30) or c >= 34 for c in codes):
            assert oracle.cpu.reg_read(UC_MIPS_REG_V0) == 0, index
        if index < 34 * len(CARDS) and code in (
            13,
            14,
            15,
            18,
            19,
            20,
            21,
            22,
            31,
            32,
            33,
        ):
            assert oracle.cpu.reg_read(UC_MIPS_REG_V0) == 1, index
    # Explicit terminal-false regressions: later unconditional eligibility must
    # not override code1/code5 false, whereas an ordinary skipped code may precede it.
    for codes, mode, turn, expected in [
        ([1, 18], 0, 0, 0),
        ([5, 18], 0, 0, 0),
        ([26, 18], 0, 0, 1),
        ([5, 18], 0, 1, 1),
    ]:
        pending = bytearray(rng.randbytes(168))
        struct.pack_into("<I", pending, 0, len(codes))
        pending[8:40] = bytes(codes) + bytes(32 - len(codes))
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[4], state[5], state[29], state[31] = 0, 0, 4348, SP, STOP
        oracle.compare(
            base,
            0,
            state,
            [
                (base + TABLE, relocated_table),
                (base + COUNT, bytes(pending)),
                (base + MODES, struct.pack("<II", mode, mode)),
                (base + TURN, struct.pack("<I", turn)),
                (SP - 64, rng.randbytes(96)),
            ],
            controlled,
        )
        assert oracle.cpu.reg_read(UC_MIPS_REG_V0) == expected, (codes, expected)
        assert not oracle.trace
    print(
        hex(base),
        args.cases,
        "eligibility corpus and4 terminal/skip regressions passed",
        flush=True,
    )
visited = oracle.visited[ROOT]
missing = reachable - visited
print(
    "physical",
    SIZE // 4,
    "reachable",
    len(reachable),
    "visited",
    len(visited),
    "unvisited reachable",
    [hex(v) for v in sorted(missing)],
    "proven CFG-dead offsets",
    [hex(v) for v in sorted(dead)],
    flush=True,
)
assert not missing
assert not visited & dead
assert {target - ROOT for target in entries} <= visited
