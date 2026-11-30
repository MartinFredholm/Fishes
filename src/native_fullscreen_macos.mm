#include "native_fullscreen.h"

#import <AppKit/AppKit.h>

static bool entered_fullscreen = false;

void requestNativeFullscreen(void *window_handle) {
    NSWindow *window = (__bridge NSWindow *)window_handle;
    window.collectionBehavior |= NSWindowCollectionBehaviorFullScreenPrimary;
    [NSNotificationCenter.defaultCenter
        addObserverForName:NSWindowDidEnterFullScreenNotification
                    object:window
                     queue:nil
                usingBlock:^(NSNotification *) {
                  entered_fullscreen = true;
                }];
    if (!(window.styleMask & NSWindowStyleMaskFullScreen))
        [window toggleFullScreen:nil];
}

bool hasEnteredNativeFullscreen() { return entered_fullscreen; }
