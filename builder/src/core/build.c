/* build.c: checking the player's ROM and assembling the build.
 *
 * What the builder ships of a game is the game packed for each system (build.sh), without its data.
 * A build is a copy of that with the data, game.dat, put in:
 *
 *   Mac      Secret of Mana.app        Contents/Resources/game.dat, sealed anew
 *   iPhone   Secret of Mana.ipa        in the app, which is signed with the player's Xcode
 *                                      signing when this Mac has it (rb_ios_signing), else not
 *   Windows  Secret of Mana\           beside secretofmana.exe
 *   Linux    Secret of Mana/           beside secretofmana
 *   Android  Secret of Mana.apk        assets/game.dat, signed with the player's own key (apk.c)
 *
 * The data is made here, by the converter of native/som/tools/convert: the same file for every
 * system, and always the same bytes from the same ROM, so it is checked before it is used.
 *
 * The build is made in a hidden folder beside its destination and renamed into place when
 * complete; an earlier build is replaced only when it carries this builder's marker. On Windows
 * and Linux the game keeps its saved games in its own folder, in "save": that folder goes over
 * into the new build, and back should the new one not get into place. */
#include <stdlib.h>
#include <string.h>
#include "rb_int.h"
#include "som_convert.h"
#include "games.h"              /* made by build.sh: the MD5 of each game's data */

#define MARKER ".secret-of-mana-builder"
#define APK_MARKER "assets/secret-of-mana-builder.txt"
#define PACK "game.dat"
#define SAVES "save"            /* the game's own folder for its saved games (nshvc_game.save_in_game_folder) */

#if defined(__APPLE__)
enum { HERE = RB_MACOS };
#elif defined(_WIN32)
enum { HERE = RB_WINDOWS };
#else
enum { HERE = RB_LINUX };
#endif

static const struct {
    const char *name, *dir, *exe, *what, *rom, *md5, *data_md5;
} k_game[RB_GAMES] = {
    { "Secret of Mana", "us", "secretofmana", "The 1993 Super NES game in English, from your cartridge ROM (USA).",
      "Secret of Mana (USA)", "10a894199a9adc50ff88815fd9853e19", RB_US_DATA_MD5 },
    { "Seiken Densetsu 2", "jp", "seikendensetsu2", "The same game as released first, for the Super Famicom, in Japanese, from your "
      "cartridge ROM (Japan).", "Seiken Densetsu 2 (Japan)", "0836745a2275bad48e0f98a7925fe4a2", RB_JP_DATA_MD5 },
};

static const struct { const char *name, *arg, *dir, *ext; } k_target[RB_TARGETS] = {
    { "Mac", "mac", "mac", ".app" },
    { "iPhone and iPad", "ios", "ios", ".ipa" },
    { "Windows", "windows", "windows", "" },
    { "Linux", "linux", "linux", "" },
    { "Android", "android", "android.apk", ".apk" },
};

const char *rb_game_name(int g) { return k_game[g].name; }
const char *rb_game_what(int g) { return k_game[g].what; }
const char *rb_rom_name(int g) { return k_game[g].rom; }
const char *rb_rom_md5(int g) { return k_game[g].md5; }
const char *rb_target_name(int t) { return k_target[t].name; }

int rb_targets(int out[RB_TARGETS])
{
    int n = 0;
    out[n++] = HERE;
    if ((int)HERE == RB_MACOS)
        out[n++] = RB_IOS;
    out[n++] = RB_ANDROID;
    return n;
}

int rb_target_arg(const char *s)
{
    int t[RB_TARGETS], n = rb_targets(t), i;
    for (i = 0; i < n; i++)
        if (!strcmp(s, k_target[t[i]].arg))
            return t[i];
    return -1;
}

int rb_game_arg(const char *s) { return !strcmp(s, "us") ? RB_US : !strcmp(s, "jp") ? RB_JP : -1; }

const char *rb_output_name(int g, int t)
{
    static char buf[RB_GAMES][RB_TARGETS][64];
    snprintf(buf[g][t], sizeof buf[g][t], "%s%s", k_game[g].name, k_target[t].ext);
    return buf[g][t];
}

