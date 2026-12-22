/* main.c: the builder's Windows front end (Win32, common controls 6).
 *
 *   1 which game: Secret of Mana (USA) or Seiken Densetsu 2 (Japan)
 *   2 what to build for: Windows or Android
 *   3 the player's ROM of that game, checked by MD5, and the folder to build into; only a ROM that
 *     matches is built from
 *   4 the build (core/build.c), with progress
 *   5 the result: the game's folder or the .apk and what to do with it, or the error that
 *     stopped it
 *
 * The games are plain files in the games folder beside it.
 *
 * Arguments fill in the choices, and --build starts the build:
 *   --game us|jp  --target windows|android  --rom FILE  --dest DIR  --build
 * With --cli first it builds without a window (core/cli.c), saying how it goes where its output is
 * sent (a file or a pipe) or in the console it was started from. RB_SNAPSHOT=DIR goes through the
 * pages by itself and writes each to DIR as a bitmap. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rb.h"

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 2
#endif

#define WM_RB_PROGRESS (WM_APP + 1)
#define WM_RB_CHECKED  (WM_APP + 2)
#define WM_RB_DONE     (WM_APP + 3)

enum { ID_NEXT = 100, ID_BACK, ID_BUILD, ID_CANCEL, ID_SHOW, ID_PLAY, ID_DONE, ID_ROM, ID_DEST,
       ID_GAME = 200,                       /* + each game */
       ID_TARGET = 220 };                   /* + each target */
enum { P_GAME = 1, P_TARGET, P_ROM, P_BUILD, P_RESULT };
enum { W = 588, X = 24, WIDE = 540, BOTTOM = 440, PATHS = MAX_PATH * 4 };     /* BOTTOM: the buttons' row */

static const wchar_t k_product[] = L"" RB_PRODUCT;
static HWND s_wnd, s_bar, s_status, s_build, s_errtext, s_romtext;
static HFONT s_font, s_bold, s_title, s_mono;
static HWND s_ctl[64];
static int s_nctl, s_page, s_game, s_target = RB_WINDOWS;
static wchar_t s_dest[PATHS];               /* chosen; empty: the target's own (dest_dir) */
static wchar_t s_rom[PATHS];
static int s_check_state;                   /* of s_rom: 0 not checked, 1 being read, 2 s_check has it */
static rb_check s_check;
static volatile int s_cancel;
static wchar_t s_status_text[256];
static double s_fraction;
static char s_err[1024], s_out[PATHS];
static int s_result;
static wchar_t s_snapshots[MAX_PATH];       /* RB_SNAPSHOT */

/* ---- UTF-8 <-> UTF-16 -------------------------------------------------------------------- */
static void to8(const wchar_t *w, char *out, int n) { out[0] = 0; WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL); }
static const wchar_t *to16(const char *s, wchar_t *out, int n)
{
    out[0] = 0;
    MultiByteToWideChar(CP_UTF8, 0, s, -1, out, n);
    return out;
}

void rb_host_games(char *path, size_t n)
{
    wchar_t w[PATHS], *s;
    GetModuleFileNameW(NULL, w, PATHS - 8);
    if ((s = wcsrchr(w, L'\\')) != NULL)
        *s = 0;
    wcscat(w, L"\\games");
    to8(w, path, (int)n);
}

/* where the build goes: the player's choice, else Documents\Games for a game, the desktop for an .apk */
static const wchar_t *dest_dir(void)
{
    static wchar_t own[PATHS];
    PWSTR p = NULL;
    if (s_dest[0])
        return s_dest;
    own[0] = 0;
    if (SUCCEEDED(SHGetKnownFolderPath(s_target == RB_ANDROID ? &FOLDERID_Desktop : &FOLDERID_Documents, 0, NULL, &p)))
        swprintf(own, PATHS, s_target == RB_ANDROID ? L"%ls" : L"%ls\\Games", p);
    CoTaskMemFree(p);
    return own;
}

static const wchar_t *base(const wchar_t *p) { return wcsrchr(p, L'\\') ? wcsrchr(p, L'\\') + 1 : p; }

/* ---- layout ----------------------------------------------------------------------------------- */
static int dpi(int v) { return MulDiv(v, (int)GetDpiForWindow(s_wnd), 96); }

