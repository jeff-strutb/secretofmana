# Played by touch

Only the first player plays by touch. The controls are those of the place he is in; the console's buttons are there where nothing better is yet, and
everywhere if he chooses so in the pause menu ([PAUSE.md](PAUSE.md)).

## On a map

| Control | What it does | There when |
|---|---|---|
| Stick | walks, in the game's eight directions; its middle goes where the left thumb lands | always |
| Weapon | a tap strikes, held it charges; the frame round it is the gauge, in its colours | the map has fights, or somebody can be talked to |
| Bubble | talks to the one under it; he can be tapped as well, and the weapon does the same and shows the bubble | the B button would talk to him now |
| Dash | runs while held | always; grey while the weapon recharges |
| Corners with an arrow | keep the hero's facing while he walks. The thumb slides up to it from the weapon, which stays held; or another finger does | the weapon has been held for 12 updates |
| Menu | his own ring menu | the story has begun |
| Faces | a tap opens that hero's ring menu, held for 24 updates the player leads him | he has such companions |
| Join | brings the player in, as Start does | he leads nobody |

A bubble has three dots for people, an exclamation mark for chests and things, a coin for shops and inns.

A tap on Menu or a face during a blow is not lost, as a button of the console's is: it waits for up to 40 updates until the hero is free
(`PlayerWish()` in `engine/player_buttons.c`).

## While an event speaks

The stick, for the choice in a text; an arrow that goes on, grey while nothing waits for it; a tick in its place while there is a choice; and Back
where the choice can be left.

## Everywhere else

The ring menus, shops, menus that fill the screen, the title, the map of the world and the flights have the console's buttons.

## How it looks

Everything is made of the game's own pictures, out of the player's data and as he has set it: its windows in the style and colour chosen under "Window
Edit", the weapon as on the ring menu, the faces from the line with the heroes' points, the gauge's colours, the letters. Where the game has no picture
there is one drawn in dots like its own (`input/touch_signs.c`): the boot, the bubbles, the arrow and the tick. A dot of the controls has the shape of the
game's and is a whole number of pixels.

The controls keep out of the screen's unsafe edges, and over the line with the heroes' points where that reaches so far.

## The files

| File in `src/input/` | |
|---|---|
| `touch.c` | the fingers: what each holds, and the buttons that comes to |
| `touch_offers.c` | what the game can be asked for now |
| `touch_places.c` | where everything is |
| `touch_draw.c`, `touch_signs.c` | the pictures |

Everything the game reads of it is kept for running ahead ([RUNAHEAD.md](RUNAHEAD.md)); the pictures are drawing alone.

A tap shorter than an update counts from nativeshvc 6.28.1 on.
