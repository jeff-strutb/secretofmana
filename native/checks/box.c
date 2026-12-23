/* box.c: plays a script (play.h) on the original, in the bsnes core. The core and the ROM are the user's own and are not in the repository.
 *   box CORE ROM SCRIPT OUTDIR
 */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"
#include "play.h"

static const char *out;
static __typeof__(&retro_serialize) keep_state;
static __typeof__(&retro_unserialize) take_state;
static __typeof__(&retro_serialize_size) state_size;
static uint8_t *ram;
static uint8_t rom[8 << 20];
static uint32_t picture[512 * 512];
static unsigned width, height, given;
static unsigned format = RETRO_PIXEL_FORMAT_0RGB1555;

static uint8_t at8(unsigned a) { return ram[a & 0x1FFFF]; }
static unsigned at16(unsigned a) { return at8(a) | at8(a + 1) << 8; }

long side_get(const char *name, int i)
{
    unsigned record = 0xE000 + 0x200 * (unsigned)i;

    if (!strcmp(name, "map")) return at16(0xDC);
    if (!strcmp(name, "door")) return at16(0x10E);
    if (!strcmp(name, "event")) return at8(0xD0);
    if (!strcmp(name, "leave")) return at8(0xFF);
    if (!strcmp(name, "bright")) return at8(0xE6) & 0x80 ? 0 : at8(0xE6);
    if (!strcmp(name, "turn")) return at8(0x56);
    if (!strcmp(name, "count")) return at16(0xF4);
    if (!strcmp(name, "led")) return (at16(0xD4) & 0x1FFF) >> 9;
    if (!strcmp(name, "money")) return at16(0xCC6A) | at8(0xCC6C) << 16;
    if (!strcmp(name, "flag")) return at8(0xCF00 + (unsigned)i);
    if (!strcmp(name, "s")) return at8(record) == 0 ? 0 : at8(record) & 0x80 ? 2 : 1;
    if (!strcmp(name, "x")) return at16(record + 2);
    if (!strcmp(name, "y")) return at16(record + 4);
    if (!strcmp(name, "d")) return at8(record + 0x10);
    if (!strcmp(name, "hp")) return at16(record + 0x182);
    if (!strcmp(name, "ram")) return at8((unsigned)i);
    if (!strcmp(name, "rnd")) return at8(0x3F0);
    fprintf(stderr, "box: no value %s\n", name);
    exit(2);
}

void side_touch(int finger, const char *where) { (void)finger; (void)where; }

void side_put(const char *name, int i, long value)
{
    unsigned record = 0xE000 + 0x200 * (unsigned)i;

    if (!strcmp(name, "door")) {                        /* as the event reader's use_door; the way back is not noted */
        const uint8_t *door = rom + 0x083000 + value * 4;

        ram[0x10E] = (uint8_t)value; ram[0x10F] = (uint8_t)(value >> 8);
        ram[0xDC] = door[0]; ram[0xDD] = door[1] & 1;
        ram[0xDE] = door[1] >> 1; ram[0xDF] = door[2]; ram[0xE0] = door[3];
        ram[0xFF] = 0x40; ram[0xE8] = 0;
    }
    else if (!strcmp(name, "event")) {                  /* as the event reader starts one */
        unsigned at = (value < 0x400 ? 0x090000 : 0x0A0000) + ((unsigned)value & 0x3FF) * 2, hero = 0xE000 + (at16(0xD4) & 0x1FFF);
        unsigned player = ram[hero + 0x2C] & 7;

        ram[0xD1] = rom[at]; ram[0xD2] = rom[at + 1]; ram[0xD3] = value < 0x400 ? 0xC9 : 0xCA;
        ram[0xD0] = 1;
        ram[0xCC] = ram[0xCD] = ram[0xCE] = 0;
        if (player) ram[0xD9 + player / 2] |= 0x80;
        ram[hero + 6] = ram[hero + 7] = ram[hero + 8] = 0;
        ram[0x3A] = 0; ram[0x3B] = ram[0xE600] == 1 ? 0x06 : 0;     /* the first one on the map besides the heroes is who started it */
    }
    else if (!strcmp(name, "x")) { ram[record + 2] = (uint8_t)value; ram[record + 3] = (uint8_t)(value >> 8); }
    else if (!strcmp(name, "y")) { ram[record + 4] = (uint8_t)value; ram[record + 5] = (uint8_t)(value >> 8); }
    else if (!strcmp(name, "hp")) { ram[record + 0x182] = (uint8_t)value; ram[record + 0x183] = (uint8_t)(value >> 8); }
    else if (!strcmp(name, "quit")) {
        ram[0xF1] = ram[0xD0] = ram[0x4E] = ram[0x3A] = ram[0x3B] = ram[0xCC] = ram[0xCD] = ram[0xCE] = 0;
        for (int i = 0; i < 3; i++) ram[0xD9 + i] &= 0x7F;
    }
    else if (!strcmp(name, "s")) ram[record] = (uint8_t)value;
    else if (!strcmp(name, "mp")) ram[record + 0x186] = (uint8_t)value;
    else if (!strcmp(name, "level")) ram[record + 0x181] = (uint8_t)value;
    else if (!strcmp(name, "spells")) memset(ram + record + 0x1C8, (int)value, 8);
    else if (!strcmp(name, "skills")) memset(ram + record + 0x1C0, (int)(value << 4 | value), 8);
    else if (!strcmp(name, "money")) { ram[0xCC6A] = (uint8_t)value; ram[0xCC6B] = (uint8_t)(value >> 8); ram[0xCC6C] = (uint8_t)(value >> 16); }
    else if (!strcmp(name, "flag")) ram[0xCF00 + i] = (uint8_t)value;
    else { fprintf(stderr, "box: cannot put %s\n", name); exit(2); }
}

