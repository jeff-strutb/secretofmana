/* main.c: the builder's Linux front end (GTK 3), on a desktop or a Steam Deck in its desktop mode.
 *
 *   1 which game: Secret of Mana (USA) or Seiken Densetsu 2 (Japan)
 *   2 what to build for: Linux or Android
 *   3 the player's ROM of that game, checked by MD5, and the folder to build into; only a ROM that
 *     matches is built from
 *   4 the build (core/build.c), with progress
 *   5 the result: the game's folder (its install.sh puts it among the desktop's applications,
 *     where Steam's Add a Non-Steam Game finds it) or the .apk and what to do with it, or the
 *     error that stopped it
 *
 * The games are plain files in the games folder: in the AppImage, usr/share/secret-of-mana-builder/games
 * beside usr/bin; else games/ beside the builder.
 *
 * Arguments fill in the choices, and --build starts the build:
 *   --game us|jp  --target linux|android  --rom FILE  --dest DIR  --build
 * With --cli first it builds without a window (core/cli.c): over SSH, say. RB_SNAPSHOT=DIR goes
 * through the pages by itself, off the screen, and writes each to DIR as a PNG. */
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "rb.h"

enum { P_GAME = 1, P_TARGET, P_ROM, P_BUILD, P_RESULT };

static GtkWidget *s_win, *s_page_box, *s_bar, *s_status, *s_build, *s_cancel_btn, *s_romtext;
static int s_page, s_game, s_target = RB_LINUX;
static char s_dest[4096];                   /* chosen; empty: the target's own (dest_dir) */
static char s_rom[4096];
static int s_check_state;                   /* of s_rom: 0 not checked, 1 being read, 2 s_check has it */
static rb_check s_check;
static volatile int s_cancel;
static char s_err[1024], s_out[4096];
static int s_result;
static const char *s_snapshots;             /* RB_SNAPSHOT */

void rb_host_games(char *path, size_t n)
{
    char here[2048], *s;
    ssize_t k = readlink("/proc/self/exe", here, sizeof here - 1);
    here[k > 0 ? k : 0] = 0;
    if ((s = strrchr(here, '/')) != NULL)
        *s = 0;
    snprintf(path, n, "%s/../share/secret-of-mana-builder/games", here);
    if (!g_file_test(path, G_FILE_TEST_IS_DIR))
        snprintf(path, n, "%s/games", here);
}

/* where the build goes: the player's choice, else ~/Games for a game, the desktop for an .apk */
static const char *dest_dir(void)
{
    static char own[4096];
    const char *home = g_get_home_dir(), *desk = g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP);
    if (s_dest[0])
        return s_dest;
    if (s_target == RB_ANDROID)
        snprintf(own, sizeof own, "%s", desk ? desk : home);
    else
        snprintf(own, sizeof own, "%s/Games", home);
    return own;
}

static const char *base(const char *p) { return strrchr(p, '/') ? strrchr(p, '/') + 1 : p; }

/* ---- layout ------------------------------------------------------------------------------- */
static void clear_page(int page)
{
    if (s_page_box)
        gtk_widget_destroy(s_page_box);
    s_page = page;
    s_page_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(s_page_box), 24);
    gtk_container_add(GTK_CONTAINER(s_win), s_page_box);
    s_bar = s_status = s_build = s_cancel_btn = s_romtext = NULL;
}

static GtkWidget *label(const char *markup, int wrap)
{
    GtkWidget *l = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(l), markup);
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), wrap);
    gtk_label_set_line_wrap_mode(GTK_LABEL(l), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(l), 70);
    return l;
}

static GtkWidget *put(GtkWidget *w)
{
    gtk_box_pack_start(GTK_BOX(s_page_box), w, FALSE, FALSE, 0);
    return w;
}

static GtkWidget *styled(const char *format, const char *s, int wrap)
{
    char *m = g_markup_printf_escaped(format, s);
    GtkWidget *l = label(m, wrap);
    g_free(m);
    return l;
}

static GtkWidget *text(const char *s) { return put(styled("%s", s, 1)); }
static void title(const char *s) { put(styled("<span size='x-large' weight='bold'>%s</span>", s, 0)); }

