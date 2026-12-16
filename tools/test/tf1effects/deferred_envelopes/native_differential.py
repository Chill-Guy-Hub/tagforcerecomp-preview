"""Bounded deferred-envelope callers against local original EU MIPS instructions.

Requires Unicorn and the separately built native_driver shared library. No game
bytes or generated game implementation are included. Callees are controlled ABI
and memory doubles, not a reconstruction of network/provider implementation.
"""

import argparse
import ctypes as ct
import hashlib
import random
import struct
from unicorn import (
    Uc,
    UC_ARCH_MIPS,
    UC_MODE_MIPS32,
    UC_MODE_LITTLE_ENDIAN,
    UC_HOOK_CODE,
)
from unicorn.mips_const import (
    UC_MIPS_REG_0,
    UC_MIPS_REG_HI,
    UC_MIPS_REG_LO,
    UC_MIPS_REG_PC,
)

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True)
parser.add_argument("--library", required=True)
parser.add_argument("--cases", type=int, default=2048)
parser.add_argument(
    "--native-selector",
    action="store_true",
    help="Execute the original selector body; imports remain doubles",
)
args = parser.parse_args()
with open(args.prx, "rb") as source:
    data = source.read()
assert (
    hashlib.sha256(data).hexdigest()
    == "6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91"
)
lib = ct.CDLL(args.library)
CB = ct.CFUNCTYPE(
    None,
    ct.c_uint32,
    ct.POINTER(ct.c_uint32),
    ct.POINTER(ct.c_uint32),
    ct.POINTER(ct.c_uint32),
)
registers = [UC_MIPS_REG_0 + j for j in range(32)] + [UC_MIPS_REG_HI, UC_MIPS_REG_LO]
MASK = 0xFFFFFFFF
SETTINGS, PROVIDERS, OUTPUT, INPUT, SP, END = (
    0x08802000,
    0x08803000,
    0x08805000,
    0x08801000,
    0x08810000,
    0x0881F000,
)
CALLEES = {
    0xFBC90,
    0xFBCA0,
    0xFA278,
    0xFA288,
    0xF04C8,
    0xF6CA0,
    0xFC8A0,
    0xFC8F8,
    0xFC858,
    0xFC868,
    0xF66C8,
    0xFC898,
    0xFA290,
}
callback_error = None


def read(address, size):
    if cpp:
        return ct.string_at(memory + address, size)
    return bytes(machine.mem_read(address, size))


def write(address, value):
    if cpp:
        ct.memmove(memory + address, value, len(value))
    else:
        machine.mem_write(address, value)


def word(address):
    return struct.unpack("<I", read(address, 4))[0]


def store_word(address, value):
    write(address, struct.pack("<I", value & MASK))


def capture_boundary(off, state):
    # Full entry ABI, envelope/snapshots/settings and guest frame are observable.
    trace.append(
        (
            off,
            tuple(state),
            read(base + 0x111C00, 0x700),
            read(SP - 320, 352),
            read(PROVIDERS, 1040),
            read(OUTPUT, 512),
            read(SETTINGS, 1600),
        )
    )


