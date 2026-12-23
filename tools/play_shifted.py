import argparse
import os
import sys
from concurrent.futures import ThreadPoolExecutor

from tools.build_port import build_and_run
from tools.rom_facts import run_original
from tools.verify_port import ROOT, movies


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("--frames", type=int, default=1500)
    parser.add_argument("--seeds", type=int, default=1)
    parser.add_argument("--only", default="")
    options = parser.parse_args(argv)
    if build_and_run(run_tests=False) != 0:
        return 1
    folder = ROOT / "build" / "shifted"
    folder.mkdir(parents=True, exist_ok=True)
    chosen = [movie for movie in movies(options.frames, options.seeds) if movie[0].startswith(options.only)]
    failed = []

    def run(movie):
        done = run_original(folder, *movie, against=os.path.abspath(options.rom))
        return movie[0], done

    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) - 2)) as pool:
        for name, done in pool.map(run, chosen):
            lines = (done.stderr.splitlines()[-3:] if done.returncode else []) + done.stdout.splitlines()[-1:]
            print(f"{name}: {' '.join(lines)}", flush=True)
            if done.returncode:
                failed.append(name)
    print(f"{len(chosen) - len(failed)} of {len(chosen)} movies match" + (f", failed: {' '.join(failed)}" if failed else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
