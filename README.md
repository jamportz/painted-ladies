# Painted Ladies

A photograph of San Francisco's Painted Ladies, rebuilt by Claude as about 1,500 lines of C++ and rendered in Autodesk Arnold.
There are no 3D scans, model files or photo textures. The only images it loads are four small maps of the sky.

**[See the showcase: how it was made, with the numbers](https://jamportz.github.io/painted-ladies/)**

![Mesh on the left, Arnold render on the right](docs/swipe.jpg)

## Ask Claude to do it

Open this folder in Claude Code and say what you want. `CLAUDE.md` and the skill in `.claude/skills` tell Claude how the project works.

- "Render the Painted Ladies in Arnold at a quarter size."
- "Paint the blue house yellow and show me before and after."
- "Here's my photo. Rebuild it in Arnold the same way."

You need your own Arnold and a licence. The copy that comes with Maya works. Without a licence, renders have a watermark.

A new photograph is real work, not one click. This one took two long sessions and a person's feedback.

## See it without Arnold

    ./preview.sh A .2        # needs g++; writes out/preview_A.ppm

## Render it

    export ARNOLD_PATH=/path/to/arnold
    ./build.sh
    bin/ladies data/scene.cfg view=A scale=.25 aa=3 aovs=1 clamp=60 backdrop.image=data/backdrop_A.exr out=out/test_A
    pip install -r requirements.txt
    cd tools && python3 develop.py test_A A      # denoise and tone: /tmp/test_A.png

On Windows use `build.bat` and `run.bat`. `cloud/` has the AWS Deadline Cloud job used for the full-size pictures.
Views: `A` and `B` match the photographs; `gable`, `bay`, `pavement`, `farend` and `above` are new viewpoints.

Tested with the Arnold in Maya 2027. `build.sh` uses the same compiler flags as the cloud job but hasn't been run on its own yet.

## What is where

| Folder | What it holds |
|---|---|
| `src/` | the scene: geometry kit, houses, trees, skyline, and the Arnold host (`ladies.cpp`) |
| `data/` | cameras, light and paint settings, sky maps, and the small fitted corrections (`settle.bin`) |
| `tools/` | camera solving, measuring, light solving, developing. Research scripts: expect rough edges. `fit.py` was rewritten for this repo and the light solver hasn't been re-run with it |
| `film/` | the making-of film: pieces assembling, the exploded house, wireframes |
| `site/` | the source of the showcase page, which is built onto the `gh-pages` branch |
| `reference/` | the two photographs |

![The white house taken apart](docs/explode.jpg)
![Surface direction, paint colour and light](docs/passes.jpg)

## What is guessed

Neither photograph shows the road, the backs of the houses or the rear roofs, so those are invented.
Curtains, carving and leaves are similar to the real ones, not copies.

## Licence

MIT, see [LICENSE](LICENSE). It covers the code, not the photographs in `reference/`, which are credited below, and not Arnold, which needs its own licence.

## Credits

Photographs by Carol M. Highsmith, 2012: [the match](https://www.loc.gov/item/2013630350/) and [the second angle](https://www.loc.gov/item/2013630349/).
The Jon B. Lovelace Collection of California Photographs in Carol M. Highsmith's America Project, Library of Congress, Prints and Photographs Division. The Library lists no known restrictions on publication.

Arnold is a trademark of Autodesk. This repository contains no Arnold code.
