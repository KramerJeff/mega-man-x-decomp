import subprocess

import pytest

from tools.build_port import build_and_run
from tools.rom import rom_path
from tools.verify_port import CHECKPOINTS, CURSOR_MOVES, MMX, clear_movie, ending_movie, menu_movie, movies, run_movie, stage_movie


def test_stage_movie_picks_the_boss_with_the_cursor():
    lines = stage_movie(4, 0, 100, 7)
    picked = lines.index("press b 2")
    assert [line for line in lines[:picked] if line.startswith(("press right", "press down"))] == [
        "press right 2", "press right 2", "press down 2"]
    assert not any(line.startswith("hold 1F7A") for line in lines)
    assert lines[-1] == "random 100 7"


def test_sigma_stage_movie_holds_the_level_until_it_loads():
    lines = stage_movie(11, 0, 100, 2)
    assert lines.index("hold 1F7A 0B") < lines.index("release")


def test_later_checkpoint_is_reached_by_dying():
    lines = stage_movie(1, 2, 100, 2)
    start = lines.index("poke 1F81 02")
    assert lines[start:start + 4] == ["poke 1F81 02", "poke 0BCF 00", "wait 30", "poke 1F0B 01"]


def test_odd_seeds_own_every_weapon():
    assert "poke 1F88 5C" in stage_movie(1, 0, 100, 3)
    assert "poke 1F88 5C" not in stage_movie(1, 0, 100, 2)


def test_movies_cover_every_checkpoint_and_every_boss_clear():
    names = [name for name, _ in movies(100, 1)]
    assert len(names) == len(set(names))
    for level, count in enumerate(CHECKPOINTS):
        for checkpoint in range(count):
            assert f"stage_{level:02d}_{checkpoint}_0" in names
    for level in CURSOR_MOVES:
        assert f"clear_{level:02d}" in names
    assert {"attract", "ending", "password_0", "options_0"} <= set(names)


def test_menu_movies_pick_a_title_line_and_play_at_random():
    assert menu_movie(1, 300, 4) == ["wait 700", "press start 2", "wait 400", "press down 2", "wait 30", "press start 2", "wait 200", "random 300 4"]
    assert menu_movie(2, 300, 4).count("press down 2") == 2


def test_clear_and_ending_movies_leave_the_stage():
    assert "poke 1F23 80" in clear_movie(3)
    assert "poke 1F7B 04" in ending_movie()
    assert "poke 1F96 5C" in ending_movie()


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_port_matches_the_rom_in_the_first_stage(tmp_path):
    assert build_and_run(run_tests=False) == 0
    ok, text = run_movie(tmp_path, "stage", stage_movie(0, 0, 300, 1))
    assert ok, text
    assert "level 00" in text and "play 02 04" in text


def play(*arguments):
    return subprocess.run([str(MMX), str(rom_path()), *map(str, arguments)], capture_output=True, text=True)


def last_screen(done):
    assert done.returncode == 0, done.stderr
    return done.stdout.split(" frames: ")[1]


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_recording_can_be_stopped_continued_and_replayed(tmp_path):
    assert build_and_run(run_tests=False) == 0
    first, second, whole, tape = (tmp_path / name for name in ("a.txt", "b.txt", "ab.txt", "tape.txt"))
    first.write_text("wait 700\npress start 2\nwait 400\npress start 2\nwait 200\npress start 2\nwait 700\nrandom 300 5\n")
    second.write_text("random 300 8\nwait 5\n")
    whole.write_text(first.read_text() + second.read_text())
    play("--movie", first, "--record", tape)
    recorded = last_screen(play("--movie", second, "--record", tape))
    pictures = [tmp_path / "whole.bmp", tmp_path / "tape.bmp"]
    assert last_screen(play("--movie", whole, "--picture", pictures[0])) == recorded
    assert last_screen(play("--movie", tape, "--verify", "--picture", pictures[1])) == recorded
    assert pictures[0].read_bytes() == pictures[1].read_bytes()
    assert "random" not in tape.read_text()


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_recording_refuses_a_broken_tape(tmp_path):
    assert build_and_run(run_tests=False) == 0
    tape = tmp_path / "tape.txt"
    tape.write_text("wait 5\njump 3\n")
    movie = tmp_path / "movie.txt"
    movie.write_text("wait 5\n")
    assert play("--movie", movie, "--record", tape).returncode != 0
    assert tape.read_text() == "wait 5\njump 3\n"


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_lagged_and_dropped_frames_run_the_interrupt_without_the_logic(tmp_path):
    assert build_and_run(run_tests=False) == 0
    movie = tmp_path / "movie.txt"
    movie.write_text("wait 100\nlag b 3\ndrop none 2\nwait 5\nexpect 0B9B 69\nexpect 0B9E 6E\nwait 1\n")
    done = play("--movie", movie, "--verify")
    assert done.returncode == 0, done.stderr
    assert "VERIFIED 111 frames" in done.stdout


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_an_expected_byte_that_differs_stops_the_movie(tmp_path):
    assert build_and_run(run_tests=False) == 0
    movie = tmp_path / "movie.txt"
    movie.write_text("wait 100\nexpect 0B9E 63\nwait 1\n")
    done = play("--movie", movie)
    assert done.returncode != 0
    assert "$00B9E expected=$63 actual=$64" in done.stderr


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_a_cut_background_task_goes_on_in_the_next_frame(tmp_path):
    assert build_and_run(run_tests=False) == 0
    movie = tmp_path / "movie.txt"
    for load, busy in (("wait 5\n", "00"), ("cut 1\nwait 1\n" * 5, "01")):
        movie.write_text(f"{load}expect 00F4 {busy}\nwait 1\n")
        done = play("--movie", movie, "--verify")
        assert done.returncode == 0, done.stderr


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_a_tape_keeps_lagged_dropped_and_cut_frames(tmp_path):
    assert build_and_run(run_tests=False) == 0
    movie, tape = tmp_path / "movie.txt", tmp_path / "tape.txt"
    lines = "wait 100\nlag b+up 3\ndrop none 2\ncut 4\npress a 5\n"
    movie.write_text(lines)
    assert play("--movie", movie, "--record", tape).returncode == 0
    assert tape.read_text() == lines


def test_the_full_run_uses_only_the_pad():
    lines = dict(movies(100, 1))["full_run"]
    kinds = {line.split()[0] for line in lines}
    assert kinds == {"wait", "press", "lag", "drop", "cut", "expect"}
    assert lines[-1] == "wait 26000"
