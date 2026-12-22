/* The messages of a fight: each routine puts one or more lines into the queue. */
#include "som.h"

/* Fixed pieces of text in bank C0. */
enum {
    TEXT_LEVEL_OF_SPELL = VER(0x6251, 0x6308), /* " Lv" */
    TEXT_REACHES_LEVEL = VER(0x6256, 0x6308),  /* " reaches Lv" */
    TEXT_LEVEL_END = VER(0x6263, 0x630D),
    TEXT_WEAPON_SKILL_UP = VER(0x6265, 0x6312),
    TEXT_MAGIC_SKILL_UP = VER(0x6279, 0x6320),
    TEXT_HP = VER(0x628C, 0x632D),
    TEXT_MP = VER(0x6290, 0x6331),
    TEXT_MONEY_INSIDE = VER(0x6294, 0x6335),
    TEXT_THING_FOUND = VER(0x62A0, 0x633E),
    TEXT_MAGIC_REPELLED = VER(0x62A3, 0x6348),
    TEXT_GETS_WHACKED = VER(0x62B7, 0x6354),
    TEXT_THING_NO_ROOM = VER(0x62C6, 0x635E), /* " won't fit" */
    TEXT_EXPERIENCE = VER(0x62D2, 0x6366),
    TEXT_MONEY_TOTAL = VER(0x62D7, 0x636B),
    TEXT_RECOVERY_FAILED = VER(0x62E2, 0x6374),
    TEXT_MAGIC_FADED = VER(0x62F3, 0x637F),
    TEXT_STILL_ALIVE = VER(0x6303, 0x6389),
    TEXT_NO_WALL_UNDO = VER(0x6310, 0x6394)
};

/* Codes the text program turns into a name; the name's number follows. */
enum { NAME_THING = 0x55, NAME_SPELL = 0x56 };

enum {
    TEXT_BANK = 0xC0,
    OUT_OF = VER(0xC1, 0xF8), /* the stroke between a number and its most */
    NAMELESS = 0x83           /* actors from this number on get no messages */
};

/* Fixed text at a place in a message; hands back where the text goes on. */
static u16 put_text(u16 text, u16 at)
{
    return TextPutFixed(text, at).y;
}

/* A new message at the end of the queue that begins with an actor's name. */
static u16 begin_with_name(u16 actor)
{
    return TextPutActorName(actor, TextQueueAddLast().y);
}

/*
 * @routine C0:58AF TextSayRecoveryFailed
 * WHAT IT DOES: "Recovery failed".
 * HOW: A line at the end of the queue.
 * WAITS: no.
 * Entry: nothing. Exit: where the text ends.
 */
u16 TextSayRecoveryFailed(void)
{
    return put_text(TEXT_RECOVERY_FAILED, TextQueueAddLast().y);
}

/*
 * @routine C0:58B9 TextSayMagicFaded
 * WHAT IT DOES: "(name)'s magic faded".
 * HOW: A line at the end of the queue.
 * WAITS: no.
 * Entry: the actor's record offset. Exit: where the text ends.
 */
u16 TextSayMagicFaded(u16 actor)
{
    return put_text(TEXT_MAGIC_FADED, begin_with_name(actor));
}

/*
 * @routine C0:58C8 TextSayMoneyInside
 * WHAT IT DOES: "(number) GP inside", for a chest.
 * HOW: A line at the head of the queue.
 * WAITS: no.
 * Entry: how much money. Exit: nothing.
 */
void TextSayMoneyInside(u8 money)
{
    u16 at = TextQueueAddFirst().y;
    wr8(rules_sum, money);
    wr8(rules_sum + 1, 0);
    at = TextPutNumber(at).y;
    (void)put_text(TEXT_MONEY_INSIDE, at);
}

/*
 * @routine C0:58DB TextSayThingFound
 * WHAT IT DOES: Names the thing found in a chest.
 * HOW: A line at the end of the queue.
 * WAITS: no.
 * Entry: the thing's name number at $03A6. Exit: nothing.
 */