void rb_output_path(const rb_job *job, char *out, size_t n)
{
    char dest[2048];
    rb_abspath(dest, sizeof dest, job->dest_dir);
    rb_join(out, n, dest, rb_output_name(job->game, job->target));
}

/* where a build's program is in it (`root`: the build) */
static void program_in(int g, int t, const char *root, char *out, size_t n)
{
    char rel[128];
    snprintf(rel, sizeof rel, "%s%s%s", t == RB_MACOS ? "Contents/MacOS/" : "", k_game[g].exe, t == RB_WINDOWS ? ".exe" : "");
    rb_join(out, n, root, rel);
}

void rb_program_path(const rb_job *job, char *out, size_t n)
{
    char root[2048];
    rb_output_path(job, root, sizeof root);
    program_in(job->game, job->target, root, out, n);
}

/* ---- the ROM ----------------------------------------------------------------------------- */
static void md5_of(const uint8_t *p, size_t n, char hex[33])
{
    rb_md5 m;
    uint8_t d[16];
    rb_md5_init(&m);
    rb_md5_update(&m, p, n);
    rb_md5_final(&m, d);
    rb_md5_hex(d, hex);
}

/* the file, read, without a copier's header, checked against the game; NULL: it cannot be read, or is
 * no ROM of this size */
static uint8_t *load_rom(const char *path, int game, rb_check *c)
{
    enum { HEADER = 512 };
    size_t n = 0;
    uint8_t *r;
    char md5[33];
    int g, header;
    memset(c, 0, sizeof *c);
    if (rb_file_size(path) > 16 * (uint64_t)SOM_ROM_BYTES) {        /* (not read whole to say so) */
        snprintf(c->note, sizeof c->note, "This is not %s, which has 2 MB.", k_game[game].rom);
        return NULL;
    }
    if (!(r = rb_read_file(path, &n))) {
        snprintf(c->note, sizeof c->note, "The file could not be read.");
        return NULL;
    }
    md5_of(r, n, c->md5);
    header = n == SOM_ROM_BYTES + HEADER;
    if (header)
        memmove(r, r + HEADER, n -= HEADER);
    if (n == SOM_ROM_BYTES) {
        md5_of(r, n, md5);
        if (!strcmp(md5, k_game[game].md5)) {
            c->ok = 1;
            if (header)
                snprintf(c->note, sizeof c->note, "%s with a copier's header: without it, its MD5 is the expected one.", k_game[game].rom);
            return r;
        }
        for (g = 0; g < RB_GAMES; g++)
            if (!strcmp(md5, k_game[g].md5))
                snprintf(c->note, sizeof c->note, "This is %s. To build %s, go back and choose it.", k_game[g].rom, k_game[g].name);
    }
    if (n > 4 && !memcmp(r, "PK\3\4", 4))
        snprintf(c->note, sizeof c->note, "This is a zip: unzip it and choose the ROM that is in it.");
    else if (!c->note[0])
        snprintf(c->note, sizeof c->note, "This is not %s, or it is a changed copy.", k_game[game].rom);
    free(r);
    return NULL;
}

int rb_check_rom(const char *path, int game, rb_check *out)
{
    free(load_rom(path, game, out));
    return out->ok;
}

int rb_game_of(const char *path)
{
    rb_check c;
    int g;
    for (g = 0; g < RB_GAMES; g++)
        if (rb_check_rom(path, g, &c))
            return g;
    return -1;
}

/* ---- the output ------------------------------------------------------------------------- */
/* a game's piece of what the builder ships */
static void shipped(int g, const char *name, char *out, size_t n)
{
    char dir[2048], game[2048];
    rb_host_games(dir, sizeof dir);
    rb_join(game, sizeof game, dir, k_game[g].dir);
    rb_join(out, n, game, name);
}

#ifdef __APPLE__
static int ios_sign(int game, const char *verb, const char *app, char *out, size_t n)
{
    char dir[2048], sh[2048];
    const char *argv[] = { "sh", sh, verb, k_game[game].exe, app, NULL };
    rb_host_games(dir, sizeof dir);
    rb_join(sh, sizeof sh, dir, "ios_sign.sh");
    return rb_run("/bin/sh", argv, NULL, NULL, out, n) == 0;
}
#endif

