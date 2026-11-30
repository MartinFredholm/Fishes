#include "native_fullscreen.h"

#import <AppKit/AppKit.h>

static bool entered_fullscreen = false;
static bool observing_fullscreen = false;

static void observeFullscreenEntry(NSWindow *window) {
    if (observing_fullscreen)
        return;
    observing_fullscreen = true;
    window.collectionBehavior |= NSWindowCollectionBehaviorFullScreenPrimary;
    [NSNotificationCenter.defaultCenter
        addObserverForName:NSWindowDidEnterFullScreenNotification
                    object:window
                     queue:nil
                usingBlock:^(NSNotification *) {
                  entered_fullscreen = true;
                }];
}

void requestNativeFullscreen(void *window_handle) {
    NSWindow *window = (__bridge NSWindow *)window_handle;
    observeFullscreenEntry(window);
    if (!(window.styleMask & NSWindowStyleMaskFullScreen))
        [window toggleFullScreen:nil];
}

bool hasEnteredNativeFullscreen() { return entered_fullscreen; }
