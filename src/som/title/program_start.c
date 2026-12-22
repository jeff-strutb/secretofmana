/* How the title program starts and ends: it is set up, its first thread runs, and the game goes on. */
#include "som.h"

/* What the variables of the program take at the start of bank 7F. */
enum { VARIABLE_BYTES = 0x032E };

/* The plans of the two first threads, in bank 7E. */
enum { PLAN_INTRO = VER(0x6488, 0x6499), PLAN_SKY = VER(0x5EC3, 0x5ED4) };

/* The program's copies of the screen registers. */
#define REGISTER_VALUE (title_record_head + 2)
enum { REG_INIDISP = 0x00 };

/* Unpacks a picture or table from ROM into bank 7E. */
static void unpack(u8 from_bank, u16 from, u16 to)
{
    SpriteDoorBlockCopy(W(0x7E, from_bank), from, to);
}

/*
 * @routine E0:AD75 TitleProgramInit
 * WHAT IT DOES: Sets up the whole title program: its memory, tables, messages, timers and screen.
 * HOW: The memory comes first, then the program's tables are unpacked to $7E:5000 and every part makes what
 * it needs. While title_sends_at_once is raised transfers are not left to the vertical blank. The four words in
 * cartridge RAM behind the save files' first bytes, put together, start the random numbers. Three more
 * pieces are unpacked, and the brightness is asked to go to 0.
 * WAITS: no.
 * Entry: nothing. Exit: A, of which only the high byte means anything.
 */
u16 TitleProgramInit(void)
{
    u16 a, chance, copy;

    TitleMemoryInit(VARIABLE_BYTES);
    unpack(0xC7, VER(0xB480, 0xB4C0), 0x5000);
    TitleRegisterInit();
    (void)TitleRegisterKeep(TitleRegisterWrite(TitleRegisterSetStart()));
    TitleCopyInit();
    inc16(title_sends_at_once);

    chance = rd16(save_memory + 1);
    chance ^= rd16(save_memory + 1025);
    chance ^= rd16(save_memory + 2049);
    chance ^= rd16(save_memory + 3073);
    TitleRandomSeed(chance);

    TitleThreadInit();
    a = TitleMessageInit(chance);
    TitleTimerInit(a);
    a = TitlePadInit(a);
    TitleTransferInit(a);
    TitleVramInit(a);
    a = TitlePaletteInit();
    TitleTilesInit(a);
    TitleTilemapInit(a);

    unpack(0xDC, 0xF240, 0x2000);
    unpack(0xDC, 0xE800, 0x4000);
    unpack(0xC7, 0xC1C0, 0x4C00);

    copy = TitleRegisterTake(REG_INIDISP).x;
    wr16(REGISTER_VALUE + copy, 0);
    a = TitleRegisterQueue(copy);
    dec16(title_sends_at_once);
    return a;
}

/*
 * @routine E0:AE28 TitleProgramDone
 * WHAT IT DOES: Stands where the program would be taken down after its threads have ended.
 * HOW: The original only saves and restores registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleProgramDone(void)
{
}

/* Sets the program up, runs one thread and all that come of it, then hands back what is left in X. */
static u16 run_program(u16 plan)
{
    u16 a = TitleProgramInit(), x;

    (void)TitleThreadStart(W(HI(a), 0x7E), plan);
    x = TitleThreadRunAll().x;
    TitleProgramDone();
    return x;
}

/*
 * @routine E0:AF0B TitleProgramIntro
 * WHAT IT DOES: Runs the intro and then goes on into the game.
 * HOW: Sets the program up, starts the intro's thread, and lets the threads run until the last has ended.
 * Then the game's own start routines in bank C0 follow.
 * WAITS: as the intro does.
 * Entry: nothing. Exit: does not come back.
 */
void TitleProgramIntro(void)
{
    TextDoorInit(run_program(PLAN_INTRO));
    RingDoorInit();
    MenuDoorTitleChoice();
}

/*
 * @routine E0:AF28 TitleProgramSky
 * WHAT IT DOES: Runs the thread with the starry sky, and after it the intro.
 * HOW: Sets the program up, starts the sky's thread, lets the threads run until the last has ended, and
 * starts all over with TitleProgramIntro.
 * WAITS: as the threads do.
 * Entry: nothing. Exit: does not come back.
 */
void TitleProgramSky(void)
{
    (void)run_program(PLAN_SKY);
    TitleProgramIntro();
}
