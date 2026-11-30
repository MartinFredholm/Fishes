#pragma once

#include "drawing.h"
#include "motion.h"
#include "shark_body.h"
#include "simulation.h"

struct ParameterSet {
    MotionParams fish_motion;
    MotionParams shark_motion;
    FishSteeringParams fish_steering;
    SharkSteeringParams shark_steering;
    SafetyParams safety;
    HuntingParams shark_hunting;
    BodyParams shark_body;
    FishLookParams fish_look;
    SharkLookParams shark_look;
    BloodParams blood;
    WarningOverlayParams warning_overlay;
};