static GtkWidget *path_label(const char *s)
{
    GtkWidget *l = styled("<tt>%s</tt>", s, 0);
    gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_selectable(GTK_LABEL(l), TRUE);
    gtk_widget_set_can_focus(l, FALSE);
    return l;
}

/* the buttons' row, at the bottom right */
static GtkWidget *buttons(void)
{
    GtkWidget *spacer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0), *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(s_page_box), spacer, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(s_page_box), row, FALSE, FALSE, 0);
    return row;
}

static GtkWidget *button(GtkWidget *row, const char *s, GCallback cb, int def)
{
    GtkWidget *b = gtk_button_new_with_mnemonic(s);
    g_signal_connect(b, "clicked", cb, NULL);
    gtk_box_pack_end(GTK_BOX(row), b, FALSE, FALSE, 0);
    if (def) {
        gtk_widget_set_can_default(b, TRUE);
        gtk_style_context_add_class(gtk_widget_get_style_context(b), "suggested-action");
        gtk_widget_grab_default(b);
    }
    return b;
}

static gboolean snapshot(gpointer);

static void show_page(void)
{
    gtk_widget_show_all(s_win);
    if (s_snapshots)
        g_timeout_add(400, snapshot, NULL);
}

/* ---- pages --------------------------------------------------------------------------------- */
static void page_game(void);
static void page_target(void);
static void page_rom(void);
static void build(void);
static void start_check(void);

static void on_next(void)
{
    if (s_page == P_GAME)
        page_target();
    else
        page_rom();
}

static void on_back(void)
{
    if (s_page == P_RESULT)
        page_rom();
    else if (s_page == P_ROM)
        page_target();
    else
        page_game();
}

/* choices, each with a line on it */
static void choice(GtkWidget **group, const char *name, const char *what, int on, GCallback cb, int tag)
{
    GtkWidget *r = gtk_radio_button_new_from_widget(*group ? GTK_RADIO_BUTTON(*group) : NULL), *d;
    gtk_container_add(GTK_CONTAINER(r), styled("<b>%s</b>", name, 0));
    *group = r;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(r), on);
    g_signal_connect(r, "toggled", cb, GINT_TO_POINTER(tag));
    gtk_widget_set_margin_top(r, 12);
    put(r);
    d = text(what);
    gtk_widget_set_margin_start(d, 26);
}

static void on_game(GtkToggleButton *b, gpointer g)
{
    if (!gtk_toggle_button_get_active(b) || s_game == GPOINTER_TO_INT(g))
        return;
    s_game = GPOINTER_TO_INT(g);
    s_rom[0] = 0;                           /* its ROM is another */
    s_check_state = 0;
}

static void on_target(GtkToggleButton *b, gpointer t)
{
    if (gtk_toggle_button_get_active(b))
        s_target = GPOINTER_TO_INT(t);
}

static void page_game(void)
{
    GtkWidget *group = NULL;
    int g;
    clear_page(P_GAME);
    title(RB_PRODUCT);
    text("This makes a native build of Secret of Mana, or of Seiken Densetsu 2, from your own copy of it: for Linux, or for Android. Choose the game.");
    for (g = 0; g < RB_GAMES; g++)
        choice(&group, rb_game_name(g), rb_game_what(g), g == s_game, G_CALLBACK(on_game), g);
    button(buttons(), "_Continue", G_CALLBACK(on_next), 1);
    show_page();
}

static void page_target(void)
{
    GtkWidget *group = NULL, *r;
    char t[128];
    int tg[RB_TARGETS], n = rb_targets(tg), i;
    clear_page(P_TARGET);
    snprintf(t, sizeof t, "Build %s", rb_game_name(s_game));
    title(t);
    text("Choose what to build it for.");
    for (i = 0; i < n; i++)
        choice(&group, rb_target_name(tg[i]), rb_target_what(s_game, tg[i]), tg[i] == s_target, G_CALLBACK(on_target), tg[i]);
    r = buttons();
    button(r, "_Continue", G_CALLBACK(on_next), 1);
    button(r, "_Back", G_CALLBACK(on_back), 0);
    show_page();
}

