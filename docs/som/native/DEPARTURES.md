# Departures: where the native game does not do what the cartridge does

The game's logic is the reference's on every path. What is listed here is left out, replaced or guessed on purpose. What of it has
been compared with the original is in [PLAN.md](PLAN.md), "State of the testing". Other mistakes of the original that a player can see are kept, and are not listed. What a "New Game +"
changes besides is in [PLUS.md](PLUS.md).

## Time the console needed and the native game does not

- Unpacking pictures and sending them to video memory over several frames; the ring menu's icons; the time a song took to be sent to the
  sound program. The program of the title does not stop for the check for a five player adapter.
- Two paces came from how long the console took to compute, so they are set by hand from cycle counts: the turning globe (34 frames a step)
  and the drawing of the flat map (about 570 frames). The globe's picture comes whole, where the original shows it in thirds.
- The title's scene changes are not interrupted in the middle of a frame.

## Buttons in the menus

The original looks at the pads seldom in its menus, which on a keyboard and a display of today is felt as lag. The paces are kept, how long a ring
turns and how fast a held button repeats; what changes is how soon a press is obeyed:

- The full screen menus obey a new press in the frame it comes in and show it in the same one. The original looks at the pads in every fourth
  frame, shows the change a frame later, and misses a press that comes and goes in between.
- On a map the buttons for the rings, for changing heroes and for joining are obeyed in every frame, not in one of five.
- A press while a ring turns, opens or changes is obeyed when it stands still. The original loses it unless it is still held then. One is kept,
  the last.
- A key or a controller's button that is down for less than an update counts as pressed, and so does one that is let go and pressed
  again within an update.
- Of two opposite directions the one pressed last counts, also while the first is still down. The console's pad could not give both.
- In a full screen menu a direction can be tapped again while another button is still down. A new press of another button does not
  make a held direction repeat early.
- An event that waits for a button goes on in the frame after the press, not at its next turn, which is one frame in five.
- On the globe and the flat map the buttons that leave or change over count at any time, also while the picture is still being made.

## The pause menu

The console has none. Escape and a controller's menu button hold the game wherever it is, and the buttons can be bound anew. So Start is on the right trigger
of a controller; the menu button is Start only for a player who can join, and where a name is entered. The menu also has a quick
save, which the console could not have either. The rules are in [PAUSE.md](PAUSE.md).

## Over the network

Each player can sit at a machine of his own, with his own picture and his own way on the map ([NETWORK.md](NETWORK.md)). In such a game alone: the buttons that
start the console again (L, R, Start and Select) do nothing, and the third player who drops out leaves his own hero, where the original looks at another's record.
On one machine all is as before, but for one more line in the first menu.

## Sound without the console's eight voices

The console had eight voices for everything. An effect took one from the song, so in a busy fight instruments of the music fell silent, and an effect that found
no voice was not heard. Here every track of a song and of an effect has a voice of its own (`src/audio/driver/driver.h`), with room for all effects of the game at once.

- Nothing an effect does reaches the music: `native/checks/music.c` plays every song alone and among fifteen effects a second and finds no difference.
- A song alone and an effect alone sound as before, to the last sample and order.
- An effect of two sequences that is started again plays both again; the original left one silent whose sequence had ended.
- An effect that a new song cut off can be heard again at once; the original could take it for still playing.
- Three effects (141, 167 and 170) had their pitch bent by whatever the song played on the voice below theirs. They are no longer bent by that.
- An effect still plays once at a time: asked for again it starts anew or goes on, as the game says.

## A name typed

Where a name is entered the keys of a keyboard are letters (`src/input/typing.c`): A to Z go into the name and take the frame along, Backspace takes the last
one away, Return is done. The arrows still move the frame, and Space takes the letter in it, for the kana. No other key is a
button there, whatever it is bound to. The American help says so to a player at the keyboard.

## Played by touch

On a touch screen the first player has controls that go by what the game does, in place of the console's buttons: one for each of his companions' ring
menus and for leading them, and a sign over whom he can talk to. A wish for a ring menu or another hero waits until his hero is free. What the
game then does is the console's. "Controller Edit" is on the ring of settings only for a player with a controller. The rules are in [TOUCH.md](TOUCH.md).

## The choice of a game

The original's screen behind the title has two choices, New Game and Game File, one above the other. Ours has "New Game +" and "Join Game" besides. The four
stand two by two, with the title in the middle above them, and the cross goes in all four directions. The box below has a line for each, what it is, in
place of the text on what to press, and the picture of the cross is gone. Without a saved game the cursor does not go to Game File, as before.

## The painting of the title

