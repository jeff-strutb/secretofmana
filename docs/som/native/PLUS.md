# New Game +

Beside the game as it was there is a second one, "New Game +". It is the game with the combat, magic, items, balance, comforts, pictures and world map
of the hack "Secret of Mana, Turbo" (build 231108), written anew for this port. None of the hack's program is used. The choice is made when a game
is begun, and a saved game stays what it was begun as; its window in the list of files says which. A saved game of the one is never changed into the other.

What the hack mends is mended in both games; that is in [DEPARTURES.md](DEPARTURES.md), "Mistakes that are put right".

## The switches

The pause menu of such a game has one line more among its settings, for a page of switches ([PAUSE.md](PAUSE.md)). They can be changed at any time and hold at once. They are
the hack's options that are off, or a matter of taste; at first all are off. The rest of it always holds. Each saved game has its own. Over
the network it is played like the other game, and the host's switches hold for all ([NETWORK.md](NETWORK.md)).

| List | Switches |
|---|---|
| Combat | the bow's two blows change places; blocking tires; no blocking by itself; quick recovery from hits; even faster enemies; better allies |
| Magic | spirits begin at a level; Black Hex for Evil Gate; Moon Energy for less; other powers and costs |
| Items | 9 of each; Watts always takes money; twice as many treasures; Midge Mallet earlier or later (with both on neither holds); Stardust Herb; other values for some armour |
| Balance | double bonus damage; fair prices at Neko's; spells hold the game; spells end charging; vampires can be hit with their capes shut; Gigas scatter less, or never; other rewards; harder final boss; running while tired only with Speed Up |
| Quality of life | running only while a direction is held; changing weapons only with the button to strafe; all weapons cut and break, but no rocks; simpler patterns; centered camera; allies keep closer; chests open at once; the girl does not hold up Gaia's Navel; no early Gaia's Navel; the ring, or the shop, turns the other way; L and R change places |
| Graphics | the Super Famicom's button colours; a red and white frame; no windows behind texts; the wandering helmsman |

## The controls

| Button | On a map |
|---|---|
| B | a blow, which with a direction held is another one: the sword cuts or thrusts, the bow shoots straight or lets arrows rain |
| A | runs, also tired. He turns while he runs, and goes on running over doors, stairs and events while it is held |
| R held | holds the weapon up against blows, if it is fully recharged; with gloves he throws who comes near. The directions turn him |
| X | changes to his second weapon, if nobody has it; else it is the ring menu as ever |
| L | the quick menu |

A weapon becomes the second one in the ring of weapons, by R.

**The quick menu** stands over the hero while the game goes on. While L is held, directions lead to a spell or an item at once: two to an element and one for the spell. Let go, it
is done to whom it is aimed at. Tapped, L leaves the menu open, B takes what is shown and the directions aim. Y, X and A choose the girl's spells, the sprite child's and the
items. It opens with what was used last. With the simpler patterns the first step has eight directions, one for each element, and nothing is taken before B is pressed.

**In a ring** a spell that can go to all is aimed at all first; up is all, down is one. **On the status and skill screens** X shows the next hero and Start changes between
the two. **In a flight** A flies on, X rises, L and R turn, Start opens the flat map and Select the globe.

By touch nothing of this is a button: a finger on the hero blocks, a control with the second weapon changes to it, and the quick menu is a panel to tap ([TOUCH.md](TOUCH.md)).

## The line with the heroes' points

It is drawn anew (`src/plus/status_line.c`): the face in a frame as high as both rows, with the number of the player who leads the hero in its corner; hit points
on the left and magic points in blue on the right; below, the level of the charge out of the skill with the weapon in hand, always there, and the bar over all the space that is left.
The bar shows the charge in its level's colours and shines gold when it is full; after a blow it shows how far the weapon has recharged. When a ring asks for one hero the others' faces are grey.

## The world from the air

The map changes with the story: the fortress, the great tree, the tropics and the desert's water. It has waves, more kinds of forest and dunes, and the tree stands
upright. All of that is in pictures that are not ours (below); without them the world is the usual one, and only the controls and the faster globe are new.

## What needs the player's copy of the hack

Pictures that somebody else drew are not in this repository. They are in `game.dat` when it was made with `SoM Turbo.231108.zps` ([BUILD.md](BUILD.md)):
clothes in the colours of the armour, the heroes', monsters' and weapons' new pictures, the mushroom cap, and the world's. What has no pictures there
is as in the other game. The tidied pieces of the maps come from there too, and are in both games. All else is there without it.

## How it is made

| File in `src/plus/` | |
|---|---|
| `features.inc` | every feature: if it always holds, is a switch, or needs the pictures; the pause menu's switches come out of this list |
| `plus.h` | `plus(PLUS_NAME)`: this one holds now; `plus_game()`: it is such a game |
| `plus_data.c` | puts the changed numbers, words, events and animations into two copies of the data that belong to this alone |
| `data_rows.inc`, `words.inc`, `events.inc`, `scripts.inc`, `objects.inc` | those |
| `repairs.inc` | numbers that are put right in both games |
| `art.c` | the pictures out of the third part of `game.dat`, by packs with the names of their features |
| `strikes.c`, `blocking.c`, `blows.c`, `second_weapon.c`, `running.c`, `feedback.c` | fighting and running |
| `spells.c`, `bosses.c` | what spells and great enemies do besides |
| `quick.c`, `quick_draw.c` | the quick menu |
| `companions.c`, `fashion.c`, `full_screens.c`, `status_line.c`, `world.c` | the rest |

Rules for it:

- Where the game's own code asks `plus(...)`, the other branch is the original's, untouched. A plain game must not change by a dot.
- A feature that is a matter of numbers is a row of data and no code. A row begins at a byte of a named table or set; the converter's forms are what it counts in, so
  a change of a form moves the rows of that table.
- A saved game has the switches by their order in `features.inc` (`src/save/save_slot.c`): once this has been released, a new one goes behind the last.
- No row may hold a run of bytes out of the cartridge; `builder/check_payload.py` looks for that. What is only elsewhere in the cartridge is copied by the converter.
- Three event orders are ours, which the original has no use for: `3D` turns somebody, `3E` names the door to come back to, `3F` does the next order only if the party has no
  weapon of a kind.

## What of the hack is not here

Its options for text, sound, day and night, and new places were not asked for. The four options that pack or unpack the cartridge's data mean nothing here. Where it
only works round the console's limits there is nothing to do.
