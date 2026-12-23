# The view at any shape

The picture follows the window's shape, wide or tall, and changes with it while the game runs. A 4:3 window shows exactly the original's
256 x 224. Nothing in it is new art: what comes into sight is the game's own maps, sprites and skies.

## The idea

The game goes on playing in the original's screen: its camera, the zone in which the camera stands still, the leash that keeps the party
together, the places of its text and everything it stores are those of 256 x 224. The view is a frame round that screen, `view.x` dots more on
each side and `view.y` more above and below ([view.h](../../../native/som/src/video/view.h)). It is chosen at the beginning of every update.

- Wider than 4:3: 224 lines, and as many dots across as the shape asks for, at the original's shape of a dot. 16:9 is 341 x 224.
- Taller than 4:3: 256 dots across, and more lines. 1:1 is 256 x 298.
- At most 768 across and 672 down; beyond that there are bars.
- The view has whole dots, so its shape is hardly ever that of the window to the last bit. The picture is stretched by that part of a dot, so
  that no thin black line is left at a side.

Places on the screen stay the original's in all of the game's code, so a place left of the original's screen is below 0. Only `video.c`, which
hands the picture to the engine, adds the frame.

**State: written, compiled for both versions; the US version looked at in about two dozen places, not yet played through.** At 4:3 98
pictures of it were compared with those of the version before the view, and none differs by a dot.

The game's step is 60 a second as before. Nothing is drawn between two steps.

## A phone that is turned

The view is chosen anew at every update, so a phone or tablet can be turned at any time, in a ring, a menu, a flight or with the pause menu open. Upright
a phone shows the 256 dots across and as many lines as its glass is long, about 550.

- While the game is held by the pause menu no step places anything, so the map is put together again for the new shape, and so are the ground and the
  sky of a flight (`follow_window()` in `system/main.c`).
- What the original places once and leaves there, the objects behind a ring, keeps its place. The icons of the status line go with the line, for the
  frame is added to them when they are drawn (`SPRITE_AT_FOOT`). An object that was in sight only above or below the original's screen is left out on a
  wide screen, where the engine's lines come round after 256.
- Someone who comes into sight only by the turn, behind an open ring or the pause menu, is there when the game goes on.

`view.foot` says how far below its first place the status line stands. That is the foot of the view, or higher where a phone's line for going home or
the system's bar would lie on the points.

## The map

The original draws into a ring of 512 x 256 dots, a row or a column at a time. That is still done, and at 4:3 it is what is shown. A larger view
has a map of its own for each layer, put together from the same fields ([map_view.c](../../../native/som/src/engine/map_view.c)). It keeps which
field was drawn when, so a door or a cut hedge changes in the same frame as before.

All maps of the game join up with themselves at their edges, though most were never seen to. So for each map it is worked out, when it is
entered, what the original could show of it. It goes by the layer the heroes walk on, most often the first. On some maps that is the second one,
with clouds or nothing at all before it, and the two can have different sizes.

1. The fields the heroes can reach: a flood from where they come in, over ground that is no wall, on both planes. Where it goes out at one edge
   and in at the other the map really is a loop, and is shown as one.
2. The screens the original could show from there: every place of the camera, found by walking the fields together with the camera's rule.
3. The map's background: the one field, of a single colour, that its rim is made of, if it has one. If the heroes walk on it, it is ground, and
   the map has none; the dark of a doorway does not count.
4. The rooms between the background. Two whose outlines touch are still two: fields hang together only if something is drawn across the edge
   between them. A tile of the second layer that the first one hides is not looked at.
5. A room the heroes do not reach is covered, for the original never showed it with theirs. It stays if the original could show some of its floor
   from where they are, more than a strip at its screen's edge. What is covered has the background that is seen most round the heroes. Bits of
   outline go with the room they touch; a small piece that touches none is scenery and stays.
6. Beyond an edge that is no loop the map's own border goes on: its last two to eight fields, whichever number repeats best. Where the map maker
   filled the unseen edge with one single field, the pattern before it goes on instead. Past background there is only background.

When a hero comes to a field that was not reached, or an event moves the camera to another part, that part is added. A first form
of these rules was tried on the data of all 392 maps; as they are now ([map_rooms.c](../../../native/som/src/engine/map_rooms.c)) they were
looked at in the places above only.

A layer that moves by itself, water or clouds, repeats as it always did.

The night scene of the prologue has rules of its own ([map_night.c](../../../native/som/src/engine/map_night.c)), for its picture ends in the
middle of the map: the mountains go on every seven fields, the clouds every 21, with the one moon, and the grass and the river go on below.

## Who is awake

Objects come into play in a strip outside the picture, go to sleep farther outside and give up their record farther still. All three are
moved out by the frame, so nobody appears in sight. There are still three enemies at once, as there are records for three. Those on covered
fields neither come into play for the frame's sake nor are drawn.

What is a rule of the game keeps the original's screen: whom a spell can choose, and what a companion or an enemy sees.

## In and out

The heroes walk in from the edge of the window, with the more steps that takes, and walk out as far. The fade begins when the led hero is past
the edge that is seen.

## The rest

| What | In a larger view |
|---|---|
| Status line and icons | at the foot of the view, over what the system has there, in the middle |
| Talk, ring, shops | at the original's place, in the middle |
| Big menus | in the middle, their drifting background over all of the view |
| Bosses drawn as a layer | once, at their place; they no longer vanish or come round at the old edge |
| Round of light, gusts, drifting sprites | from edge to edge |
| Flight | ground, haze, hills and sky over all of the view; the compass has more marks |
| Rings | come from outside the view and leave it |
| Logo over the opening | slides through the whole view, in the original's time |
| Title, prologue, the flat map, the globe, the show of the creature | the original's picture in the middle of black |

## What stays short

- Hills and sky of the flight are 16 rows of tiles high. In a very tall window the sky above them is its highest row again.
- A boss's own arena is as wide as its map; past it stands the map's border. Where the ground itself turns, it goes on as it does in the original.
- On a map hardly larger than the view, an enemy can only wake at its far end, and that may be in sight.
- The flight's ground is a map of 1024 dots that comes round. In the widest views its farthest lines, in the haze, show some of it twice.
- The round of light is at most 510 dots wide, as in the original.