Behind the prologue stands a painting of the same scene in high resolution (`native/som/pictures/title.jpg`), in place of the cartridge's picture of
256 x 192 dots, or 208 on the Japanese one. It is in the program itself and is made for the window at the window's own pixels
([painting.h](../../../native/som/src/video/painting.h)). The band that opens and the way down the picture take as long as they did over the
Japanese one, but move by parts of a dot, and at the end the painting fills the window, where the original left some lines black. A build with
`-DSOM_TITLE_PAINTING=` shows the cartridge's picture, for comparing with the original.

## The rolling text of the title

The original moves the prologue's text by a whole dot in every eighth frame, and stands a ninth at the end of each line. Here it moves by a part
of a dot in every frame, at the same pace: 8 dots in 65 frames.

## The bridge of the opening

On map 256 the original moves the second layer two dots to the left and one up against the first. Both hold the same rock and are mixed half and
half, so on a sharp display every stone is seen twice. Here the two are in step. It is the only map with such a shift.

## Limits of the console

- The menus are 512 dots wide. The console got there by weaving two half-wide pictures; here their letters, frames and background are tiles
  of that fineness (video/video.c). The console's first half column, which that trick leaves black, has the background.
- As many sprites can stand on a line as there are; the original drops the ones past its limit.
- The limit of 22 copies of tiles a frame is gone; a spell that is ready still waits for a frame in which none were sent.
- Three pads are read, not the five an adapter could carry; the game uses three.

## Two languages

- One game speaks English and Japanese, and the pause menu changes the language at any time ([PAUSE.md](PAUSE.md)). In Japanese too the rules, prices, maps
  and enemies are Secret of Mana's; Seiken Densetsu 2 differed in some of them.
- The title is the same in both languages: the painting (above). Its text's colours move in Japanese alone, as they did.
- A saved game has the heroes' names in both languages, in bytes the original leaves unused.

## Mistakes that are put right

In both games. Most were found by the makers of the hack "Secret of Mana, Turbo"; where only numbers of the data are wrong, the right ones are in `src/plus/repairs.inc`.

- **Fights.** A beaten enemy is always beaten and goes. Enemy beams from the wall hit again whom they have hit before. The second place of the rooted boss's arm is the
  right one. The Dark Lich cannot be held by blows on its head. The snakes have no boxes beside their bodies. What always turns a blow away spoils nothing. The dead are not
  hit by shots. All players' buttons rest when a boss is beaten, and the heroes are seen again. Bosses' rooms begin where all of the boss is in the picture. The strongest
  Change Form works on bosses. An actor's ailments no longer count towards his aim.
- **Magic.** The last blow of magic on a weapon does what the others do. The Lucid Barrier's defence stops at its most. Magic on a weapon does not stop the time of the Mana Magic,
  after which each has the weapon he had; its sword is told from the ninth one. A spell a wall throws back earns nothing when it beats a hero. Magic's colours move at their own pace.
- **Heroes.** A charge does not go on past the hero's skill. Armour that gives wisdom gives it. A better weapon from Watts is in the hand at once. He who sleeps, is ice or stone, keeps
  the look of it, and nobody is lost for good by an animation. The whip's strongest blow does not jump, and a hero in a barrel is drawn right. The whip takes the party over a
  gap only by a plain blow.
- **Events.** One who is tangled or slowed walks through an event as the others do. An event whose player is lost goes on for another. An event does not move one who has another form, and
  ailments do not hold a text up. A flight, and the end of a boss, wait for the event of the place. People cannot be spoken to before they stand where they belong. The whole party
  comes to the leader from any side. The sprite child's player can leave.
- **Story.** The earth's seed is noted as itself. The spear cannot be missed, and an orb too many does not stop the event that finds it. The king of Pandora finds his bed.
  No drum before the ice castle, no rope in Pandora's barracks, and the rope leads out of the northern ruins by the front door. Three spots where one was caught are closed. The
  far west of the frozen land is there to land on.
- **Menus.** A ring never opens beyond the picture. The rope and the drum are refused only when the ring stands still. Nothing can be sold that is not there.
- **Sight and sound.** The last fight, the sky and the edge of the world have their right colours; the shadows keep theirs whatever ails the boy. Sounds from the left, and from beside
  the picture, come from there. The underground city, the tropics and the places the cannons lead to have their songs. The snow of the credits is snow. The vampire's room has no door
  that opens. The water of the seeds' fountains runs down.
- The title has the painting (above). The window with the money can be shut while a talk is open and leaves the talk's window as it is.

Others of the hack's repairs are for what cannot happen here, since nothing is packed, sent or written past its place: the pictures of rings, bosses and windows, colours that came late, and
the memory of what is thrown away.

## What was censored