void TextSayThingFound(void)
{
    u16 at = TextQueueAddLast().y;
    wr8(message_queue + at, NAME_THING);
    at++;
    wr8(message_queue + at, rd8(rules_scratch_second));
    at++;
    (void)put_text(TEXT_THING_FOUND, at);
}

/*
 * @routine C0:58F1 TextSayThingNoRoom
 * WHAT IT DOES: "(thing) won't fit", for a chest whose thing the bag has no
 * room for.
 * HOW: A line at the end of the queue.
 * WAITS: no.
 * Entry: the thing's name number at $03A6. Exit: nothing.
 */
void TextSayThingNoRoom(void)
{
    u16 at = TextQueueAddLast().y;
    wr8(message_queue + at, NAME_THING);
    at++;
    wr8(message_queue + at, rd8(rules_scratch_second));
    at++;
    (void)put_text(TEXT_THING_NO_ROOM, at);
}

/*
 * @routine C0:5907 TextSayTrapName
 * WHAT IT DOES: Names the trap of a chest.
 * HOW: A line at the head of the queue; the texts' addresses are in a table by
 * the trap's number.
 * WAITS: no.
 * Entry: the chest's record offset at $0385. Exit: nothing.
 */
void TextSayTrapName(void)
{
    u16 at = TextQueueAddFirst().y;
    u16 chest = rd16(rules_second);
    u8 entry = (u8)(rd8(actor_money + chest) << 1);
    (void)put_text(rd16(trap_texts + entry), at);
}

/*
 * @routine C0:5921 TextSayStrengthChanges
 * WHAT IT DOES: Tells which of attack, hit, evade and defense went up or down.
 * HOW: Eight bits, the top one first, each with a text of its own that follows
 * the actor's name. Lines at the end of the queue, with half the usual time.
 * WAITS: no.
 * Entry: the actor's record offset (also at $0385) and the eight bits. Exit:
 * nothing.
 */
void TextSayStrengthChanges(u16 actor, u16 changes)
{
    if (rd8(actor_name + actor) >= NAMELESS) {
        return;
    }
    wr16(rules_product, changes);
    wr8(rules_scratch_fourth, 7);
    wr8(rules_scratch_fourth + 1, 0);
    do {
        u8 bits = rd8(rules_product);
        wr8(rules_product, (u8)(bits << 1));
        if (bits & 0x80) {
            u16 entry = (u16)(rd16(rules_scratch_fourth) << 1);
            u16 text = rd16(strength_texts + entry);
            u16 at = TextQueueAddLast().y;
            u16 time = (u16)(at - 1);
            wr8(message_queue + time, rd8(message_queue + time) >> 1);
            at = TextPutActorName(rd16(rules_second), at);
            (void)put_text(text, at);
        }
    } while (!(dec8(rules_scratch_fourth) & 0x80));
}

/*
 * @routine C0:595F TextSayMagicRepelled
 * WHAT IT DOES: "Repelled the magic", unless that is already waiting.
 * HOW: The line's last byte is set to 1 as a mark, and eleven places of the
 * queue are searched for it first. A line at the head of the queue.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSayMagicRepelled(void)
{
    enum { PLACE_SIZE = 30, MARK = 1 };

    u16 place = 0;
    wr8(rules_count, 11);
    do {
        if (rd8(message_queue + place) != 0 && rd8(message_queue + 29 + place) == MARK) {
            return;
        }
        place += PLACE_SIZE;
    } while (dec8(rules_count) != 0);

    u16 at = TextQueueAddFirst().y;
    wr8(message_queue + 28 + at, MARK);
    (void)put_text(TEXT_MAGIC_REPELLED, at);
}

/*
 * @routine C0:5990 TextSayGetsWhacked
 * WHAT IT DOES: "(name) gets whacked".
 * HOW: A line at the head of the queue.
 * WAITS: no.
 * Entry: the actor's record offset. Exit: nothing.
 */
void TextSayGetsWhacked(u16 actor)
{
    u16 at = TextQueueAddFirst().y;
    at = TextPutActorName(actor, at);
    (void)put_text(TEXT_GETS_WHACKED, at);
}

