/* main.m: the builder's macOS front end (AppKit).
 *
 *   1 which game: Secret of Mana (USA) or Seiken Densetsu 2 (Japan)
 *   2 what to build for: the Mac, the iPhone and iPad (signed with the player's own Xcode
 *     signing when this Mac has it, else an unsigned .ipa), or Android
 *   3 the player's ROM of that game, checked by MD5, and the folder to build into; only a ROM that
 *     matches is built from
 *   4 the build (core/build.c), with progress
 *   5 the result: the app, .ipa or .apk and what to do with it, or the error that stopped it
 *
 * Arguments fill in the choices:
 *   --game us|jp  --target mac|ios|android  --rom FILE  --dest DIR
 * With --cli first it builds without a window (core/cli.c). RB_SNAPSHOT=DIR goes through the
 * pages by itself, with no window on the screen, and writes each to DIR as a PNG. */
#import <Cocoa/Cocoa.h>
#include "rb.h"

void rb_host_games(char *path, size_t n)
{
    @autoreleasepool {
        snprintf(path, n, "%s", [NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"payload"].fileSystemRepresentation);
    }
}

@interface Builder : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property (strong) NSWindow *window;
@property int game, target;
@property (copy) NSString *signing;           /* the iPhone build's signing for the game, nil: unsigned */
@property (copy) NSString *dest;              /* nil: the target's own (Applications, or the Desktop for a file) */
@property (copy) NSString *rom;
@property int checking;                       /* a ROM is being read */
@property BOOL checked;                       /* what it said is in _check */
@property BOOL building;
@property (strong) NSArray<NSButton *> *radios;
@property (strong) NSTextField *destLabel, *romLabel, *status;
@property (strong) NSButton *buildButton, *defaultButton;
@property (strong) NSProgressIndicator *bar;
@end

static volatile int g_cancel;
static NSString *g_snapshots;                 /* RB_SNAPSHOT */

static NSTextField *label(NSString *s, CGFloat size, BOOL bold)
{
    NSTextField *t = [NSTextField wrappingLabelWithString:s];
    t.font = bold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size];
    t.selectable = YES;
    return t;
}

static NSTextField *mono(NSString *s)
{
    NSTextField *t = [NSTextField labelWithString:s];
    t.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
    t.textColor = NSColor.secondaryLabelColor;
    t.lineBreakMode = NSLineBreakByTruncatingMiddle;
    t.selectable = YES;
    [t setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    return t;
}

static NSStackView *vstack(NSArray<NSView *> *views, CGFloat spacing)
{
    NSStackView *s = [NSStackView stackViewWithViews:views];
    s.orientation = NSUserInterfaceLayoutOrientationVertical;
    s.alignment = NSLayoutAttributeLeading;
    s.spacing = spacing;
    return s;
}

static NSStackView *hstack(NSArray<NSView *> *views)
{
    NSStackView *s = [NSStackView stackViewWithViews:views];
    s.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    s.spacing = 8;
    return s;
}

static void progress_cb(void *ctx, double f, const char *s)
{
    Builder *b = (__bridge Builder *)ctx;
    NSString *str = s ? @(s) : nil;
    dispatch_async(dispatch_get_main_queue(), ^{
        b.bar.doubleValue = f * 100;
        if (str && !g_cancel)
            b.status.stringValue = str;
    });
}

@implementation Builder {
    rb_check _check;
}

- (void)applicationDidFinishLaunching:(NSNotification *)n
{
    NSMenu *bar = [NSMenu new], *app = [NSMenu new];
    NSMenuItem *item = [NSMenuItem new];
    NSArray<NSString *> *a = NSProcessInfo.processInfo.arguments;
    [app addItemWithTitle:@"Quit " RB_PRODUCT action:@selector(terminate:) keyEquivalent:@"q"];
    item.submenu = app;
    [bar addItem:item];
    NSApp.mainMenu = bar;
    self.target = RB_MACOS;
    for (NSUInteger i = 1; i + 1 < a.count; i++) {
        NSString *k = a[i], *v = a[i + 1];
        if ([k isEqualToString:@"--game"]) self.game = MAX(0, rb_game_arg(v.UTF8String));
        else if ([k isEqualToString:@"--target"]) self.target = MAX(0, rb_target_arg(v.UTF8String));
        else if ([k isEqualToString:@"--dest"]) self.dest = v;
        else if ([k isEqualToString:@"--rom"]) self.rom = v;
        else continue;
        i++;
    }
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 620, 470)
                                              styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable
                                                backing:NSBackingStoreBuffered defer:NO];
    self.window.title = @RB_PRODUCT;
    self.window.delegate = self;
    self.window.releasedWhenClosed = NO;
    [self.window center];
    [self showGame:nil];
    if (g_snapshots)
        return;
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)a { return YES; }

