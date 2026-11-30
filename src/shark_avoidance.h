#pragma once

#include "kinematics.h"
#include "motion.h"
#include "world.h"
#include <vector>

constexpr float SHARK_CONTACT_DISTANCE = 0.36f;

struct OtherShark {
    Kinematics kin;
    std::vector<Vector2> body_line;
};

// World frame [m], y down. Positive turn rate turns screen-left of the
// swimming direction. others does not contain the shark itself.
Commands avoidSharks(const Kinematics &self, Commands commanded,
                     const std::vector<OtherShark> &others,
                     const MotionParams &params, World world);
