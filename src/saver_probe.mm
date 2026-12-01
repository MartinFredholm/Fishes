#import <AppKit/AppKit.h>
#include <pwd.h>
#include <unistd.h>

#include "config.h"
#include "raylib.h"
#include "saver_view.h"
#include "screen_layout.h"
#include "settings_file.h"
#include "user_settings.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>

constexpr int WARM_UP_FRAMES = 20;
constexpr int TIMED_FRAMES = 700;
constexpr NSSize THUMBNAIL_SIZE = {143.0, 80.0}; // [pt]
constexpr double MAX_MEAN_FRAME_TIME = 0.0167;    // [s]
constexpr double MAX_RATE_FRACTION = 1.05;
constexpr double MIN_THUMBNAIL_RATE_FRACTION = 0.9;
constexpr float SCALE_RELATIVE_TOLERANCE = 1e-5f;

struct ProbeRun {
    const char *name;
    BOOL is_preview;
    NSRect frame; // [pt], screen coordinates
};

struct Measurement {
    ScreenLayout layout;
    int render_width;   // [px]
    int render_height;  // [px]
    NSSize backing;     // [px]
    double mean_frame_time; // [s]
};

static double secondsNow() {
    return std::chrono::duration<double>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

static NSScreen *mainDisplay() { return NSScreen.screens.firstObject; }

static LayoutParams userLayoutParams() {
    const passwd *account = getpwuid(getuid());
    if (!account || !account->pw_dir)
        return LAYOUT;
    ParsedSettings settings =
        readUserSettingsReadOnly(USER_SETTINGS, account->pw_dir);
    return applyToLayout(settings.values, LAYOUT);
}

static ScreenLayout expectedLayout(const ProbeRun &run) {
    NSSize main = mainDisplay().frame.size;
    float width = (float)main.width;
    float height = (float)main.height;
    LayoutParams params = userLayoutParams();
    if (run.is_preview)
        return thumbnailLayout(width, height, (float)run.frame.size.width,
                               (float)run.frame.size.height, params);
    return screenLayout(width, height,
                        layoutReachingFishCap(width, height, params));
}

static const char *verdict(bool pass) { return pass ? "pass" : "FAIL"; }

static bool report(const ProbeRun &run, const Measurement &measured,
                   double refresh_rate) {
    ScreenLayout expected = expectedLayout(run);
    bool counts_match = measured.layout.fish_count == expected.fish_count &&
                        measured.layout.shark_count == expected.shark_count;
    bool scale_matches = std::fabs(measured.layout.scale - expected.scale) <=
                         SCALE_RELATIVE_TOLERANCE * expected.scale;
    bool render_is_backing =
        measured.render_width == (int)measured.backing.width &&
        measured.render_height == (int)measured.backing.height;
    double fps = 1.0 / measured.mean_frame_time;
    bool fps_within_rate = fps <= MAX_RATE_FRACTION * refresh_rate;
    bool fps_reaches_rate =
        !run.is_preview || fps >= MIN_THUMBNAIL_RATE_FRACTION * refresh_rate;
    bool frame_time_ok = measured.mean_frame_time < MAX_MEAN_FRAME_TIME;

    std::printf("%s, %.0f x %.0f pt\n", run.name, run.frame.size.width,
                run.frame.size.height);
    std::printf("  counts: %d fish, %d sharks; screenLayout: %d fish, %d "
                "sharks: %s\n",
                measured.layout.fish_count, measured.layout.shark_count,
                expected.fish_count, expected.shark_count,
                verdict(counts_match));
    std::printf("  scale: %.6f m/pt; screenLayout: %.6f m/pt: %s\n",
                measured.layout.scale, expected.scale, verdict(scale_matches));
    std::printf("  render %d x %d px, backing %.0f x %.0f px: %s\n",
                measured.render_width, measured.render_height,
                measured.backing.width, measured.backing.height,
                verdict(render_is_backing));
    std::printf("  %.1f fps, refresh rate %.0f Hz, at most %.2f x: %s\n", fps,
                refresh_rate, MAX_RATE_FRACTION, verdict(fps_within_rate));
    if (run.is_preview)
        std::printf("  %.1f fps, at least %.2f x the refresh rate: %s\n", fps,
                    MIN_THUMBNAIL_RATE_FRACTION, verdict(fps_reaches_rate));
    std::printf("  mean frame time %.2f ms over %d frames, below %.1f ms: "
                "%s\n",
                1000.0 * measured.mean_frame_time, TIMED_FRAMES,
                1000.0 * MAX_MEAN_FRAME_TIME, verdict(frame_time_ok));
    return counts_match && scale_matches && render_is_backing &&
           fps_within_rate && fps_reaches_rate && frame_time_ok;
}

static void measure(const ProbeRun &run,
                    std::function<void(const Measurement &)> done) {
    NSWindow *window =
        [[NSWindow alloc] initWithContentRect:run.frame
                                    styleMask:NSWindowStyleMaskBorderless
                                      backing:NSBackingStoreBuffered
                                        defer:NO];
    window.level = NSScreenSaverWindowLevel;
    window.releasedWhenClosed = NO;
    NSRect bounds = {NSZeroPoint, run.frame.size};
    FishesSaverView *view =
        [[FishesSaverView alloc] initWithFrame:bounds
                                     isPreview:run.is_preview];
    view.probeForcesFishCap = !run.is_preview;
    window.contentView = view;
    [window makeKeyAndOrderFront:nil];

    __block int frames_drawn = 0;
    __block double timing_start = 0.0;
    __weak FishesSaverView *weak_view = view;
    view.probeFrameDrawn = ^{
      ++frames_drawn;
      if (frames_drawn == WARM_UP_FRAMES)
          timing_start = secondsNow();
      if (frames_drawn != WARM_UP_FRAMES + TIMED_FRAMES)
          return;
      FishesSaverView *probed = weak_view;
      Measurement measured = {
          .layout = probed.probeRunningLayout,
          .render_width = GetRenderWidth(),
          .render_height = GetRenderHeight(),
          .backing = [probed convertRectToBacking:probed.bounds].size,
          .mean_frame_time = (secondsNow() - timing_start) / TIMED_FRAMES};
      dispatch_async(dispatch_get_main_queue(), ^{
        [probed stopAnimation];
        probed.probeFrameDrawn = nil;
        [window close];
        done(measured);
      });
    };
    [view startAnimation];
}

static void runAll(const std::vector<ProbeRun> &runs, size_t next,
                   double refresh_rate, bool all_passed) {
    if (next == runs.size())
        std::exit(all_passed ? 0 : 1);
    measure(runs[next], [=](const Measurement &measured) {
        bool passed = report(runs[next], measured, refresh_rate);
        runAll(runs, next + 1, refresh_rate, all_passed && passed);
    });
}

int main() {
    @autoreleasepool {
        NSApplication *app = NSApplication.sharedApplication;
        app.activationPolicy = NSApplicationActivationPolicyRegular;
        [app activateIgnoringOtherApps:YES];
        [NSProcessInfo.processInfo
            beginActivityWithOptions:NSActivityLatencyCritical |
                                     NSActivityUserInitiated
                              reason:@"Timing the saver view"];

        double refresh_rate = 0.0;
        if (@available(macOS 12.0, *))
            refresh_rate = (double)mainDisplay().maximumFramesPerSecond;
        if (refresh_rate <= 0.0) {
            std::fprintf(stderr, "No maximum refresh rate for the main "
                                 "display (needs macOS 12)\n");
            return 1;
        }

        NSRect main = mainDisplay().frame;
        NSRect thumbnail = {main.origin, THUMBNAIL_SIZE};
        std::vector<ProbeRun> runs = {
            {"Full screen", NO, main},
            {"Preview thumbnail", YES, thumbnail},
        };
        dispatch_async(dispatch_get_main_queue(), ^{
          runAll(runs, 0, refresh_rate, true);
        });
        [app run];
    }
    return 0;
}
