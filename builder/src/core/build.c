/* build.c: checking what the player provides and assembling the build.
 *
 * What the builder ships is the game packed for each system (build.sh), without its data.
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
 * system, one part for each file the player provides, and always the same bytes from the same file, so
 * each part is checked before it is used.
 *
 * The build is made in a hidden folder beside its destination and renamed into place when
 * complete; an earlier build is replaced only when it carries this builder's marker. On Windows
 * and Linux the game keeps its saved games in its own folder, in "save": that folder goes over
 * into the new build, and back should the new one not get into place. */
#include <stdlib.h>
#include <string.h>
#include "rb_int.h"
#include "som_convert.h"
#include "data_md5.h"           /* made by build.sh: the MD5 of what is made of each file */

#define MARKER ".secret-of-mana-builder"
#define APK_MARKER "assets/secret-of-mana-builder.txt"
#define PROGRAM "secretofmana"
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
    const char *name, *title, *md5, *data_md5;
} k_file[RB_FILES] = {
    { "Secret of Mana (USA)", "Secret of Mana (USA): cartridge ROM", "10a894199a9adc50ff88815fd9853e19", RB_US_DATA_MD5 },
    { "Seiken Densetsu 2 (Japan)", "Seiken Densetsu 2 (Japan): cartridge ROM", "0836745a2275bad48e0f98a7925fe4a2", RB_JP_DATA_MD5 },
    { "SoM Turbo.231108.zps", "Secret of Mana, Turbo: SoM Turbo.231108.zps", "8d3dad29e4c01e04132e403af203bc4a", RB_PATCH_DATA_MD5 },
};

static const struct { const char *name, *arg, *dir, *ext; } k_target[RB_TARGETS] = {
    { "Mac", "mac", "mac", ".app" },
    { "iPhone and iPad", "ios", "ios", ".ipa" },
    { "Windows", "windows", "windows", "" },
    { "Linux", "linux", "linux", "" },
    { "Android", "android", "android.apk", ".apk" },
};

const char *rb_file_name(int f) { return k_file[f].name; }
const char *rb_file_title(int f) { return k_file[f].title; }
const char *rb_file_md5(int f) { return k_file[f].md5; }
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

const char *rb_output_name(int t)
{
    static char buf[RB_TARGETS][64];
    snprintf(buf[t], sizeof buf[t], "%s%s", RB_GAME, k_target[t].ext);
    return buf[t];
}

void rb_output_path(const rb_job *job, char *out, size_t n)
{
    char dest[2048];
    rb_abspath(dest, sizeof dest, job->dest_dir);
    rb_join(out, n, dest, rb_output_name(job->target));
}

/* where a build's program is in it (`root`: the build) */
static void program_in(int t, const char *root, char *out, size_t n)
{
    char rel[128];
    snprintf(rel, sizeof rel, "%s%s%s", t == RB_MACOS ? "Contents/MacOS/" : "", PROGRAM, t == RB_WINDOWS ? ".exe" : "");
    rb_join(out, n, root, rel);
}

