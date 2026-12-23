/* main.c: the builder's Linux front end (GTK 3), on a desktop or a Steam Deck in its desktop mode.
 *
 *   1 what to build for: Linux or Android
 *   2 the player's ROM of the game, the two files that add to it, each checked by MD5, and the folder
 *     to build into; only files that match are built from
 *   3 the build (core/build.c), with progress
 *   4 the result: the game's folder (its install.sh puts it among the desktop's applications,
 *     where Steam's Add a Non-Steam Game finds it) or the .apk and what to do with it, or the
 *     error that stopped it
 *
 * The game is plain files in the game folder: in the AppImage, usr/share/secret-of-mana-builder/game
 * beside usr/bin; else game/ beside the builder.
 *
 * Arguments fill in the choices, --rom once for each file, and --build starts the build:
 *   --target linux|android  --rom FILE  --dest DIR  --build
 * With --cli first it builds without a window (core/cli.c): over SSH, say. RB_SNAPSHOT=DIR goes
 * through the pages by itself, off the screen, and writes each to DIR as a PNG. */
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "rb.h"

enum { P_TARGET = 1, P_FILES, P_BUILD, P_RESULT };

static GtkWidget *s_win, *s_page_box, *s_bar, *s_status, *s_build, *s_cancel_btn, *s_filetext[RB_FILES];
static int s_page, s_target = RB_LINUX;
static char s_dest[4096];                   /* chosen; empty: the target's own (dest_dir) */
static char s_file[RB_FILES][4096];         /* empty: not chosen */
static int s_check_state[RB_FILES];         /* of each: 0 not checked, 1 being read, 2 s_check has it */
static rb_check s_check[RB_FILES];
static volatile int s_cancel;
static char s_err[1024], s_out[4096];
static int s_result;
static const char *s_snapshots;             /* RB_SNAPSHOT */