/*
 * @routine C0:599D TextSayAnalyzed
 * WHAT IT DOES: What the analyzing spell tells: hit points and magic points,
 * now and at most, an enemy's experience and money, and the spirits it fears.
 * HOW: Lines at the end of the queue with half the usual time. The weak points
 * are eight bits in $E1A1, the top one first, each with a text that follows the
 * actor's name. Experience and money are left out for the party.
 * WAITS: no.
 * Entry: only the high byte of the word means anything; the actor's record
 * offset (also at $0385). Exit: only the high byte means anything.
 */
u16 TextSayAnalyzed(u16 a, u16 x)
{
    enum { FEARS_TABLE = VER(0x5DDB, 0x5FA1) };

    u8 name = rd8(actor_name + x);
    if (name >= NAMELESS) {
        return W(HI(a), name);
    }

    u16 at = TextQueueStayShort(TextQueueAddLast().y);
    at = put_text(TEXT_HP, at);
    u16 actor = rd16(rules_second);
    wr16(rules_sum, rd16(object_hit_points + actor));
    at = TextPutNumber(at).y;
    wr8(message_queue + at, OUT_OF);
    at++;
    actor = rd16(rules_second);
    wr16(rules_sum, rd16(object_hit_points_most + actor));
    (void)TextPutNumber(at);

    struct r_a16_y16 line = TextQueueAddLast();
    u16 result = line.a;
    at = TextQueueStayShort(line.y);
    at = put_text(TEXT_MP, at);
    actor = rd16(rules_second);
    u8 magic = rd8(object_magic_points + actor);
    wr8(rules_sum, magic);
    at = TextPutTwoDigits(magic, at);
    wr8(message_queue + at, OUT_OF);
    at++;
    actor = rd16(rules_second);
    bool of_party = (rd8(actor_marks + actor) & 0x80) != 0;
    magic = rd8(object_magic_points_most + actor);
    wr8(rules_sum, magic);
    (void)TextPutTwoDigits(magic, at);

    if (!of_party) {
        at = TextQueueStayShort(TextQueueAddLast().y);
        at = put_text(TEXT_EXPERIENCE, at);
        actor = rd16(rules_second);
        wr16(rules_sum, rd16(actor_experience + actor));
        (void)TextPutNumber(at);

        at = TextQueueStayShort(TextQueueAddLast().y);
        actor = rd16(rules_second);
        wr16(rules_sum, rd16(actor_money + actor));
        line = TextPutNumber(at);
        result = line.a;
        (void)put_text(TEXT_MONEY_TOTAL, line.y);
    }

    actor = rd16(rules_second);
    wr8(rules_work_number, rd8(actor_weak_elements + 1 + actor));
    wr16(rules_seed, FEARS_TABLE);
    wr8(rules_sum, 7);
    wr8(rules_product, 0x80);
    wr8(rules_table_bank, TEXT_BANK);
    u8 bit;
    do {
        bit = rd8(rules_product);
        if (bit & rd8(rules_work_number)) {
            u8 entry = (u8)(rd8(rules_sum) << 1);
            u32 table = rd24(rules_seed);
            u16 text = rd16(table + entry);
            line = TextQueueAddLast();
            result = line.a;
            at = TextQueueStayShort(line.y);
            at = TextPutActorName(rd16(rules_second), at);
            (void)put_text(text, at);
        }
        dec8(rules_sum);
        bit = rd8(rules_product) >> 1;
        wr8(rules_product, bit);
    } while (bit != 0);
    return result;
}

/*
 * @routine C0:5A87 TextSayAilments
 * WHAT IT DOES: Tells which ailments an actor has just got.
 * HOW: The word at $0398 has a bit for each, the top one first; each has a text
 * that follows the actor's name. The lines, at the end of the queue, carry the
 * record's offset and its status, and the top bit of their time, so that a line
 * whose ailment has gone meanwhile can be dropped. Death is not told of enemies.
 * WAITS: no.
 * Entry: only the high byte of the word means anything; the actor's record
 * offset (also at $0385). Exit: only the high byte means anything.
 */
