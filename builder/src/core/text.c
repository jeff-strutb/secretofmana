/* text.c: what the pages of all three front ends say of a build. */
#include <string.h>
#include "rb_int.h"

const char *rb_what(void)
{
    return "This makes a native build of Secret of Mana from your own copy of it, with English and Japanese in one game. Choose what to "
           "build it for.";
}

const char *rb_target_what(int target)
{
    switch (target) {
    case RB_MACOS: return "An app, for macOS 12 or later, on Apple silicon and Intel.";
    case RB_IOS: return "An .ipa, for iOS and iPadOS 15 or later, played by touch or with a game controller.";
    case RB_WINDOWS: return "A folder with the game in it, for 64-bit Windows 10 or later.";
    case RB_LINUX: return "A folder with the game in it, for 64-bit PCs and the Steam Deck. It draws with Vulkan.";
    default: return "An .apk, for phones and tablets with Android 8 or later, a 64-bit ARM processor and Vulkan, played by "
                    "touch or with a game controller.";
    }
}

const char *rb_files_what(void)
{
    return "The game's data is copyrighted, so the builder cannot include it. Provide a ROM of your cartridge "
           "(.sfc or .smc). The build takes the game's data from it; the ROM's program is not used.";
}

const char *rb_file_adds(int file)
{
    switch (file) {
    case RB_ROM_US: return "Needed: the game itself.";
    case RB_ROM_JP: return "If you have it: adds Japanese, which the pause menu switches to, and the title picture as it was drawn.";
    default: return "If you have it: the patch of the hack \"Secret of Mana, Turbo\". Adds its pictures to New Game + and tidies some maps.";
    }
}

void rb_check_text(int file, const char *name, const rb_check *c, char *out, size_t n)
{
    if (c->ok)
        snprintf(out, n, "\xE2\x9C\x93 %s matches%s%s", name, c->note[0] ? ". " : "", c->note);
    else
        snprintf(out, n, "\xE2\x9C\x97 %s does not match%s: its MD5 is %s. %s", name, file == RB_ROM_US ? "" : " and is left out",
                 c->md5[0] ? c->md5 : "unknown", c->note);
}

const char *rb_saves_kept(int target)
{
    return target == RB_IOS || target == RB_ANDROID
        ? "Your saved games are on the device, not in this file."
        : target == RB_MACOS ? "Your saved games are kept; they are in a folder beside the app, not in it."
        : "Your saved games are kept: the folder \"save\" goes over into the new build.";
}

void rb_ready_text(int target, int is_signed, char *out, size_t n)
{
    static const char *const keys = "The arrow keys move, Z attacks, X runs, A opens the ring menu, S an ally's, Shift changes the "
                                    "hero and Return is Start; a controller works as it is plugged in. Escape, or a controller's "
                                    "menu button, opens the pause menu, where every key and button can be changed.";
    char key[2048];
    switch (target) {
    case RB_MACOS:
        snprintf(out, n, "%s\n\nYour saved games go in the folder secret-of-mana-save, beside the app: keep the two together. View, Enter "
                         "Full Screen (Control-Command-F) switches to full screen and back.", keys);
        break;
    case RB_WINDOWS:
        snprintf(out, n, "%s\n\nYour saved games go in the folder \"save\" beside the game; building again keeps them. F11 "
                         "switches to full screen and back.", keys);
        break;
    case RB_LINUX:
        snprintf(out, n, "%s\n\nYour saved games go in the folder \"save\" beside the game; building again keeps them. F11 "
                         "switches to full screen and back. Add to Applications puts the game in your desktop's menu, where "
                         "Steam's Add a Non-Steam Game finds it (on a Steam Deck, it then plays in Game Mode).", keys);
        break;
    case RB_IOS:
        snprintf(out, n, "%s\n\nOn the Home Screen it is called " RB_GAME ".", is_signed
            ? "It is signed with your Xcode signing. Install it on your iPhone or iPad from Xcode (Window, Devices and "
              "Simulators: drag it onto the device's installed apps) or with Apple Configurator."
            : "It is not signed: sign and install it yourself, for example with AltStore or Sideloadly.");
        break;
    default:
        rb_android_key_path(key, sizeof key);
        snprintf(out, n, "Copy it to your phone or tablet and open it there; Android asks once whether that app may "
                         "install others. Or, with a cable and Android's platform tools: adb install -r, and the file. "
                         "Among your apps it is called " RB_GAME ".\n\n"
                         "It is signed with a key of your own, which the builder made and keeps at\n%s\n"
                         "Keep that file. Android puts a newer build over this one only when both have the same key; "
                         "otherwise the game has to be removed first, and its saves go with it.", key);
    }
}