In both games, and nothing turns it off. The American version took things out of the Japanese one or gave them milder names; the game in English has them again.
What it says in Japanese is as it was. The words are in `src/plus/uncensored.inc`, the pictures come from the Japanese cartridge while the game is built.

- **Death Machine,** which was Kettle Kin, has its chainsaw and its drill, its own steps with them, and stands higher when it is angry. The American version had given
  it the hammers and the wheel of Kilroy.
- **The tiles that lead elsewhere** have the six-pointed star, which had become a triangle.
- **Earth Slide** has the catfish that shakes the earth for its icon in the ring, in its two pictures. It had become a boulder.
- **Names** with blood, death, demons, hell and Satan in them: Blood Owl, Death Crab, Dark Priest, Death Scorpion, Blood Pansy, Killer Fish, Li'l Devil, Demon Head,
  Chaos Sorcerer, Hell Water, Hell Hound, Satan Head, Wolf Devil, Satan's Wall and Satan's Eye, Blood Roper, Hell Phoenix; the Death Beam and the death trap of a chest; the
  Demon's Axe and Spear, Devil Axe, Li'l Devil Fork, Devil Cap, Li'l Devil Ring, Demon Ring, Angel's Grail and Rose Leotard; Fire Cocktail, Holy Saber and Saint Beam.
- **Devil's Folio** was National Scar. In Japanese it is "Devil Magazine"; the name is ours. The picture on the page that it and the Mystic Book open when they cast a spell is on both
  cartridges, and is shown.
- **The Holy Sword** is called that, and the Holy Land. "Mana Sword" stays where the Japanese too says so, of what the tree makes of it.
- **Temples** are temples where they had become palaces. The Ice Palace is one.
- **What is said** in 63 events, the sword's name among it: of killing, dying and executions, prayer, gods and demons, holy water, altars, how Serin died, what was done to the sprite's
  grandfather, and what Thanatos wants of a woman.

Without the Japanese cartridge the words are there and the pictures are not, but for the books' page. All passages of the events were read side by side in both languages. The two versions
differ in more than this; what looked like a choice of the translation or a lack of room was left: the Mana Beast is one in Japanese too.

## In a window that is not 4:3

What a larger view shows and does differently is in [VIEW.md](VIEW.md). What of it can be told in playing: enemies wake and go to sleep further
out, the walk in and out of a map takes more steps, a ring menu opens from further away and so for some frames longer, and the logo over the opening
moves faster. Slips of the original that need the old edges are left out there: a sprite that comes round at the other side, the slanted ground's
last line, the wrong third number of its lower lines. In a 4:3 window all of it is as before.

## Reads of memory that holds something else

The original's result depends on what happened to lie there. Where the effect is known and can be seen, it is kept; the rest:

| Where | Here |
|---|---|
| A boss casts a flying spell with no hero left standing | the shot ends |
| Arms boss: which arm folds first on its way to the boy; orders left for the arms after a flying spell; rows of the map from the wrong layer after a strike at full length | the left arm; none; left out |
| Rooted boss: colours put back when its ball ends early on the boy; the second arm's wrong place | the boss's own; places near the map kept, the others far outside |
| Spell $0C: palette of its extra chasers, distance of the swinging one | chosen, see PLAN.md |
| The side a spark is heard from | the middle |
| Title: high byte of the limit for the nearest colour | 0 |
| Light ring's circle, last line of the slanted ground | 0 |
| Song 16, track 3, every fourth time round: a note may last two ticks longer | it does not |
| The guard's mark for a strike from far above or below | kept where it met an actor's data, else no mark |
| An enemy on the second layer whose left edge is off the map, from row 97 on (`tile_at`, actor/actor_walls.c) | the ground there is tile 0 |
| Setup commands $25 and $33 with all nine records taken | make no actor; the original overwrites low memory |

## Ends of the original that hang or run wild

- Event order $3B with player 0: the original can loop for ever; here it means the third player. No event uses it.
- Two events wanted in one frame: the original can run into bytes that are no program. Left out.
- Moving tiles of kind 11: an endless loop in the original; no map has the kind.
- Maps without a header, pieces of a map that do not exist: the game stops with a message. No door that is used leads to one.

- An animation a kind does not have (0xFFFF): on map 368 an event asks for one, and the original reads its steps from the beginning of the
  bank. The converter lays down those bytes, with an end behind them.

## Choices that would do harm

- An empty place chosen in the item ring is refused; the original goes on with a number that is no item.
- A shop can be paid for an empty place, as in the original, but no nameless thing is put into the bags.
- The gauge of a character without defence stops at the edge of the status screen's map instead of writing past it.
- US version: "'s unconscious!" and "'s transformed!" are told while the actor still has the ailment, as they were meant. The original compares
  bytes that nothing writes when they are not the first message in an open window.