u16 TextSayAilments(u16 a, u16 x)
{
    enum { AILMENT_TABLE = VER(0x5DBB, 0x5F81), TIME_AILMENT = 0xC0 };

    u8 name = rd8(actor_name + x);
    if (name >= NAMELESS) {
        return W(HI(a), name);
    }

    wr16(rules_seed, AILMENT_TABLE);
    wr16(rules_work_number, rd16(rules_ailments_begun));
    if (!(rd8(actor_marks + x) & 0x80)) {
        clear8(bits_to_tell_high, 0x80);
    }
    wr16(rules_sum, 15);
    wr16(rules_product, 0x8000);
    wr8(rules_table_bank, TEXT_BANK);

    u16 result;
    u16 bit;
    do {
        result = rd16(rules_product);
        if (result & rd16(rules_work_number)) {
            u16 entry = (u16)(rd16(rules_sum) << 1);
            u32 table = rd24(rules_seed);
            u16 text = rd16(table + entry);
            u16 at = TextQueueAddLast().y;
            wr8(message_queue + (u16)(at - 1), TIME_AILMENT);
            u16 actor = rd16(rules_second);
            wr16(message_queue + 15 + at, actor);
            u16 status = rd16(actor_condition_now + actor);
            wr16(message_queue + 17 + at, status);
            at = TextPutActorName(actor, at);
            (void)put_text(text, at);
            result = W(HI(status), 0);
        }
        dec16(rules_sum);
        bit = rd16(rules_product) >> 1;
        wr16(rules_product, bit);
    } while (bit != 0);
    return result;
}

/*
 * @routine C0:5AFD TextSaySpellCast
 * WHAT IT DOES: "(spell) Lv(number)", as a spell is cast.
 * HOW: A line at the head of the queue. In the Japanese version the fourth
 * byte from the end of the fixed text is replaced by $FF. The number is ended
 * with a zero.
 * WAITS: no.
 * Entry: the caster's record offset at $0383, the level at $039D. Exit: only
 * the high byte of the word means anything; the low bytes of the fixed text's
 * end and of the line's.
 */
struct r_a16_x8_y8 TextSaySpellCast(void)
{
    struct r_a16_y16 line = TextQueueAddFirst();
    u16 at = line.y;
    wr8(message_queue + at, NAME_SPELL);
    at++;
    u16 caster = rd16(rules_first);
    wr8(message_queue + at, rd8(menu_actor_spell + caster));
    at++;
    struct r_x8_y16 text = TextPutFixed(TEXT_LEVEL_OF_SPELL, at);
    at = text.y;
#if JP
    wr8(message_queue + (u16)(at - 4), 0xFF);
#endif
    at = TextPutTwoDigits(rd8(blow_charge_twice), at);
    wr8(message_queue + at, 0);
    return (struct r_a16_x8_y8){ W(HI(line.a), 0), text.x, (u8)at };
}

/*
 * @routine C0:5B20 TextSayLevelUp
 * WHAT IT DOES: "(name) reaches Lv(number)".
 * HOW: A line at the end of the queue. The record holds the level less one.
 * WAITS: no.
 * Entry: the character's record offset. Exit: the same, and where the text ends.
 */
struct r_x16_y16 TextSayLevelUp(u16 actor)
{
    wr16(rules_seed, actor);
    u16 at = put_text(TEXT_REACHES_LEVEL, begin_with_name(actor));
    actor = rd16(rules_seed);
    u8 level = (u8)(rd8(actor_level + actor) + 1);
    return TextPutLevelEnd(level, at);
}

/*
 * @routine C0:5B34 TextPutLevelEnd
 * WHAT IT DOES: The end of the lines that tell of a new level: the number and
 * the closing text.
 * HOW: Two digits and a fixed text.
 * WAITS: no.
 * Entry: the level and where to write; a record offset at $03B4. Exit: that
 * offset, and where the text ends.
 */
struct r_x16_y16 TextPutLevelEnd(u8 level, u16 at)
{
    at = TextPutTwoDigits(level, at);
    at = put_text(TEXT_LEVEL_END, at);
    u16 actor = rd16(rules_seed);
    return (struct r_x16_y16){ actor, at };
}

