/* play.h: a script of buttons and conditions, played alike on the port (port.c) and on the original (box.c). One command a line, # begins
 * a comment:
 *   wait N                    N frames without buttons
 *   hold B[+B...] N           buttons held for N frames
 *   press B[+B...] [N]        held for N frames (4), then as long let go
 *   until VAR OP VALUE [MAX]  waits until a value of the game fits; after MAX frames (3600) the play has failed
 *   mash B VAR OP VALUE [MAX] the same, pressing the button now and then (8 frames held, 8 let go)
 *   go DIR VAR OP VALUE [MAX] the same with a button held
 *   put VAR VALUE             changes a value of the game; put door N goes through a door, put event N starts an event,
 *                             put leave 0x80 a flight (0x81: one that goes by itself), over field
 *                             X, Y of the world after put world of Y * 1000 + X
 *                             put cast.A 0xTLNN: actor A casts spell NN at level L at actor T; put blow.A T: his blow has reached actor T;
 *                             put switch.N a switch of a "New Game +"; put thing.0 N puts a thing into the bags, put item.A N uses an
 * item on
 *                             A; put weapon.A, put condition.A, put family.A; put part.N 0 writes a part
 *                             of the data (data/data.h) as N.part, as a "New Game +" has it now
 *   orders HEX [HEX...]       starts an event made of these orders of the game, up to 90 bytes, two digits each; ends with 00
 *   monkey N SEED             N frames of buttons by chance, on the port alone
 *   roam N SEED               the same, with long ways in one direction
 *   shot NAME                 the picture
 *   show VAR                  tells a value; changes.K is where a weapon of kind K changes a field of the map
 *   tell NAME                 a line about the whole state of the game, to compare
 *   again                     ends an event that still runs, and puts back the flags, the money and the party of `ready`
 *   quick save NAME           makes the quick save (docs/som/native/PAUSE.md), and a copy of its file as NAME.quick; on the port alone
 *   quick load                loads it, whatever goes on
 *   quick hold, quick go      holds the sound, as the pause menu does before either, and lets it go on
 *   net host, net join, net leave     hosts, joins the first game that is found, leaves (net close: ends hosting as the pause menu does); on the port alone. `guests` and `plays` tell of it
 *   touch PIECE N             a finger for N frames on a control of the touch screen, by its number in input/touch.h, then N frames
 * without;
 *                             PIECE:X:Y where on it, in hundredths; at:X:Y a place of the original's screen; on the port alone
 *   rest PIECE, lift          another finger, which stays where it is until it is lifted
 *   language english, language japanese   as chosen in the pause menu; on the port alone
 *   every N                   from here on a picture every N frames (0: none)
 *   ready                     here a side that can keeps its state, and begins with it the next time
 *   repeat N ... end
 *   may WAITING...            before one of the three waits: goes on after MAX frames instead of failing
 * The game runs ahead for its pictures (docs/som/native/RUNAHEAD.md); to compare them with the original's, play with --ahead 0. The checks of
 * addresses also need it, or ASAN_OPTIONS=replace_intrin=0: the engine copies the game's variables together with what lies between them.
 * Buttons: B Y SELECT START UP DOWN LEFT RIGHT A X L R. OP: = ! < > (numbers may be hexadecimal, 0x..).
 */
#ifndef CHECK_PLAY_H
#define CHECK_PLAY_H

/* What each side gives. Values have the original's form: numbers of actors, not places. */
long side_get(const char *name, int index);
void side_put(const char *name, int index, long value);
void side_orders(const unsigned char *orders, int bytes);
void side_shot(const char *name);
void side_quick_save(const char *name);
void side_quick_load(void);
void side_quick_hold(int held);
void side_net(const char *what);
void side_language(int japanese);
void side_touch(int finger, const char *where);  /* NULL: it is lifted */
int side_kept(void);            /* whether a state from `ready` has been taken up */
void side_keep(void);

void play_open(const char *script, const char *log);
unsigned play_step(void);       /* before each frame: logs what there is, gives the buttons as BUTTON_ bits; ends the program at the script's end */
extern long play_frame;

#endif
