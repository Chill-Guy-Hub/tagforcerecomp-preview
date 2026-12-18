"""Select a build target independently of the host operating system."""
import argparse
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
TARGETS = ("native", "exe", "elf", "wasm", "macho", "checks")
NATIVE = {"Windows": "exe", "Linux": "elf", "Darwin": "macho"}


def select_preset(target, system):
    if target == "native":
        if system not in NATIVE:
            raise ValueError(f"No native target defined for {system}.")
        target = NATIVE[system]
    if target == "checks":
        return "host-checks"
    if target == "exe":
        return "windows-ucrt" if system == "Windows" else "windows-cross"
    if target == "elf":
        if system != "Linux":
            raise ValueError("The ELF preset requires a native Linux x86-64 build host.")
        return "linux-elf"
    if target in ("wasm", "macho"):
        raise ValueError(
            f"Target {target} is not implemented yet: the runtime still uses Win32 APIs. "
            "Use 'checks' for portable tooling or 'exe' for the Windows target."
        )
    raise ValueError(f"Unknown target: {target}")


def build_environment(preset, environ):
    env = dict(environ)
    if preset == "windows-ucrt":
        # A regular cmd.exe can locate the existing UCRT64 toolchain. Preserve
        # an already active UCRT64 environment unless the user overrides it.
        override = env.get("TF_MSYS2_ROOT")
        if override or env.get("MSYSTEM") != "UCRT64":
            bin_dir = Path(override or r"C:\msys64") / "ucrt64" / "bin"
            if override and not bin_dir.is_dir():
                raise ValueError(f"Invalid TF_MSYS2_ROOT: {bin_dir} does not exist.")
            if bin_dir.is_dir():
                env["PATH"] = str(bin_dir) + os.pathsep + env.get("PATH", "")
    return env


def positive_int(value):
    count = int(value)
    if count < 1:
        raise argparse.ArgumentTypeError("must be at least 1")
    return count


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", nargs="?", choices=TARGETS, default="native")
    parser.add_argument("-j", "--jobs", type=positive_int)
    parser.add_argument("--configure-only", action="store_true")
    parser.add_argument("--test", action="store_true", help="Run tooling tests after building")
    parser.add_argument("-D", action="append", default=[], metavar="KEY=VALUE",
                        help="Forward a CMake cache definition (repeatable)")
    args = parser.parse_args(argv)
    try:
        preset = select_preset(args.target, platform.system())
        env = build_environment(preset, os.environ)
        testing = not args.configure_only and (preset == "host-checks" or args.test)
        tools = ["cmake", "ninja"] + (["ctest"] if testing else [])
        missing = [tool for tool in tools if not shutil.which(tool, path=env.get("PATH"))]
        if missing:
            raise ValueError("Missing build tools on PATH: " + ", ".join(missing))
        configure = ["cmake", "--preset", preset] + ["-D" + item for item in args.D]
        commands = [configure]
        if not args.configure_only:
            build = ["cmake", "--build", "--preset", preset, "--parallel"]
            if args.jobs is not None:
                build.append(str(args.jobs))
            commands.append(build)
            if testing:
                commands.append(["ctest", "--preset", preset])
        print(f"Host: {platform.system()}; preset: {preset}", flush=True)
        for command in commands:
            result = subprocess.run(command, cwd=ROOT, env=env, check=False)
            if result.returncode:
                return result.returncode if result.returncode > 0 else 1
        if not args.configure_only and preset != "host-checks":
            output = ROOT / "build" / preset / ("TagForceRecomp" if preset == "linux-elf" else "TagForceRecomp.exe")
            if not output.is_file():
                raise ValueError(f"Build returned success but the executable is missing: {output}")
            print(f"Executable: {output}", flush=True)
        return 0
    except (OSError, ValueError) as error:
        print(f"build: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