/* a build under way is stopped first: it clears up after itself, and its result page says so */
- (BOOL)stopBuild
{
    if (!self.building)
        return NO;
    [self cancelBuild:self.defaultButton];
    return YES;
}
- (BOOL)windowShouldClose:(NSWindow *)w { return ![self stopBuild]; }
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)a
{
    return [self stopBuild] ? NSTerminateCancel : NSTerminateNow;
}

- (NSString *)destination
{
    if (self.dest)
        return self.dest;
    return NSSearchPathForDirectoriesInDomains(self.target == RB_MACOS ? NSApplicationDirectory : NSDesktopDirectory,
                                               NSUserDomainMask, YES).firstObject;
}

/* the page: its content, and the buttons' row at the bottom right, the default one last */
- (void)setPage:(NSArray<NSView *> *)views spacing:(CGFloat)gap buttons:(NSArray<NSButton *> *)buttons
{
    NSView *root = [NSView new];
    NSStackView *content = vstack(views, gap), *bb = hstack(buttons);
    content.translatesAutoresizingMaskIntoConstraints = NO;
    bb.translatesAutoresizingMaskIntoConstraints = NO;
    [root addSubview:content];
    [root addSubview:bb];
    [NSLayoutConstraint activateConstraints:@[
        [content.topAnchor constraintEqualToAnchor:root.topAnchor constant:24],
        [content.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:28],
        [content.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-28],
        [bb.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],
        [bb.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],
        [content.bottomAnchor constraintLessThanOrEqualToAnchor:bb.topAnchor constant:-16],
    ]];
    self.defaultButton = buttons.lastObject;
    if (!self.building)
        self.defaultButton.keyEquivalent = @"\r";
    self.window.contentView = root;
    [self snapshot];
}

/* RB_SNAPSHOT: the page to a file, then on as its default button goes */
- (void)snapshot
{
    static int n;
    if (!g_snapshots)
        return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 300 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        NSView *v = self.window.contentView;
        NSRect r = v.bounds;
        NSButton *next = self.defaultButton;
        if (self.checking) {                                /* (the ROM's line is to come) */
            [self snapshot];
            return;
        }
        NSBitmapImageRep *rep = [v bitmapImageRepForCachingDisplayInRect:r];
        [v.effectiveAppearance performAsCurrentDrawingAppearance:^{
            NSGraphicsContext *g = [NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
            [NSGraphicsContext saveGraphicsState];
            NSGraphicsContext.currentContext = g;
            [NSColor.windowBackgroundColor setFill];
            NSRectFill(r);
            [v displayRectIgnoringOpacity:r inContext:g];
            [NSGraphicsContext restoreGraphicsState];
        }];
        [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
            writeToFile:[g_snapshots stringByAppendingPathComponent:[NSString stringWithFormat:@"page%02d.png", ++n]] atomically:YES];
        if (self.building)
            return;
        if (next.action == @selector(play:) || next.action == @selector(reveal:) || [next.title isEqualToString:@"Back"] ||
            !next.enabled || (next.action == @selector(build:) && !self->_check.ok))
            exit(0);
        [next performClick:nil];
    });
}

- (NSButton *)button:(NSString *)t action:(SEL)a { return [NSButton buttonWithTitle:t target:self action:a]; }

/* choices, each with a line on it */
- (NSArray<NSView *> *)radios:(NSArray<NSString *> *)names notes:(NSArray<NSView *> *)notes tags:(const int *)tags
                       chosen:(int)chosen action:(SEL)a
{
    NSMutableArray<NSView *> *v = [NSMutableArray new];
    NSMutableArray<NSButton *> *all = [NSMutableArray new];
    for (NSUInteger i = 0; i < names.count; i++) {
        NSButton *r = [NSButton radioButtonWithTitle:names[i] target:self action:a];
        NSStackView *note = hstack(@[ notes[i] ]);
        r.font = [NSFont systemFontOfSize:13 weight:NSFontWeightSemibold];
        r.tag = tags[i];
        r.state = tags[i] == chosen ? NSControlStateValueOn : NSControlStateValueOff;
        [notes[i].widthAnchor constraintEqualToConstant:520].active = YES;
        note.edgeInsets = NSEdgeInsetsMake(0, 20, 0, 0);
        [all addObject:r];
        [v addObject:vstack(@[ r, note ], 3)];
    }
    self.radios = all;
    return v;
}

