/*
 * battle_messages.c: the one-line messages of a fight, and the queue in which they wait.
 *
 * Twelve places are used round and round. What has just happened to somebody goes to the end of the queue, what announces
 * something (a spell, a trap, an enemy's attack) to its head.
 */
#include "menu/battle_messages.h"

#include <string.h>

#include "data/data.h"
#include "menu/actor_timers.h"
#include "menu/status_random.h"
#include "menu/text.h"
#include "sprite/script_run.h"

enum {
    LINE_PLACES = 12,
    LINE_LETTERS = 29,
    TIME_NORMAL = JP ? 0x40 : 0x60,
    TIME_SHORT = 0x30,
    DIGIT_ZERO = JP ? 0x80 : 0xB5,
    LETTER_SPACE = 0xFF,                    /* SD2 */
    DIGIT_PAGE = 0x60,                      /* SD2: one letter of page 1 follows */
    OUT_OF = JP ? 0xF8 : 0xC1,              /* the stroke between a number and its most */
    FIRST_HERO_NAME = 0x80,
    NAMELESS = 0x83                         /* who has this name or a higher one gets no messages */
};

typedef struct Line {
    u8 time;                                /* how long it stays when no other waits; 0: the place is empty */
    bool about_ailment;                     /* `who` had the ailments `condition` when it was written */
    bool magic_repelled;                    /* it is the line of TextSayMagicRepelled */
    u16 ailment;                            /* the one it tells of */
    u16 condition;
    const Actor *who;
    int length;
    u8 text[LINE_LETTERS + 1];              /* codes of a text up to a 0 */
} Line;

static KEEP struct {
    Line lines[LINE_PLACES];
    int first, last;                        /* the place to be shown next, and the one the next line goes to */
    u8 count;                               /* how many wait */
    u8 wait;                                /* frames the line on the screen still stays */
    u8 shown;                               /* lines shown since the window opened */
} queue;
KEPT_LINKS(queue.lines, who);

static KEEP u8 text_shown[LINE_LETTERS + 1];     /* the line the text machine reads */

/* ---- writing a line ---- */

static void put(Line *line, u8 code)
{
    line->text[line->length++] = code;
}

/*
 * @routine C0:5C2A TextPutFixed
 * WHAT IT DOES: Puts a piece of fixed text into a line.
 */
static void put_fixed(Line *line, const u8 *text)
{
    while (*text != 0)
        put(line, *text++);
}

static void put_text(Line *line, BattleText text)
{
    put_fixed(line, data_at(SET_BATTLE_TEXTS, data.battle_texts[text]));
}

/*
 * @routine C0:5C06 TextPutActorName
 * WHAT IT DOES: Puts an actor's name into a line: a code and the name's number, which the text machine turns into the name.
 */
static void put_name(Line *line, const Actor *who)
{
    if (who->marks & MARK_HERO) {
        put(line, TEXT_PERSON_NAME);
        put(line, (u8)(who->name - FIRST_HERO_NAME));
    } else {
        put(line, TEXT_ENEMY_NAME);
        put(line, who->name);
    }
}

static void put_digit(Line *line, int digit)
{
    if (JP)
        put(line, DIGIT_PAGE);
    put(line, (u8)(DIGIT_ZERO + digit));
}

/*
 * @routine C0:5C38 TextPutTwoDigits
 * WHAT IT DOES: Puts a number of up to two digits into a line, without a leading zero.
 * HOW: As the original counted: from 100 to 137 the tens go on past the digit 9 into the letters behind it, and from 138 on
 * the number shows as 0.
 */
static void put_two_digits(Line *line, u8 number)
{
    enum { TOO_MUCH = 138 };

    if (number >= TOO_MUCH)
        number = 0;
    if (number >= 10)
        put_digit(line, number / 10);
    put_digit(line, number % 10);
}

/*
 * @routine C0:5C6C TextPutNumber
 * WHAT IT DOES: Puts a number of up to five digits into a line, without leading zeros.
 * HOW: The original took the powers of ten away as long as the rest, as a number with a sign, stayed positive. That comes out
 * right up to 42767; anything above shows as 0.
 */
