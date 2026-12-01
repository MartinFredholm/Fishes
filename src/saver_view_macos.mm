#import "saver_view.h"

#import <AppKit/AppKit.h>
#include <dlfcn.h>

#include "config.h"
#include "drawing.h"
#include "frame.h"
#include "raylib.h"
#include "screen_layout.h"
#include <algorithm>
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
    World world;
    ViewParams view;
    Seabed seabed;
};

static FishesSaverView *raylib_owner = nil;
static __weak FishesSaverView *newest_started = nil;

static NSScreen *mainDisplay() { return NSScreen.screens.firstObject; }

static BOOL isSameDisplay(NSScreen *a, NSScreen *b) {
    NSString *key = @"NSScreenNumber";
    return a && b && [a.deviceDescription[key] isEqual:b.deviceDescription[key]];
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
    if ([self showsFishes])
        newest_started = self;
    [super startAnimation];
}

- (void)stopAnimation {
    [self releaseRaylib];
    [super stopAnimation];
}

- (BOOL)showsFishes {
    return self.isPreview || isSameDisplay(self.window.screen, mainDisplay());
}

- (NSSize)layoutSize {
    return self.isPreview ? self.bounds.size : mainDisplay().frame.size;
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

    NSSize layout_size = [self layoutSize];
    ScreenLayout layout = screenLayout((float)layout_size.width,
                                       (float)layout_size.height, LAYOUT);
    ViewParams view = {.window_width = GetScreenWidth(),
                       .window_height = GetScreenHeight(),
                       .meters_per_pixel = layout.scale};
    World world = worldForWindow((float)view.window_width,
                                 (float)view.window_height, layout.scale);
    Seabed seabed = loadSeabed(SEABED, view);
    _run.reset(new SaverRun{
        spawnSimulation(world, layout.fish_count, layout.shark_count,
                        DEFAULT_PARAMETERS, SPAWN_MARGIN, GRID_CELL_SIZE),
        world, view, seabed});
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
    [_gl.openGLContext makeCurrentContext];
    const std::vector<std::string> no_overlay;
    float dt = std::min(GetFrameTime(), MAX_DT);
    stepFrame(_run->state, DEFAULT_PARAMETERS, _run->world, _run->view,
              _run->seabed, no_overlay, dt);
}

- (BOOL)hasConfigureSheet {
    return NO;
}

@end