- (void)picked:(NSButton *)b                                /* (each is in a view of its own: AppKit does not group them) */
{
    for (NSButton *r in self.radios)
        r.state = r == b ? NSControlStateValueOn : NSControlStateValueOff;
}

static NSTextField *note(NSString *s)
{
    NSTextField *t = label(s, 12, NO);
    t.textColor = NSColor.secondaryLabelColor;
    return t;
}

/* ---- 1: which game ------------------------------------------------------------------------------ */
- (void)showGame:(id)s
{
    static const int tags[RB_GAMES] = { RB_US, RB_JP };
    NSMutableArray<NSView *> *v = [NSMutableArray arrayWithArray:@[
        label(@RB_PRODUCT, 20, YES),
        label(@"This makes a native build of Secret of Mana, or of Seiken Densetsu 2, from your own copy of it: for this Mac, for the iPhone and iPad, or for "
              @"Android. Choose the game.", 13, NO) ]];
    [v addObjectsFromArray:[self radios:@[ @(rb_game_name(RB_US)), @(rb_game_name(RB_JP)) ]
                                  notes:@[ note(@(rb_game_what(RB_US))), note(@(rb_game_what(RB_JP))) ]
                                   tags:tags chosen:self.game action:@selector(pickGame:)]];
    [self setPage:v spacing:16 buttons:@[ [self button:@"Continue" action:@selector(showTarget:)] ]];
}

- (void)pickGame:(NSButton *)b
{
    if (self.game != (int)b.tag) {                          /* its ROM is another */
        self.game = (int)b.tag;
        self.rom = nil;
        self.checked = NO;
    }
    [self picked:b];
}

/* ---- 2: what to build for ------------------------------------------------------------------------ */
- (void)showTarget:(id)s
{
    int t[RB_TARGETS], n = rb_targets(t);
    NSMutableArray<NSString *> *names = [NSMutableArray new];
    NSMutableArray<NSView *> *notes = [NSMutableArray new], *v = [NSMutableArray arrayWithArray:@[
        label([NSString stringWithFormat:@"Build %s", rb_game_name(self.game)], 20, YES),
        label(@"Choose what to build it for.", 13, NO) ]];
    char d[512];
    self.signing = rb_ios_signing(self.game, d, sizeof d) ? @(d) : nil;
    for (int i = 0; i < n; i++) {
        NSString *what = @(rb_target_what(self.game, t[i]));
        [names addObject:@(rb_target_name(t[i]))];
        if (t[i] == RB_IOS && self.signing)
            what = [what stringByAppendingFormat:@" Signed with your Xcode signing (%@), ready to install.", self.signing];
        if (t[i] == RB_IOS && !self.signing) {
            NSTextField *no = label(@"No Xcode signing certificate with a provisioning profile was found on this Mac, so it "
                                    @"will not be signed: you sign and install it yourself (for example with AltStore or "
                                    @"Sideloadly).", 12, NO);
            no.textColor = NSColor.systemRedColor;
            [no.widthAnchor constraintEqualToConstant:520].active = YES;
            [notes addObject:vstack(@[ note(what), no ], 3)];
        } else {
            [notes addObject:note(what)];
        }
    }
    [v addObjectsFromArray:[self radios:names notes:notes tags:t chosen:self.target action:@selector(pickTarget:)]];
    [self setPage:v spacing:16 buttons:@[ [self button:@"Back" action:@selector(showGame:)],
                                          [self button:@"Continue" action:@selector(showRom:)] ]];
}

- (void)pickTarget:(NSButton *)b
{
    self.target = (int)b.tag;
    [self picked:b];
}