void rb_host_game(char *path, size_t n)
{
    char here[2048], *s;
    ssize_t k = readlink("/proc/self/exe", here, sizeof here - 1);
    here[k > 0 ? k : 0] = 0;
    if ((s = strrchr(here, '/')) != NULL)
        *s = 0;
    snprintf(path, n, "%s/../share/secret-of-mana-builder/game", here);
    if (!g_file_test(path, G_FILE_TEST_IS_DIR))
        snprintf(path, n, "%s/game", here);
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
    s_bar = s_status = s_build = s_cancel_btn = NULL;
    memset(s_filetext, 0, sizeof s_filetext);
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
static void page_target(void);
static void page_files(void);
static void build(void);
static void start_check(int f);

static void on_next(void) { page_files(); }

static void on_back(void)
{
    if (s_page == P_RESULT)
        page_files();
    else
        page_target();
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

static void on_target(GtkToggleButton *b, gpointer t)
{
    if (gtk_toggle_button_get_active(b))
        s_target = GPOINTER_TO_INT(t);
}

static void page_target(void)
{
    GtkWidget *group = NULL;
    int tg[RB_TARGETS], n = rb_targets(tg), i;
    clear_page(P_TARGET);
    title(RB_PRODUCT);
    text(rb_what());
    for (i = 0; i < n; i++)
        choice(&group, rb_target_name(tg[i]), rb_target_what(tg[i]), tg[i] == s_target, G_CALLBACK(on_target), tg[i]);
    button(buttons(), "_Continue", G_CALLBACK(on_next), 1);
    show_page();
}

/* a chooser: a folder, or a file */
static int pick(int folder, char *out, size_t n)
{
    static const char *const pats[] = { "*.sfc", "*.smc", "*.zps", "*.SFC", "*.SMC", "*.ZPS" };
    GtkFileChooserNative *d = gtk_file_chooser_native_new(folder ? "Choose a folder" : "Choose a file", GTK_WINDOW(s_win),
                                                          folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER
                                                                 : GTK_FILE_CHOOSER_ACTION_OPEN, "_Choose", "_Cancel");
    int ok = 0;
    size_t i;
    if (!folder) {
        GtkFileFilter *f = gtk_file_filter_new(), *all = gtk_file_filter_new();
        gtk_file_filter_set_name(f, "Super NES ROM or patch (.sfc, .smc, .zps)");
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

static void on_file(GtkButton *b, gpointer f)
{
    (void)b;
    if (pick(0, s_file[GPOINTER_TO_INT(f)], sizeof s_file[0]))
        start_check(GPOINTER_TO_INT(f));
}

static void on_dest(void)
{
    if (pick(1, s_dest, sizeof s_dest))
        page_files();
}

static int checking(void)
{
    int f, n = 0;
    for (f = 0; f < RB_FILES; f++)
        n += s_check_state[f] == 1;
    return n;
}

static int fits(int f) { return s_file[f][0] && s_check_state[f] == 2 && s_check[f].ok; }

/* each file's line, from its check; one that adds to the game and does not match is left out of the build */
static void show_checks(void)
{
    int f;
    if (s_build)
        gtk_widget_set_sensitive(s_build, !checking() && fits(RB_ROM_US));
    for (f = 0; f < RB_FILES; f++) {
        char t[1024], *m;
        if (!s_filetext[f])
            continue;
        if (!s_file[f][0]) {
            m = g_markup_printf_escaped("<tt>Expected MD5 %s</tt>", rb_file_md5(f));
        } else if (s_check_state[f] != 2) {
            m = g_markup_printf_escaped("<tt>%s: checking...</tt>", base(s_file[f]));
        } else {
            rb_check_text(f, base(s_file[f]), &s_check[f], t, sizeof t);
            m = g_markup_printf_escaped("<span foreground='%s'>%s</span>", s_check[f].ok ? "#2e9e4f" : "#e0443e", t);
        }
        gtk_label_set_markup(GTK_LABEL(s_filetext[f]), m);
        g_free(m);
    }
}

/* a bold line with a Choose button at its end */
static void chooser(const char *s, GCallback cb, int tag)
{
    GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8), *b = gtk_button_new_with_label("Choose...");
    gtk_box_pack_start(GTK_BOX(h), styled("<b>%s</b>", s, 0), TRUE, TRUE, 0);
    g_signal_connect(b, "clicked", cb, GINT_TO_POINTER(tag));
    gtk_box_pack_end(GTK_BOX(h), b, FALSE, FALSE, 0);
    gtk_widget_set_margin_top(h, 8);
    put(h);
}

static void page_files(void)
{
    char t[256];
    GtkWidget *r;
    int f;
    clear_page(P_FILES);
    gtk_box_set_spacing(GTK_BOX(s_page_box), 6);
    title("Your copy of the game");
    text(rb_files_what());
    for (f = 0; f < RB_FILES; f++) {
        chooser(rb_file_title(f), G_CALLBACK(on_file), f);
        text(rb_file_adds(f));
        s_filetext[f] = put(label("", 1));
    }
    snprintf(t, sizeof t, "Build %s into:", rb_output_name(s_target));
    chooser(t, G_CALLBACK(on_dest), 0);
    put(path_label(dest_dir()));
    r = buttons();
    s_build = button(r, "_Build", G_CALLBACK(build), 1);
    button(r, "_Back", G_CALLBACK(on_back), 0);
    for (f = 0; f < RB_FILES; f++)
        if (s_file[f][0] && s_check_state[f] == 0)          /* (named on the command line) */
            start_check(f);
    show_checks();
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
    snprintf(t, sizeof t, "Building " RB_GAME " for %s", rb_target_name(s_target));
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
                                          GTK_BUTTONS_OK, ok ? RB_GAME " is in your applications"
                                                             : "Could not add " RB_GAME " to your applications");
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
        title(RB_GAME " is ready");
        text("The build is complete. It carries everything it needs: the ROM is not needed to play.");
        put(path_label(s_out));
        rb_ready_text(s_target, 0, t, sizeof t);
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
            title(RB_GAME " could not be built");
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
    if (s_page == P_FILES && checking())
        return G_SOURCE_CONTINUE;           /* (a file's line is to come) */
    if ((pb = gtk_offscreen_window_get_pixbuf(GTK_OFFSCREEN_WINDOW(s_win))) != NULL) {
        snprintf(path, sizeof path, "%s/page%02d.png", s_snapshots, ++n);
        gdk_pixbuf_save(pb, path, "png", NULL, NULL);
        g_object_unref(pb);
    }
    if (s_page == P_TARGET)
        on_next();
    else if (s_page == P_FILES && fits(RB_ROM_US))
        build();
    else if (s_page != P_BUILD)
        on_done();
    return G_SOURCE_REMOVE;
}

/* ---- the files' checks --------------------------------------------------------------------------- */
typedef struct check_job { int file; char path[4096]; rb_check c; } check_job;

static gboolean checked(gpointer p)
{
    check_job *j = (check_job *)p;
    if (!strcmp(j->path, s_file[j->file])) {                /* (else another was chosen since) */
        s_check[j->file] = j->c;
        s_check_state[j->file] = 2;
        show_checks();
    }
    g_free(j);
    return G_SOURCE_REMOVE;
}

static gpointer check_thread(gpointer p)
{
    check_job *j = (check_job *)p;
    rb_check_file(j->path, j->file, &j->c);
    g_idle_add(checked, j);
    return NULL;
}

static void start_check(int f)
{
    check_job *j = g_new0(check_job, 1);
    j->file = f;
    strcpy(j->path, s_file[f]);
    s_check_state[f] = 1;
    show_checks();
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
    int f;
    (void)p;
    snprintf(dest, sizeof dest, "%s", dest_dir());
    job.target = s_target;
    job.dest_dir = dest;
    for (f = 0; f < RB_FILES; f++)
        job.file[f] = fits(f) ? s_file[f] : NULL;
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
    int i, f, go = 0;
    if (argc > 1 && !strcmp(argv[1], "--cli"))
        return rb_cli(argc, argv);
    for (i = 1; i < argc; i++) {
        const char *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : "";
        if (!strcmp(k, "--build")) { go = 1; continue; }
        if (!strcmp(k, "--target")) s_target = rb_target_arg(v) < 0 ? RB_LINUX : rb_target_arg(v);
        else if (!strcmp(k, "--dest")) snprintf(s_dest, sizeof s_dest, "%s", v);
        else if (!strcmp(k, "--rom")) {
            f = MAX(RB_ROM_US, rb_file_of(v));
            snprintf(s_file[f], sizeof s_file[f], "%s", v);
        }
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
        gtk_widget_set_size_request(s_win, 640, 560);
    } else {
        gtk_window_set_title(GTK_WINDOW(s_win), RB_PRODUCT);
        gtk_window_set_icon_name(GTK_WINDOW(s_win), "secret-of-mana-builder");
        gtk_window_set_default_size(GTK_WINDOW(s_win), 640, 560);
        gtk_window_set_position(GTK_WINDOW(s_win), GTK_WIN_POS_CENTER);
    }
    g_signal_connect(s_win, "delete-event", G_CALLBACK(on_close), NULL);
    g_signal_connect(s_win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    for (f = 0; go && f < RB_FILES; f++)    /* (the checks here: the build asks what they said) */
        if (s_file[f][0]) {
            rb_check_file(s_file[f], f, &s_check[f]);
            s_check_state[f] = 2;
        }
    if (go && fits(RB_ROM_US)) {
        page_files();
        build();
    } else {
        page_target();
    }
    gtk_main();
    return 0;
}
