#pragma once
#include "animation/Skeleton.h"

namespace fps {

// Order must match POSE_NAMES in HudView.java.
enum PoseId { kPoseRelaxed = 0, kPoseOpen, kPoseFist, kPosePoint, kPoseGrip, kPoseCount };

struct FingerPose {
    float curl[kSegments];  // radians per joint
    float spread;           // radians, positive fans toward the little-finger side
};

struct HandPose {
    FingerPose finger[kFingers];
    float wristPitch, wristYaw, wristRoll;  // yaw/roll are mirrored for the left hand
};

const HandPose& handPose(PoseId pose, bool rightHand);

}  // namespace fps
