/*
 * The pictures of the objects, brought into the sprites' tiles.
 *
 * Not everybody has a turn in every frame: g.frame_turn counts five, three for an enemy each, one for the three heroes' bodies
 * and what the first holds, one for what the other two hold.
 *
 * A picture is made of pieces of 16 by 16 dots, and two pieces make a block of eight tiles: a row of four, and the four in
 * the row of the tile set below. In an object's list a piece has its two upper tiles first, then the two lower ones.
 */
#include "engine/object_tile_sending.h"

#include "actor/actor_vblank.h"
#include "engine/objects.h"
#include "video/video.h"

enum { BLOCK = 8, PIECE = 4, ROW_BELOW = 16, HELD_BLOCKS = 5, SMALL_BLOCKS = 2, BIG_BLOCKS = 6 };

static void send_tile(int to, TileRef tile)
{
    static const u8 empty[32];

    video_tiles(TILES_SPRITES, to, tile != NULL ? tile : empty, 1);
}

static void send_block(const TileRef *tiles, int to)
{
    for (int i = 0; i < BLOCK; i++) {
        int piece = i / PIECE;
        int in_piece = i % PIECE;

        send_tile(to + piece * 2 + (in_piece & 1) + (in_piece >= 2 ? ROW_BELOW : 0), tiles[i]);
    }
}

/* As many blocks as the pieces need, but no more than there are places for; an odd last piece takes a whole one. */
static void send_picture(int pieces, const TileRef *tiles, const u16 *to, int most)
{
    for (int i = 0; i < most && pieces > 2 * i; i++)
        send_block(&tiles[i * BLOCK], to[i]);
}

/* What an object holds, or the effect it is under. The last block can be asked for by itself. */
static void send_held(Actor *a, const u16 to[HELD_BLOCKS])
{
    send_picture(a->held_pieces, a->held_tiles, to, HELD_BLOCKS);
    if (a->held_last_block) {
        a->held_last_block = false;
        send_block(&a->held_tiles[(HELD_BLOCKS - 1) * BLOCK], to[HELD_BLOCKS - 1]);
    }
}

/*
 * @routine C1:95BC ScreenSendHeroBodies
 * WHAT IT DOES: The fourth turn: the bodies of the three heroes and what the first one holds.
 */
static void send_hero_bodies(void)
{
    static const u16 bodies[HEROES][SMALL_BLOCKS] = { { 0x1C0, 0x1C4 }, { 0x1C8, 0x1CC }, { 0x1E0, 0x1E4 } };
    static const u16 held[HELD_BLOCKS] = { 0x144, 0x148, 0x14C, 0x160, 0x164 };

    for (int hero = 0; hero < HEROES; hero++)
        send_picture(g.actors[hero].body_pieces, g.actors[hero].body_tiles, bodies[hero], SMALL_BLOCKS);
    send_held(&g.actors[0], held);
}

/*
 * @routine C1:99CB ScreenSendHeroHeld
 * WHAT IT DOES: The fifth turn: what the second and the third hero hold.
 */
static void send_hero_held(void)
{
    static const u16 held_2[HELD_BLOCKS] = { 0x168, 0x16C, 0x180, 0x184, 0x188 };
    static const u16 held_3[HELD_BLOCKS] = { 0x18C, 0x1A0, 0x1A4, 0x1A8, 0x1AC };

    send_held(&g.actors[1], held_2);
    send_held(&g.actors[2], held_3);
}

/*
 * @routine C1:9FAA ScreenSendEnemyFirstHeld
 * @routine C1:A3B0 EnemyTilesSendSecondHeld
 * @routine C1:A7B6 EnemyTilesSendThirdHeld
 * WHAT IT DOES: What one of the three enemies holds, or the picture of the effect it is under.
 */
