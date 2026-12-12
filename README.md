# Mega Man X decompilation

A project to turn Mega Man X (SNES, USA Rev 1) into readable, named, documented 65816 source that rebuilds to a byte-identical ROM, then into a C port that behaves the same frame by frame.

You need your own legally obtained ROM; this repo contains no game code or data.

## Setup
1. Install Python 3.12, then run `pip install -r requirements.txt`.
2. Download asar 1.91 from https://github.com/RPGHacker/asar/releases and put `asar.exe` in `tools/bin/`.
3. Put `Mega Man X (USA) (Rev 1).sfc` in the repo root.

## Plan
See `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`.