/* a chooser: a folder, or a ROM */
static int pick(int folder, char *out, size_t n)
{
    static const char *const pats[] = { "*.sfc", "*.smc", "*.SFC", "*.SMC" };
    GtkFileChooserNative *d = gtk_file_chooser_native_new(folder ? "Choose a folder" : "Choose a ROM", GTK_WINDOW(s_win),
                                                          folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER
                                                                 : GTK_FILE_CHOOSER_ACTION_OPEN, "_Choose", "_Cancel");
    int ok = 0;
    size_t i;
    if (!folder) {
        GtkFileFilter *f = gtk_file_filter_new(), *all = gtk_file_filter_new();
        gtk_file_filter_set_name(f, "Super NES ROM (.sfc, .smc)");
        for (i = 0; i < G_N_ELEMENTS(pats); i++)
            gtk_file_filter_add_pattern(f, pats[i]);
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
        gtk_file_filter_set_name(all, "All files");
        gtk_file_filter_add_pattern(all, "*");
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), all);
    } else {
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(d), dest_dir());
    }
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *p = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        if (p && strlen(p) < n) {
            strcpy(out, p);
            ok = 1;
        }
        g_free(p);
    }
    g_object_unref(d);
    return ok;
}

static void on_rom(void)
{
    if (pick(0, s_rom, sizeof s_rom))
        start_check();
}

static void on_dest(void)
{
    if (pick(1, s_dest, sizeof s_dest))
        page_rom();
}

/* the ROM's line, from its check */
static void show_check(void)
{
    char *m;
    if (s_build)
        gtk_widget_set_sensitive(s_build, s_rom[0] && s_check_state == 2 && s_check.ok);
    if (!s_romtext || !s_rom[0])
        return;
    if (s_check_state != 2)
        m = g_markup_printf_escaped("<tt>%s: checking...</tt>", base(s_rom));
    else
        m = g_markup_printf_escaped("<tt>%s\nYour file's MD5 %s  </tt><span foreground='%s'>%s</span>%s%s", base(s_rom),
                                    s_check.md5, s_check.ok ? "#2e9e4f" : "#e0443e",
                                    s_check.ok ? "✓ matches" : "✗ does not match", s_check.note[0] ? "\n" : "", s_check.note);
    gtk_label_set_markup(GTK_LABEL(s_romtext), m);
    g_free(m);
}

/* a bold line with a Choose button at its end */
static void chooser(const char *s, GCallback cb)
{
    GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8), *b = gtk_button_new_with_label("Choose...");
    gtk_box_pack_start(GTK_BOX(h), styled("<b>%s</b>", s, 0), TRUE, TRUE, 0);
    g_signal_connect(b, "clicked", cb, NULL);
    gtk_box_pack_end(GTK_BOX(h), b, FALSE, FALSE, 0);
    gtk_widget_set_margin_top(h, 14);
    put(h);
}

static void page_rom(void)
{
    char t[256];
    GtkWidget *r;
    clear_page(P_ROM);
    title("Your copy of the game");
    text(rb_rom_what());
    snprintf(t, sizeof t, "%s: cartridge ROM", rb_rom_name(s_game));
    chooser(t, G_CALLBACK(on_rom));
    snprintf(t, sizeof t, "Expected MD5    %s", rb_rom_md5(s_game));
    put(styled("<tt>%s</tt>", t, 0));
    s_romtext = put(label("<tt>No file chosen</tt>", 1));
    snprintf(t, sizeof t, "Build %s into:", rb_output_name(s_game, s_target));
    chooser(t, G_CALLBACK(on_dest));
    put(path_label(dest_dir()));
    r = buttons();
    s_build = button(r, "_Build", G_CALLBACK(build), 1);
    button(r, "_Back", G_CALLBACK(on_back), 0);
    if (s_rom[0] && s_check_state == 0)     /* (named on the command line) */
        start_check();
    show_check();
    show_page();
}