static void put_number(Line *line, u16 number)
{
    enum { TOO_MUCH = 42768, DIGITS = 5 };
    u8 digits[DIGITS];
    int count = 0;

    if (number >= TOO_MUCH)
        number = 0;
    do {
        digits[count++] = number % 10;
        number /= 10;
    } while (number != 0);
    while (count != 0)
        put_digit(line, digits[--count]);
}

/* ---- the queue ---- */

static Line *begin_line(int place)
{
    Line *line = &queue.lines[place];

    *line = (Line){ .time = TIME_NORMAL };
    queue.count++;
    return line;
}

/*
 * @routine C0:5CCF TextQueueAddLast
 * WHAT IT DOES: Begins a line at the end of the queue.
 * HOW: When all twelve places are taken, the oldest line is written over. The original looked whether the queue was full but
 * then went on all the same.
 */
static Line *add_last(void)
{
    Line *line = begin_line(queue.last);

    queue.last = (queue.last + 1) % LINE_PLACES;
    return line;
}

/*
 * @routine C0:5D08 TextQueueAddFirst
 * WHAT IT DOES: Begins a line that is shown before all those that wait.
 */
static Line *add_first(void)
{
    queue.first = (queue.first + LINE_PLACES - 1) % LINE_PLACES;
    return begin_line(queue.first);
}

/* A line at the end of the queue that begins with a name. */
static Line *add_last_about(const Actor *who)
{
    Line *line = add_last();

    put_name(line, who);
    return line;
}

/*
 * @routine C0:5A7F TextQueueStayShort
 * WHAT IT DOES: Begins a line at the end of the queue that stays for a shorter time.
 */
static Line *add_last_short(void)
{
    Line *line = add_last();

    line->time = TIME_SHORT;
    return line;
}

/* ---- lines about ailments that are over ---- */

/* The two fields of the map's second layer that "sees the reaper!" is judged by, see below. */
enum { REAPER_ROW = 78, REAPER_COLUMN = 32 };

static void set_reaper_fields(u8 first, u8 second)
{
    g.map_second_fields[REAPER_ROW][REAPER_COLUMN] = first;
    g.map_second_fields[REAPER_ROW][REAPER_COLUMN + 1] = second;
}

/* What a big enemy's tiles, or the packed form they were first unpacked to, left in the two fields. */
void TextTilesUnpacked(int number)
{
    const TileLoadRest *rest = &data.tile_load_rests[number];

    if (rest->reaches)
        set_reaper_fields(rest->fields[0], rest->fields[1]);
}

void TextBurstWiped(void)
{
    set_reaper_fields(0, 0);
}

/* Whether a line about an ailment still holds: he has one of the ailments he had when it was written. So it is in SD2. The
   American texts are longer: four of them ran over the notes behind the text, of whom the line is about and what he had. */
static bool still_holds(const Line *line)
{
    if (!JP && line->ailment == AILMENT_BALLOON) {
        /* Not his own ailments were looked at but two bytes of the next actor's record: on which side of him the third hero
           is, and who has struck him. */
        const Actor *next = line->who + 1;
        u16 found = (u16)(next->hit_by << 8);

        if (next->gaps[2].hero_left)
            found |= 0x40;
        if (next->gaps[2].hero_above)
            found |= 0x80;
        return (line->condition & found) != 0;
    }
    if (!JP && line->ailment == AILMENT_DEAD) {
        /* What he had was written over too, by the last two letters; the ailments were looked for in the two fields. */
        enum { LETTERS = 0xC892 };
        const u8 *fields = &g.map_second_fields[REAPER_ROW][REAPER_COLUMN];

        return (LETTERS & (fields[0] | fields[1] << 8)) != 0;
    }
    /* For "'s unconscious!" and "'s transformed!" the original looked at two places in memory that nothing ever writes, so
       it depended on what the console had there when it was switched on. They are judged as they were meant to be. */
    return (line->condition & line->who->condition) != 0;
}

/* ---- showing them ---- */

/*
 * @routine C0:5BEA TextQueueOpenWindow
 * WHAT IT DOES: Has the text machine open the window for the messages.
 */
static void open_window(void)
{
    g.text_pointer = data_at(SET_BATTLE_TEXTS, data.battle_texts[TEXT_WINDOW_OPEN]);
    queue.shown = 0;
}

/*
 * @routine C0:5BF8 TextQueueCloseWindow
 * WHAT IT DOES: Has the text machine close the window.
 */
