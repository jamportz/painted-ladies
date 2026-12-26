# For Claude

This repo rebuilds a photograph as a C++ scene and renders it through the Arnold C++ API. The person who opened it probably wants one of these:

1. **Render or change this scene.** Follow "Run it".
2. **Do the same with their own photograph.** Use the `match-photo` skill in `.claude/skills/match-photo/SKILL.md`.
3. **Remake the making-of film.** `film/breakdown.cpp` draws the mesh shots, `film/makingof.py` cuts them. Paths under `/tmp` are working files.

## Run it

- `./preview.sh A .2` needs only g++. Use it first, and for every geometry check. It costs nothing.
- For Arnold, ask where Arnold is installed if `ARNOLD_PATH` is not set. Maya's MtoA includes it. Never download it or work around its licence. Without a licence, renders carry a watermark; say so.
- Linux: `./build.sh`, then `bin/ladies data/scene.cfg view=A scale=.25 aa=3 aovs=1 clamp=60 backdrop.image=data/backdrop_A.exr out=out/test_A`.
- Windows: `build.bat` and `run.bat`. Check the Arnold and Visual Studio paths at the top of each.
- Start small (`scale=.25`). The full picture (`scale=.70 aa=4`) took 15 minutes on 32 cores. Tell the person before starting anything that long, and get a yes before spending money on a cloud machine.
- Develop a render: `cd tools && python3 develop.py test_A A` writes `/tmp/test_A.png`.

## Rules worth keeping

- Units are metres, z is up, x runs along the street. Arnold gets y up.
- Judge with measurements and with your eyes. A lower number can hide a worse picture.
- Look at 100% crops beside the photograph, not only at the whole frame.
- Say what is guessed. Neither photograph shows the road, the backs of the houses or the rear roofs.
- `data/settle.bin` depends on the order in which pieces are built. After changing geometry in `src/`, refit it (`tools/settle.py`) or render with `settled=0`.
- Credit the photographs: Carol M. Highsmith, Library of Congress.