def callee(off, state):
    global selected_address
    capture_boundary(off, state)
    a, b, length = state[4:7]
    result = call_rng.getrandbits(32)
    if off == 0xFBC90:
        result = SETTINGS
    elif off == 0xF04C8:
        result = routes[index % len(routes)]
    elif off == 0xF6CA0:
        result = (index // 7) % 4
    elif off == 0xFC8F8:
        result = [0, 1, 0x80, MASK][(index // 5) % 4]
    elif off == 0xFC8A0:
        slot = struct.unpack("<b", read(base + 0x111D38, 1))[0] & MASK
        result = (
            (index // 13) % 4
            if args.native_selector
            else (slot if index & 8 else slot ^ 1)
        )
    elif off == 0xFC898:
        result = [0, 1, 2, 3, 4, MASK][(index // 7) % 6]
    elif off == 0xFA290:
        left, right = read(a, length), read(b, length)
        result = (left > right) - (left < right)
        result &= MASK
    elif off == 0xFA278:
        write(a, bytes([b & 255]) * length)
    elif off == 0xFA288:
        assert length <= 260, (hex(a), hex(b), length)
        write(a, read(b, length))
        # Mutation after the active copy changes the payload-copy length;
        # mutation after payload copy changes the returned length once more.
        if a == base + 0x111D30:
            selected_address = b
            if index & 16:
                store_word(b + 12, (index // 32) % 245)
        elif a == OUTPUT and index & 32:
            store_word(selected_address + 12, 0x80000000 | index)
    elif off == 0xFC868:
        # Intentionally 256-byte spacing despite the caller's 260-byte copy.
        assert a < 4
        result = PROVIDERS + 256 * a
    elif off == 0xF66C8:
        result = selections[index % len(selections)] & MASK
        # Selector effects must persist even on failure. Selected contents can
        # change, but this fixture deliberately bounds the next copy length.
        store_word(base + 0x112250, call_rng.getrandbits(32))
        if result < 4 and index & 64:
            store_word(base + 0x111E40 + result * 260 + 12, (index // 8) % 245)
    # Imported/native calls may change shared route/sequence/settings data.
    # Subsequent caller loads must observe the changes; saved s0 still retains
    # the route-one slot or first settings pointer from its original boundary.
    write(base + 0x111D38, bytes([call_rng.randrange(256)]))
    write(base + 0x112280, bytes([call_rng.randrange(256)]))
    for mapped in range(4):
        write(
            SETTINGS + mapped * 396 + 296,
            struct.pack("<H", [0, 7, 8, 31, 32, 255, 65535][call_rng.randrange(7)]),
        )
    for j in range(2, 16):
        state[j] = call_rng.getrandbits(32)
    state[32] = call_rng.getrandbits(32)
    state[33] = call_rng.getrandbits(32)
    state[2] = result
    return state


@CB
def callback(off, r, hi, lo):
    global callback_error, cpp, machine
    try:
        state = list(r[:32]) + [hi[0], lo[0]]
        if args.native_selector and off == 0xF66C8:
            # Transfer precisely the fixture's readable/writable regions to
            # the real native dependency, then bring all effects back.
            outgoing = [(a, read(a, len(b))) for a, b in regions]
            previous_machine = machine
            # A fresh dependency CPU avoids carrying Unicorn's pending MIPS
            # delay-slot state across nested runs of a reused caller CPU.
            machine = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
            machine.mem_map(0x08800000, 0x20000)
            machine.mem_map(base & ~4095, 0x120000)
            load_original(0xF66C8, 476)
            for target in CALLEES - {0xF66C8}:
                machine.mem_write(base + target, bytes.fromhex("0800e00300000000"))
            machine.hook_add(UC_HOOK_CODE, hook)
            cpp = False
            for a, b in outgoing:
                write(a, b)
            for reg, value in zip(registers, state):
                machine.reg_write(reg, value)
            machine.emu_start(base + off, state[31], count=5000)
            assert machine.reg_read(UC_MIPS_REG_PC) == state[31]
            result = [machine.reg_read(reg) & MASK for reg in registers]
            incoming = [(a, read(a, len(b))) for a, b in regions]
            machine = previous_machine
            cpp = True
            for a, b in incoming:
                write(a, b)
        else:
            result = callee(off, state)
        for j in range(32):
            r[j] = result[j]
        hi[0], lo[0] = result[32:]
    except Exception as error:
        callback_error = (
            error,
            hex(machine.reg_read(UC_MIPS_REG_PC)),
            index,
            [(hex(t[0]), hex(t[1][31])) for t in trace],
        )


def load_original(offset, size):
    original = list(
        struct.unpack("<" + "I" * (size // 4), data[96 + offset : 96 + offset + size])
    )
    relocated = original[:]
    for j, instruction in enumerate(original):
        op = instruction >> 26
        if op in (2, 3):
            relocated[j] = (instruction & 0xFC000000) | (
                ((base + ((instruction & 0x3FFFFFF) << 2)) >> 2) & 0x3FFFFFF
            )
        elif op == 15:
            reg = (instruction >> 16) & 31
            for k in range(j + 1, len(original)):
                low = original[k]
                if low >> 26 in (9, 32, 35, 36, 37, 40, 43) and (low >> 21) & 31 == reg:
                    signed = (low & 0xFFFF) - (0x10000 if low & 0x8000 else 0)
                    target = ((instruction & 0xFFFF) << 16) + signed
                    assert target in {
                        0x111D38,
                        0x112280,
                        0x111E40,
                        0x111D30,
                        0x112250,
                        0x112260,
                    }, hex(target)
                    address = base + target
                    relocated[j] = (instruction & 0xFFFF0000) | (
                        (address + 0x8000) >> 16
                    )
                    relocated[k] = (low & 0xFFFF0000) | (address & 0xFFFF)
                    break
            else:
                raise AssertionError(("unpaired relocation", j))
    machine.mem_write(
        base + offset, struct.pack("<" + "I" * len(relocated), *relocated)
    )


lib.init(callback)
memory = ct.c_void_p.in_dll(lib, "g_mem").value
routes = [0, 1, 2, 3, 0x7F, 0x80, 0xFF, 0x100, 0x101, 0x102, MASK]
selections = [-1, -2, -0x80000000, 0, 1, 2, 3]
rng = random.Random(0xF68AC)
for offset, size in [(0xF68AC, 332), (0xF69F8, 188)]:
    visited = set()
    for base in [0x09E6B800, 0x09000000]:
        machine = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        machine.mem_map(0x08800000, 0x20000)
        machine.mem_map(base & ~4095, 0x120000)
        load_original(offset, size)
        for target in CALLEES:
            machine.mem_write(base + target, bytes.fromhex("0800e00300000000"))
        if args.native_selector:
            load_original(0xF66C8, 476)
        selector_visited = set()

        def hook(u, address, length, opaque):
            if base + offset <= address < base + offset + size:
                visited.add(address - base - offset)
            elif (
                args.native_selector
                and base + 0xF66C8 <= address < base + 0xF66C8 + 476
            ):
                selector_visited.add(address - base - 0xF66C8)
                if address == base + 0xF66C8:
                    capture_boundary(0xF66C8, [u.reg_read(r) & MASK for r in registers])
            elif address - base in CALLEES:
                result = callee(
                    address - base, [u.reg_read(r) & MASK for r in registers]
                )
                for reg, value in zip(registers, result):
                    u.reg_write(reg, value)

        machine.hook_add(UC_HOOK_CODE, hook)
        for index in range(args.cases):
            module = bytearray(rng.randbytes(0x700))
            module[0x138] = [0, 1, 7, 8, 31, 32, 127, 128, 255][(index // 11) % 9]
            module[0x680] = [0, 1, 254, 255][(index // 44) % 4]
            providers = bytearray(rng.randbytes(1040))
            for provider in range(4):
                struct.pack_into(
                    "<I",
                    providers,
                    provider * 256 + 12,
                    [0, 1, 2, 239, 240, 244][(index // (provider + 1)) % 6],
                )
            if args.native_selector:
                actor = (index // 13) % 4
                module[0x650:0x660] = bytes(16)
                for provider in range(4):
                    at = provider * 256
                    providers[at + 4] = [6, 0, 0x86][(index // (provider + 1)) % 3]
                    providers[at + 5] = [0, 1, 2, 3][(index // 3 + provider) % 4]
                    providers[at + 6] = (1 << actor) if index & 2 else 0
                    providers[at + 8] = actor if index & 4 else actor ^ 1
                    if index & 128:
                        module[0x660 + provider * 8 : 0x668 + provider * 8] = providers[
                            at + 4 : at + 12
                        ]
            settings = bytearray(rng.randbytes(1600))
            for route in range(4):
                struct.pack_into(
                    "<H",
                    settings,
                    route * 396 + 296,
                    [0, 1, 7, 8, 31, 32, 255, 65535][(index // (route + 1)) % 8],
                )
            regions = [
                (base + 0x111C00, bytes(module)),
                (SP - 320, rng.randbytes(352)),
                (PROVIDERS, bytes(providers)),
                (OUTPUT, rng.randbytes(512)),
                (SETTINGS, bytes(settings)),
                (INPUT, rng.randbytes(256)),
            ]
            state = [rng.getrandbits(32) for _ in registers]
            state[0], state[4], state[5], state[29], state[31] = (
                0,
                INPUT if offset == 0xF68AC else OUTPUT,
                [0, 1, 2, 239, 240][(index // 11) % 5],
                SP,
                END,
            )
            results = []
            for cpp in [True, False]:
                selected_address = None
                call_rng = random.Random(index)
                trace = []
                for address, contents in regions:
                    write(address, contents)
                if cpp:
                    arr = (ct.c_uint32 * 34)(*state)
                    assert lib.run(offset, base, arr) == 0
                    assert callback_error is None, callback_error
                    final = tuple(arr)
                else:
                    for reg, value in zip(registers, state):
                        machine.reg_write(reg, value)
                    machine.emu_start(base + offset, END, count=2000)
                    assert machine.reg_read(UC_MIPS_REG_PC) == END
                    final = tuple(machine.reg_read(reg) & MASK for reg in registers)
                results.append(
                    (
                        final,
                        trace[:],
                        [read(address, len(contents)) for address, contents in regions],
                    )
                )
            expected, actual = results
            assert expected[0] == actual[0], (
                hex(offset),
                hex(base),
                index,
                "registers",
                [
                    (j, hex(a), hex(b))
                    for j, (a, b) in enumerate(zip(expected[0], actual[0]))
                    if a != b
                ],
            )
            assert expected[1] == actual[1], (
                hex(offset),
                hex(base),
                index,
                "native boundary",
                next(
                    (
                        (
                            j,
                            a[0],
                            b[0],
                            [
                                (k, hex(v), hex(w))
                                for k, (v, w) in enumerate(zip(a[1], b[1]))
                                if v != w
                            ],
                        )
                        for j, (a, b) in enumerate(zip(expected[1], actual[1]))
                        if a != b
                    ),
                    "call count",
                ),
            )
            assert expected[2] == actual[2], (hex(offset), hex(base), index, "memory")
        if args.native_selector and offset == 0xF69F8:
            print(
                "native selector coverage",
                len(selector_visited),
                "of",
                119,
                "instruction offsets",
                flush=True,
            )
            assert selector_visited == set(range(0, 476, 4)), sorted(
                set(range(0, 476, 4)) - selector_visited
            )
        print(
            hex(offset),
            hex(base),
            args.cases,
            "original-MIPS differential cases passed",
            flush=True,
        )
    assert visited == set(range(0, size, 4)), sorted(set(range(0, size, 4)) - visited)
    print(len(visited), "of", size // 4, "instruction offsets visited", flush=True)