static void close_window(void)
{
    g.text_pointer = data_at(SET_BATTLE_TEXTS, data.battle_texts[TEXT_WINDOW_CLOSE]);
    queue.count = 0;
}

/*
 * @routine C0:57C9 TextQueueShowNext
 * WHAT IT DOES: Shows the next line when the last one has had its time, and takes the window away when none waits.
 * HOW: Opening the window is one call's work, the first line the next one's. A line about an ailment that does not hold any
 * more is shown empty, unless it is the first in this window. The more lines wait, the shorter each one stays. Every call
 * uses up a random number.
 */
void TextQueueShowNext(void)
{
    TextMessageFrame(true);
    (void)StatusRandom();
    if (g.fight_over || g.text_status.runs)
        return;
    if (queue.wait != 0) {
        queue.wait--;
        return;
    }

    Line *line = &queue.lines[queue.first];
    if (line->time == 0) {
        if (g.text_window_open)
            close_window();
        return;
    }
    if (!g.text_window_open) {
        open_window();
        return;
    }

    queue.first = (queue.first + 1) % LINE_PLACES;
    memcpy(text_shown, line->text, sizeof text_shown);
    if (line->about_ailment && queue.shown != 0 && !still_holds(line))
        text_shown[0] = 0;
    queue.shown++;
    g.text_pointer = text_shown;

    queue.count--;
    u8 share = (u8)(queue.count << 3) ^ 0xFF;
    queue.wait = (u8)(share * line->time >> 8);
    line->time = 0;
}

static void clear_counters(void)
{
    queue.first = queue.last = 0;
    queue.count = queue.wait = queue.shown = 0;
}

/*
 * @routine C0:5D46 TextQueueReset
 * WHAT IT DOES: Empties the queue and settles the three heroes, as after a fight or on a change of place.
 * HOW: Damage and healing still to come are forgotten, and who has struck them; they wake up, stand up and have their own
 * shape again. Whoever no player leads, or whose look an ailment changes, has his script broken into.
 */
void TextQueueReset(void)
{
    enum {
        CURED = AILMENT_FLINCHES | AILMENT_FALLEN | AILMENT_ASLEEP | AILMENT_OTHER_SHAPE,
        CHANGES_LOOK = AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_BALLOON | AILMENT_ON_FIRE
    };

    memset(queue.lines, 0, sizeof queue.lines);
    StatusPlaceForget();

    for (int i = HEROES - 1; i >= 0; i--) {
        Actor *hero = &g.actors[i];

        hero->damage = 0;
        hero->healing = 0;
        hero->magic_loss = 0;
        hero->condition &= (u16)~CURED;
        hero->hit_by = 0;
        if (hero->player == 0 || (hero->condition & CHANGES_LOOK))
            ActorScriptInterrupt(hero, SCRIPT_HERO_AILING);
    }

    clear_counters();
    TextClearAll();
}

void TextQueueStartMap(void)
{
    enum { LINES_CLEARED = 7 };

    clear_counters();
    for (int i = 0; i < LINES_CLEARED; i++)
        queue.lines[i].time = 0;
}

/* ---- what is told ---- */

/*
 * @routine C0:58AF TextSayRecoveryFailed
 * WHAT IT DOES: "Recovery failed!"
 */
void TextSayRecoveryFailed(void)
{
    put_text(add_last(), TEXT_RECOVERY_FAILED);
}

/*
 * @routine C0:58B9 TextSayMagicFaded
 * WHAT IT DOES: "(name)'s magic faded."
 */
void TextSayMagicFaded(const Actor *who)
{
    put_text(add_last_about(who), TEXT_MAGIC_FADED);
}

/*
 * @routine C0:58C8 TextSayMoneyInside
 * WHAT IT DOES: "(number) GP inside!", for a chest.
 */
void TextSayMoneyInside(int money)
{
    Line *line = add_first();

    put_number(line, (u16)money);
    put_text(line, TEXT_MONEY_INSIDE);
}

static void say_thing(int thing_name, BattleText end)
{
    Line *line = add_last();

    put(line, TEXT_THING_NAME);
    put(line, (u8)thing_name);
    put_text(line, end);
}

/*
 * @routine C0:58DB TextSayThingFound
 * WHAT IT DOES: Names the thing found in a chest.
 */
