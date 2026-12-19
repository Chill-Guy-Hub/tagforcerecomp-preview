"""Whole EU publication/traversal roots against original instruction words.

Controlled publishers mutate counters, polls mutate flags, and coordinate
providers resize the live count. No original bytes are embedded in this test.
"""

import argparse, random, struct, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "common"))
from mips_caller import CallerOracle, STOP
from unicorn.mips_const import UC_CPU_MIPS32_24KF

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--prx", required=True)
p.add_argument("--library", required=True)
p.add_argument("--cases", type=int, default=2048)
p.add_argument(
    "--native-helpers",
    action="store_true",
    help="Run real publication and bounded poll bodies for seven roots",
)
a = p.parse_args()
PUB, POLL, COORD = 0xF7588, 0xF75D0, 0xB88B4
COUNTER, FLAG, PACKET, RECORDS = 0x10D8D0, 0x10D8CC, 0x10D0C0, 0x10E4EC
ROOTS = [
    (0xD583C, 104, 1, 0),
    (0xD61FC, 112, 58, 1),
    (0xD648C, 112, 60, 1),
    (0xD5EE8, 120, 66, 2),
    (0xCC1C4, 124, 69, 3),
    (0xD5FF4, 124, 47, 3),
    (0xD6304, 124, 59, 4),
    (0xAD42C, 116, 12, 24),
    (0xB0048, 116, 14, 20),
    (0xB265C, 116, 15, 28),
]
PROBE, IMPORT = 0x100000, 0xFBD50
SP = 0x08810000
VALUES = [0, 1, 2, 3, 7, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
blob = Path(a.prx).read_bytes()
for root, size, code, form in ROOTS:
    scan = code in (12, 14, 15)
    if a.native_helpers and scan:
        continue
    externals = (
        {COORD} if scan else {PROBE, IMPORT} if a.native_helpers else {PUB, POLL}
    )
    native = {PUB: 72, POLL: 52} if a.native_helpers else {}
    o = CallerOracle(
        a.prx,
        a.library,
        (root, size),
        externals,
        {
            COUNTER,
            FLAG,
            PACKET,
            PACKET + 2,
            PACKET + 4,
            RECORDS,
            0x112810,
            0x112814,
            0x112818,
            0x11281C,
            0x112820,
        },
        native=native,
        cpu_model=UC_CPU_MIPS32_24KF,
    )
    for base in (0x09E6B800, 0x09000000):
        for case in range(a.cases):
            rng = random.Random(0xA6000000 + root * 7 + case)
            state = [rng.getrandbits(32) for _ in range(34)]
            state[0], state[29], state[31] = 0, SP, STOP
            owner = VALUES[case % len(VALUES)]
            state[4] = owner
            phase = VALUES[(case // 8) % len(VALUES)]
            header = [0, 1, 0x7FFF, 0x8000, 0xFFFF][(case // 64) % 5]
            first = [0, 1, 0x8000, 0xFFFF][(case // 320) % 4]
            second = [0, 5, 0x7FFF, 0xFFFF][(case // 80) % 4]
            count = VALUES[(case // 8) % len(VALUES)]
            module = bytearray(rng.randbytes(0x7000))

            def initial(address, value, fmt="I"):
                struct.pack_into("<" + fmt, module, address - 0x10C000, value)

            initial(COUNTER, phase)
            initial(FLAG, rng.getrandbits(32))
            initial(0x112810, base + PROBE)
            initial(PACKET, header, "H")
            initial(PACKET + 2, first, "H")
            initial(PACKET + 4, second, "H")
            for side in range(2):
                for field in (20, 24, 28):
                    initial(
                        RECORDS + side * 4012 + field,
                        count if side == (owner & 1) and field == form else 5,
                    )
            regions = [(SP - 128, rng.randbytes(160)), (base + 0x10C000, bytes(module))]

            def controlled(oracle, off, before):
                n = oracle.counts.get(off, 0)
                oracle.counts[off] = n + 1
                out = before[:]
                result = VALUES[(case // 64 + n) % len(VALUES)]
                if off in (PUB, PROBE):
                    payload = (
                        [0, 0, 0] if form == 0 else [int(bool(header & 0x8000)), 0, 0]
                    )
                    if form >= 2:
                        payload[1] = first
                    if form >= 3:
                        payload[2] = second
                    if form == 4:
                        payload[1:] = [second, first]
                    assert before[4:8] == [code, *payload]
                    if off == PROBE:
                        assert [
                            oracle.word(base + 0x112814 + 4 * j) for j in range(4)
                        ] == before[4:8]
                    oracle.store_word(
                        base + COUNTER, VALUES[(case // 64) % len(VALUES)]
                    )
                elif off in (POLL, IMPORT):
                    assert before[4] == code
                    oracle.store_word(base + FLAG, 0x80000000 | case)
                else:
                    assert before[4:7] == [owner, code, n]
                    new_count = count
                    strategy = (case // 64) % 3
                    if count > 7 or strategy == 1:
                        new_count = 0
                    elif strategy == 2:
                        new_count = 3
                    oracle.store_word(
                        base + RECORDS + (owner & 1) * 4012 + form, new_count
                    )
                for r in (1, *range(2, 16), 24, 25, 32, 33):
                    out[r] = oracle.rng.getrandbits(32)
                out[2] = result
                return out

            o.compare(base, case, state, regions, controlled)
            calls = [
                row[0]
                for row in o.trace
                if row[0] in ({COORD} if scan else {PUB, POLL})
            ]
            if not scan:
                assert calls == (
                    [PUB, POLL]
                    if code == 69 and phase == 0
                    else [PUB] if phase == 0 else [POLL]
                )
            elif count == 0:
                assert calls == []
    print(hex(root), a.cases * 2, "publication/zone comparisons PASS", flush=True)
    o.require_coverage()
