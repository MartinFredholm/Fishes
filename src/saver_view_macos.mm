#import "saver_view.h"

#import <AppKit/AppKit.h>
#include <dlfcn.h>
#include <pwd.h>
#include <unistd.h>

#include "config.h"
#include "drawing.h"
#include "frame.h"
#include "frame_pacer.h"
#include "raylib.h"
#include "screen_layout.h"
#include "settings_file.h"
#include "user_settings.h"
#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

static float content_scale = 1.0f; // [pixel/pt]

extern "C" float saverContentScale(void) { return content_scale; }

extern "C" void saverSwapBuffers(void) {
    [[NSOpenGLContext currentContext] flushBuffer];
}

extern "C" void *saverGetProcAddress(const char *name) {
    return dlsym(RTLD_DEFAULT, name);
}

struct SaverRun {
    SimulationState state;
    ParameterSet params;
    ScreenLayout layout;
    World world;
    ViewParams view;
    Seabed seabed;
    std::vector<std::string> overlay_lines;
    double overlay_start;
    FramePacer pacer;
};

static FishesSaverView *raylib_owner = nil;
static __weak FishesSaverView *newest_started = nil;

static NSScreen *mainDisplay() { return NSScreen.screens.firstObject; }

static double secondsNow() {
    return std::chrono::duration<double>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

static CGDirectDisplayID displayID(NSScreen *screen) {
    return [screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
}

// [Hz]. Before macOS 12 there is no variable refresh rate on Macs, and the
// display mode gives the rate, or 0 for built-in panels.
static double maximumRefreshRate(NSScreen *screen) {
    double rate = 0.0;
    if (@available(macOS 12.0, *)) {
        rate = (double)screen.maximumFramesPerSecond;
    } else {
        CGDisplayModeRef mode = CGDisplayCopyDisplayMode(displayID(screen));
        if (mode) {
            rate = CGDisplayModeGetRefreshRate(mode);
            CGDisplayModeRelease(mode);
        }
    }
    return rate > 0.0 ? rate : SAVER_FALLBACK_REFRESH_RATE;
}

// The saver host's $HOME is its container; the account database gives the
// real home, where the app keeps the settings file.
static ParsedSettings readSettingsFromRealHome(const SettingsTable &table) {
    const passwd *account = getpwuid(getuid());
    if (!account || !account->pw_dir)
        return {defaultValues(table), {}};
    return readUserSettingsReadOnly(table, account->pw_dir);
}

static std::vector<std::string>
warningOverlayLines(const std::vector<std::string> &warnings) {
    if (warnings.empty())
        return {};
    std::vector<std::string> lines = {"Settings warnings:"};
    lines.insert(lines.end(), warnings.begin(), warnings.end());
    return lines;
}

static BOOL isSameDisplay(NSScreen *a, NSScreen *b) {
    return a && b && displayID(a) == displayID(b);
}

static NSOpenGLView *makeOpenGLView(NSRect frame) {
    NSOpenGLPixelFormatAttribute attributes[] = {
        NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersion3_2Core,
        NSOpenGLPFADoubleBuffer, NSOpenGLPFAAccelerated,
        NSOpenGLPFAColorSize, 24, NSOpenGLPFAAlphaSize, 8,
        NSOpenGLPFADepthSize, 24, NSOpenGLPFAMultisample,
        NSOpenGLPFASampleBuffers, 1, NSOpenGLPFASamples, 4, 0};
    NSOpenGLPixelFormat *format =
        [[NSOpenGLPixelFormat alloc] initWithAttributes:attributes];
    NSOpenGLView *view = [[NSOpenGLView alloc] initWithFrame:frame
                                                 pixelFormat:format];
    view.wantsBestResolutionOpenGLSurface = YES;
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    GLint no_vsync = 0;
    [view.openGLContext setValues:&no_vsync
                     forParameter:NSOpenGLContextParameterSwapInterval];
    return view;
}

@implementation FishesSaverView {
    NSOpenGLView *_gl;
    std::unique_ptr<SaverRun> _run;
    id _willStopObserver;
}

- (instancetype)initWithFrame:(NSRect)frame isPreview:(BOOL)isPreview {
    self = [super initWithFrame:frame isPreview:isPreview];
    if (!self)
        return nil;
    __weak FishesSaverView *weakSelf = self;
    _willStopObserver = [NSDistributedNotificationCenter.defaultCenter
        addObserverForName:@"com.apple.screensaver.willstop"
                    object:nil
                     queue:NSOperationQueue.mainQueue
                usingBlock:^(NSNotification *) {
                  [weakSelf stopAnimation];
                }];
    return self;
}

- (void)dealloc {
    [NSDistributedNotificationCenter.defaultCenter
        removeObserver:_willStopObserver];
    [self releaseRaylib];
}

- (BOOL)isOpaque {
    return YES;
}

- (void)drawRect:(NSRect)rect {
    [NSColor.blackColor setFill];
    NSRectFill(rect);
}

- (void)startAnimation {
    self.animationTimeInterval = SAVER_ANIMATION_INTERVAL;
    if ([self showsFishes]) {
        [newest_started hideWindowReplacedBy:self];
        newest_started = self;
    }
    [super startAnimation];
}

// The host never closes a session's window. Left on screen, older windows show
// black behind the lock screen instead of the wallpaper.
- (void)hideWindowReplacedBy:(FishesSaverView *)newer {
    if (self == newer || self.isPreview || self.window == newer.window)
        return;
    [self.window orderOut:nil];
}

- (void)stopAnimation {
    [self releaseRaylib];
    [super stopAnimation];
}

- (BOOL)showsFishes {
    return self.isPreview || isSameDisplay(self.window.screen, mainDisplay());
}

- (ScreenLayout)layoutWith:(const LayoutParams &)params {
    NSSize main = mainDisplay().frame.size;
    if (self.isPreview)
        return thumbnailLayout((float)main.width, (float)main.height,
                               (float)self.bounds.size.width,
                               (float)self.bounds.size.height, params);
    return screenLayout((float)main.width, (float)main.height, params);
}

- (BOOL)acquireRaylib {
    if (_run)
        return YES;
    if (raylib_owner || self != newest_started)
        return NO;

    _gl = makeOpenGLView(self.bounds);
    [self addSubview:_gl];
    [_gl.openGLContext makeCurrentContext];
    NSSize points = _gl.bounds.size;
    content_scale =
        (float)([_gl convertRectToBacking:_gl.bounds].size.width / points.width);
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT);
    InitWindow((int)points.width, (int)points.height, "Fishes");
    raylib_owner = self;

    ParsedSettings settings = readSettingsFromRealHome(USER_SETTINGS);
    ParameterSet params =
        applyToParameters(settings.values, DEFAULT_PARAMETERS);
    LayoutParams layout_params = applyToLayout(settings.values, LAYOUT);
    if (self.probeForcesFishCap) {
        NSSize main = mainDisplay().frame.size;
        layout_params = layoutReachingFishCap((float)main.width,
                                              (float)main.height, layout_params);
    }
    ScreenLayout layout = [self layoutWith:layout_params];
    ViewParams view = {.window_width = GetScreenWidth(),
                       .window_height = GetScreenHeight(),
                       .meters_per_pixel = layout.scale};
    World world = worldForWindow((float)view.window_width,
                                 (float)view.window_height, layout.scale);
    Seabed seabed = loadSeabed(SEABED, view);
    std::vector<std::string> overlay_lines;
    if (!self.isPreview)
        overlay_lines = warningOverlayLines(settings.warnings);
    _run.reset(new SaverRun{
        spawnSimulation(world, layout.fish_count, layout.shark_count, params,
                        SPAWN_MARGIN, GRID_CELL_SIZE),
        params, layout, world, view, seabed, overlay_lines, GetTime(),
        startPacing(maximumRefreshRate(mainDisplay()), secondsNow())});
    return YES;
}

- (void)releaseRaylib {
    if (!_run)
        return;
    [_gl.openGLContext makeCurrentContext];
    unloadSeabed(_run->seabed);
    CloseWindow();
    _run.reset();
    [NSOpenGLContext clearCurrentContext];
    [_gl removeFromSuperview];
    _gl = nil;
    raylib_owner = nil;
}

- (void)animateOneFrame {
    if (_run && self != newest_started)
        [self releaseRaylib];
    if (![self acquireRaylib])
        return;
    if (!takeFrameIfDue(_run->pacer, secondsNow()))
        return;
    [_gl.openGLContext makeCurrentContext];
    if (!_run->overlay_lines.empty() &&
        GetTime() - _run->overlay_start > WARNING_DISPLAY_TIME)
        _run->overlay_lines.clear();
    float dt = std::min(GetFrameTime(), MAX_DT);
    stepFrame(_run->state, _run->params, _run->world, _run->view,
              _run->seabed, _run->overlay_lines, dt);
    if (self.probeFrameDrawn)
        self.probeFrameDrawn();
}

- (ScreenLayout)probeRunningLayout {
    return _run ? _run->layout : ScreenLayout{};
}

- (BOOL)hasConfigureSheet {
    return NO;
}

@end