void TextSayThingFound(int thing_name)
{
    say_thing(thing_name, TEXT_THING_FOUND);
}

/*
 * @routine C0:58F1 TextSayThingNoRoom
 * WHAT IT DOES: "(thing) won't fit!", for a chest whose thing the pack has no room for.
 */
void TextSayThingNoRoom(int thing_name)
{
    say_thing(thing_name, TEXT_THING_NO_ROOM);
}

/*
 * @routine C0:5907 TextSayTrapName
 * WHAT IT DOES: Names the trap of a chest.
 */
void TextSayTrapName(const Actor *chest)
{
    put_fixed(add_first(), data_at(SET_BATTLE_TEXTS, data.trap_texts[chest->chest_outcome]));
}

/*
 * @routine C0:5921 TextSayStrengthChanges
 * WHAT IT DOES: Tells which of attack, hit, evade and defense went up or down, a line for each, the highest bit first.
 */
void TextSayStrengthChanges(const Actor *who, u8 changes)
{
    if (who->name >= NAMELESS)
        return;
    for (int i = 7; i >= 0; i--) {
        if (changes & (1 << i)) {
            Line *line = add_last_about(who);

            line->time = TIME_NORMAL / 2;
            put_fixed(line, data_at(SET_BATTLE_TEXTS, data.strength_texts[i]));
        }
    }
}

/*
 * @routine C0:595F TextSayMagicRepelled
 * WHAT IT DOES: "Repelled the magic!", unless that waits already.
 * HOW: The twelfth place is not looked at: a line that waits there is not found and a second one comes.
 */
void TextSayMagicRepelled(void)
{
    enum { LINES_SEARCHED = 11 };

    for (int i = 0; i < LINES_SEARCHED; i++) {
        if (queue.lines[i].time != 0 && queue.lines[i].magic_repelled)
            return;
    }

    Line *line = add_first();
    line->magic_repelled = true;
    put_text(line, TEXT_MAGIC_REPELLED);
}

/*
 * @routine C0:5990 TextSayGetsWhacked
 * WHAT IT DOES: "(name) gets whacked!"
 */
void TextSayGetsWhacked(const Actor *who)
{
    Line *line = add_first();

    put_name(line, who);
    put_text(line, TEXT_GETS_WHACKED);
}

/*
 * @routine C0:599D TextSayAnalyzed
 * WHAT IT DOES: What the analyzing spell tells: hit points and magic points, now and at most, an enemy's experience and money,
 * and which spirits he fears, the highest bit first.
 */
void TextSayAnalyzed(const Actor *who)
{
    if (who->name >= NAMELESS)
        return;

    Line *line = add_last_short();
    put_text(line, TEXT_HP);
    put_number(line, who->hit_points);
    put(line, OUT_OF);
    put_number(line, who->hit_points_most);

    line = add_last_short();
    put_text(line, TEXT_MP);
    put_two_digits(line, who->magic_points);
    put(line, OUT_OF);
    put_two_digits(line, who->magic_points_most);

    if (!(who->marks & MARK_HERO)) {
        line = add_last_short();
        put_text(line, TEXT_EXPERIENCE);
        put_number(line, (u16)who->experience);

        line = add_last_short();
        put_number(line, who->money);
        put_text(line, TEXT_MONEY_TOTAL);
    }

    for (int i = 7; i >= 0; i--) {
        if (who->weak_elements & (1 << i)) {
            line = add_last_short();
            put_name(line, who);
            put_fixed(line, data_at(SET_BATTLE_TEXTS, data.weak_element_texts[i]));
        }
    }
}

/*
 * @routine C0:5A87 TextSayAilments
 * WHAT IT DOES: Tells which ailments somebody has just got, a line for each, the highest bit first. Death is told of heroes
 * alone.
 */
