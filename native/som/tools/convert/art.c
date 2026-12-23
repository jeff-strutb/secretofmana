/*
 * art.c: the pictures of the "New Game +" that are not ours, and the maps that are put right, out of the player's own copy of the hack they
 * come from.
 *
 * That hack, Secret of Mana, Turbo, is a patch in the form of a text: sections, each headed by & and its name, whose lines put bytes at
 * places of the cartridge. PACKS names the sections of each feature's pictures. What they do is put into a copy of the cartridge, that is
 * converted like any other, and what is then different in game.dat is what the feature changes there.
 *
 * What comes out: "SOMGART1", all its bytes and how many packs; then each pack: its name (32 bytes), its bytes, and runs: which part of
 * game.dat, how many bytes, where in the part, the bytes. All numbers are of 32 bits, the low byte first.
 */
#include <stdlib.h>
#include <string.h>

#include "convert.h"
#include "lists.h"

typedef struct Pack {
    const char *name;               /* the feature's in src/plus/features.inc, or as src/plus/art.c asks for it */
    const char *sections[3];
    int moved;                      /* only what is written this many bytes behind the cartridge's banks, as if it were not */
    const char *only;               /* the one option that counts as on, or NULL for those that are on in the patch */
} Pack;

enum { WEAPONS_MOVED = 0x100000 };  /* the hack keeps the second looks of the weapons in bank E4, laid out like D4 */

#define PATCH "(patches)\\"
#define MOD "(mods)\\"
#define WEAPONS MOD "Misc\\NegativeWeapons\\"
#define WORLD MOD "Misc\\EnhancedWorldMap\\"
#define REPAIR MOD "BugFixes\\"
static const Pack PACKS[] = {
    { .name = "REPAIRS", .sections = { REPAIR "RoomShift\\.asm", REPAIR "TempleFountain\\.asm" }, .only = "Tidy_Map_Pieces" },
    { .name = "REPAIRS", .sections = { REPAIR "TidyMapPieces\\.asm", REPAIR "CannonMusic\\.asm" }, .only = "Tidy_Map_Pieces" },
    { .name = "FUNCTIONAL_FASHION", .sections = { MOD "Misc\\FunctionalFashion\\.asm", MOD "Misc\\FunctionalFashion\\encoded\\.asm" } },
    { .name = "RETOUCHED_CHARACTERS", .sections = { MOD "Actions\\CharacterArtEdits\\.asm" } },
    { .name = "MANICURED_MONSTERS", .sections = { MOD "Actions\\EnemyArtEdits\\.asm", MOD "Actions\\EnemyArtEdits\\encoded\\.asm" } },
    { .name = "POLISHED_WEAPONS", .sections = { WEAPONS "tables.asm", WEAPONS "animations.asm" } },
    { .name = "POLISHED_WEAPONS", .sections = { WEAPONS "encoded\\.asm" } },
    { .name = "SECOND_LOOKS", .sections = { WEAPONS "encoded\\.asm" }, .moved = WEAPONS_MOVED },
    { .name = "RESTORE_WARP_TILES", .sections = { PATCH "WarpTiles\\.asm" } },
    { .name = "MODIFY_MENU_ICONS", .sections = { PATCH "MenuIcons\\encoded\\.asm" } },
    { .name = "MENU_CONTROLLER_ICON", .sections = { MOD "Misc\\MenuControllerIcon\\.asm" } },
    { .name = "TEXT_BOX_WAIT_INDICATOR", .sections = { MOD "Misc\\TextBoxWait\\.asm" } },
    { .name = "ALTERNATE_TEXT_BOXES", .sections = { MOD "Misc\\TextBoxGraphics\\.asm" } },
    { .name = "MUSHROOM_CAP_REPLACEMENT", .sections = { MOD "Misc\\MushroomCap\\encoded\\.asm" } },
    { .name = "FAERIE_COCONUT_REPLACEMENT", .sections = { PATCH "FaerieCoconutIcon\\encoded\\.asm" } },
    { .name = "STARDUST_HERB", .sections = { PATCH "StardustHerbIcon\\encoded\\.asm" } },
    { .name = "SHADOW_SABER_REPLACES_EVIL_GATE", .sections = { MOD "Magic\\SpellSystemExtensions\\Shadow_Saber\\encoded\\.asm" } },
    { .name = "BLACK_HEX_REPLACES_EVIL_GATE", .sections = { MOD "Magic\\SpellSystemExtensions\\Black_Hex\\encoded\\.asm" } },
    { .name = "HELLFIRE_REPLACES_EXPLODER", .sections = { MOD "Magic\\spell_NewEffects\\Hellfire\\encoded\\.asm" } },
    { .name = "ENHANCED_WORLD_MAP", .sections = { WORLD "Decompressed\\.asm", WORLD "Alterations\\.asm", WORLD ".asm" } }
};