/* The reader takes them out of memory that only the title uses. */
void side_orders(const unsigned char *orders, int bytes)
{
    enum { HERE = 0x1C00 };

    side_put("event", 0, 1);
    memcpy(ram + HERE, orders, (size_t)bytes);
    ram[0xD1] = HERE & 0xFF; ram[0xD2] = HERE >> 8; ram[0xD3] = 0x7E;
}

/* CHECK_STATE: the file of the state kept at `ready` */
void side_net(const char *what) { (void)what; fprintf(stderr, "box: no network\n"); exit(2); }
int side_kept(void)
{
    const char *path = getenv("CHECK_STATE");
    size_t size = state_size();
    void *state = malloc(size);
    FILE *f = path ? fopen(path, "rb") : NULL;
    int took = f && fread(state, 1, size, f) == size && take_state(state, size);

    if (f) fclose(f);
    free(state);
    return took;
}

void side_keep(void)
{
    const char *path = getenv("CHECK_STATE");
    size_t size = state_size();
    void *state = malloc(size);
    FILE *f = path && keep_state(state, size) ? fopen(path, "wb") : NULL;

    if (f) { fwrite(state, 1, size, f); fclose(f); }
    free(state);
}

/* The core shows the darker lights darker, as a television did; this gives back what the console had, in eight bits. */
static int console_light(unsigned shown)
{
    static const uint8_t lights[32] = { 0, 2, 5, 10, 16, 23, 30, 38, 47, 56, 66, 75, 87, 98, 109, 121, 132, 140, 148, 156, 165, 173, 181, 189,
                                        198, 206, 214, 222, 231, 239, 247, 255 };
    int i = 0;

    while (i < 31 && lights[i] < shown)
        i++;
    return i << 3 | i >> 2;
}

/* The original has none. */
void side_quick_save(const char *name) { (void)name; fprintf(stderr, "box: no quick save\n"); exit(2); }
void side_quick_load(void) { side_quick_save(""); }
void side_language(int japanese) { (void)japanese; }
void side_quick_hold(int held) { (void)held; side_quick_save(""); }

void side_shot(const char *name)
{
    char path[1024];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s.ppm", out, name);
    if (!width || !(f = fopen(path, "wb")))
        return;
    unsigned step = width >= 512 ? 2 : 1, down = height >= 448 ? 2 : 1;
    fprintf(f, "P6\n%u %u\n255\n", width / step, height / down);
    for (unsigned y = 0; y < height; y += down)
        for (unsigned x = 0; x < width; x += step)
            for (int part = 16; part >= 0; part -= 8) {     /* two half dots of the menus' fine picture make one */
                int a = console_light(picture[y * 512 + x] >> part & 255), b = console_light(picture[y * 512 + x + step - 1] >> part & 255);

                fputc((a + b) / 2, f);
            }
    fclose(f);
}