static void send_enemy_held(int enemy)
{
    static const u16 held[ENEMIES][HELD_BLOCKS] = {
        { 0x0C8, 0x0CC, 0x0E0, 0x0E4, 0x0E8 },
        { 0x0EC, 0x100, 0x104, 0x108, 0x10C },
        { 0x120, 0x124, 0x128, 0x12C, 0x140 }
    };

    send_held(&g.actors[HEROES + enemy], held[enemy]);
}

/*
 * @routine C1:9D7F ScreenSendEnemyFirst
 * @routine C1:A185 EnemyTilesSendSecondBig
 * @routine C1:A58B EnemyTilesSendThirdBig
 * WHAT IT DOES: One of the first three turns in a fight: an enemy, its body and what it holds.
 */
static void send_enemy(int enemy)
{
    static const u16 bodies[ENEMIES][BIG_BLOCKS] = {
        { 0x040, 0x044, 0x048, 0x04C, 0x060, 0x064 },
        { 0x068, 0x06C, 0x080, 0x084, 0x088, 0x08C },
        { 0x0A0, 0x0A4, 0x0A8, 0x0AC, 0x0C0, 0x0C4 }
    };
    const Actor *a = &g.actors[HEROES + enemy];

    send_picture(a->body_pieces, a->body_tiles, bodies[enemy], BIG_BLOCKS);
    send_enemy_held(enemy);
}

/*
 * @routine C1:A991 EnemyTilesSendSmallFirst
 * @routine C1:ABC7 EnemyTilesSendSmallMiddle
 * @routine C1:ADFD EnemyTilesSendSmallLast
 * WHAT IT DOES: One of the first three turns on a map without fights: the bodies of three of the nine people or things, up to
 * four pieces each.
 */
static void send_small(int turn)
{
    enum { A_TURN = 3 };
    static const u16 bodies[ACTORS - HEROES][SMALL_BLOCKS] = {
        { 0x040, 0x044 }, { 0x048, 0x04C }, { 0x060, 0x064 },
        { 0x068, 0x06C }, { 0x080, 0x084 }, { 0x088, 0x08C },
        { 0x0A0, 0x0A4 }, { 0x0A8, 0x0AC }, { 0x0C0, 0x0C4 }
    };

    for (int i = turn * A_TURN; i < (turn + 1) * A_TURN; i++) {
        const Actor *a = &g.actors[HEROES + i];

        send_picture(a->body_pieces, a->body_tiles, bodies[i], SMALL_BLOCKS);
    }
}

/*
 * @routine C1:9579 ScreenSendBossRecord
 * @routine C1:9566 ScreenSendBossFirst
 * @routine C1:956D ScreenSendBossSecond
 * @routine C1:9574 ScreenSendBossThird
 * WHAT IT DOES: One of the first three turns while a boss is in play: the boss's own turn, and the effect one of its three
 * records is under.
 * HOW: With a spell on the record its tiles are sent, and the boss has no turn. A lesser effect, such as a number, has them sent
 * only when it asks for it, behind the boss's turn.
 */
static void send_boss(int enemy)
{
    enum { SPELL = 0x80 };
    Actor *a = &g.actors[HEROES + enemy];

    if (!(a->effect & SPELL)) {
        bool asked = a->effect != EFFECT_NONE && a->effect_tiles_new;

        if (asked)
            a->effect_tiles_new = false;
        ActorBlankTransfers();
        if (!asked)
            return;
    }
    send_enemy_held(enemy);
}

/*
 * @routine C1:950D ScreenSendObjectTiles
 * WHAT IT DOES: Shows the new tiles of those whose turn it is.
 */
void ScreenSendObjectTiles(void)
{
    enum { HEROES_TURN = 3 };

    if (g.frame_turn == HEROES_TURN)
        send_hero_bodies();
    else if (g.frame_turn > HEROES_TURN)
        send_hero_held();
    else if (!g.map_has_fights)
        send_small(g.frame_turn);
    else if (g.boss_in_play)
        send_boss(g.frame_turn);
    else
        send_enemy(g.frame_turn);
}