/* ---- the patch ---- */

typedef struct Text { const char *at, *end; } Text;

static struct {
    Text patch;
    uint8_t *rom;
    uint8_t *before;                /* the same without the piece that is being written */
    uint8_t *world;                 /* the map of the world, unpacked */
    int64_t piece, at;              /* where that began, and where the next byte goes; -1: nowhere */
    int moved;
    const char *only;
    char *why;
    size_t room;
    bool failed;
} now;

static void fail(const char *what, Text line)
{
    if (!now.failed)
        snprintf(now.why, now.room, "the hack's patch: %s: %.*s", what, (int)(line.end - line.at < 80 ? line.end - line.at : 80), line.at);
    now.failed = true;
}

/* The next line, without what ends it. %\n% written out ends one too. */
static bool next_line(Text *rest, Text *line)
{
    if (rest->at >= rest->end)
        return false;
    const char *end = memchr(rest->at, '\n', (size_t)(rest->end - rest->at));
    if (end == NULL)
        end = rest->end;
    for (const char *c = rest->at; c + 4 <= end; c++) {
        if (memcmp(c, "%\\n%", 4) == 0) {
            *line = (Text){ rest->at, c };
            rest->at = c + 4;
            return true;
        }
    }
    *line = (Text){ rest->at, end };
    if (line->end > line->at && line->end[-1] == '\r')
        line->end--;
    rest->at = end < rest->end ? end + 1 : rest->end;
    return true;
}

/* The next word of a line; a note begins with an apostrophe. */
static bool next_word(Text *line, Text *word)
{
    while (line->at < line->end && (*line->at == ' ' || *line->at == '\t'))
        line->at++;
    if (line->at == line->end || *line->at == '\'')
        return false;
    word->at = line->at;
    while (line->at < line->end && *line->at != ' ' && *line->at != '\t' && *line->at != '\'')
        line->at++;
    word->end = line->at;
    return true;
}

static bool same(Text word, const char *text)
{
    size_t size = strlen(text);

    return (size_t)(word.end - word.at) == size && memcmp(word.at, text, size) == 0;
}

/* The lines of a section. */
static Text section(const char *name)
{
    Text rest = now.patch, line;

    while (next_line(&rest, &line)) {
        if (line.at == line.end || *line.at != '&')
            continue;
        line.at++;
        while (line.end > line.at && (line.end[-1] == ' ' || line.end[-1] == '\t'))
            line.end--;
        if (!same(line, name))
            continue;
        Text found = { rest.at, rest.at };
        while (next_line(&rest, &line) && (line.at == line.end || *line.at != '&'))
            found.end = line.end;
        return found;
    }
    fail("a section is not there", (Text){ name, name + strlen(name) });
    return (Text){ name, name };
}

/* Whether an option is on. The patch lists them before its first section but two: "1 1 1 Name", the second number is what holds. */
static bool option_on(Text name)
{
    Text rest = now.patch, line, words[4];

    if (same(name, "FALSE"))
        return false;
    if (name.end - name.at > 2 && *name.at == '[')      /* a whole part of the options */
        return true;
    if (now.only != NULL)
        return same(name, now.only);
    while (next_line(&rest, &line)) {
        int count = 0;
        while (count < 4 && next_word(&line, &words[count]))
            count++;
        if (count == 4 && words[3].end - words[3].at == name.end - name.at
            && memcmp(words[3].at, name.at, (size_t)(name.end - name.at)) == 0)
            return *words[1].at == '1';
    }
    fail("an option is not there", name);
    return false;
}

