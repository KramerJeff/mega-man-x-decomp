import argparse
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from tools.build_port import build_and_run
from tools.rom import rom_path

ROOT = Path(__file__).resolve().parent.parent
MMX = ROOT / "build" / "port" / "mmx.exe"
FULL_RUN = ROOT / "port" / "movies" / "full_run.txt"
CHECKPOINTS = [4, 3, 3, 3, 3, 3, 3, 3, 3, 5, 4, 6, 1]
CURSOR_MOVES = {
    1: [],
    2: ["right", "right", "down", "down", "down", "left"],
    3: ["left", "down"],
    4: ["right", "right", "down"],
    5: ["left", "down", "down"],
    6: ["left", "down", "down", "down", "right"],
    7: ["right", "right", "down", "down"],
    8: ["right"],
}
FIRST_SIGMA_LEVEL = 9
SIGMA_BEATEN = 4

HEALTH = 0x0BCF
DEATH_DONE = 0x1F0B
STAGE_EXIT = 0x1F23
LEVEL = 0x1F7A
SIGMA_PROGRESS = 0x1F7B
LIVES = 0x1F80
CHECKPOINT = 0x1F81
WEAPON_ENERGY = 0x1F87
UPGRADES = 0x1F99
INTRO_DONE = 0x1F9B
NO_NEW_WEAPON = 0x1FA0


def poke(address, value):
    return f"poke {address:04X} {value:02X}"


def hold(address, value):
    return f"hold {address:04X} {value:02X}"


def press(button, wait):
    return [f"press {button} 2", f"wait {wait}"]


def own_all_weapons():
    return [poke(WEAPON_ENERGY + 1 + 2 * weapon, 0x5C) for weapon in range(8)]


def new_game():
    return ["wait 700", *press("start", 400), *press("start", 200), *press("start", 700)]


def enter_stage(level):
    lines = new_game()
    if level == 0:
        return lines
    lines += [poke(INTRO_DONE, 4), poke(STAGE_EXIT, 0x80), "wait 500", *press("start", 400)]
    for button in CURSOR_MOVES.get(level, []):
        lines += press(button, 30)
    lines += ["press b 2"]
    if level >= FIRST_SIGMA_LEVEL:
        lines += [hold(LEVEL, level)]
    return lines + ["wait 200", "release", "wait 800"]


def stage_movie(level, checkpoint, frames, seed):
    lines = enter_stage(level)
    if checkpoint:
        lines += [poke(CHECKPOINT, checkpoint), poke(HEALTH, 0), "wait 30", poke(DEATH_DONE, 1), "wait 600"]
    if seed % 2:
        lines += own_all_weapons() + [poke(UPGRADES, 0x0F)]
    return lines + [hold(HEALTH, 0x10), hold(LIVES, 5), f"random {frames} {seed}"]


def clear_movie(level):
    return [*enter_stage(level), poke(NO_NEW_WEAPON, 0), poke(STAGE_EXIT, 0x80), "wait 1500", *press("start", 600)]


def all_weapons_movie():
    return [*enter_stage(8), *own_all_weapons(), poke(STAGE_EXIT, 0x80), "wait 3000"]


def ending_movie():
    return [*enter_stage(12), *own_all_weapons(), poke(SIGMA_PROGRESS, SIGMA_BEATEN), poke(STAGE_EXIT, 0x80), "wait 9000"]


def menu_movie(line, frames, seed):
    lines = ["wait 700", *press("start", 400)]
    for _ in range(line):
        lines += press("down", 30)
    return [*lines, *press("start", 200), f"random {frames} {seed}"]


def movies(frames, seeds):
    listed = [("attract", ["wait 9000"]), ("ending", ending_movie()), ("all_weapons", all_weapons_movie()),
              ("full_run", FULL_RUN.read_text(encoding="ascii").splitlines())]
    listed += [(f"clear_{level:02d}", clear_movie(level)) for level in sorted(CURSOR_MOVES)]
    for run in range(seeds):
        listed += [(f"password_{run}", menu_movie(1, frames, run)), (f"options_{run}", menu_movie(2, frames, run))]
    for level, count in enumerate(CHECKPOINTS):
        for checkpoint in range(count):
            for run in range(seeds):
                seed = level * 100 + checkpoint * 10 + run
                listed.append((f"stage_{level:02d}_{checkpoint}_{run}", stage_movie(level, checkpoint, frames, seed)))
    return listed


def run_movie(folder, name, lines):
    path = Path(folder) / f"{name}.txt"
    path.write_text("\n".join(lines) + "\n", newline="\n")
    command = [str(MMX), str(rom_path()), "--verify", "--movie", str(path), "--picture", str(path.with_suffix(".bmp"))]
    done = subprocess.run(command, capture_output=True, text=True)
    text = "\n".join(done.stderr.splitlines()[-30:] + done.stdout.splitlines()[-1:])
    return done.returncode == 0, text


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--frames", type=int, default=1500)
    parser.add_argument("--seeds", type=int, default=1)
    parser.add_argument("--only", default="")
    options = parser.parse_args(argv)
    if build_and_run(run_tests=False) != 0:
        return 1
    folder = ROOT / "build" / "movies"
    folder.mkdir(parents=True, exist_ok=True)
    chosen = [movie for movie in movies(options.frames, options.seeds) if movie[0].startswith(options.only)]
    failed = []

    def run(movie):
        ok, text = run_movie(folder, *movie)
        print(f"{movie[0]}: {text}", flush=True)
        if not ok:
            failed.append(movie[0])

    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) - 1)) as pool:
        list(pool.map(run, chosen))
    print(f"{len(chosen) - len(failed)} of {len(chosen)} movies match" + (f", failed: {' '.join(sorted(failed))}" if failed else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
