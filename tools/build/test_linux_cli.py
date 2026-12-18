"""Install and verify a synthetic ISO through the linked native application."""
from pathlib import Path
import subprocess
import sys
import tempfile
import os


def test_cli(exe):
    for relative in ("tools/translator/build_modules.py", "tools/translator/modules.tsv",
                     "tools/translator_version.txt", "include/psp_rt.h"):
        if not (exe.parent / relative).is_file():
            raise RuntimeError(f"missing staged runtime dependency {relative}")
    with tempfile.TemporaryDirectory(prefix="tf linux è ") as tmp:
        root = Path(tmp)
        image = root / "synthetic.iso"
        dest = root / "new install"
        data = bytearray(24 * 2048)

        def entry(offset, name, sector, size, directory):
            data[offset] = (34 + len(name)) & ~1
            data[offset + 2] = sector
            data[offset + 10:offset + 14] = size.to_bytes(4, "little")
            data[offset + 25] = 2 if directory else 0
            data[offset + 32] = len(name)
            data[offset + 33:offset + 33 + len(name)] = name

        data[16*2048+1:16*2048+6] = b"CD001"
        entry(16*2048+156, b".", 17, 2048, True)
        entry(17*2048, b"PSP_GAME", 18, 2048, True)
        entry(18*2048, b"USRDIR", 19, 2048, True)
        entry(19*2048, b"CHECK.BIN;1", 20, 3000, False)
        data[20*2048:20*2048+3000] = bytes(i % 251 for i in range(3000))
        image.write_bytes(data)

        def run(action, expected):
            proc = subprocess.run([exe, action, image, dest], cwd=root,
                                  env=dict(os.environ, TF_LOG_DIR=str(root)), timeout=20)
            if proc.returncode != expected:
                raise RuntimeError(f"{action} returned {proc.returncode}, expected {expected}")
        run("--install", 0)
        run("--verify", 0)
        run("--install", 1)
        file = dest / "PSP_GAME/USRDIR/CHECK.BIN"
        if file.read_bytes() != data[20*2048:20*2048+3000]:
            raise RuntimeError("extracted bytes differ")
        file.write_bytes(b"X" * 3000)
        run("--verify", 1)
        print("Native ELF installation, verification and error paths passed")


if __name__ == "__main__":
    test_cli(Path(sys.argv[1]).resolve())
