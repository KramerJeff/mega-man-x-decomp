import os
import shutil
import subprocess
import sys
from pathlib import Path

from tools.rom import rom_path


VS_BUILDTOOLS = Path(r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools")
VS_CMAKE = VS_BUILDTOOLS / r"Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
VS_NINJA = VS_BUILDTOOLS / r"Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
VS_VCVARS = VS_BUILDTOOLS / r"VC\Auxiliary\Build\vcvars64.bat"


def find_toolchain():
    cmake = shutil.which("cmake") or (str(VS_CMAKE) if VS_CMAKE.is_file() else None)
    ninja = shutil.which("ninja") or (str(VS_NINJA) if VS_NINJA.is_file() else None)
    vcvars = str(VS_VCVARS) if VS_VCVARS.is_file() else None
    if not cmake:
        raise RuntimeError("cmake not found on PATH or in Visual Studio BuildTools")
    return cmake, ninja, vcvars


def run_with_env(cmd_str, cwd, vcvars):
    if vcvars and os.name == "nt":
        full = f'call "{vcvars}" >nul && {cmd_str}'
        return subprocess.run(full, cwd=cwd, shell=True)
    return subprocess.run(cmd_str, cwd=cwd, shell=True)


def build_and_run(root=None, run_tests=True):
    root = Path(root) if root else Path(__file__).resolve().parent.parent
    port_dir = root / "port"
    build_dir = root / "build" / "port"
    lakesnes_dir = root / "build" / "lakesnes_src"

    cmake, ninja, vcvars = find_toolchain()

    cfg_parts = [f'"{cmake}"', "-S", f'"{port_dir}"', "-B", f'"{build_dir}"']
    if ninja:
        cfg_parts += ["-G", "Ninja", f'-DCMAKE_MAKE_PROGRAM="{ninja}"']
    if lakesnes_dir.is_dir():
        cfg_parts += [f'-DFETCHCONTENT_SOURCE_DIR_LAKESNES="{lakesnes_dir.as_posix()}"']

    res = run_with_env(" ".join(cfg_parts), root, vcvars)
    if res.returncode != 0:
        return res.returncode

    res = run_with_env(f'"{cmake}" --build "{build_dir}"', root, vcvars)
    if res.returncode != 0:
        return res.returncode

    if not run_tests:
        return 0

    exe = build_dir / ("routine_harness.exe" if os.name == "nt" else "routine_harness")
    rp = rom_path()
    res = subprocess.run([str(exe), rp], cwd=root)
    return res.returncode


def main():
    run_tests = "--build-only" not in sys.argv
    return build_and_run(run_tests=run_tests)


if __name__ == "__main__":
    sys.exit(main())
