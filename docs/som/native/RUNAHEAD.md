# Running ahead

Some of what the original does it shows a frame late. When a hero starts to walk, the update that reads the button works the step out, and
the next one draws it. The native game shows it at once: after each update the engine lets the game take one step more with the same buttons
held, shows the picture of that, and puts everything back before the next real update
([nativeshvc, docs/api.md, section 1.1](https://github.com/jeff-strutb/nativeshvc/blob/main/docs/api.md)).

The game itself is the same with and without it, to the last value: only the picture is ahead. Sound, saved games, the pause menu, the
window and the settings are the real update's alone. When a button changes, the picture before was a wrong guess of one
update, and the next one is right.

## How far

One update (`RUN_AHEAD` in `src/system/main.c`), which is what the game is late by. Counted from the update that reads the button to the
picture that shows it, at each of the five turns of a map's frames:

| | Updates late |
|---|---|
| A hero starts to walk; a ring turns; a turn in flight | 1 |
| An attack, a ring opened, a choice in a full screen menu, speed in flight | 0 |
| A walking hero stops or turns | 0 to 7 |

The last is no lag of the picture: a hero walks in steps of eight updates and obeys at the end of one. More updates ahead would hide some of that, but
the hero would be seen to jump back at each change, and attacks would lose their first pictures.

`--ahead 0` on the command line plays without it.

## What the code keeps to

- The engine must have all that an update changes. Each such variable is marked `KEEP`, inside functions too, and they lie together so that the
  engine is given them at once ([kept.h](../../../native/som/src/system/kept.h)), 2 MB in all. **A new variable that is not marked goes wrong
  quietly**, so after adding one run `python3 native/som/tools/check_kept.py`, which names those forgotten and lists what is left out on purpose.
- What belongs to this run of the program and not to the game that is played (the controls, the view, the file of the saved games, the title) is marked
  `KEEP_HERE`. The engine puts it back all the same, but it is not in the quick save ([PAUSE.md](PAUSE.md)).
- The quick save is the memory of all that is marked `KEEP`, and a pointer means nothing in the next run. So **each pointer in it is named** in a
  `KEPT_LINK` line below its variable, those of `g` in `src/system/state_links.c`. `check_kept.py` names those forgotten too.
- A network game puts back the same variables and sends them by name ([NETWORK.md](NETWORK.md)), and asks more of a step: nothing of the machine, and no
  `sinf()` and the like.
- Nothing that an update runs makes tile sets or maps or allocates memory. `video_open()` makes them once; `video_init()` empties them.
- `ahead()` in `src/system/main.c` is an update without the pause menu, the window and the settings. With the menu open there is no step ahead.
- What is drawn with (`video_draw`, `src/pause/`) keeps its own variables, unmarked.

`--ahead-check` compares each update with the step ahead that guessed it. It names a byte of the game's state, and
`check_kept.py --at BYTE PROGRAM` the variable there (with `--here`, a byte of "the run's own state").

## What has been compared

The US version, headless on macOS, against the version before this: 47 scripts through the title, maps, talks, rings, all magic, shops, saving, menus,
flights and play by chance with three heroes.

- The log of every actor in every frame and the saved games are the same without it and with 1 and 3 updates ahead; so is the sound, in a play from
  the title into a new game.
- Without it all 190,000 pictures are the same. With it, each of 181,000 pictures is the one of an update later, wherever the buttons did not change
  in between; the one that is not is where the script itself starts an event.
- Six of the scripts under the address and undefined behaviour checks.
- It costs 0.04 ms an update, and 12 ms at most, in an update that loads a map.

The Japanese version was only run through its title. iOS, Android and Windows were built, not run. Not done: a real window and a display's own timing.