/* ---- 3: the player's ROM, and where to -------------------------------------------------------------- */
- (void)showRom:(id)s
{
    self.romLabel = mono(@"No file chosen");
    self.destLabel = mono(self.destination);
    self.buildButton = [self button:@"Build" action:@selector(build:)];
    NSView *rom = vstack(@[
        hstack(@[ label([NSString stringWithFormat:@"%s: cartridge ROM", rb_rom_name(self.game)], 13, YES),
                  [self button:@"Choose..." action:@selector(chooseRom:)] ]),
        mono([NSString stringWithFormat:@"Expected MD5    %s", rb_rom_md5(self.game)]), self.romLabel ], 4);
    NSView *dest = vstack(@[ label([NSString stringWithFormat:@"Build %s into:", rb_output_name(self.game, self.target)], 13, YES),
                             hstack(@[ self.destLabel, [self button:@"Choose..." action:@selector(chooseDest:)] ]) ], 4);
    [self showCheck];
    if (self.rom && !self.checked && !self.checking)        /* (named on the command line) */
        [self check:self.rom];
    [self setPage:@[ label(@"Your copy of the game", 20, YES), label(@(rb_rom_what()), 13, NO), rom, dest ] spacing:18
          buttons:@[ [self button:@"Back" action:@selector(showTarget:)], self.buildButton ]];
}

- (void)showCheck
{
    self.buildButton.enabled = self.rom && self.checked && _check.ok;
    if (!self.rom)
        return;
    if (!self.checked) {
        self.romLabel.stringValue = [NSString stringWithFormat:@"%@: checking...", self.rom.lastPathComponent];
        self.romLabel.textColor = NSColor.secondaryLabelColor;
        return;
    }
    self.romLabel.maximumNumberOfLines = 0;
    self.romLabel.stringValue = [NSString stringWithFormat:@"%@\nYour file's MD5 %s  %@%s%s", self.rom.lastPathComponent, _check.md5,
                                 _check.ok ? @"✓ matches" : @"✗ does not match", _check.note[0] ? "\n" : "", _check.note];
    self.romLabel.textColor = _check.ok ? NSColor.systemGreenColor : NSColor.systemRedColor;
}

- (void)check:(NSString *)path
{
    int game = self.game;
    self.rom = path;
    self.checked = NO;
    self.checking++;
    [self showCheck];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        rb_check c;
        rb_check_rom(path.fileSystemRepresentation, game, &c);
        dispatch_async(dispatch_get_main_queue(), ^{
            self.checking--;
            if (game != self.game || ![path isEqualToString:self.rom])
                return;                                     /* another was chosen since */
            self->_check = c;
            self.checked = YES;
            [self showCheck];
        });
    });
}

- (void)chooseRom:(id)s
{
    NSOpenPanel *p = [NSOpenPanel openPanel];
    p.canChooseFiles = YES;
    p.canChooseDirectories = NO;
    [p beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        if (r == NSModalResponseOK)
            [self check:p.URL.path];
    }];
}

- (void)chooseDest:(id)s
{
    NSOpenPanel *p = [NSOpenPanel openPanel];
    p.canChooseDirectories = YES;
    p.canChooseFiles = NO;
    p.canCreateDirectories = YES;
    p.prompt = @"Choose";
    p.directoryURL = [NSURL fileURLWithPath:self.destination];
    [p beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        if (r == NSModalResponseOK) {
            self.dest = p.URL.path;
            self.destLabel.stringValue = self.dest;
        }
    }];
}

/* ---- 4: the build ------------------------------------------------------------------------------ */
- (void)build:(id)s
{
    rb_job job = { 0 };
    char out[2048];
    int ours = 0;
    job.game = self.game;
    job.target = self.target;
    job.dest_dir = self.destination.fileSystemRepresentation;
    if (!rb_output_exists(&job, &ours)) {
        [self startBuild];
        return;
    }
    NSAlert *a = [NSAlert new];
    rb_output_path(&job, out, sizeof out);
    if (!ours) {
        a.messageText = [NSString stringWithFormat:@"%s already exists", rb_output_name(self.game, self.target)];
        a.informativeText = [NSString stringWithFormat:@"%@ was not made by " RB_PRODUCT ", so it will not be replaced. Move it "
                                                       @"away or choose another folder.", @(out)];
        [a beginSheetModalForWindow:self.window completionHandler:nil];
        return;
    }
    a.messageText = [NSString stringWithFormat:@"Replace %s?", rb_output_name(self.game, self.target)];
    a.informativeText = [NSString stringWithFormat:@"An earlier build is at %@. %s", @(out), rb_saves_kept(self.target)];
    [a addButtonWithTitle:@"Replace"];
    [a addButtonWithTitle:@"Cancel"];
    [a beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        if (r == NSAlertFirstButtonReturn)
            [self startBuild];
    }];
}

