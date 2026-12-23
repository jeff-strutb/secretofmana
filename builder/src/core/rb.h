/* rb.h: the release builder's core, shared by the macOS, Windows and Linux front ends.
 *
 * The builder turns the player's own cartridge ROM into a build of the native game (native/som).
 * The code ships inside the builder, built with none of the cartridges' data in it. The data comes
 * from what the player provides, each file checked by MD5: Secret of Mana (USA), which the game is;
 * with it, for those who have them, Seiken Densetsu 2 (Japan) for the Japanese language, and the patch
 * of the hack "Secret of Mana, Turbo" for its pictures and tidied maps. The converter
 * (native/som/tools/convert), which is part of the builder, turns them into one game.dat, which goes
 * into the build beside the game. The result needs none of them.
 *
 * It is for the system the builder runs on, or for a phone or tablet:
 *   macOS     the Mac (.app), iPhone and iPad (.ipa), Android (.apk)
 *   Windows   Windows (a folder), Android
 *   Linux     Linux (a folder), Android
 * One conversion serves them all.
 *
 * Paths are UTF-8 everywhere. rb_build reports progress through an rb_progress and stops
 * at the next step (with an error) when *cancel becomes nonzero. */
#ifndef RB_H
#define RB_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RB_PRODUCT "Secret of Mana Builder"
#define RB_GAME "Secret of Mana"

/* what the player provides: the first is needed, the others add to it */
enum { RB_ROM_US, RB_ROM_JP, RB_PATCH, RB_FILES };
/* what the build is for */
enum { RB_MACOS, RB_IOS, RB_WINDOWS, RB_LINUX, RB_ANDROID, RB_TARGETS };

typedef void (*rb_progress)(void *ctx, double fraction, const char *status);

const char *rb_file_name(int file);           /* "Secret of Mana (USA)" / "Seiken Densetsu 2 (Japan)" / "SoM Turbo.231108.zps" */
const char *rb_file_title(int file);          /* the same with what it is, for its line on the page */
const char *rb_file_md5(int file);
const char *rb_target_name(int target);       /* "Mac" / "iPhone and iPad" / "Windows" / "Linux" / "Android" */
/* what this system's builder builds for, its own system first; how many */
int rb_targets(int out[RB_TARGETS]);
/* what the build is called in its folder: "Secret of Mana.app", ".ipa", ".apk", or the
 * folder "Secret of Mana" */
const char *rb_output_name(int target);

/* ---- checking what the player provides ---------------------------------------- */
typedef struct rb_check {
    int  ok;                  /* the file is the one asked for */
    char md5[33];             /* the file's MD5, as it is */
    char note[256];           /* why it is not, or how it was taken (a copier's header) */
} rb_check;

/* one of the files above; a ROM with or without the 512 bytes a copier put before it */
int rb_check_file(const char *path, int file, rb_check *out);
int rb_file_of(const char *path);             /* which of them the file is, -1 none */

/* ---- building ---------------------------------------------------------------------- */
typedef struct rb_job {
    int         target;       /* one of rb_targets */
    const char *file[RB_FILES];     /* NULL or "": not provided, which only the first cannot be */
    const char *dest_dir;     /* the folder the build goes into */
} rb_job;

/* 1 when dest_dir already holds this target's output; *ours is 1 when this
 * builder made it (it then may be replaced) */
int rb_output_exists(const rb_job *job, int *ours);
/* the whole build; 1 on success, else 0 with the reason in err */
int rb_build(const rb_job *job, rb_progress cb, void *ctx, volatile int *cancel, char *err, size_t errlen);
/* where the build went (dest_dir/rb_output_name) */
void rb_output_path(const rb_job *job, char *out, size_t n);
/* the program in it to run (Windows, Linux) */
void rb_program_path(const rb_job *job, char *out, size_t n);

/* the iPhone build's signing: the player's own Xcode signing when this Mac has it (a
 * certificate with a provisioning profile for it): 1 and its description ("Apple
 * Development: Name (ID)") in desc; 0 when the build will be an unsigned .ipa. macOS only. */
int rb_ios_signing(char *desc, size_t n);
/* the Android build's signing: the file with this player's own key, made with the first
 * Android build. Android takes a newer build over an older one only with the same key. */
void rb_android_key_path(char *out, size_t n);

/* a build without a window: --cli --target NAME --rom FILE [--rom FILE...] --dest DIR; the exit status */
int rb_cli(int argc, char **argv);
/* the target an argument names ("mac", "ios", "windows", "linux", "android"), -1 none of this system's */
int rb_target_arg(const char *s);

/* ---- what the pages say (text.c) -------------------------------------------------- */
const char *rb_what(void);                    /* what the builder does, for the first page */
const char *rb_target_what(int target);       /* what is made, and what runs it */
const char *rb_files_what(void);
const char *rb_file_adds(int file);           /* what the file is for */
/* how a file's check went, its own MD5 with it where that is not the one expected */
void rb_check_text(int file, const char *name, const rb_check *c, char *out, size_t n);
const char *rb_saves_kept(int target);        /* before an earlier build is replaced */
/* how to play or install a finished build; is_signed: an iPhone's, by rb_ios_signing's */
void rb_ready_text(int target, int is_signed, char *out, size_t n);

/* ---- supplied by each front end -------------------------------------------------- */
/* the folder with the game the builder ships: in it mac/, ios/, windows/, linux/ (those this
 * system builds for) and android.apk */
void rb_host_game(char *path, size_t n);

/* ---- MD5 (md5.c) ------------------------------------------------------------------ */
typedef struct rb_md5 { uint32_t a, b, c, d; uint64_t len; uint8_t buf[64]; } rb_md5;
void rb_md5_init(rb_md5 *m);
void rb_md5_update(rb_md5 *m, const void *p, size_t n);
void rb_md5_final(rb_md5 *m, uint8_t out[16]);
void rb_md5_hex(const uint8_t d[16], char out[33]);

#ifdef __cplusplus
}
#endif
#endif