static void on_cancel(void)
{
    s_cancel = 1;
    if (s_cancel_btn)
        gtk_widget_set_sensitive(s_cancel_btn, FALSE);
    if (s_status)
        gtk_label_set_text(GTK_LABEL(s_status), "Stopping...");
}

static void page_build(void)
{
    char t[256];
    clear_page(P_BUILD);
    snprintf(t, sizeof t, "Building %s for %s", rb_game_name(s_game), rb_target_name(s_target));
    title(t);
    s_bar = put(gtk_progress_bar_new());
    gtk_widget_set_margin_top(s_bar, 20);
    s_status = text("Starting");
    s_cancel_btn = button(buttons(), "_Cancel", G_CALLBACK(on_cancel), 0);
    show_page();
}

/* the build's folder: for an .apk the one it is in */
static void on_show(void)
{
    char *dir = s_target == RB_ANDROID ? g_path_get_dirname(s_out) : g_strdup(s_out), *uri = g_filename_to_uri(dir, NULL, NULL);
    if (uri)
        gtk_show_uri_on_window(GTK_WINDOW(s_win), uri, GDK_CURRENT_TIME, NULL);
    g_free(uri);
    g_free(dir);
}

/* the environment without what the AppImage put there: a game is none of it */
static char **clean_env(void)
{
    static const char *const ours[] = { "APPDIR", "APPIMAGE", "ARGV0", "OWD" };
    char **e = g_get_environ();
    size_t i;
    for (i = 0; i < G_N_ELEMENTS(ours); i++)
        e = g_environ_unsetenv(e, ours[i]);
    return e;
}

static void on_play(void)
{
    char exe[4096], *argv[] = { exe, NULL }, **env = clean_env();
    rb_job job = { 0 };
    job.game = s_game;
    job.target = s_target;
    job.dest_dir = dest_dir();
    rb_program_path(&job, exe, sizeof exe);
    g_spawn_async(s_out, argv, env, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL);
    g_strfreev(env);
}

/* the build's own install.sh: its launcher among the player's applications, where the desktop's
 * menus list it and Steam's Add a Non-Steam Game finds it */
static void on_add_apps(GtkButton *b)
{
    char *argv[] = { "/bin/sh", "install.sh", NULL };
    gint st = -1;
    int ok = g_spawn_sync(s_out, argv, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL,
                          &st, NULL) && st == 0;
    GtkWidget *m = gtk_message_dialog_new(GTK_WINDOW(s_win), GTK_DIALOG_MODAL, ok ? GTK_MESSAGE_INFO : GTK_MESSAGE_ERROR,
                                          GTK_BUTTONS_OK, ok ? "%s is in your applications" : "Could not add %s to your applications",
                                          rb_game_name(s_game));
    if (ok)
        gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(m), "%s",
            "Find it in your desktop's menu. In Steam: Games > Add a Non-Steam Game to My Library, then tick it.");
    gtk_dialog_run(GTK_DIALOG(m));
    gtk_widget_destroy(m);
    if (ok)
        gtk_widget_set_sensitive(GTK_WIDGET(b), FALSE);
}

static void on_done(void) { gtk_widget_destroy(s_win); }

static void page_result(void)
{
    GtkWidget *r;
    char t[8192];
    clear_page(P_RESULT);
    if (s_result) {
        snprintf(t, sizeof t, "%s is ready", rb_game_name(s_game));
        title(t);
        text("The build is complete. It carries everything it needs: the ROM is not needed to play.");
        put(path_label(s_out));
        rb_ready_text(s_game, s_target, 0, t, sizeof t);
        text(t);
        r = buttons();
        if (s_target == RB_ANDROID) {
            button(r, "_Open Folder", G_CALLBACK(on_show), 1);
        } else {
            button(r, "_Play", G_CALLBACK(on_play), 1);
            button(r, "_Add to Applications", G_CALLBACK(on_add_apps), 0);
            button(r, "_Open Folder", G_CALLBACK(on_show), 0);
        }
        button(r, "_Done", G_CALLBACK(on_done), 0);
    } else {
        if (s_cancel) {
            title("The build was cancelled");
        } else {
            snprintf(t, sizeof t, "%s could not be built", rb_game_name(s_game));
            title(t);
            put(styled("<span foreground='#e0443e'>Error: %s</span>", s_err, 1));
        }
        text("Nothing was left behind in the folder.");
        r = buttons();
        button(r, "_Back", G_CALLBACK(on_back), 1);
        button(r, "_Quit", G_CALLBACK(on_done), 0);
    }
    show_page();
}

