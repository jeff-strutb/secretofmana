# The pause menu

Escape, or the menu button of any player's controller, holds the game and its sound and opens the menu; either shuts it again, and the game goes
on where it was. It looks like the game: its windows are the ones a talk on a map opens, in the style and the colour the players have chosen under
"Window Edit", with the game's letters, the blue frame of its menus round the choice and its corners round a control. The picture behind is
left as it is. All of it is drawn from the game's data (`src/pause/canvas.c`, `letters.c`), dot for dot over the game's picture.

## What it has

- **Player 1, 2, 3**: whose controls are shown. The controller whose menu button opened the menu shows its own player's.
- **The twelve controls**, named by what they do on a map. Choose one, then press the key or button it is to have. One that is taken already
  changes places, so every control always has one. The first player has a keyboard and a controller, and sees the names for the one used last;
  the others have a controller each. Where the game's own controller screen has changed buttons round, the names go with it.
- **Resume**; **Default controls**, for the player shown; **Full screen**, on or off; **Quit to title**, not on the title; **Quit game**.
  Both ways of quitting ask once more.

The menu's own controls are fixed, so that nothing bound can lock a player out: arrows, cross or stick; Return or the lower button; Backspace, the
right button, Escape or the menu button to go back; or the mouse. Escape, Caps Lock, F11, F12, the system's keys and the menu button cannot be bound.

## Controllers

A new controller goes to the first player without one, and a window tells who plays with what for three seconds. What a controller holds as it is connected
counts only after it is let go. Buttons have the names that are printed on that controller.

The console's Start is on the right trigger, as the menu button pauses. In two places the menu button is Start all the same: for a player who can join
on a map, and where a name is entered, for the game's text there asks for Start.

## Played by touch

On a phone or tablet the controls are on the screen from the start, elsewhere from the first touch: a stick where the left thumb goes down, the four
buttons in the console's places at the right, L and R above, Select, Start and the pause button at the top (`src/input/touch.c`, `touch_draw.c`).
A key or a controller puts them away until the next touch. The menu is worked by tapping; the controls have the console's names there, and
as there is no key to press for one, they cannot be changed until a keyboard or controller is used.

## What is kept

`options`, beside the saved games: full screen or a window, and all the bindings (`src/system/settings.c`). A file that makes no sense is
left out, and the defaults hold. The game opens full screen until a window has been chosen.
