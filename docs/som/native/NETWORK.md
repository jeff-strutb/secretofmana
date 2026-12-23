# Playing over the network

Two or three machines play one game together on a local network. It is no game of its own kind: whoever plays can let others in at any time, and
they come and go while he plays on.

## For the players

- **Host**, in the pause menu, lets others in, and lets them out again. It is there once the party has a second member. Hosting goes on through
  maps, saves, a quick load, the title after everybody has fallen; it ends with the program, with "Quit to title", or at the end of the story.
  Turned off in the menu it asks once more, and then all who have joined are out at once and read that the host has ended the game. The host
  plays on, and their heroes are the computer's.
- **Join Game**, on the first menu between "New Game +" and "Game File", lists the games on the network: the heroes' names, the place, the level, how many
  have joined and how many can, and whether it is a "New Game +". Names are shown in the language of the machine that looks. A game of another version of the program is listed too, and says so.
- **As many as there are members** can play: with two heroes one can join, with three two. Players at the host's own machine, with controllers,
  count as well. When a third member joins the party, there is room for a third player.
- **Who joins** plays the first member that nobody plays. A small 1, 2 or 3 at the icons at the bottom says who plays whom, and a line tells who came or left.
- **The kind of game is the host's.** Who joins has nothing to choose: he gets the host's game as it runs, a "New Game" or a "New Game +", whatever he has played or saved
  himself. The host's switches of a "New Game +" ([PLUS.md](PLUS.md)) and his language hold for all, also when he changes them while they play, so
  neither is in a guest's pause menu. Each player has his own quick menu and second weapon.
- **Changing heroes** is as in the original: Select goes to a member the computer plays. With three players there is none; one has to
  drop out first.
- **Dropping out** (Start, or by touch "Watch" in the pause menu) is not leaving: the machine stays in the game and sees what the first player sees, and
  Start, or "Join" on the glass, takes the first free member again.
- **Each machine has its own picture** and goes where it wants on the map; nobody is held by the edge of another's screen. A door taken by one takes
  all along, as in the original.
- **A ring menu, a shop's or a full screen menu holds the game for all**, as in the original. The others keep their picture and read who is choosing.
  The pause menu holds nobody in a network game: whoever has it open stands still, and the rest go on.
- **The game is the host's.** Saving, wherever it is done, writes to his files alone; those of the others are untouched. Quick save, quick load, "Quit to title" and Host are
  not in a guest's pause menu.
- **Leave game**, in a guest's pause menu, takes him out and back to his title; it asks once more. The others play on, and his hero is the computer's.
- **A machine that goes silent** is out after 4 seconds, and its hero is the computer's; it can join again. A host that goes silent for 6 seconds ends the
  game for the others.

Both have to have the same version of the program and of the cartridge; the systems can differ. macOS and iOS ask once whether the game may use the
local network, Windows asks its host once in the firewall's window.

## One picture for all

Where the original needs everybody on one screen, there is one: while an event gathers or holds the party, while a map is left or begins, with a boss,
on turning ground, and in flight. Then the first hero's picture is everybody's. A talk that does not hold the party leaves the others free to walk.

The game goes by places on the screen in many rules: who can be a target, which enemy wakes, how far a shot flies. So whoever has his turn has it in his own
machine's view (`src/engine/views.h`), and the rules stay as they are. What follows from it:

- An enemy is awake when any view is near it.
- The original has room for three enemies at a time. That holds for all views together, so two players far from each other on one map share them.
- A hero the computer plays follows the first player's, or the player's who led him last. One too far behind is put beside him.
- Sounds are heard by all.

On one machine there is always one view, and nothing of this does anything.

## How it works

Every machine runs the whole game, 60 steps a second, and only what the players do is sent (`src/net/steps.h`). Nobody waits for it: a step is run at
once with what is known, the others taken to go on as they did. When it turns out otherwise the state from before that step is put back and the steps
since are run again, within the same update. One's own hero therefore answers at once. With nothing heard for 12 steps the game stands until something comes.

