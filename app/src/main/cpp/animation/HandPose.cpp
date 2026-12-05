#include "animation/HandPose.h"

namespace fps {
namespace {

// Fingers: thumb, index, middle, ring, little. Then wrist pitch, yaw, roll.
// Roll: negative turns the thumb up (palm faces inward); mirrored for the left hand.
const HandPose kRelaxed = {{{{0.00f, 0.08f, 0.10f}, 0.00f},
                            {{0.25f, 0.40f, 0.25f}, -0.04f},
                            {{0.35f, 0.50f, 0.30f}, 0.00f},
                            {{0.45f, 0.58f, 0.35f}, 0.04f},
                            {{0.52f, 0.62f, 0.38f}, 0.08f}},
                           0.12f, 0.00f, -0.65f};

const HandPose kOpen = {{{{-0.10f, 0.00f, 0.00f}, 0.00f},
                         {{0.02f, 0.04f, 0.02f}, -0.10f},
                         {{0.02f, 0.04f, 0.02f}, -0.02f},
                         {{0.02f, 0.04f, 0.02f}, 0.07f},
                         {{0.02f, 0.04f, 0.02f}, 0.16f}},
                        0.30f, 0.00f, -0.20f};

const HandPose kFist = {{{{0.25f, 0.45f, 0.70f}, 0.00f},
                         {{1.35f, 1.55f, 1.00f}, 0.00f},
                         {{1.40f, 1.60f, 1.05f}, 0.00f},
                         {{1.42f, 1.60f, 1.05f}, 0.02f},
                         {{1.45f, 1.60f, 1.05f}, 0.05f}},
                        0.05f, 0.05f, -1.05f};

const HandPose kPoint = {{{{0.30f, 0.45f, 0.55f}, 0.00f},
                          {{0.02f, 0.05f, 0.03f}, 0.00f},
                          {{1.35f, 1.55f, 1.00f}, 0.00f},
                          {{1.42f, 1.60f, 1.05f}, 0.02f},
                          {{1.45f, 1.60f, 1.05f}, 0.05f}},
                         0.08f, 0.05f, -0.85f};

// Right hand wraps a grip with the index finger along the trigger.
const HandPose kGripTrigger = {{{{0.10f, 0.30f, 0.30f}, 0.00f},
                                {{0.30f, 0.60f, 0.35f}, -0.04f},
                                {{1.05f, 1.20f, 0.70f}, 0.00f},
                                {{1.10f, 1.25f, 0.75f}, 0.02f},
                                {{1.15f, 1.30f, 0.80f}, 0.04f}},
                               0.05f, 0.08f, -1.25f};

// Left hand cups a handguard from below.
const HandPose kGripSupport = {{{{0.00f, 0.15f, 0.15f}, 0.00f},
                                {{0.55f, 0.70f, 0.45f}, -0.02f},
                                {{0.60f, 0.75f, 0.50f}, 0.00f},
                                {{0.65f, 0.80f, 0.50f}, 0.02f},
                                {{0.70f, 0.80f, 0.55f}, 0.05f}},
                               0.15f, 0.15f, -1.30f};

}  // namespace

const HandPose& handPose(PoseId pose, bool rightHand) {
    switch (pose) {
        case kPoseOpen: return kOpen;
        case kPoseFist: return kFist;
        case kPosePoint: return rightHand ? kPoint : kRelaxed;
        case kPoseGrip: return rightHand ? kGripTrigger : kGripSupport;
        default: return kRelaxed;
    }
}

}  // namespace fps