/* RB_SNAPSHOT: the page to a file, then on as its default button goes */
static gboolean snapshot(gpointer p)
{
    static int n;
    char path[4096];
    GdkPixbuf *pb;
    (void)p;
    if (s_page == P_ROM && s_check_state == 1)
        return G_SOURCE_CONTINUE;           /* (its line is to come) */
    if ((pb = gtk_offscreen_window_get_pixbuf(GTK_OFFSCREEN_WINDOW(s_win))) != NULL) {
        snprintf(path, sizeof path, "%s/page%02d.png", s_snapshots, ++n);
        gdk_pixbuf_save(pb, path, "png", NULL, NULL);
        g_object_unref(pb);
    }
    if (s_page == P_GAME || s_page == P_TARGET)
        on_next();
    else if (s_page == P_ROM && s_check_state == 2 && s_check.ok)
        build();
    else if (s_page != P_BUILD)
        on_done();
    return G_SOURCE_REMOVE;
}

/* ---- the ROM's check ----------------------------------------------------------------------------- */
typedef struct check_job { int game; char path[4096]; rb_check c; } check_job;

static gboolean checked(gpointer p)
{
    check_job *j = (check_job *)p;
    if (j->game == s_game && !strcmp(j->path, s_rom)) {     /* (else another was chosen since) */
        s_check = j->c;
        s_check_state = 2;
        show_check();
    }
    g_free(j);
    return G_SOURCE_REMOVE;
}

static gpointer check_thread(gpointer p)
{
    check_job *j = (check_job *)p;
    rb_check_rom(j->path, j->game, &j->c);
    g_idle_add(checked, j);
    return NULL;
}

static void start_check(void)
{
    check_job *j = g_new0(check_job, 1);
    j->game = s_game;
    strcpy(j->path, s_rom);
    s_check_state = 1;
    show_check();
    g_thread_unref(g_thread_new("check", check_thread, j));
}

/* ---- the build ------------------------------------------------------------------------------- */
static double s_fraction;
static char s_status_text[256];
static GMutex s_pm;
static int s_progress_queued;

static gboolean progressed(gpointer p)
{
    (void)p;
    g_mutex_lock(&s_pm);
    s_progress_queued = 0;
    if (s_bar)
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(s_bar), s_fraction);
    if (s_status && !s_cancel)
        gtk_label_set_text(GTK_LABEL(s_status), s_status_text);
    g_mutex_unlock(&s_pm);
    return G_SOURCE_REMOVE;
}

static void progress(void *ctx, double f, const char *s)
{
    (void)ctx;
    g_mutex_lock(&s_pm);
    s_fraction = f;
    if (s)
        snprintf(s_status_text, sizeof s_status_text, "%s", s);
    if (!s_progress_queued) {
        s_progress_queued = 1;
        g_idle_add(progressed, NULL);
    }
    g_mutex_unlock(&s_pm);
}

static gboolean built(gpointer p)
{
    (void)p;
    page_result();
    return G_SOURCE_REMOVE;
}

static gpointer build_thread(gpointer p)
{
    rb_job job = { 0 };
    char dest[4096];
    (void)p;
    snprintf(dest, sizeof dest, "%s", dest_dir());
    job.game = s_game;
    job.target = s_target;
    job.dest_dir = dest;
    job.rom = s_rom;
    s_result = rb_build(&job, progress, NULL, &s_cancel, s_err, sizeof s_err);
    rb_output_path(&job, s_out, sizeof s_out);
    g_idle_add(built, NULL);
    return NULL;
}

