# The pause menu

Escape, or the menu button of any player's controller, holds the game and its sound and opens the menu; either shuts it again, and the game goes
on where it was. It looks like the game: its windows are the ones a talk on a map opens, in the style and the colour the players have chosen under
"Window Edit", with the game's letters, the blue frame of its menus round the choice and its corners round a control. The picture behind is
left as it is. It is one window with a plain heading; a frame of its own has only what can be chosen. All of it is drawn from the game's data (`src/pause/canvas.c`, `letters.c`), dot for dot over the game's picture.

## What it has

The menu is four lists in two columns, each with its name in blue, the same everywhere; what is not there leaves no gap (`src/pause/panel.c`). What a setting is now
stands at the right of its line, in yellow.

| List | |
|---|---|
| Game | **Resume**; **Quick save** and **Quick load** (below) |
| Leave | **Quit to title**, not on the title; for a guest in a network game **Leave game** instead; **Quit game**. All ask once more |
| Settings | the **language** (below); **Full screen**; **Controls**, a page of its own; **New Game +**, the switches of such a game (below) |
| Play together | **Host game**, which lets others join over the network and, turned off, puts them out after asking once more; **Watch only**, by touch alone, which gives the hero to the computer: [NETWORK.md](NETWORK.md) |

In a network game the menu holds nobody but the player who has it open, and a guest's has no quick save, no quick load, no language, no New Game + and no Host.

The page of the controls has:

- **Player 1, 2, 3**, when several have controls to set: whose are shown. The controller whose menu button opened the menu shows its own player's.
- **The twelve controls**, named by what they do on a map. Choose one, then press the key or button it is to have. One that is taken already
  changes places, so every control always has one. The first player has a keyboard and a controller, and sees the names for the one used last;
  the others have a controller each. Where the game's own controller screen has changed buttons round, the names go with it.
- **Defaults**, the first controls again for the player shown, and **Back**.

The menu's own controls are fixed, so that nothing bound can lock a player out: arrows, cross or stick; Return or the lower button; Backspace, the
right button, Escape or the menu button to go back; or the mouse. Escape, Caps Lock, F11, F12, the system's keys and the menu button cannot be bound.

## The language

The line shows the language of now, English or にほんご, and changes it at once in the menu. The game follows as soon as nothing of the old language is half read
(`src/system/language.c`): as a rule in its next frame, after a ring, a page of the menus or a message that is on the screen when that is shut. A page of a talk that waits for a
button is said again in the other language. 51 of the events speak at places where the American version does not; one of those goes to its end in the language it began in. On the
title the title begins again; the menu that chooses a game opens again.

The heroes' names turn too, for each language has letters of its own (`src/menu/hero_names.c`): kana into Latin letters by their sound, at most six; Latin letters stay. Turned
back they are what was typed, and a saved game keeps both.

## The switches of a "New Game +"

While such a game is played there is one line more among the settings, New Game +. It leads to the pages of its switches ([PLUS.md](PLUS.md)), which hold at once; the title says
which list a switch belongs to. In a network game the host's hold for all. The names come out of `src/plus/features.inc`; the page is `src/pause/switches.c`.

## The quick save

There is one, beside the four saved games of the original and apart from them. It can be made anywhere but on the title: in a fight, with a ring open, in
the middle of a talk, in flight. Loaded, the game goes on from that very frame.

- **Quick save** saves at once when there is none yet. When there is one, it is shown, and the menu asks before it saves over it.
- **Quick load** is there when there is a quick save, on the title too. It shows it and asks, for what has not been saved is lost.
- Both show it as the game shows a game before it saves (`src/pause/card.c`): who is in the party with level, HP and MP, the last place with a name,
  the money, the number of the save, which counts the quick saves, and the Mana power.
- Yes is chosen first; back, Escape or the menu button is no.

It is the file `quick.sav` beside the saved games (`src/save/quick_save.c`): the whole memory of the game's state, about 2 MB, and where the sound driver was in
its song. A note that sounds at that moment is not taken up again; the song goes on with the next ones. The window, the bindings and the
four saved games are not in it: a game saved in a slot after the quick save is still there after loading it.

**Only the build that made it can load it.** The memory has the form this very program gives it, so the file has a print of the program's code and one of
`game.dat`, and where they differ the menu shows the quick save but does not load it. The saved games of the original's own screens go from
build to build and from system to system; the quick save does not. Building the same version again gives the same program.

## Controllers

A new controller goes to the first player without one, and a window tells who plays with what for three seconds. What a controller holds as it is connected
counts only after it is let go. Buttons have the names that are printed on that controller.

The console's Start is on the right trigger, as the menu button pauses. In two places the menu button is Start all the same: for a player who can join
on a map, and where a name is entered, for the game's text there asks for Start.

## Played by touch

On a phone or tablet the first player's controls are on the screen from the start, elsewhere from the first touch; a key or a controller puts them
away until the next one. What is there goes by what the game does ([TOUCH.md](TOUCH.md)). The menu itself is worked by tapping.

A phone or tablet has the page of the controls only while a controller is connected, and only for the players who have
one; so does any other touch screen without a keyboard (`controls_can_be_set()` in `src/input/controls.c`). Without a controller there is no
Controls among the settings. It changes at once when a controller comes or goes. On a phone or tablet a control takes a button, never a key.

## What is kept

`options`, beside the saved games: full screen or a window, all the bindings, and the language (`src/system/settings.c`). A file that
makes no sense is left out, and the defaults hold. `quick.sav`: the quick save. The game opens full screen until a window has been chosen.