int rb_ios_signing(int game, char *desc, size_t n)
{
#ifdef __APPLE__
    char line[2048];
    if (!ios_sign(game, "check", NULL, line, sizeof line) || !line[0])
        return 0;
    line[strcspn(line, "\t\n")] = 0;                        /* the certificate's name */
    snprintf(desc, n, "%s", line);
    return 1;
#else
    (void)game, (void)desc, (void)n;
    return 0;
#endif
}

/* the app inside the .ipa */
static void ios_app(int g, const char *root, char *out, size_t n)
{
    char rel[128];
    snprintf(rel, sizeof rel, "Payload/%s.app", k_game[g].name);
    rb_join(out, n, root, rel);
}

/* where a folder's data goes: the Mac app's Resources, the iPhone's app, the folder itself */
static void data_dir(int g, int t, const char *root, char *out, size_t n)
{
    if (t == RB_MACOS)
        rb_join(out, n, root, "Contents/Resources");
    else if (t == RB_IOS)
        ios_app(g, root, out, n);
    else
        snprintf(out, n, "%s", root);
}

/* an .ipa is a zip: this builder's has its marker among the names */
static int ipa_ours(int g, const char *path)
{
    char name[160];
    size_t n = 0, i, k = (size_t)snprintf(name, sizeof name, "Payload/%s.app/" MARKER, k_game[g].name);
    char *d = rb_read_file(path, &n);
    int ours = 0;
    for (i = 0; d && !ours && i + k <= n; i++)
        ours = d[i] == 'P' && !memcmp(d + i, name, k);
    free(d);
    return ours;
}

int rb_output_exists(const rb_job *job, int *ours)
{
    char out[2048], dir[2048], mk[2048];
    rb_output_path(job, out, sizeof out);
    if (!rb_exists(out))
        return 0;
    if (ours) {
        if (job->target == RB_IOS) {
            *ours = ipa_ours(job->game, out);
        } else if (job->target == RB_ANDROID) {
            *ours = rb_apk_has(out, APK_MARKER);
        } else {
            data_dir(job->game, job->target, out, dir, sizeof dir);
            rb_join(mk, sizeof mk, dir, MARKER);
            *ours = rb_exists(mk);
        }
    }
    return 1;
}

/* ---- the build ---------------------------------------------------------------------------- */
typedef struct ctx {
    const rb_job *job;
    rb_progress cb;
    void *cctx;
    volatile int *cancel;
    char *err;
    size_t errlen;
    char out[2048];             /* where the build will be */
    char root[2048];            /* the hidden folder it is made in */
    char old[2048];             /* and the one the earlier build waits in while the new one takes its place */
    uint8_t *data;              /* game.dat */
    size_t data_n;
} ctx;

/* the next step; 0: the player has stopped the build */
static int step(ctx *c, double f, const char *s)
{
    if (c->cancel && *c->cancel) {
        rb_err(c->err, c->errlen, "stopped");
        return 0;
    }
    if (c->cb)
        c->cb(c->cctx, f, s);
    return 1;
}

static int fail(ctx *c, const char *what, const char *path)
{
    rb_err(c->err, c->errlen, "%s %s", what, path);
    return 0;
}

/* what a build that stopped between the two moves of place() left: the earlier build, back where it was,
 * its saved games with it */
static int recover(ctx *c)
{
    char from[2048], to[2048];
    if (!rb_exists(c->old))
        return 1;
    rb_join(from, sizeof from, c->root, SAVES);
    rb_join(to, sizeof to, c->old, SAVES);
    if (rb_is_dir(from) && !rb_exists(to) && !rb_rename(from, to))
        return fail(c, "cannot move the saved games of an earlier build from", from);
    if (!rb_exists(c->out))
        return rb_rename(c->old, c->out) ? 1 : fail(c, "cannot bring back the earlier build from", c->old);
    if (rb_exists(to))
        return fail(c, "a build was interrupted; move away the saved games it left in", to);
    return rb_rmtree(c->old) ? 1 : fail(c, "cannot clear", c->old);
}