static int digit(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/* A number in hexadecimal, with one of the signs that may stand before it; -1: it is none. */
static int64_t number(Text word)
{
    int64_t value = 0;

    if (word.at < word.end && (*word.at == '$' || *word.at == '#'))
        word.at++;
    if (word.end - word.at > 2 && word.at[0] == '0' && word.at[1] == 'x')
        word.at += 2;
    if (word.at == word.end || word.end - word.at > 8)
        return -1;
    for (; word.at < word.end; word.at++) {
        if (digit(*word.at) < 0)
            return -1;
        value = value * 16 + digit(*word.at);
    }
    return value;
}

/* The hack keeps the map of the world unpacked in four banks behind the cartridge, where a patch has no numbers yet: a line names the
   bank or the row. Here they are places of their own. */
#define WORLD_PLACE ((int64_t)1 << 32)
enum { WORLD_ROW = 512, WORLD_BYTES = WORLD_ROW * WORLD_ROW, BANK = 0x10000 };
static uint32_t world_part;                     /* which part of game.dat it is */

static bool find_world(void)
{
    const Lists *lists = &som_lists[0];

    for (int i = 0; i < lists->set_count; i++) {
        if (strcmp(lists->sets[i], "WORLD_FIELDS") == 0) {
            world_part = (uint32_t)(lists->field_count + i);
            return true;
        }
    }
    return false;
}

/* The number in brackets behind a name, or -1 when the word is something else. */
static int64_t numbered(Text word, const char *name)
{
    const size_t size = strlen(name);

    if ((size_t)(word.end - word.at) < size + 2 || memcmp(word.at, name, size) != 0 || word.at[size] != '[' || word.end[-1] != ']')
        return -1;
    return number((Text){ word.at + size + 1, word.end - 1 });
}

/* Where a piece goes: $C64789, $%MAP_BANK2%378F or WorldMapData[0A3]; -1: nowhere that counts here. */
static int64_t place_of(Text word)
{
    static const char BANK_NAME[] = "$%MAP_BANK";
    enum { NAME_LENGTH = sizeof BANK_NAME - 1 };
    const int64_t row = numbered(word, "WorldMapData");

    if (row >= 0)
        return WORLD_PLACE + row * WORLD_ROW;
    if (word.end - word.at == NAME_LENGTH + 6 && memcmp(word.at, BANK_NAME, NAME_LENGTH) == 0)
        return WORLD_PLACE + (digit(word.at[NAME_LENGTH]) - 1) * BANK + number((Text){ word.at + NAME_LENGTH + 2, word.end });
    return *word.at == '$' ? number(word) : -1;
}

static void put_byte(unsigned value)
{
    int64_t place = now.at - CARTRIDGE - now.moved;

    if (now.at < 0)
        return;
    if (now.at >= WORLD_PLACE) {
        if (now.at < WORLD_PLACE + WORLD_BYTES)
            now.world[now.at - WORLD_PLACE] = (uint8_t)value;
        now.at++;
        return;
    }
    if (place >= 0 && place < SOM_ROM_BYTES && (now.moved == 0 || now.at >= CARTRIDGE + SOM_ROM_BYTES))
        now.rom[place] = (uint8_t)value;
    now.at++;
}

/* The four bits between two signs, %1101%, or -1. */
static int four_bits(const char *c, const char *end)
{
    int value = 0;

    if (end - c < 6 || c[0] != '%' || c[5] != '%')
        return -1;
    for (int i = 1; i <= 4; i++) {
        if (c[i] != '0' && c[i] != '1')
            return -1;
        value = value << 1 | (c[i] - '0');
    }
    return value;
}

/* RAW: digits, two a byte wherever the blanks are. %1101% are the bits of one, %X-X-% are dots, four of them a digit; ~A is a letter, and
   only fills up. */
static void put_raw(Text line)
{
    int half = -1;
    Text word;

    while (now.at >= 0 && next_word(&line, &word)) {
        for (const char *c = word.at; c < word.end; c++) {
            int value = digit(*c);

            if (*c == '%') {
                value = four_bits(c, word.end);
                if (value < 0)
                    continue;
                c += 4;
            }
            if (*c == '~') {
                put_byte(0);
                break;
            }
            if ((*c == 'X' || *c == '-') && word.end - c >= 4) {
                value = (c[0] == 'X') << 3 | (c[1] == 'X') << 2 | (c[2] == 'X') << 1 | (c[3] == 'X');
                c += 3;
            }
            if (value < 0) {
                fail("no number", word);
                return;
            }
            if (half >= 0)
                put_byte((unsigned)(half << 4 | value));
            half = half < 0 ? value : -1;
        }
    }
}

/* Ends a piece and begins the next. */
static void put_at(int64_t at)
{
    for (int64_t i = now.piece - CARTRIDGE; now.piece >= CARTRIDGE && i < now.at - CARTRIDGE && i < SOM_ROM_BYTES; i++)
        now.before[i] = now.rom[i];
    now.piece = now.at = at;
}

/* Another part of the cartridge, as it was before this piece; what lies behind the cartridge is empty. */
static void put_copy(Text line)
{
    Text from, count;
    int64_t at, bytes;

    if (!next_word(&line, &from) || !next_word(&line, &count) || (at = number(from)) < CARTRIDGE || (bytes = number(count)) < 0)
        return;
    for (int64_t i = at - CARTRIDGE; i < at - CARTRIDGE + bytes; i++)
        put_byte(i < SOM_ROM_BYTES ? now.before[i] : 0);
}

/* Lines that are neither bytes nor places are instructions of the hack's program and mean nothing here. */
static void put_section(const char *name)
{
    Text rest = section(name), line, word, value;
    bool skips = false;

    now.piece = now.at = -1;
    while (next_line(&rest, &line)) {
        if (!next_word(&line, &word))
            continue;
        if (same(word, "ENDIF"))
            skips = false;
        else if (same(word, "IF") || same(word, "IFNOT"))
            skips = skips || (next_word(&line, &value) && option_on(value) != same(word, "IF"));
        else if (skips)
            continue;
        else if (same(word, "@OFF"))
            put_at(next_word(&line, &value) ? place_of(value) : -1);
        else if (same(word, "RAW"))
            put_raw(line);
        else if (same(word, "COPY"))
            put_copy(line);
        else if (same(word, "ADR.16") && next_word(&line, &value) && number(value) >= 0) {
            put_byte((unsigned)(number(value) & 0xFF));
            put_byte((unsigned)(number(value) >> 8 & 0xFF));
        }
    }
    put_at(-1);
}

/* ---- what is different ---- */

enum { HEAD = 32, TABLES_AT = 20, SETS_AT = 24, NAME = 32, APART = 12 };

static uint32_t u32_of(const uint8_t *at) { return at[0] | at[1] << 8 | at[2] << 16 | (uint32_t)at[3] << 24; }

static void set32(uint8_t *at, size_t value)
{
    for (int i = 0; i < 4; i++)
        at[i] = (uint8_t)(value >> 8 * i);
}

typedef struct Out { uint8_t *data; size_t count, room; } Out;

/* Bytes behind what is there, NULL for zeros. */
static void add(Out *to, const void *data, size_t count)
{
    if (to->count + count > to->room) {
        size_t room = (to->count + count) * 2;
        uint8_t *more = realloc(to->data, room);

        if (more == NULL) {
            fail("out of memory", (Text){ "", "" });
            return;
        }
        to->data = more;
        to->room = room;
    }
    if (data != NULL)
        memcpy(to->data + to->count, data, count);
    else
        memset(to->data + to->count, 0, count);
    to->count += count;
}

static void add32(Out *to, size_t value)
{
    uint8_t bytes[4];

    set32(bytes, value);
    add(to, bytes, sizeof bytes);
}

static size_t begin_pack(Out *out, const char *name)
{
    size_t start = out->count;

    add(out, name, strlen(name));
    add(out, NULL, NAME - strlen(name));
    add32(out, 0);
    return start;
}

static void end_pack(Out *out, size_t start)
{
    if (!now.failed)
        set32(out->data + start + NAME, out->count - start - NAME - 4);
}

static void put_run(Out *out, uint32_t part, size_t at, const uint8_t *data, size_t count)
{
    add32(out, part);
    add32(out, count);
    add32(out, at);
    add(out, data, count);
    add(out, NULL, (4 - count % 4) % 4);
}

/* The runs in which one part is another; two that are close by are one. */
static void compare_part(Out *out, uint32_t part, const uint8_t *was, const uint8_t *is, size_t size)
{
    size_t from = 0;

    while (from < size) {
        if (was[from] == is[from]) {
            from++;
            continue;
        }
        size_t end = from + 1;
        for (size_t i = end; i < size && i < end + APART; i++)
            if (was[i] != is[i])
                end = i + 1;
        put_run(out, part, from, is + from, end - from);
        from = end;
    }
}

static void compare(Out *out, const uint8_t *was, const uint8_t *is, const char *name)
{
    uint32_t parts = u32_of(was + TABLES_AT) + u32_of(was + SETS_AT);
    size_t start = begin_pack(out, name);

    for (uint32_t i = 0; i < parts; i++) {
        const uint8_t *here = was + HEAD + 8 * i, *there = is + HEAD + 8 * i;

        if (u32_of(here + 4) != u32_of(there + 4)) {
            fail("another size of what is changed", (Text){ name, name + strlen(name) });
            return;
        }
        compare_part(out, i, was + u32_of(here), i == world_part ? now.world : is + u32_of(there), u32_of(here + 4));
    }
    end_pack(out, start);
}

/* ---- the map of the world ---- */

/* What the story changes there: a few fields of some rows, named by the row, after a place and a count that are halved. */
static const struct Story {
    const char *pack, *name;
    int first, last;                            /* its rows */
    int count;                                  /* how many fields, or 0 for the line's own count */
} STORY[] = {
    { "WORLD_PURE_LAND", "WorldMapDynamicData", 0x29, 0x38, 0 },
    { "WORLD_DRY_DESERT", "WorldMapDynamicData", 0xB2, 0xBE, 0 },
    { "WORLD_TROPICS", "WorldMapDynami2Data", 0x2B, 0x36, 0 },
    { "WORLD_MANA_TREE", "WorldMapDynami1Data", 0x2E, 0x32, 25 }       /* five fields as seen from above, and from each side */
};

static void put_story(Out *out, const struct Story *story)
{
    enum { LINE = 64 };
    static uint8_t scratch[SOM_ROM_BYTES];
    Text rest = section(WORLD "Dynamic\\.asm"), line, word, name;
    int64_t row = -1;
    size_t start = begin_pack(out, story->pack);

    now.rom = scratch;
    now.moved = 0;
    while (next_line(&rest, &line)) {
        if (!next_word(&line, &word))
            continue;
        if (same(word, "@OFF"))
            row = next_word(&line, &name) ? numbered(name, story->name) : -1;
        if (!same(word, "RAW") || row < story->first || row > story->last)
            continue;
        now.at = CARTRIDGE;
        put_raw(line);

        const size_t count = story->count != 0 ? (size_t)story->count : 2u * scratch[1];
        if (now.at != (int64_t)(CARTRIDGE + 2 + count) || count > LINE)
            fail("a row of the world of another length", name);
        else
            put_run(out, world_part, (size_t)row * WORLD_ROW + 2u * scratch[0], scratch + 2, count);
        row = -1;
    }
    end_pack(out, start);
}

/* ---- the frames of the second look of the whips ---- */

/* They are made anew, each with a name, and a table has their names in the place of numbers. What comes out has the table first: for each
   of the 256 frames its place behind the table, two bytes; and then the frames. */
static void put_whips(Out *out)
{
    enum { FRAMES = 256, FRAME = 80, TABLE = 2 * FRAMES };
    static const char TABLE_START[] = "$%WEAPON_BANK%37E2";
    static uint8_t made[TABLE + FRAMES * FRAME];
    static uint8_t scratch[SOM_ROM_BYTES];
    Text rest = section(WEAPONS "tables.asm"), line, word, name;
    size_t end = TABLE;
    int frame = -1;

    now.rom = scratch;
    now.moved = 0;
    while (!now.failed && frame < FRAMES && next_line(&rest, &line)) {
        if (!next_word(&line, &word) || !next_word(&line, &name))
            continue;
        if (same(word, "@OFF"))
            frame = same(name, TABLE_START) ? 0 : -1;
        if (!same(word, "ADR.16") || frame < 0)
            continue;

        Text frames = section(WEAPONS "animations.asm"), of;
        bool found = false;
        now.at = -1;
        while (next_line(&frames, &line)) {
            if (!next_word(&line, &word))
                continue;
            if (same(word, "@OFF")) {
                if (found)
                    break;
                found = next_word(&line, &of) && of.end - of.at == name.end - name.at
                     && memcmp(of.at, name.at, (size_t)(name.end - name.at)) == 0;
                now.at = found ? CARTRIDGE : -1;
            } else if (same(word, "RAW")) {
                put_raw(line);
            }
        }
        size_t size = (size_t)(now.at - CARTRIDGE);
        if (!found || size > FRAME) {
            fail("no frame of this name", name);
            return;
        }
        made[2 * frame] = (uint8_t)end;
        made[2 * frame + 1] = (uint8_t)(end >> 8);
        frame++;
        memcpy(made + end, scratch, size);
        end += size;
    }
    if (frame != FRAMES)
        fail("not all frames are there", (Text){ TABLE_START, TABLE_START + sizeof TABLE_START - 1 });
    size_t start = begin_pack(out, "WHIP_FRAMES");
    put_run(out, 0, 0, made, end);
    end_pack(out, start);
}

/* ---- all of it ---- */

uint8_t *som_art(const uint8_t *rom, const uint8_t *american, const char *patch, size_t patch_size, size_t *count, char *why, size_t room)
{
    static uint8_t changed[SOM_ROM_BYTES], before[SOM_ROM_BYTES], world[WORLD_BYTES];
    Out out = { 0 };

    memset(&now, 0, sizeof now);
    now.patch = (Text){ patch, patch + patch_size };
    now.why = why;
    now.room = room;
    now.world = world;
    if (!find_world())
        fail("sets.inc has no map of the world", (Text){ "", "" });
    add(&out, "SOMGART1", 8);
    add32(&out, 0);
    add32(&out, COUNT(PACKS) + COUNT(STORY) + 1);
    for (int i = 0; i < COUNT(PACKS) && !now.failed; i++) {
        const Pack *pack = &PACKS[i];

        memcpy(changed, rom, sizeof changed);
        memcpy(before, rom, sizeof before);
        now.rom = changed;
        now.before = before;
        now.moved = pack->moved;
        now.only = pack->only;
        memcpy(world, american + u32_of(american + HEAD + 8 * world_part), sizeof world);
        for (int n = 0; n < COUNT(pack->sections) && pack->sections[n] != NULL; n++)
            put_section(pack->sections[n]);
        if (now.failed)
            break;
        size_t size;
        uint8_t *made = som_convert(changed, 0, &size, why, room, NULL);
        if (made == NULL) {
            now.failed = true;
            break;
        }
        compare(&out, american, made, pack->name);
        free(made);
    }
    for (int i = 0; i < COUNT(STORY) && !now.failed; i++)
        put_story(&out, &STORY[i]);
    if (!now.failed)
        put_whips(&out);
    if (now.failed) {
        free(out.data);
        return NULL;
    }
    set32(out.data + 8, out.count);
    *count = out.count;
    return out.data;
}
