"""Complete EU queue-pump caller against original MIPS; controlled endpoints.

Counts are allocated within the producer's verified 256-packet capacity. Native
callee mutation cases retain bounded readable queue storage; corrupt oversized
fetch counts and arbitrary transport/dispatcher semantics are not established.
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
parser.add_argument("--cases", type=int, default=2048)
parser.add_argument("--native-copy", action="store_true")
args = parser.parse_args()
BUSY, ALTERNATE, COPY, TRANSPORT, DISPATCH, MODE = (
    0xF75D0,
    0xCDF90,
    0xF7650,
    0xEFA80,
    0xCD8C4,
    0x48178,
)
MEMCPY = 0xFA288
ACTIVE, COUNT, ACTIVE_BUSY, CONSUMER, AUX, FLAGS, STAGE, LINK, COMPLETION_MODE = (
    0x10D0C0,
    0x10D8C8,
    0x10D8CC,
    0x10D8D0,
    0x10D8D4,
    0x10C9D0,
    0x111CF4,
    0x111C7C,
    0x10C088,
)
native = {COPY: 8} if args.native_copy else {}
external = {
    BUSY,
    ALTERNATE,
    TRANSPORT,
    DISPATCH,
    MODE,
    MEMCPY if args.native_copy else COPY,
}
oracle = CallerOracle(
    args.prx,
    args.library,
    (0xCE07C, 600),
    external,
    {
        ACTIVE,
        ACTIVE + 8,
        COUNT,
        ACTIVE_BUSY,
        CONSUMER,
        AUX,
        FLAGS,
        STAGE,
        LINK,
        COMPLETION_MODE,
    },
    native,
    # The branch-likely delay-slot LUI at +CE184 feeds +CE14C on its backedge.
    relocation_pairs={(0xCE07C, 66): [52]},
)


def controlled(x, off, state):
    n = x.counts.get(off, 0)
    x.counts[off] = n + 1
    index = x.index
    result = x.rng.getrandbits(32)
    if off == BUSY:
        assert state[4] == 0
        result = [0, 1, 0xFFFFFFFF, 0, 0, 0, 0, 0x80000000][index % 8]
    elif off in (COPY, MEMCPY):
        destination, source, size = state[4:7]
        assert size == 8
        x.write(destination, x.read(source, size))
        if index & 32:
            count = (index // 8) % 6
            # A zero post-first-copy count would make native decrement wrap
            # into an invalid huge fetch loop; that is outside this fixture.
            if destination == x.base + ACTIVE:
                count += 1
            x.store_word(x.base + COUNT, count)
            x.store_word(x.base + STAGE, [0, 1, 2, 0xFFFFFFFF][(index // 16) % 4])
            x.write(x.base + FLAGS, bytes([x.rng.randrange(256)]))
            x.store_word(x.base + LINK, (index // 64) & 1)
    elif off == DISPATCH:
        x.store_word(x.base + ACTIVE_BUSY, [0, 1, 0xFFFFFFFF][(index // 7) % 3])
        if index & 64:
            x.store_word(x.base + STAGE, [0, 1, 2, 0xFFFFFFFF][(index // 11) % 4])
            x.store_word(x.base + COUNT, [0, 1, 256, 0xFFFFFFFF][(index // 13) % 4])
            x.write(x.base + FLAGS, bytes([x.rng.randrange(256)]))
            x.write(x.base + ACTIVE, x.rng.randbytes(8))
    elif off == TRANSPORT:
        assert tuple(state[4:8]) == (7, 0xFFFFFFFF, x.base + ACTIVE, 8)
        x.write(x.base + FLAGS, bytes([x.rng.randrange(256)]))
        x.store_word(x.base + STAGE, [0, 1, 2, 0xFFFFFFFF][(index // 11) % 4])
        x.write(x.base + ACTIVE, x.rng.randbytes(8))
    elif off == MODE:
        assert state[4] == 0
        x.store_word(x.base + COMPLETION_MODE, x.rng.getrandbits(32))
        x.store_word(x.base + AUX, x.rng.getrandbits(32))
    elif off == ALTERNATE:
        x.store_word(x.base + STAGE, x.rng.getrandbits(32))
        x.store_word(x.base + COUNT, x.rng.getrandbits(32))
        result = [0, 1, 0xFFFFFFFF, 0x80000000][(index // 8) % 4]
    for j in range(2, 16):
        state[j] = x.rng.getrandbits(32)
    state[32], state[33] = x.rng.getrandbits(32), x.rng.getrandbits(32)
    state[2] = result
    return state


rng = random.Random(0xCE07C)
for base in [0x09E6B800, 0x09000000]:
    for index in range(args.cases):
        module = bytearray(rng.randbytes(0x1A00))
        other = bytearray(rng.randbytes(256))
        count = [0, 1, 2, 5, 8, 255, 256][(index // 6) % 7]
        stage = [0, 1, 2, 3, 0xFFFFFFFF, 0x80000000][index % 6]
        struct.pack_into("<I", module, COUNT - 0x10C000, count)
        struct.pack_into("<I", module, ACTIVE_BUSY - 0x10C000, (index // 17) & 1)
        struct.pack_into(
            "<I",
            module,
            COMPLETION_MODE - 0x10C000,
            [0, 1, 3, 0xFFFFFFFF][(index // 19) % 4],
        )
        module[FLAGS - 0x10C000] = [0, 4, 8, 12, 255][(index // 5) % 5]
        struct.pack_into("<I", other, STAGE - 0x111C00, stage)
        struct.pack_into(
            "<I", other, LINK - 0x111C00, [0, 1, 0xFFFFFFFF][(index // 23) % 3]
        )
        if index in (0, 3, 4):
            # Explicit native branches: mode3 local-busy/no-busy completion,
            # and the full producer-bound queue with all 255 shifts.
            struct.pack_into("<I", module, COUNT - 0x10C000, 256 if index == 4 else 0)
            struct.pack_into("<I", module, ACTIVE_BUSY - 0x10C000, int(index == 0))
            struct.pack_into(
                "<I", module, COMPLETION_MODE - 0x10C000, 0 if index == 4 else 3
            )
            module[FLAGS - 0x10C000] = 0 if index == 4 else 8
            struct.pack_into("<I", other, STAGE - 0x111C00, 0 if index == 4 else 2)
            struct.pack_into("<I", other, LINK - 0x111C00, 0)
        state = [rng.getrandbits(32) for _ in range(34)]
        state[0], state[29], state[31] = 0, 0x08810000, STOP
        regions = [
            (base + 0x10C000, bytes(module)),
            (base + 0x111C00, bytes(other)),
            (0x0880FFC0, rng.randbytes(96)),
        ]
        oracle.compare(base, index, state, regions, controlled)
        if index == 4:
            assert sum(t[0] == COPY for t in oracle.trace) == 256
        if index == 3:
            assert sum(t[0] == MODE for t in oracle.trace) == 1
    print(
        hex(base),
        args.cases,
        "complete pump cases passed; native copy",
        args.native_copy,
        flush=True,
    )
oracle.require_coverage()