static void clear_page(int page)
{
    int i;
    for (i = 0; i < s_nctl; i++)
        DestroyWindow(s_ctl[i]);
    s_nctl = 0;
    s_page = page;
    s_bar = s_status = s_build = s_errtext = s_romtext = NULL;
}

static HWND add(const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id, HFONT font)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, dpi(x), dpi(y), dpi(w), dpi(h), s_wnd,
                             (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    if (s_nctl < 64)
        s_ctl[s_nctl++] = c;
    return c;
}

/* a text in its own height for the width, which goes on from *y */
static HWND flow(const wchar_t *s, int x, int *y, int w, HFONT f, int gap)
{
    RECT r = { 0, 0, dpi(w), 0 };
    HDC dc = GetDC(s_wnd);
    HGDIOBJ old = SelectObject(dc, f);
    int h;
    HWND c;
    DrawTextW(dc, s, -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
    SelectObject(dc, old);
    ReleaseDC(s_wnd, dc);
    h = MulDiv(r.bottom, 96, (int)GetDpiForWindow(s_wnd)) + 2;
    c = add(L"STATIC", s, SS_LEFT | SS_NOPREFIX | SS_EDITCONTROL, x, *y, w, h, 0, f);
    *y += h + gap;
    return c;
}

/* a path on one line, shortened in the middle where it is too long */
static HWND path_line(const wchar_t *s, int y, int w)
{
    return add(L"STATIC", s, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS, X, y, w, 20, 0, s_mono);
}

static HWND button(const wchar_t *s, int x, int y, int w, int id, int def)
{
    return add(L"BUTTON", s, WS_TABSTOP | (def ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), x, y, w, 28, id, s_font);
}

/* the buttons' row, right to left: the default one first */
static void buttons(const wchar_t *const *names, const int *ids, int n)
{
    int x = X + WIDE, i;
    for (i = 0; i < n; i++) {
        HWND b;
        x -= 104;
        b = button(names[i], x, BOTTOM, 104, ids[i], i == 0 && ids[i] != ID_CANCEL);
        if (i == 0)
            SetFocus(b);
        x -= 10;
    }
}

/* ---- the pages --------------------------------------------------------------------------------- */
static void page_shown(void);

static void choices(int y, int n, const int *tags, int id, int chosen, const char *(*name)(int), const wchar_t *const *what)
{
    int i;
    for (i = 0; i < n; i++) {
        wchar_t t[128];
        HWND r = add(L"BUTTON", to16(name(tags[i]), t, 128), WS_TABSTOP | BS_AUTORADIOBUTTON | (i ? 0 : WS_GROUP),
                     X, y, WIDE, 24, id + tags[i], s_bold);
        SendMessageW(r, BM_SETCHECK, tags[i] == chosen ? BST_CHECKED : BST_UNCHECKED, 0);
        y += 26;
        flow(what[i], X + 20, &y, WIDE - 20, s_font, 16);
    }
}

static void page_game(void)
{
    static const int tags[RB_GAMES] = { RB_US, RB_JP };
    static const wchar_t *const b[] = { L"Continue" };
    static const int id[] = { ID_NEXT };
    wchar_t w1[256], w2[256];
    const wchar_t *what[RB_GAMES] = { to16(rb_game_what(RB_US), w1, 256), to16(rb_game_what(RB_JP), w2, 256) };
    int y = 20;
    clear_page(P_GAME);
    flow(k_product, X, &y, WIDE, s_title, 10);
    flow(L"This makes a native build of Secret of Mana, or of Seiken Densetsu 2, from your own copy of it: for Windows, or for Android. Choose the game.",
         X, &y, WIDE, s_font, 18);
    choices(y, RB_GAMES, tags, ID_GAME, s_game, rb_game_name, what);
    buttons(b, id, 1);
    page_shown();
}

static void page_target(void)
{
    static const wchar_t *const b[] = { L"Continue", L"Back" };
    static const int id[] = { ID_NEXT, ID_BACK };
    int t[RB_TARGETS], n = rb_targets(t), y = 20, i;
    wchar_t name[128], title[160], text[RB_TARGETS][256];
    const wchar_t *what[RB_TARGETS];
    clear_page(P_TARGET);
    swprintf(title, 160, L"Build %ls", to16(rb_game_name(s_game), name, 128));
    flow(title, X, &y, WIDE, s_title, 10);
    flow(L"Choose what to build it for.", X, &y, WIDE, s_font, 18);
    for (i = 0; i < n; i++)
        what[i] = to16(rb_target_what(s_game, t[i]), text[i], 256);
    choices(y, n, t, ID_TARGET, s_target, rb_target_name, what);
    buttons(b, id, 2);
    page_shown();
}

/* the ROM's line, from its check */
static void show_check(void)
{
    wchar_t t[PATHS + 512], note[256];
    if (s_build)
        EnableWindow(s_build, s_rom[0] && s_check_state == 2 && s_check.ok);
    if (!s_romtext || !s_rom[0])
        return;
    if (s_check_state != 2)
        swprintf(t, PATHS + 512, L"%ls: checking...", base(s_rom));
    else
        swprintf(t, PATHS + 512, L"%ls\r\nYour file's MD5 %hs  %ls%ls%ls", base(s_rom), s_check.md5,
                 s_check.ok ? L"\x2713 matches" : L"\x2717 does not match", s_check.note[0] ? L"\r\n" : L"",
                 to16(s_check.note, note, 256));
    SetWindowTextW(s_romtext, t);
    InvalidateRect(s_romtext, NULL, TRUE);
}

static void start_check(void);

static void page_rom(void)
{
    static const wchar_t *const b[] = { L"Build", L"Back" };
    static const int id[] = { ID_BUILD, ID_BACK };
    wchar_t t[1024], name[256];
    int y = 20;
    clear_page(P_ROM);
    flow(L"Your copy of the game", X, &y, WIDE, s_title, 10);
    flow(to16(rb_rom_what(), t, 1024), X, &y, WIDE, s_font, 20);
    button(L"Choose...", X + WIDE - 104, y - 4, 104, ID_ROM, 0);
    swprintf(t, 1024, L"%ls: cartridge ROM", to16(rb_rom_name(s_game), name, 256));
    flow(t, X, &y, WIDE - 120, s_bold, 8);
    swprintf(t, 1024, L"Expected MD5    %hs", rb_rom_md5(s_game));
    flow(t, X, &y, WIDE, s_mono, 2);
    s_romtext = add(L"STATIC", L"No file chosen", SS_LEFT | SS_NOPREFIX | SS_EDITCONTROL, X, y, WIDE, 76, 0, s_mono);
    y += 92;
    button(L"Choose...", X + WIDE - 104, y - 4, 104, ID_DEST, 0);
    swprintf(t, 1024, L"Build %ls into:", to16(rb_output_name(s_game, s_target), name, 256));
    flow(t, X, &y, WIDE - 120, s_bold, 8);
    path_line(dest_dir(), y, WIDE);
    buttons(b, id, 2);
    s_build = GetDlgItem(s_wnd, ID_BUILD);
    if (s_rom[0] && s_check_state == 0)     /* (named on the command line) */
        start_check();
    show_check();
    page_shown();
}

static void page_build(void)
{
    static const wchar_t *const b[] = { L"Cancel" };
    static const int id[] = { ID_CANCEL };
    wchar_t t[256], name[64], target[64];
    int y = 20;
    clear_page(P_BUILD);
    swprintf(t, 256, L"Building %ls for %ls", to16(rb_game_name(s_game), name, 64), to16(rb_target_name(s_target), target, 64));
    flow(t, X, &y, WIDE, s_title, 20);
    s_bar = add(PROGRESS_CLASSW, L"", 0, X, y, WIDE, 22, 0, s_font);
    SendMessageW(s_bar, PBM_SETRANGE32, 0, 1000);
    s_status = add(L"STATIC", L"Starting", SS_LEFT | SS_NOPREFIX, X, y + 32, WIDE, 44, 0, s_font);
    buttons(b, id, 1);
    page_shown();
}

static void page_result(void)
{
    static const wchar_t *const played[] = { L"Play", L"Open Folder", L"Done" }, *const file[] = { L"Open Folder", L"Done" },
                         *const again[] = { L"Back", L"Quit" };
    static const int played_id[] = { ID_PLAY, ID_SHOW, ID_DONE }, file_id[] = { ID_SHOW, ID_DONE }, again_id[] = { ID_BACK, ID_DONE };
    wchar_t t[4096], name[64], w[4096];
    int y = 20;
    clear_page(P_RESULT);
    to16(rb_game_name(s_game), name, 64);
    if (s_result) {
        char how[4096], *p;
        swprintf(t, 4096, L"%ls is ready", name);
        flow(t, X, &y, WIDE, s_title, 10);
        flow(L"The build is complete. It carries everything it needs: the ROM is not needed to play.", X, &y, WIDE, s_font, 10);
        path_line(to16(s_out, w, 4096), y, WIDE);
        y += 32;
        rb_ready_text(s_game, s_target, 0, how, sizeof how);
        for (p = how; p; ) {                /* each paragraph a control of its own: a static wants \r\n */
            char *e = strchr(p, '\n');
            if (e)
                *e++ = 0;
            if (*p)
                flow(to16(p, w, 4096), X, &y, WIDE, s_font, 8);
            p = e;
        }
        if (s_target == RB_ANDROID)
            buttons(file, file_id, 2);
        else
            buttons(played, played_id, 3);
    } else if (s_cancel) {
        flow(L"The build was cancelled", X, &y, WIDE, s_title, 10);
        flow(L"Nothing was left behind in the folder.", X, &y, WIDE, s_font, 0);
        buttons(again, again_id, 2);
    } else {
        HWND icon = add(L"STATIC", L"", SS_ICON, X, 20, 32, 32, 0, s_font);
        SendMessageW(icon, STM_SETICON, (WPARAM)LoadIconW(NULL, (LPCWSTR)IDI_ERROR), 0);
        swprintf(t, 4096, L"%ls could not be built", name);
        flow(t, X + 44, &y, WIDE - 44, s_title, 20);
        swprintf(t, 4096, L"Error: %ls", to16(s_err, w, 4096));
        s_errtext = flow(t, X, &y, WIDE, s_font, 10);
        flow(L"Nothing was left behind in the folder.", X, &y, WIDE, s_font, 0);
        buttons(again, again_id, 2);
    }
    page_shown();
}

/* ---- RB_SNAPSHOT: each page to a file, then on as its default button goes ---------------------------- */
static void snapshot(void)
{
    static int n;
    wchar_t path[MAX_PATH * 2];
    RECT r;
    HDC dc = GetDC(s_wnd), mem = CreateCompatibleDC(dc);
    HBITMAP bm;
    HGDIOBJ old;
    BITMAPFILEHEADER fh = { 0x4D42, 0, 0, 0, sizeof fh + sizeof(BITMAPINFOHEADER) };
    BITMAPINFOHEADER ih = { sizeof ih, 0, 0, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
    void *px;
    FILE *f;
    GetClientRect(s_wnd, &r);
    bm = CreateCompatibleBitmap(dc, r.right, r.bottom);
    old = SelectObject(mem, bm);
    PrintWindow(s_wnd, mem, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    ih.biWidth = r.right;
    ih.biHeight = r.bottom;
    ih.biSizeImage = (DWORD)(r.right * r.bottom * 4);
    fh.bfSize = fh.bfOffBits + ih.biSizeImage;
    px = calloc(1, ih.biSizeImage);
    SelectObject(mem, old);
    swprintf(path, MAX_PATH * 2, L"%ls\\page%02d.bmp", s_snapshots, ++n);
    if (px && GetDIBits(dc, bm, 0, (UINT)r.bottom, px, (BITMAPINFO *)&ih, DIB_RGB_COLORS) && (f = _wfopen(path, L"wb")) != NULL) {
        fwrite(&fh, sizeof fh, 1, f);
        fwrite(&ih, sizeof ih, 1, f);
        fwrite(px, ih.biSizeImage, 1, f);
        fclose(f);
    }
    free(px);
    DeleteObject(bm);
    DeleteDC(mem);
    ReleaseDC(s_wnd, dc);
}

static void CALLBACK snapshot_due(HWND w, UINT m, UINT_PTR id, DWORD t)
{
    (void)m, (void)t;
    if (s_page == P_ROM && s_check_state == 1)
        return;                             /* (its line is to come: the timer goes on) */
    KillTimer(w, id);
    snapshot();
    if (s_page == P_GAME || s_page == P_TARGET)
        PostMessageW(w, WM_COMMAND, ID_NEXT, 0);
    else if (s_page == P_ROM && s_check_state == 2 && s_check.ok)
        PostMessageW(w, WM_COMMAND, ID_BUILD, 0);
    else if (s_page != P_BUILD)
        DestroyWindow(w);
}

static void page_shown(void)
{
    if (s_snapshots[0])
        SetTimer(s_wnd, 1, 400, snapshot_due);
}

/* ---- the ROM's check ------------------------------------------------------------------------------ */
typedef struct check_job { int game; wchar_t path[PATHS]; rb_check c; } check_job;

static DWORD WINAPI check_thread(LPVOID p)
{
    check_job *j = (check_job *)p;
    char path[PATHS * 3];
    to8(j->path, path, sizeof path);
    rb_check_rom(path, j->game, &j->c);
    PostMessageW(s_wnd, WM_RB_CHECKED, 0, (LPARAM)j);
    return 0;
}

static void start_check(void)
{
    check_job *j = calloc(1, sizeof *j);
    HANDLE h;
    if (!j)
        return;
    j->game = s_game;
    wcscpy(j->path, s_rom);
    s_check_state = 1;
    show_check();
    if ((h = CreateThread(NULL, 0, check_thread, j, 0, NULL)) != NULL)
        CloseHandle(h);
}

static void checked(check_job *j)
{
    if (j->game == s_game && !wcscmp(j->path, s_rom)) {     /* (else another was chosen since) */
        s_check = j->c;
        s_check_state = 2;
        show_check();
    }
    free(j);
}

/* ---- pickers ---------------------------------------------------------------------------------- */
static int pick(int folder, wchar_t *out)
{
    IFileOpenDialog *d;
    IShellItem *it;
    PWSTR p;
    int ok = 0;
    if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&d)))
        return 0;
    if (folder) {
        DWORD o;
        IFileOpenDialog_GetOptions(d, &o);
        IFileOpenDialog_SetOptions(d, o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    } else {
        COMDLG_FILTERSPEC f[2] = { { L"Super NES ROM (*.sfc;*.smc)", L"*.sfc;*.smc" }, { L"All files", L"*.*" } };
        IFileOpenDialog_SetFileTypes(d, 2, f);
    }
    if (SUCCEEDED(IFileOpenDialog_Show(d, s_wnd)) && SUCCEEDED(IFileOpenDialog_GetResult(d, &it))) {
        if (SUCCEEDED(IShellItem_GetDisplayName(it, SIGDN_FILESYSPATH, &p))) {
            if (wcslen(p) < PATHS) {
                wcscpy(out, p);
                ok = 1;
            }
            CoTaskMemFree(p);
        }
        IShellItem_Release(it);
    }
    IFileOpenDialog_Release(d);
    return ok;
}

/* ---- the build ------------------------------------------------------------------------------- */
static void progress(void *ctx, double f, const char *s)
{
    (void)ctx;
    s_fraction = f;
    if (s)
        to16(s, s_status_text, 256);
    PostMessageW(s_wnd, WM_RB_PROGRESS, 0, 0);
}

static DWORD WINAPI build_thread(LPVOID p)
{
    static char dest[PATHS * 3], rom[PATHS * 3];
    rb_job job = { 0 };
    (void)p;
    to8(dest_dir(), dest, sizeof dest);
    to8(s_rom, rom, sizeof rom);
    job.game = s_game;
    job.target = s_target;
    job.dest_dir = dest;
    job.rom = rom;
    s_result = rb_build(&job, progress, NULL, &s_cancel, s_err, sizeof s_err);
    rb_output_path(&job, s_out, sizeof s_out);
    PostMessageW(s_wnd, WM_RB_DONE, 0, 0);
    return 0;
}

static void build(void)
{
    rb_job job = { 0 };
    char dest[PATHS * 3], out[PATHS];
    wchar_t msg[4096], o16[PATHS], w[1024];
    int ours = 0;
    HANDLE h;
    to8(dest_dir(), dest, sizeof dest);
    job.game = s_game;
    job.target = s_target;
    job.dest_dir = dest;
    if (rb_output_exists(&job, &ours)) {
        rb_output_path(&job, out, sizeof out);
        to16(out, o16, PATHS);
        if (!ours) {
            swprintf(msg, 4096, L"%ls already exists and was not made by %ls, so it will not be replaced. Move it away or "
                                L"choose another folder.", o16, k_product);
            MessageBoxW(s_wnd, msg, k_product, MB_ICONWARNING | MB_OK);
            return;
        }
        swprintf(msg, 4096, L"An earlier build is at %ls.\r\n\r\nReplace it? %ls", o16, to16(rb_saves_kept(s_target), w, 1024));
        if (MessageBoxW(s_wnd, msg, k_product, MB_ICONQUESTION | MB_YESNO) != IDYES)
            return;
    }
    s_cancel = 0;
    page_build();
    if ((h = CreateThread(NULL, 0, build_thread, NULL, 0, NULL)) != NULL)
        CloseHandle(h);
}

/* the build's folder, the file in it chosen where it is one; or the game itself */
static void open_build(int play)
{
    rb_job job = { 0 };
    char dest[PATHS * 3], exe[PATHS];
    wchar_t o[PATHS], w[PATHS + 16];
    to16(s_out, o, PATHS);
    if (play) {
        to8(dest_dir(), dest, sizeof dest);
        job.game = s_game;
        job.target = s_target;
        job.dest_dir = dest;
        rb_program_path(&job, exe, sizeof exe);
        ShellExecuteW(s_wnd, L"open", to16(exe, w, PATHS), NULL, o, SW_SHOWNORMAL);
    } else if (s_target == RB_ANDROID) {
        swprintf(w, PATHS + 16, L"/select,\"%ls\"", o);
        ShellExecuteW(s_wnd, L"open", L"explorer.exe", w, NULL, SW_SHOWNORMAL);
    } else {
        ShellExecuteW(s_wnd, L"open", o, NULL, NULL, SW_SHOWNORMAL);
    }
}

/* ---- the window ------------------------------------------------------------------------------ */
static void stop_build(void)
{
    HWND b = GetDlgItem(s_wnd, ID_CANCEL);
    s_cancel = 1;
    if (b)
        EnableWindow(b, FALSE);
    if (s_status)
        SetWindowTextW(s_status, L"Stopping...");
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_CTLCOLORSTATIC: {
        HWND c = (HWND)lp;
        SetBkMode((HDC)wp, TRANSPARENT);
        if (c == s_romtext && s_rom[0] && s_check_state == 2)
            SetTextColor((HDC)wp, s_check.ok ? RGB(0, 128, 0) : RGB(192, 0, 0));
        if (c == s_errtext)
            SetTextColor((HDC)wp, RGB(192, 0, 0));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id >= ID_GAME && id < ID_GAME + RB_GAMES) {
            if (s_game != id - ID_GAME) {                   /* its ROM is another */
                s_game = id - ID_GAME;
                s_rom[0] = 0;
                s_check_state = 0;
            }
            return 0;
        }
        if (id >= ID_TARGET && id < ID_TARGET + RB_TARGETS) {
            s_target = id - ID_TARGET;
            return 0;
        }
        switch (id) {
        case ID_NEXT: if (s_page == P_GAME) page_target(); else page_rom(); break;
        case ID_BACK: if (s_page == P_RESULT) page_rom(); else if (s_page == P_ROM) page_target(); else page_game(); break;
        case ID_ROM: if (pick(0, s_rom)) start_check(); break;
        case ID_DEST: if (pick(1, s_dest)) page_rom(); break;
        case ID_BUILD: build(); break;
        case ID_CANCEL: stop_build(); break;
        case ID_SHOW: open_build(0); break;
        case ID_PLAY: open_build(1); break;
        case ID_DONE: DestroyWindow(w); break;
        case IDCANCEL: break;                               /* (Escape, by IsDialogMessage: nothing) */
        }
        return 0;
    }
    case WM_RB_CHECKED:
        checked((check_job *)lp);
        return 0;
    case WM_RB_PROGRESS:
        if (s_bar) {
            SendMessageW(s_bar, PBM_SETPOS, (WPARAM)(s_fraction * 1000), 0);
            if (!s_cancel)
                SetWindowTextW(s_status, s_status_text);
        }
        return 0;
    case WM_RB_DONE:
        page_result();
        return 0;
    case WM_CLOSE:
        if (s_page == P_BUILD)                              /* stop the build first; it clears up after itself */
            stop_build();
        else
            DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

/* --cli: the arguments in UTF-8, and somewhere for what is said */
static int cli(int argc, LPWSTR *argv)
{
    char **a = calloc((size_t)argc + 1, sizeof *a);
    HANDLE o = GetStdHandle(STD_OUTPUT_HANDLE);
    int i;
    if (!a)
        return 1;
    for (i = 0; i < argc; i++) {
        size_t n = wcslen(argv[i]) * 3 + 1;
        if ((a[i] = malloc(n)) == NULL)
            return 1;
        to8(argv[i], a[i], (int)n);
    }
    if ((!o || o == INVALID_HANDLE_VALUE || GetFileType(o) == FILE_TYPE_UNKNOWN) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
    i = rb_cli(argc, a);
    fflush(stdout);
    fflush(stderr);
    return i;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    WNDCLASSW wc = { 0 };
    NONCLIENTMETRICSW ncm = { .cbSize = sizeof ncm };
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES };
    LOGFONTW lf;
    RECT r = { 0, 0, W, BOTTOM + 48 };
    MSG msg;
    UINT d;
    int argc = 0, i, go = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    (void)prev, (void)cmd;
    if (argv && argc > 1 && !wcscmp(argv[1], L"--cli"))
        return cli(argc, argv);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    InitCommonControlsEx(&icc);
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    for (i = 1; argv && i < argc; i++) {
        const wchar_t *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : L"";
        char v8[64];
        to8(v, v8, sizeof v8);
        if (!wcscmp(k, L"--build")) { go = 1; continue; }
        if (!wcscmp(k, L"--game")) s_game = rb_game_arg(v8) < 0 ? RB_US : rb_game_arg(v8);
        else if (!wcscmp(k, L"--target")) s_target = rb_target_arg(v8) < 0 ? RB_WINDOWS : rb_target_arg(v8);
        else if (!wcscmp(k, L"--dest") && wcslen(v) < PATHS) wcscpy(s_dest, v);
        else if (!wcscmp(k, L"--rom") && wcslen(v) < PATHS) wcscpy(s_rom, v);
        else continue;
        i++;
    }
    LocalFree(argv);
    if (GetEnvironmentVariableW(L"RB_SNAPSHOT", s_snapshots, MAX_PATH) >= MAX_PATH)
        s_snapshots[0] = 0;
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.hIcon = LoadIconW(inst, L"APPICON");
    wc.lpszClassName = L"SecretOfManaBuilder";
    RegisterClassW(&wc);
    s_wnd = CreateWindowExW(0, wc.lpszClassName, k_product, style, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, NULL, NULL, inst, NULL);
    d = GetDpiForWindow(s_wnd);
    r.right = MulDiv(r.right, (int)d, 96);
    r.bottom = MulDiv(r.bottom, (int)d, 96);
    AdjustWindowRectExForDpi(&r, style, FALSE, 0, d);
    SetWindowPos(s_wnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0, d);
    s_font = CreateFontIndirectW(&ncm.lfMessageFont);
    lf = ncm.lfMessageFont;
    lf.lfWeight = FW_SEMIBOLD;
    s_bold = CreateFontIndirectW(&lf);
    lf.lfHeight = MulDiv(lf.lfHeight, 3, 2);
    s_title = CreateFontIndirectW(&lf);
    lf = ncm.lfMessageFont;
    wcscpy(lf.lfFaceName, L"Consolas");
    s_mono = CreateFontIndirectW(&lf);
    ShowWindow(s_wnd, show);
    if (go && s_rom[0]) {                                   /* (the check here: the build asks what it said) */
        char rom[PATHS * 3];
        to8(s_rom, rom, sizeof rom);
        rb_check_rom(rom, s_game, &s_check);
        s_check_state = 2;
        page_rom();
        build();
    } else {
        page_game();
    }
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(s_wnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return 0;
}