/* a question (yes: what its button says), or with no yes something to know */
static int ask(GtkMessageType kind, const char *head, const char *body, const char *yes)
{
    GtkWidget *m = gtk_message_dialog_new(GTK_WINDOW(s_win), GTK_DIALOG_MODAL, kind, GTK_BUTTONS_NONE, "%s", head);
    int r;
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(m), "%s", body);
    gtk_dialog_add_button(GTK_DIALOG(m), yes ? "_Cancel" : "_OK", GTK_RESPONSE_CANCEL);
    if (yes)
        gtk_dialog_add_button(GTK_DIALOG(m), yes, GTK_RESPONSE_YES);
    gtk_dialog_set_default_response(GTK_DIALOG(m), GTK_RESPONSE_CANCEL);
    r = gtk_dialog_run(GTK_DIALOG(m));
    gtk_widget_destroy(m);
    return r == GTK_RESPONSE_YES;
}

static void build(void)
{
    rb_job job = { 0 };
    char msg[8192], out[4096];
    int ours = 0;
    job.game = s_game;
    job.target = s_target;
    job.dest_dir = dest_dir();
    if (rb_output_exists(&job, &ours)) {
        rb_output_path(&job, out, sizeof out);
        if (!ours) {
            snprintf(msg, sizeof msg, "%s was not made by " RB_PRODUCT ", so it will not be replaced. Move it away or choose "
                                      "another folder.", out);
            ask(GTK_MESSAGE_WARNING, "This already exists", msg, NULL);
            return;
        }
        snprintf(msg, sizeof msg, "An earlier build is at %s. %s", out, rb_saves_kept(s_target));
        if (!ask(GTK_MESSAGE_QUESTION, "Replace the earlier build?", msg, "_Replace"))
            return;
    }
    s_cancel = 0;
    page_build();
    g_thread_unref(g_thread_new("build", build_thread, NULL));
}

/* ---- the window ------------------------------------------------------------------------------ */
static gboolean on_close(void)
{
    if (s_page != P_BUILD)
        return FALSE;
    on_cancel();                            /* stop the build first; it clears up after itself */
    return TRUE;
}

int main(int argc, char **argv)
{
    int i, go = 0;
    if (argc > 1 && !strcmp(argv[1], "--cli"))
        return rb_cli(argc, argv);
    for (i = 1; i < argc; i++) {
        const char *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : "";
        if (!strcmp(k, "--build")) { go = 1; continue; }
        if (!strcmp(k, "--game")) s_game = MAX(0, rb_game_arg(v));
        else if (!strcmp(k, "--target")) s_target = rb_target_arg(v) < 0 ? RB_LINUX : rb_target_arg(v);
        else if (!strcmp(k, "--dest")) snprintf(s_dest, sizeof s_dest, "%s", v);
        else if (!strcmp(k, "--rom")) snprintf(s_rom, sizeof s_rom, "%s", v);
        else continue;
        i++;
    }
    s_snapshots = getenv("RB_SNAPSHOT");
    g_set_prgname("secret-of-mana-builder");
    if (!gtk_init_check(&argc, &argv)) {
        fprintf(stderr, RB_PRODUCT ": no display; --cli builds without one\n");
        return 1;
    }
    s_win = s_snapshots ? gtk_offscreen_window_new() : gtk_window_new(GTK_WINDOW_TOPLEVEL);
    if (s_snapshots) {
        gtk_widget_set_size_request(s_win, 640, 500);
    } else {
        gtk_window_set_title(GTK_WINDOW(s_win), RB_PRODUCT);
        gtk_window_set_icon_name(GTK_WINDOW(s_win), "secret-of-mana-builder");
        gtk_window_set_default_size(GTK_WINDOW(s_win), 640, 500);
        gtk_window_set_position(GTK_WINDOW(s_win), GTK_WIN_POS_CENTER);
    }
    g_signal_connect(s_win, "delete-event", G_CALLBACK(on_close), NULL);
    g_signal_connect(s_win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    if (go && s_rom[0]) {                   /* (the check here: the build asks what it said) */
        rb_check_rom(s_rom, s_game, &s_check);
        s_check_state = 2;
        page_rom();
        build();
    } else {
        page_game();
    }
    gtk_main();
    return 0;
}
