import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from tools.rom import rom_path


VS_BUILDTOOLS = Path(r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools")
VS_CMAKE = VS_BUILDTOOLS / r"Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
VS_NINJA = VS_BUILDTOOLS / r"Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
VS_ROOTS = [
    Path(r"C:\Program Files (x86)\Microsoft Visual Studio"),
    Path(r"C:\Program Files\Microsoft Visual Studio"),
]
VS_EDITIONS = ["BuildTools", "Community", "Professional", "Enterprise"]
CLANG_CL = Path(r"C:\Program Files\LLVM\bin\clang-cl.exe")


def compiler_args(clang=CLANG_CL):
    clang = Path(clang)
    return [f'-DCMAKE_C_COMPILER="{clang.as_posix()}"'] if clang.is_file() else []


def configure_args(clang=CLANG_CL):
    return ["-DCMAKE_BUILD_TYPE=RelWithDebInfo", *compiler_args(clang)]


def find_vcvars(roots=VS_ROOTS):
    for root in roots:
        for edition in VS_EDITIONS:
            path = Path(root) / "2022" / edition / "VC" / "Auxiliary" / "Build" / "vcvars64.bat"
            if path.is_file():
                return str(path)
    return None


def find_toolchain():
    cmake = shutil.which("cmake") or (str(VS_CMAKE) if VS_CMAKE.is_file() else None)
    ninja = shutil.which("ninja") or (str(VS_NINJA) if VS_NINJA.is_file() else None)
    vcvars = find_vcvars()
    if not cmake:
        raise RuntimeError("cmake not found on PATH or in Visual Studio BuildTools")
    return cmake, ninja, vcvars


def run_with_env(cmd_str, cwd, vcvars):
    if vcvars and os.name == "nt":
        full = f'call "{vcvars}" >nul && {cmd_str}'
        return subprocess.run(full, cwd=cwd, shell=True)
    return subprocess.run(cmd_str, cwd=cwd, shell=True)


def harness_commands(exe, rom, parts):
    return [[str(exe), str(rom), "--part", f"{part}/{parts}"] for part in range(parts)]


def run_all(commands, cwd):
    running = [
        subprocess.Popen(c, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        for c in commands
    ]
    with ThreadPoolExecutor(len(running)) as pool:
        outputs = list(pool.map(lambda process: process.communicate()[0], running))
    for output in outputs:
        print(output, end="")
    return next((process.returncode for process in running if process.returncode != 0), 0)


def build_and_run(root=None, run_tests=True):
    root = Path(root) if root else Path(__file__).resolve().parent.parent
    port_dir = root / "port"
    build_dir = root / "build" / "port"
    lakesnes_dir = root / "build" / "lakesnes_src"

    cmake, ninja, vcvars = find_toolchain()

    cfg_parts = [f'"{cmake}"', "-S", f'"{port_dir}"', "-B", f'"{build_dir}"']
    if ninja:
        cfg_parts += ["-G", "Ninja", f'-DCMAKE_MAKE_PROGRAM="{ninja}"']
    cfg_parts += configure_args()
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
    parts = max(1, (os.cpu_count() or 2) // 2)
    return run_all(harness_commands(exe, rp, parts), root)


def main():
    run_tests = "--build-only" not in sys.argv
    return build_and_run(run_tests=run_tests)


if __name__ == "__main__":
    sys.exit(main())