/*
 * @routine C0:5B40 TextSayWeaponSkillUp
 * WHAT IT DOES: "(name)'s Weapon Skill up", then "(weapon) reaches Lv(number)".
 * HOW: Two lines at the end of the queue. The weapon's name comes from a table
 * by its kind.
 * WAITS: no.
 * Entry: the character's record offset. Exit: where the text ends.
 */
u16 TextSayWeaponSkillUp(u16 actor)
{
    wr16(rules_seed, actor);
    (void)put_text(TEXT_WEAPON_SKILL_UP, begin_with_name(actor));

    u16 at = TextQueueAddLast().y;
    actor = rd16(rules_seed);
    u8 level = rd8(actor_weapon_skill + actor);
    u16 entry = (u16)((rd8(actor_weapon_type + actor) & 7) << 1);
    at = put_text(rd16(weapon_kind_texts + entry), at);
    at = put_text(TEXT_REACHES_LEVEL, at);
    return TextPutLevelEnd(level, at).y;
}

/*
 * @routine C0:5B75 TextSayMagicSkillUp
 * WHAT IT DOES: "(name)'s Magic Skill up", then "(spirit) reaches Lv(number)".
 * HOW: Two lines at the end of the queue. The spirit's name number is $2A more
 * than its number in $E177.
 * WAITS: no.
 * Entry: the character's record offset; the level at $039D. Exit: nothing.
 */
void TextSayMagicSkillUp(u16 actor)
{
    enum { FIRST_SPIRIT = 0x2A };

    wr16(rules_seed, actor);
    (void)put_text(TEXT_MAGIC_SKILL_UP, begin_with_name(actor));

    u16 at = TextQueueAddLast().y;
    wr8(message_queue + at, NAME_SPELL);
    at++;
    actor = rd16(rules_seed);
    wr8(message_queue + at, (u8)(rd8(actor_spell_spirit + actor) + FIRST_SPIRIT));
    at++;
    at = put_text(TEXT_REACHES_LEVEL, at);
    (void)TextPutLevelEnd(rd8(blow_charge_twice), at);
}

/*
 * @routine C0:5BA4 TextSayRandomEffect
 * WHAT IT DOES: Tells what a spell with a random outcome has done ("Raring to
 * go", "All are confused", "Kupi ku po po" and so on).
 * HOW: A line at the head of the queue; the texts' addresses are in a table by
 * the outcome's number.
 * WAITS: no.
 * Entry: the outcome's number, high byte zero. Exit: nothing.
 */
void TextSayRandomEffect(u16 outcome)
{
    u16 entry = W(HI(outcome), outcome << 1);
    u16 text = rd16(random_effect_texts + entry);
    (void)put_text(text, TextQueueAddFirst().y);
}

/*
 * @routine C0:5BB6 TextSayNoWallUndo
 * WHAT IT DOES: "Can't undo Wall".
 * HOW: A line at the end of the queue.
 * WAITS: no.
 * Entry: nothing. Exit: only the high byte means anything.
 */
u16 TextSayNoWallUndo(void)
{
    struct r_a16_y16 line = TextQueueAddLast();
    (void)put_text(TEXT_NO_WALL_UNDO, line.y);
    return W(HI(line.a), 0);
}

/*
 * @routine C0:5BC0 TextSayStillAlive
 * WHAT IT DOES: "Still alive", for one whom a doom trap has spared.
 * HOW: A line at the end of the queue.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSayStillAlive(void)
{
    (void)put_text(TEXT_STILL_ALIVE, TextQueueAddLast().y);
}

/*
 * @routine C0:5BCA TextSayEnemyAttack
 * WHAT IT DOES: Names an enemy's special attack ("Fire Breath", "Sleep Gas").
 * HOW: A line at the head of the queue; the texts' addresses are in a table by
 * the attack's number.
 * WAITS: no.
 * Entry: the attack's number. Exit: nothing.
 */
void TextSayEnemyAttack(u16 attack)
{
    u16 text = rd16(enemy_attack_texts + (u16)(attack << 1));
    (void)put_text(text, TextQueueAddFirst().y);
}
