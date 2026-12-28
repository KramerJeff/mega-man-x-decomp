import pytest

from tools.import_tas import convert, main


def interrupt(pad, flag="0"):
    return [f"N {flag}", f"P {pad}"]


def step(pad, seed="0D37", level="00"):
    return [*interrupt(pad), f"S {seed} {level}"]


def played(lines):
    return [line for line in convert(lines) if not line.startswith("expect")]


def test_a_frame_has_the_pad_its_interrupt_read():
    assert played([*step("8100"), *step("8100"), *step("0000"), *step("0000")]) == ["press b+right 2", "wait 1"]


def test_every_button_has_its_name():
    lines = []
    for bit in range(15, 3, -1):
        lines += step(f"{1 << bit:04X}")
    lines += step("0000")
    names = [line.split()[1] for line in played(lines)]
    assert names == ["b", "y", "select", "start", "up", "down", "left", "right", "a", "x", "l", "r"]


def test_an_interrupt_during_the_logic_is_a_lag_frame():
    assert played([*step("0000"), *interrupt("4000", "255"), *step("0000"), *step("0000")]) == ["wait 1", "lag y 1", "wait 1"]


def test_an_interrupt_the_background_task_swallows_is_dropped():
    assert played([*step("0000"), *interrupt("0000"), *step("0000"), *step("0000")]) == ["wait 1", "drop none 1", "wait 1"]


def test_a_background_task_is_cut_at_the_check_that_yields():
    lines = [*step("0000"), "C", "C", *interrupt("0000"), "C", "Y", "S 0D37 00", "C", *step("0000"), *interrupt("0000")]
    assert played(lines) == ["cut 3", "wait 3"]


def test_the_random_seed_is_expected_when_the_level_changes():
    lines = [*step("0000"), *step("0000"), *step("0000", "BEEF", "08"), *step("0000", "BEEF", "08")]
    assert convert(lines) == ["expect 0BA6 37", "expect 0BA7 0D", "wait 2", "expect 0BA6 EF", "expect 0BA7 BE", "wait 1"]


def test_everything_before_the_last_reset_is_ignored():
    assert played(["R", *step("8000"), *step("8000"), "C", "R", *step("0100"), *step("0000"), *step("0000")]) == ["press right 1", "wait 1"]


def test_two_logic_steps_in_one_frame_are_refused():
    with pytest.raises(ValueError, match="line 3"):
        convert(["N 0", "S 0D37 00", "S 0D37 00", "N 0"])


def test_an_unknown_line_is_refused():
    with pytest.raises(ValueError, match="line 2"):
        convert(["N 0", "Q"])


def test_the_command_writes_a_movie(tmp_path):
    log, movie = tmp_path / "log.txt", tmp_path / "movie.txt"
    log.write_text("\n".join([*step("1000"), *step("0000"), "END"]) + "\n")
    assert main([str(log), str(movie)]) == 0
    assert movie.read_bytes().endswith(b"press start 1\n")


def test_the_ending_plays_on_after_the_last_press(tmp_path):
    log, movie = tmp_path / "log.txt", tmp_path / "movie.txt"
    log.write_text("\n".join([*step("1000"), *step("0000"), "END"]) + "\n")
    assert main([str(log), str(movie), "--ending", "500"]) == 0
    assert movie.read_text().endswith("press start 1\nwait 500\n")