static bool environment(unsigned what, void *data)
{
    const char *how = getenv("ACCURATE") ? "OFF" : "ON";
    static const char *const speed[] = { "bsnes_ppu_fast", "bsnes_dsp_fast" };

    switch (what) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char **)data = out; return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: format = *(const unsigned *)data; return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: *(bool *)data = true; return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE:
        if (!strcmp(((struct retro_variable *)data)->key, "bsnes_blur_emulation")) { ((struct retro_variable *)data)->value = "OFF"; return true; }
        for (int i = 0; i < 2; i++)
            if (!strcmp(((struct retro_variable *)data)->key, speed[i])) { ((struct retro_variable *)data)->value = how; return true; }
        return false;
    }
    return false;
}

static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (!data) return;
    width = w > 512 ? 512 : w; height = h > 512 ? 512 : h;
    for (unsigned y = 0; y < height; y++)
        for (unsigned x = 0; x < width; x++) {
            const uint8_t *row = (const uint8_t *)data + y * pitch;
            uint32_t c;
            if (format == RETRO_PIXEL_FORMAT_XRGB8888) c = ((const uint32_t *)row)[x];
            else {
                uint16_t p = ((const uint16_t *)row)[x];
                unsigned r = format == RETRO_PIXEL_FORMAT_RGB565 ? p >> 11 : p >> 10 & 31, b = p & 31;
                unsigned g = format == RETRO_PIXEL_FORMAT_RGB565 ? p >> 6 & 31 : p >> 5 & 31;
                c = (r << 3 | r >> 2) << 16 | (g << 3 | g >> 2) << 8 | (b << 3 | b >> 2);
            }
            picture[y * 512 + x] = c;
        }
}
static void sample(int16_t l, int16_t r) { (void)l; (void)r; }
static size_t samples(const int16_t *d, size_t n) { (void)d; return n; }
static void poll(void) {}
static int16_t pad(unsigned port, unsigned device, unsigned index, unsigned id)
{
    unsigned bits = 0;

    (void)index;
    if (port || device != RETRO_DEVICE_JOYPAD) return 0;
    for (int i = 0; i < 12; i++) if (given >> (15 - i) & 1) bits |= 1u << i;
    return id == RETRO_DEVICE_ID_JOYPAD_MASK ? (int16_t)bits : (int16_t)(bits >> id & 1);
}

int main(int argc, char **argv)
{
    struct retro_game_info game = { 0 };
    char log[1024];

    if (argc != 5) { fprintf(stderr, "box CORE ROM SCRIPT OUTDIR\n"); return 2; }
    out = argv[4];
    void *core = dlopen(argv[1], RTLD_NOW);
    if (!core) { fprintf(stderr, "%s\n", dlerror()); return 2; }
#define GET(name) __typeof__(&name) p_##name = (__typeof__(&name))dlsym(core, #name)
    GET(retro_init); GET(retro_set_environment); GET(retro_set_video_refresh); GET(retro_set_audio_sample);
    GET(retro_set_audio_sample_batch); GET(retro_set_input_poll); GET(retro_set_input_state); GET(retro_load_game); GET(retro_run);
    GET(retro_get_memory_data);
    GET(retro_serialize); GET(retro_unserialize); GET(retro_serialize_size);
    keep_state = p_retro_serialize; take_state = p_retro_unserialize; state_size = p_retro_serialize_size;
    p_retro_set_environment(environment); p_retro_init();
    p_retro_set_video_refresh(video); p_retro_set_audio_sample(sample); p_retro_set_audio_sample_batch(samples);
    p_retro_set_input_poll(poll); p_retro_set_input_state(pad);
    FILE *f = fopen(argv[2], "rb");
    if (!f) { fprintf(stderr, "no ROM\n"); return 2; }
    game.path = argv[2]; game.data = rom; game.size = fread(rom, 1, sizeof rom, f);
    if (!p_retro_load_game(&game)) { fprintf(stderr, "the core refuses the ROM\n"); return 2; }
    ram = p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    if (!ram) {                         /* the core of the decompilations has a door of its own */
        uint8_t *(*memory)(const char *, size_t *) = (uint8_t *(*)(const char *, size_t *))dlsym(core, "snesbox_memory");
        size_t size;

        ram = memory ? memory("wram", &size) : NULL;
    }
    if (!ram) { fprintf(stderr, "no work RAM\n"); return 2; }
    snprintf(log, sizeof log, "%s/log.csv", out);
    play_open(argv[3], log);
    for (;;) { given = play_step(); p_retro_run(); }
}