- (void)startBuild
{
    int game = self.game, target = self.target;
    NSString *dest = self.destination, *rom = self.rom;
    self.bar = [NSProgressIndicator new];
    self.bar.indeterminate = NO;
    self.bar.minValue = 0;
    self.bar.maxValue = 100;
    [self.bar.widthAnchor constraintEqualToConstant:540].active = YES;
    self.status = label(@"Starting", 13, NO);
    g_cancel = 0;
    self.building = YES;
    [self setPage:@[ label([NSString stringWithFormat:@"Building %s for %s", rb_game_name(game), rb_target_name(target)], 20, YES),
                     self.bar, self.status ] spacing:14 buttons:@[ [self button:@"Cancel" action:@selector(cancelBuild:)] ]];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        rb_job job = { 0 };
        char err[1024] = "", out[2048];
        job.game = game;
        job.target = target;
        job.dest_dir = dest.fileSystemRepresentation;
        job.rom = rom.fileSystemRepresentation;
        int ok = rb_build(&job, progress_cb, (__bridge void *)self, &g_cancel, err, sizeof err);
        rb_output_path(&job, out, sizeof out);
        NSString *e = @(err), *o = @(out);
        dispatch_async(dispatch_get_main_queue(), ^{
            self.building = NO;
            [self showResult:ok error:e output:o];
        });
    });
}

- (void)cancelBuild:(NSButton *)b
{
    g_cancel = 1;
    b.enabled = NO;
    self.status.stringValue = @"Stopping...";
}

/* ---- 5: the result ------------------------------------------------------------------------------ */
- (void)showResult:(int)ok error:(NSString *)err output:(NSString *)out
{
    NSButton *back = [self button:@"Back" action:@selector(showRom:)], *quit = [self button:@"Quit" action:@selector(terminate:)];
    if (ok) {
        char how[4096];
        NSButton *show = [self button:@"Show in Finder" action:@selector(reveal:)], *play = [self button:@"Open the Game" action:@selector(play:)];
        show.identifier = play.identifier = out;
        rb_ready_text(self.game, self.target, self.signing != nil, how, sizeof how);
        quit.title = @"Done";
        [self setPage:@[ label([NSString stringWithFormat:@"%s is ready", rb_game_name(self.game)], 20, YES),
                         label(@"The build is complete. It carries everything it needs: the ROM is not needed to play.", 13, NO),
                         mono(out), label(@(how), 13, NO) ] spacing:14
              buttons:self.target == RB_MACOS ? @[ quit, show, play ] : @[ quit, show ]];
        return;
    }
    if (g_cancel) {
        [self setPage:@[ label(@"The build was cancelled", 20, YES), label(@"Nothing was left behind in the folder.", 13, NO) ]
              spacing:14 buttons:@[ quit, back ]];
        return;
    }
    NSImageView *icon = [NSImageView imageViewWithImage:[NSImage imageNamed:NSImageNameCaution]];
    NSTextField *msg = label([NSString stringWithFormat:@"Error: %@", err], 13, NO);
    NSMutableArray<NSView *> *v = [NSMutableArray arrayWithArray:@[
        hstack(@[ icon, label([NSString stringWithFormat:@"%s could not be built", rb_game_name(self.game)], 20, YES) ]), msg ]];
    msg.textColor = NSColor.systemRedColor;
    [icon.widthAnchor constraintEqualToConstant:40].active = YES;
    [icon.heightAnchor constraintEqualToConstant:40].active = YES;
    [v addObject:label(@"Nothing was left behind in the folder.", 12, NO)];
    [self setPage:v spacing:14 buttons:@[ quit, back ]];
}

- (void)reveal:(NSButton *)b { [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[ [NSURL fileURLWithPath:b.identifier] ]]; }

- (void)play:(NSButton *)b
{
    [NSWorkspace.sharedWorkspace openApplicationAtURL:[NSURL fileURLWithPath:b.identifier]
                                        configuration:[NSWorkspaceOpenConfiguration configuration]
                                    completionHandler:nil];
}

- (void)terminate:(id)s { [NSApp terminate:nil]; }

@end

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--cli"))
        return rb_cli(argc, argv);
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        Builder *b = [Builder new];
        g_snapshots = NSProcessInfo.processInfo.environment[@"RB_SNAPSHOT"];
        app.activationPolicy = g_snapshots ? NSApplicationActivationPolicyProhibited : NSApplicationActivationPolicyRegular;
        app.delegate = b;
        [app run];
    }
    return 0;
}