| Part | What it does |
|---|---|
| `src/net/steps.c` | the steps, what is told for each, putting back and running again |
| `src/net/session.c` | who is in it, seats, the way of the packets, one who joins, one who is lost |
| `src/net/search.c` | finding games: everybody asked at once, and every address of the network by itself, as a phone may not do the first |
| `src/net/state.c`, `names.c`, `squeeze.c` | the state of a running game, for one who joins |
| `src/net/net_sound.c` | a sound of a step that is run again is not heard twice |
| `src/net/packet.c` | the packets, byte by byte |
| `src/engine/views.c` | each machine's picture |
| `src/engine/player_machines.c` | which player is at which machine |
| `src/input/told.h` | what a player does, as it is sent: buttons, stick, and by touch what is meant and not where |
| `src/pause/games.c` | the list of games |

The host alone gives out the seats, and passes on what each player does. UDP, port 41640 or one of the next three.

**What the code keeps to**, besides the rules of [RUNAHEAD.md](RUNAHEAD.md):

- A step goes by the state and what is told, and by nothing of the machine: not its window, its settings, its clock, nor who sits at it. A view's size is told by the
  host. `player_here()` is for drawing and for the touch controls.
- The language and the switches of a "New Game +" are told by the host with every step (`Seats` in `src/system/step.h`), as both are part of the game: a text's length and
  a switch change what happens. Each machine sets its own by that at the start of the step.
- A finger on a control is told as the control and where on it, not where on the glass. Whose quick menu is open is in the state, and he aims in his own view.
- **No `sinf()`, `atan2f()`, `hypotf()` and the like in a step.** Each system rounds them in its own way. Adding, multiplying, dividing, `floorf()` and
  `fabsf()` are the same everywhere; the build keeps the compiler from joining a product and a sum (`-ffp-contract=off`).
- What lies where is different in each build and on each system, so in the state each variable goes by name. The build writes the names into the program after it is
  linked (`tools/net_names.py`), from what the compiler tells debuggers: with `-g`, and stripped only afterwards. It needs Python and `dwarfdump` or
  `llvm-dwarfdump`; without them a build plays only with copies of itself.
- Every step gives a print of the state, which the machines compare. Where one is apart it gets the state anew, unseen but for a jolt.

## What has been tried

With players by chance (`roam` in `native/checks/play.h`), `tools/net_compare.py` comparing the print of every step that all are certain of:

- A Mac, Windows and Linux on one network, each found by the others' asking, with the Mac and with Linux as the host, on four maps, with and without
  enemies: 495 to 1,220 steps compared each time, none apart.
- Three copies on a Mac, also with 90 ms and 5 of 100 packets lost, on eleven maps: none apart. The same with the compiler's checks of addresses and of undefined behaviour.
- Joining, dropping out, coming back, changing heroes, a door, all fallen, a quick load, the title, a full game, another version, the end of the story.
- A guest played by made-up fingers, from the title to a talk on a map.
- Local play: three plays of 19,621 frames, byte for byte what the build before gave.

- With both languages and "New Game +" in it, on a Mac: guests with nothing saved, or with games of the other kind, in games of both kinds, by two and by three; the host turns twelve
  switches and changes the language there and back meanwhile; a guest opens the quick menu with a finger, aims and casts. None of 226 to 1,551 steps apart in any of them, and the same with the
  compiler's checks. By the first menu too: a "New Game" and a "New Game +" in the list at once, each joined.
- A "New Game +" of three with a Mac as the host, Windows and Linux, the host turning seven switches and changing the language twice: 1,490 and 1,450 steps compared, none apart.

Not tried: a real iPhone, iPad or Android device (their builds link); a whole boss fight, a flight by Flammie and a shop with several machines;
hours of play. There is no play without a network, straight from phone to phone.