void TextSayAilments(Actor *who, u16 begun)
{
    if (who->name >= NAMELESS)
        return;
    if (!(who->marks & MARK_HERO))
        begun &= (u16)~AILMENT_DEAD;
    for (int i = 15; i >= 0; i--) {
        if (begun & (1 << i)) {
            Line *line = add_last_about(who);

            line->about_ailment = true;
            line->ailment = (u16)(1 << i);
            line->condition = who->condition;
            line->who = who;
            put_fixed(line, data_at(SET_BATTLE_TEXTS, data.ailment_texts[i]));
            if (!JP && (line->ailment & (AILMENT_ASLEEP | AILMENT_OTHER_SHAPE))) {
                /* The text reached the note of what he had, without a 0 between, and was read on into it: who falls asleep
                   while he is confused gets a letter behind "'s unconscious!". Below 0x50 the text ends. */
                put(line, (u8)line->condition);
                put(line, (u8)(line->condition >> 8));
            }
        }
    }
}

/*
 * @routine C0:5AFD TextSaySpellCast
 * WHAT IT DOES: "(spell) Lv(number)", as a spell is cast.
 * HOW: In SD2 another letter takes the place of the first one of the fixed text, which is made for "reaches level".
 */
void TextSaySpellCast(const Actor *caster, int level)
{
    Line *line = add_first();

    put(line, TEXT_SPELL_NAME);
    put(line, caster->spell);
    put_text(line, TEXT_LEVEL_OF_SPELL);
    if (JP)
        line->text[line->length - 4] = LETTER_SPACE;
    put_two_digits(line, (u8)level);
}

/*
 * @routine C0:5B34 TextPutLevelEnd
 * WHAT IT DOES: The end of the lines that tell of a new level: the number and the closing text.
 */
static void put_level_end(Line *line, u8 level)
{
    put_two_digits(line, level);
    put_text(line, TEXT_LEVEL_END);
}

/*
 * @routine C0:5B20 TextSayLevelUp
 * WHAT IT DOES: "(name) reaches Lv(number)."
 */
void TextSayLevelUp(const Actor *who)
{
    Line *line = add_last_about(who);

    put_text(line, TEXT_REACHES_LEVEL);
    put_level_end(line, (u8)(who->level + 1));
}

/*
 * @routine C0:5B40 TextSayWeaponSkillUp
 * WHAT IT DOES: "(name)'s Weapon Skill up!", then "(weapon) reaches Lv(number)."
 */
void TextSayWeaponSkillUp(const Actor *who)
{
    put_text(add_last_about(who), TEXT_WEAPON_SKILL_UP);

    Line *line = add_last();
    put_fixed(line, data_at(SET_BATTLE_TEXTS, data.weapon_kind_texts[who->weapon_type % WEAPON_KINDS]));
    put_text(line, TEXT_REACHES_LEVEL);
    put_level_end(line, who->weapon_skill);
}

/*
 * @routine C0:5B75 TextSayMagicSkillUp
 * WHAT IT DOES: "(name)'s Magic Skill up!", then "(spirit) reaches Lv(number)."
 */
void TextSayMagicSkillUp(const Actor *who, int level)
{
    enum { FIRST_SPIRIT = 0x2A };           /* among the names of the spells */

    put_text(add_last_about(who), TEXT_MAGIC_SKILL_UP);

    Line *line = add_last();
    put(line, TEXT_SPELL_NAME);
    put(line, (u8)(who->spell_spirit + FIRST_SPIRIT));
    put_text(line, TEXT_REACHES_LEVEL);
    put_level_end(line, (u8)level);
}

/*
 * @routine C0:5BA4 TextSayRandomEffect
 * WHAT IT DOES: Tells what a spell with a random outcome has done.
 */
void TextSayRandomEffect(int outcome)
{
    put_fixed(add_first(), data_at(SET_BATTLE_TEXTS, data.random_effect_texts[outcome]));
}

/*
 * @routine C0:5BB6 TextSayNoWallUndo
 * WHAT IT DOES: "Can't undo Wall!"
 */
void TextSayNoWallUndo(void)
{
    put_text(add_last(), TEXT_NO_WALL_UNDO);
}

/*
 * @routine C0:5BC0 TextSayStillAlive
 * WHAT IT DOES: "Still alive!", for one whom a doom trap has spared.
 */
void TextSayStillAlive(void)
{
    put_text(add_last(), TEXT_STILL_ALIVE);
}

/*
 * @routine C0:5BCA TextSayEnemyAttack
 * WHAT IT DOES: Names an enemy's special attack.
 */
void TextSayEnemyAttack(int attack)
{
    put_fixed(add_first(), data_at(SET_BATTLE_TEXTS, data.enemy_attack_texts[attack]));
}