/* the hidden folder, with the game in it */
static int stage(ctx *c)
{
    char dest[2048], hidden[128], from[2048], to[2048];
    int g = c->job->game, t = c->job->target;
    rb_abspath(dest, sizeof dest, c->job->dest_dir);
    if (!rb_is_dir(dest) && !rb_mkdirs(dest))
        return fail(c, "cannot make the folder", dest);
    snprintf(hidden, sizeof hidden, ".%s.building", rb_output_name(g, t));
    rb_join(c->root, sizeof c->root, dest, hidden);
    snprintf(hidden, sizeof hidden, ".%s.earlier", rb_output_name(g, t));
    rb_join(c->old, sizeof c->old, dest, hidden);
    if (!recover(c))
        return 0;
    if (rb_exists(c->root) && !rb_rmtree(c->root))          /* a build that stopped partway */
        return fail(c, "cannot clear", c->root);
    if (!rb_mkdirs(c->root))
        return fail(c, "cannot write in (is it writable?)", dest);
    if (t == RB_ANDROID)
        return 1;                                           /* (made whole in finish) */
    shipped(g, k_target[t].dir, from, sizeof from);
    if (!rb_is_dir(from))
        return fail(c, "the builder is missing a part of itself; download it again, and unzip all of it. Missing:", from);
    if (t == RB_IOS)
        ios_app(g, c->root, to, sizeof to);
    else
        snprintf(to, sizeof to, "%s", c->root);
    if (!rb_copy_tree(from, to))
        return fail(c, "cannot copy the game to", to);
    return 1;
}

/* the ROM's data as the game uses it */
static int convert(ctx *c)
{
    int g = c->job->game;
    char why[512] = "", md5[33];
    rb_check ck;
    uint8_t *rom = load_rom(c->job->rom, g, &ck);
    if (!rom) {
        rb_err(c->err, c->errlen, "%s: %s", c->job->rom, ck.note);
        return 0;
    }
    c->data = som_convert(rom, g == RB_JP, &c->data_n, why, sizeof why, NULL);
    free(rom);
    if (!c->data)
        return fail(c, "converting the game's data failed:", why);
    md5_of(c->data, c->data_n, md5);
    if (strcmp(md5, k_game[g].data_md5))
        return fail(c, "the converted data is not what it should be, MD5", md5);
    return 1;
}

static int android(ctx *c, const char *staged)
{
    static const char ver[] = RB_PRODUCT " " RB_VERSION "\n";
    char from[2048];
    rb_asset add[2] = { { APK_MARKER, ver, sizeof ver - 1 }, { "assets/" PACK, NULL, 0 } };
    add[1].data = c->data;
    add[1].n = c->data_n;
    shipped(c->job->game, k_target[RB_ANDROID].dir, from, sizeof from);
    if (!rb_exists(from))
        return fail(c, "the builder is missing a part of itself; download it again, and unzip all of it. Missing:", from);
    return rb_apk_make(from, add, 2, staged, c->err, c->errlen);
}

#ifdef __APPLE__
static int run_tool(ctx *c, const char *const argv[], const char *what)
{
    char out[2048];
    size_t k;
    if (rb_run(argv[0], argv, NULL, NULL, out, sizeof out) == 0)
        return 1;
    k = strlen(out);
    rb_err(c->err, c->errlen, "%s failed: %s", what, k > 600 ? out + k - 600 : out);
    return 0;
}

static int apple(ctx *c, const char *staged)
{
    char app[2048], payload[2048], who[512], out[2048];
    if (c->job->target == RB_MACOS) {                       /* sealed as a whole, by nobody (ad hoc) */
        const char *argv[] = { "/usr/bin/codesign", "--force", "--sign", "-", c->root, NULL };
        return step(c, 0.92, "Signing the app") && run_tool(c, argv, "signing the app");
    }
    ios_app(c->job->game, c->root, app, sizeof app);
    if (rb_ios_signing(c->job->game, who, sizeof who)) {
        size_t k;
        if (!step(c, 0.90, "Signing the app with your Xcode signing"))
            return 0;
        if (!ios_sign(c->job->game, "sign", app, out, sizeof out)) {
            k = strlen(out);
            rb_err(c->err, c->errlen, "signing the app with \"%s\" failed; check your certificate in Xcode. %s", who,
                   k > 500 ? out + k - 500 : out);
            return 0;
        }
    }
    rb_join(payload, sizeof payload, c->root, "Payload");
    {
        const char *argv[] = { "/usr/bin/ditto", "-c", "-k", "--norsrc", "--keepParent", payload, staged, NULL };
        return step(c, 0.94, "Packing the .ipa") && run_tool(c, argv, "packing the .ipa");
    }
}
#endif

