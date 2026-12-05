#include "animation/HandPose.h"

namespace fps {
namespace {

//                      thumb                      index                    middle
//                      ring                       little                   wrist p/y/r
const HandPose kRelaxed = {{{{0.15f, 0.20f, 0.20f}, 0.00f},
                            {{0.20f, 0.35f, 0.20f}, -0.05f},
                            {{0.30f, 0.45f, 0.25f}, 0.00f},
                            {{0.38f, 0.52f, 0.30f}, 0.04f},
                            {{0.45f, 0.58f, 0.34f}, 0.10f}},
                           0.00f, 0.00f, 0.15f};

const HandPose kOpen = {{{{-0.10f, 0.00f, 0.00f}, 0.00f},
                         {{0.00f, 0.02f, 0.00f}, -0.14f},
                         {{0.00f, 0.02f, 0.00f}, -0.03f},
                         {{0.00f, 0.02f, 0.00f}, 0.09f},
                         {{0.00f, 0.02f, 0.00f}, 0.22f}},
                        0.30f, 0.00f, 0.00f};

const HandPose kFist = {{{{0.35f, 0.55f, 0.80f}, 0.00f},
                         {{1.40f, 1.65f, 1.10f}, 0.00f},
                         {{1.45f, 1.70f, 1.15f}, 0.00f},
                         {{1.48f, 1.70f, 1.15f}, 0.02f},
                         {{1.50f, 1.70f, 1.15f}, 0.05f}},
                        -0.10f, 0.05f, 0.70f};

const HandPose kPoint = {{{{0.40f, 0.55f, 0.60f}, 0.00f},
                          {{0.02f, 0.05f, 0.03f}, 0.00f},
                          {{1.40f, 1.65f, 1.10f}, 0.00f},
                          {{1.45f, 1.70f, 1.15f}, 0.02f},
                          {{1.50f, 1.70f, 1.15f}, 0.05f}},
                         0.05f, 0.05f, 0.45f};

// Right hand wraps a grip with the index finger along the trigger.
const HandPose kGripTrigger = {{{{0.20f, 0.35f, 0.30f}, 0.00f},
                                {{0.35f, 0.70f, 0.35f}, -0.05f},
                                {{1.15f, 1.30f, 0.70f}, 0.00f},
                                {{1.20f, 1.35f, 0.75f}, 0.02f},
                                {{1.25f, 1.40f, 0.80f}, 0.04f}},
                               0.00f, 0.10f, 1.30f};

// Left hand cups a handguard from below.
const HandPose kGripSupport = {{{{0.05f, 0.20f, 0.20f}, 0.00f},
                                {{0.65f, 0.80f, 0.50f}, -0.02f},
                                {{0.70f, 0.85f, 0.55f}, 0.00f},
                                {{0.75f, 0.90f, 0.55f}, 0.02f},
                                {{0.80f, 0.90f, 0.60f}, 0.05f}},
                               0.10f, 0.20f, -1.10f};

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
