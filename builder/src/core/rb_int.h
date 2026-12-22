/* rb_int.h: what the core's files share. */
#ifndef RB_INT_H
#define RB_INT_H

#include <stdio.h>
#include "rb.h"

#ifdef _WIN32
#define RB_SEP '\\'
#else
#define RB_SEP '/'
#endif
#ifndef RB_VERSION
#define RB_VERSION "0.0"
#endif

/* ---- files (util.c): UTF-8 paths on every system ---------------------------------- */
FILE    *rb_fopen(const char *path, const char *mode);
uint64_t rb_file_size(const char *path);              /* 0 when missing */
int      rb_is_dir(const char *path);
int      rb_exists(const char *path);
int      rb_mkdirs(const char *path);                 /* mkdir -p; 1 on success */
int      rb_rmtree(const char *path);                 /* rm -rf; 1 on success */
int      rb_rename(const char *from, const char *to);
int      rb_write_file(const char *path, const void *p, size_t n);
int      rb_write_private(const char *path, const void *p, size_t n);  /* a new file only this user reads */
void    *rb_read_file(const char *path, size_t *n);   /* malloc'd; NULL when unreadable */
void     rb_join(char *out, size_t n, const char *a, const char *b);
void     rb_dirname(char *out, size_t n, const char *path);
void     rb_abspath(char *out, size_t n, const char *path);
int      rb_set_exec(const char *path);               /* chmod 755 (POSIX) */
int      rb_copy_file(const char *from, const char *to);
int      rb_copy_tree(const char *from, const char *to);   /* cp -R of a folder */
int      rb_random(void *p, size_t n);                /* from the system; 1 on success */
void     rb_user_dir(char *out, size_t n);            /* the builder's own folder among the user's */
/* a program run to its end: exe with argv (NULL-ended, argv[0] the exe's name) in the folder cwd (NULL: ours),
 * `NAME=value` strings of env (NULL-ended, or NULL) added to its environment, what it printed (both streams;
 * the last n-1 bytes) in out; its exit status, -1 when it could not run or did not exit */
int      rb_run(const char *exe, const char *const argv[], const char *cwd, const char *const env[], char *out, size_t n);
void     rb_err(char *err, size_t errlen, const char *fmt, ...);

/* ---- SHA-256 and ECDSA over P-256 (sign.c) ------------------------------------------- */
typedef struct rb_sha256 { uint32_t h[8]; uint64_t len; uint8_t buf[64]; } rb_sha256;
void rb_sha256_init(rb_sha256 *s);
void rb_sha256_update(rb_sha256 *s, const void *p, size_t n);
void rb_sha256_final(rb_sha256 *s, uint8_t out[32]);
/* the public point (x, y; 32 bytes each, big-endian) of a private key; 0: it is no key */
int  rb_p256_public(const uint8_t key[32], uint8_t pub[64]);
/* r and s for a hash, the nonce by RFC 6979; the result is checked before it is given; 0: failed */
int  rb_p256_sign(const uint8_t key[32], const uint8_t hash[32], uint8_t rs[64]);
int  rb_p256_verify(const uint8_t pub[64], const uint8_t hash[32], const uint8_t rs[64]);

/* ---- Android packages (apk.c) -------------------------------------------------------- */
typedef struct rb_asset { const char *name; const void *data; size_t n; } rb_asset;
/* the package at `from`, not signed, with files added to it as they are (their whole names, "assets/..."),
 * signed with this player's key (made when there is none), to `to` */
int  rb_apk_make(const char *from, const rb_asset *add, int nadd, const char *to, char *err, size_t errlen);
/* 1 when the package has a file of that name */
int  rb_apk_has(const char *path, const char *name);

#endif
