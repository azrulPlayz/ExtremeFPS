#pragma once
#include <array>

#include "animation/HandPose.h"

namespace fps {

struct ArmMotion {
    float speed = 0;                   // horizontal m/s
    float yawDelta = 0, pitchDelta = 0;  // camera rotation this frame, radians
};

// Critically damped spring: smooth, interruptible transitions with no overshoot.
struct Spring {
    float value = 0, velocity = 0;
    void update(float target, float omega, float dt) {
        const float x = value - target;
        const float k = (velocity + omega * x) * dt;
        const float decay = std::exp(-omega * dt);
        value = target + (x + k) * decay;
        velocity = (velocity - omega * k) * decay;
    }
};

class ArmAnimator {
public:
    static constexpr float kInspectSeconds = 3.2f;

    ArmAnimator();
    void setPose(PoseId pose) { pose_ = pose; }
    void startInspect() {
        if (inspectTime_ < 0) inspectTime_ = 0;
    }
    bool inspecting() const { return inspectTime_ >= 0; }
    void update(float dt, const ArmMotion& motion);

    const Mat4* skin() const { return skin_.data(); }  // kBoneCount matrices
    Vec3 joint(int arm, int bone) const { return joints_[arm * kBonesPerArm + bone]; }
    const ArmSkeleton& skeleton(int arm) const { return skeletons_[arm]; }

private:
    struct ArmState {
        Spring curl[kFingers][kSegments];
        Spring spread[kFingers];
        Spring wristPitch, wristYaw, wristRoll;
    };

    void poseArm(int arm, float inspect);

    std::array<ArmSkeleton, 2> skeletons_;
    std::array<ArmState, 2> state_;
    std::array<Mat4, kBoneCount> skin_;
    std::array<Vec3, kBoneCount> joints_;
    Spring swayYaw_, swayPitch_, moveWeight_;
    PoseId pose_ = kPoseRelaxed;
    float time_ = 0, stride_ = 0, inspectTime_ = -1;
};

}  // namespace fps
