"""Compare three EU forwarding bodies with the operator's original PRX.

Only call boundaries are controlled; this does not implement libc or arbitrary
published callbacks. Valid distinct buffers and lengths 0..256 are allocated.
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
SP, END, DESTINATION, SOURCE = 0x08810000, 0x0881F000, 0x08802000, 0x08803000
CALLEES = {0xFA278, 0xFA288, 0x1000, 0x1008}
callback_error = None


def read(address, size):
    return (
        ct.string_at(memory + address, size)
        if cpp
        else bytes(machine.mem_read(address, size))
    )


def write(address, contents):
    if cpp:
        ct.memmove(memory + address, contents, len(contents))
    else:
        machine.mem_write(address, contents)


def callee(off, state):
    trace.append((off, tuple(state), tuple(read(a, len(b)) for a, b in regions)))
    a, b, count = state[4:7]
    if off == 0xFA278:
        assert count <= 256
        write(a, bytes([b & 255]) * count)
    elif off == 0xFA288:
        assert count <= 256
        write(a, read(b, count))
    else:
        # The callback observes publication first, then may replace it. Do not
        # infer event/owner semantics from its four opaque words.
        write(base + 0x112810, call_rng.randbytes(20))
        write(DESTINATION, call_rng.randbytes(32))
    for j in range(2, 16):
        state[j] = call_rng.getrandbits(32)
    state[32], state[33] = call_rng.getrandbits(32), call_rng.getrandbits(32)
    state[2] = [0, 1, 0xFFFFFFFF, 0x80000000, call_rng.getrandbits(32)][index % 5]
    return state


@CB
def callback(off, r, hi, lo):
    global callback_error
    try:
        state = callee(off, list(r[:32]) + [hi[0], lo[0]])
        for j in range(32):
            r[j] = state[j]
        hi[0], lo[0] = state[32:]
    except Exception as error:
        callback_error = error


lib.init(callback)
memory = ct.c_void_p.in_dll(lib, "g_mem").value
rng = random.Random(0xF7588)
for offset, size in [(0xF7588, 72), (0xF7644, 12), (0xF7650, 8)]:
    visited = set()
    for base in [0x09E6B800, 0x09000000]:
        machine = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        machine.mem_map(0x08800000, 0x20000)
        machine.mem_map(base & ~4095, 0x120000)
        original = list(
            struct.unpack(
                "<" + "I" * (size // 4), data[96 + offset : 96 + offset + size]
            )
        )
        relocated = original[:]
        for j, instruction in enumerate(original):
            if instruction >> 26 in (2, 3):
                relocated[j] = (instruction & 0xFC000000) | (
                    ((base + ((instruction & 0x3FFFFFF) << 2)) >> 2) & 0x3FFFFFF
                )
            elif instruction >> 26 == 15:
                low = original[j + 1]
                assert low >> 26 in (35, 43)
                target = ((instruction & 0xFFFF) << 16) + (low & 0xFFFF)
                assert target in {0x112810, 0x112814, 0x112818, 0x11281C, 0x112820}
                address = base + target
                relocated[j] = (instruction & 0xFFFF0000) | ((address + 0x8000) >> 16)
                relocated[j + 1] = (low & 0xFFFF0000) | (address & 0xFFFF)
        machine.mem_write(
            base + offset, struct.pack("<" + "I" * len(relocated), *relocated)
        )
        for target in CALLEES:
            machine.mem_write(base + target, bytes.fromhex("0800e00300000000"))

        def hook(u, address, length, opaque):
            if base + offset <= address < base + offset + size:
                visited.add(address - base - offset)
            elif address - base in CALLEES:
                state = callee(
                    address - base, [u.reg_read(r) & 0xFFFFFFFF for r in registers]
                )
                for reg, value in zip(registers, state):
                    u.reg_write(reg, value)

        machine.hook_add(UC_HOOK_CODE, hook)
        for index in range(args.cases):
            state = [rng.getrandbits(32) for _ in registers]
            state[0], state[29], state[31] = 0, SP, END
            length = [0, 1, 2, 3, 4, 15, 16, 19, 20, 255, 256][index % 11]
            if offset == 0xF7588:
                boundaries = [0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
                for argument in range(4):
                    state[4 + argument] = boundaries[(index // (5**argument)) % 5]
            if offset == 0xF7644:
                state[4], state[5] = DESTINATION, length
            elif offset == 0xF7650:
                state[4], state[5], state[6] = DESTINATION, SOURCE, length
            published = struct.pack(
                "<I", base + [0x1000, 0x1008][index & 1]
            ) + rng.randbytes(16)
            regions = [
                (base + 0x112800, rng.randbytes(16) + published + rng.randbytes(28)),
                (SP - 32, rng.randbytes(64)),
                (DESTINATION, rng.randbytes(512)),
                (SOURCE, rng.randbytes(512)),
            ]
            results = []
            for cpp in [True, False]:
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
                    machine.emu_start(base + offset, END, count=200)
                    assert machine.reg_read(UC_MIPS_REG_PC) == END
                    final = tuple(
                        machine.reg_read(reg) & 0xFFFFFFFF for reg in registers
                    )
                results.append(
                    (final, trace[:], tuple(read(a, len(b)) for a, b in regions))
                )
            assert results[0] == results[1], (
                hex(offset),
                hex(base),
                index,
                "ABI, call trace or memory difference",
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