void rb_program_path(const rb_job *job, char *out, size_t n)
{
    char root[2048];
    rb_output_path(job, root, sizeof root);
    program_in(job->target, root, out, n);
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

/* the file, read, a ROM without a copier's header, checked; NULL: it cannot be read, or is not the one asked for */
static uint8_t *load_file(const char *path, int file, rb_check *c, size_t *size)
{
    enum { HEADER = 512 };
    size_t n = 0;
    uint8_t *r;
    char md5[33];
    int f, header;
    memset(c, 0, sizeof *c);
    if (rb_file_size(path) > 16 * (uint64_t)SOM_ROM_BYTES) {        /* (not read whole to say so) */
        snprintf(c->note, sizeof c->note, "This is not %s: it is far too large.", k_file[file].name);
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
    md5_of(r, n, md5);
    if (!strcmp(md5, k_file[file].md5)) {
        c->ok = 1;
        if (header)
            snprintf(c->note, sizeof c->note, "It has a copier's header, which is left out.");
        *size = n;
        return r;
    }
    for (f = 0; f < RB_FILES; f++)
        if (!strcmp(md5, k_file[f].md5))
            snprintf(c->note, sizeof c->note, "This is %s, which has a place of its own.", k_file[f].name);
    if (n > 4 && !memcmp(r, "PK\3\4", 4))
        snprintf(c->note, sizeof c->note, "This is a zip: unzip it and choose the file that is in it.");
    else if (!c->note[0])
        snprintf(c->note, sizeof c->note, "This is not %s, or it is a changed copy.", k_file[file].name);
    free(r);
    return NULL;
}

int rb_check_file(const char *path, int file, rb_check *out)
{
    size_t n;
    free(load_file(path, file, out, &n));
    return out->ok;
}

int rb_file_of(const char *path)
{
    rb_check c;
    int f;
    for (f = 0; f < RB_FILES; f++)
        if (rb_check_file(path, f, &c))
            return f;
    return -1;
}

/* ---- the output ------------------------------------------------------------------------- */
/* a piece of what the builder ships */
static void shipped(const char *name, char *out, size_t n)
{
    char dir[2048];
    rb_host_game(dir, sizeof dir);
    rb_join(out, n, dir, name);
}

#ifdef __APPLE__
static int ios_sign(const char *verb, const char *app, char *out, size_t n)
{
    char sh[2048];
    const char *argv[] = { "sh", sh, verb, PROGRAM, app, NULL };
    shipped("ios_sign.sh", sh, sizeof sh);
    return rb_run("/bin/sh", argv, NULL, NULL, out, n) == 0;
}
#endif

int rb_ios_signing(char *desc, size_t n)
{
#ifdef __APPLE__
    char line[2048];
    if (!ios_sign("check", NULL, line, sizeof line) || !line[0])
        return 0;
    line[strcspn(line, "\t\n")] = 0;                        /* the certificate's name */
    snprintf(desc, n, "%s", line);
    return 1;
#else
    (void)desc, (void)n;
    return 0;
#endif
}

/* the app inside the .ipa */
static void ios_app(const char *root, char *out, size_t n) { rb_join(out, n, root, "Payload/" RB_GAME ".app"); }

/* where a folder's data goes: the Mac app's Resources, the iPhone's app, the folder itself */
static void data_dir(int t, const char *root, char *out, size_t n)
{
    if (t == RB_MACOS)
        rb_join(out, n, root, "Contents/Resources");
    else if (t == RB_IOS)
        ios_app(root, out, n);
    else
        snprintf(out, n, "%s", root);
}

/* an .ipa is a zip: this builder's has its marker among the names */
static int ipa_ours(const char *path)
{
    static const char name[] = "Payload/" RB_GAME ".app/" MARKER;
    size_t n = 0, i, k = sizeof name - 1;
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
            *ours = ipa_ours(out);
        } else if (job->target == RB_ANDROID) {
            *ours = rb_apk_has(out, APK_MARKER);
        } else {
            data_dir(job->target, out, dir, sizeof dir);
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
    int t = c->job->target;
    rb_abspath(dest, sizeof dest, c->job->dest_dir);
    if (!rb_is_dir(dest) && !rb_mkdirs(dest))
        return fail(c, "cannot make the folder", dest);
    snprintf(hidden, sizeof hidden, ".%s.building", rb_output_name(t));
    rb_join(c->root, sizeof c->root, dest, hidden);
    snprintf(hidden, sizeof hidden, ".%s.earlier", rb_output_name(t));
    rb_join(c->old, sizeof c->old, dest, hidden);
    if (!recover(c))
        return 0;
    if (rb_exists(c->root) && !rb_rmtree(c->root))          /* a build that stopped partway */
        return fail(c, "cannot clear", c->root);
    if (!rb_mkdirs(c->root))
        return fail(c, "cannot write in (is it writable?)", dest);
    if (t == RB_ANDROID)
        return 1;                                           /* (made whole in finish) */
    shipped(k_target[t].dir, from, sizeof from);
    if (!rb_is_dir(from))
        return fail(c, "the builder is missing a part of itself; download it again, and unzip all of it. Missing:", from);
    if (t == RB_IOS)
        ios_app(c->root, to, sizeof to);
    else
        snprintf(to, sizeof to, "%s", c->root);
    if (!rb_copy_tree(from, to))
        return fail(c, "cannot copy the game to", to);
    return 1;
}

/* one file's part of the game's data; `rom` and `american`: the American ROM and its part, once there */
static uint8_t *convert_file(ctx *c, int file, uint8_t **rom, const uint8_t *american, size_t *n)
{
    char why[512] = "", md5[33];
    const char *path = c->job->file[file];
    rb_check ck;
    size_t size = 0;
    uint8_t *part, *given = load_file(path, file, &ck, &size);
    if (!given) {
        rb_err(c->err, c->errlen, "%s: %s", path, ck.note);
        return NULL;
    }
    if (file == RB_PATCH)
        part = som_art(*rom, american, (const char *)given, size, n, why, sizeof why);
    else
        part = som_convert(given, file == RB_ROM_JP, n, why, sizeof why, NULL);
    if (file == RB_ROM_US)
        *rom = given;
    else
        free(given);
    if (!part) {
        fail(c, "converting the game's data failed:", why);
        return NULL;
    }
    md5_of(part, *n, md5);
    if (strcmp(md5, k_file[file].data_md5)) {
        free(part);
        fail(c, "the converted data is not what it should be, MD5", md5);
        return NULL;
    }
    return part;
}

/* what the player provides, as the game uses it: the parts one behind the other, the American one first */
static int convert(ctx *c)
{
    uint8_t *rom = NULL;
    int f, ok = 1;
    for (f = 0; ok && f < RB_FILES; f++) {
        size_t n = 0;
        uint8_t *part, *more;
        if (f != RB_ROM_US && (!c->job->file[f] || !c->job->file[f][0]))
            continue;
        if (!(ok = step(c, 0.30 + 0.15 * f, f == RB_PATCH ? "Converting the pictures and maps from the patch"
                                            : f == RB_ROM_JP ? "Converting the Japanese texts from the ROM"
                                            : "Converting the game's data from the ROM")))
            break;
        part = convert_file(c, f, &rom, c->data, &n);
        more = part ? realloc(c->data, c->data_n + n) : NULL;
        if (more) {
            memcpy(more + c->data_n, part, n);
            c->data = more;
            c->data_n += n;
        } else if (part) {
            rb_err(c->err, c->errlen, "out of memory");
        }
        ok = more != NULL;
        free(part);
    }
    free(rom);
    return ok;
}

static int android(ctx *c, const char *staged)
{
    static const char ver[] = RB_PRODUCT " " RB_VERSION "\n";
    char from[2048];
    rb_asset add[2] = { { APK_MARKER, ver, sizeof ver - 1 }, { "assets/" PACK, NULL, 0 } };
    add[1].data = c->data;
    add[1].n = c->data_n;
    shipped(k_target[RB_ANDROID].dir, from, sizeof from);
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
    ios_app(c->root, app, sizeof app);
    if (rb_ios_signing(who, sizeof who)) {
        size_t k;
        if (!step(c, 0.90, "Signing the app with your Xcode signing"))
            return 0;
        if (!ios_sign("sign", app, out, sizeof out)) {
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
    int t = c->job->target;
    int file = t == RB_IOS || t == RB_ANDROID;              /* the build is one file, made in the folder */
    if (file)
        rb_join(staged, sizeof staged, c->root, t == RB_IOS ? "game.ipa" : "game.apk");
    else
        snprintf(staged, sizeof staged, "%s", c->root);
    if (t == RB_ANDROID) {
        if (!step(c, 0.85, "Packing and signing the .apk") || !android(c, staged))
            return 0;
    } else {
        data_dir(t, c->root, dir, sizeof dir);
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
    ok = step(&c, 0.02, "Copying the game") && stage(&c) &&
         convert(&c) &&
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
