#pragma once

#import <ScreenSaver/ScreenSaver.h>

#include "screen_layout.h"

@interface FishesSaverView : ScreenSaverView

@property(nonatomic) BOOL probeForcesFishCap;
@property(nonatomic, copy) void (^probeFrameDrawn)(void);
@property(nonatomic, readonly) ScreenLayout probeRunningLayout;

@end