/* moved into place. An earlier build is set aside first, whole, its saved games are moved to the new one, and all of it comes back
 * when the new one cannot take its place. One that is running cannot be moved on Windows. */
static int place(ctx *c, const char *staged)
{
    char kept[2048], fresh[2048];
    int ours = 0, t = c->job->target, was = rb_output_exists(c->job, &ours), saves;
    if (was && !ours) {
        rb_err(c->err, c->errlen, "%s already exists and was not made by this builder; move it away or pick another folder", c->out);
        return 0;
    }
    if (was && !rb_rename(c->out, c->old))
        return fail(c, "cannot replace the earlier build (is the game running?) at", c->out);
    rb_join(kept, sizeof kept, c->old, SAVES);
    rb_join(fresh, sizeof fresh, staged, SAVES);
    saves = was && (t == RB_WINDOWS || t == RB_LINUX) && rb_is_dir(kept);
    if (saves && !rb_rename(kept, fresh)) {
        rb_rename(c->old, c->out);
        return fail(c, "cannot move the saved games (is the game running?) in", c->out);
    }
    if (!rb_rename(staged, c->out)) {
        if (saves)
            rb_rename(fresh, kept);
        if (was)
            rb_rename(c->old, c->out);
        return fail(c, "cannot move the build into place at", c->out);
    }
    if (was)
        rb_rmtree(c->old);                                  /* (its saved games are out of it) */
    return 1;
}

/* the data put in, the whole sealed and moved into place */
static int finish(ctx *c)
{
    char dir[2048], to[2048], staged[2048];
    int g = c->job->game, t = c->job->target;
    int file = t == RB_IOS || t == RB_ANDROID;              /* the build is one file, made in the folder */
    if (file)
        rb_join(staged, sizeof staged, c->root, t == RB_IOS ? "game.ipa" : "game.apk");
    else
        snprintf(staged, sizeof staged, "%s", c->root);
    if (t == RB_ANDROID) {
        if (!step(c, 0.85, "Packing and signing the .apk") || !android(c, staged))
            return 0;
    } else {
        data_dir(g, t, c->root, dir, sizeof dir);
        rb_join(to, sizeof to, dir, PACK);
        if (!rb_write_file(to, c->data, c->data_n))
            return fail(c, "cannot write (is the disk full?)", to);
        rb_join(to, sizeof to, dir, MARKER);
        if (!rb_write_file(to, RB_VERSION "\n", strlen(RB_VERSION "\n")))
            return fail(c, "cannot write", to);
    }
#ifdef __APPLE__
    if (t != RB_ANDROID && !apple(c, staged))
        return 0;
#endif
    if (!step(c, 0.98, "Moving the build into place") || !place(c, staged))
        return 0;
    if (file)
        rb_rmtree(c->root);
    return 1;
}

int rb_build(const rb_job *job, rb_progress cb, void *cctx, volatile int *cancel, char *err, size_t errlen)
{
    ctx c;
    char say[128];
    int ok;
    memset(&c, 0, sizeof c);
    c.job = job;
    c.cb = cb;
    c.cctx = cctx;
    c.cancel = cancel;
    c.err = err;
    c.errlen = errlen;
    if (err && errlen)
        err[0] = 0;
    rb_output_path(job, c.out, sizeof c.out);
    snprintf(say, sizeof say, "Converting %s's data from the ROM", k_game[job->game].name);
    ok = step(&c, 0.02, "Copying the game") && stage(&c) &&
         step(&c, 0.30, say) && convert(&c) &&
         step(&c, 0.80, "Putting the data in") && finish(&c);
    free(c.data);
    if (!ok) {
        if (c.root[0])
            rb_rmtree(c.root);                              /* leave nothing half-made behind */
        if (err && errlen && !err[0])
            rb_err(err, errlen, "the build failed");
    } else if (cb) {
        cb(cctx, 1.0, "Done");
    }
    return ok;
}
