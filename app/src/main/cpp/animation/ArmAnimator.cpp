#include "animation/ArmAnimator.h"

#include <algorithm>

namespace fps {
namespace {

const Vec3 kX{1, 0, 0}, kY{0, 1, 0}, kZ{0, 0, 1};

float smoothStep(float a, float b, float t) {
    t = std::clamp((t - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

}  // namespace

ArmAnimator::ArmAnimator() : skeletons_{ArmSkeleton(-1.0f), ArmSkeleton(1.0f)} {
    for (int arm = 0; arm < 2; ++arm) {
        const HandPose& p = handPose(pose_, arm == 1);
        ArmState& s = state_[arm];
        for (int f = 0; f < kFingers; ++f) {
            for (int j = 0; j < kSegments; ++j) s.curl[f][j].value = p.finger[f].curl[j];
            s.spread[f].value = p.finger[f].spread;
        }
        s.wristPitch.value = p.wristPitch;
        s.wristYaw.value = p.wristYaw;
        s.wristRoll.value = p.wristRoll;
    }
    update(0, {});
}

void ArmAnimator::update(float dt, const ArmMotion& motion) {
    // Wrap so float precision does not degrade over long sessions.
    time_ = std::fmod(time_ + dt, 200.0f * kPi);
    stride_ = std::fmod(stride_ + motion.speed * dt * 3.6f, 4.0f * kPi);
    moveWeight_.update(std::min(motion.speed / 3.8f, 1.0f), 9.0f, dt);

    // Arms lag behind quick camera turns, then catch up.
    const float inv = dt > 0 ? 1.0f / dt : 0.0f;
    swayYaw_.update(std::clamp(motion.yawDelta * inv * 0.025f, -0.12f, 0.12f), 10.0f, dt);
    swayPitch_.update(std::clamp(motion.pitchDelta * inv * 0.025f, -0.10f, 0.10f), 10.0f, dt);

    float inspect = 0;
    if (inspectTime_ >= 0) {
        inspectTime_ += dt;
        if (inspectTime_ >= kInspectSeconds) inspectTime_ = -1;
        else
            inspect = smoothStep(0.0f, 0.6f, inspectTime_) *
                      (1.0f - smoothStep(kInspectSeconds - 0.6f, kInspectSeconds, inspectTime_));
    }

    for (int arm = 0; arm < 2; ++arm) {
        const HandPose& target = handPose(pose_, arm == 1);
        ArmState& s = state_[arm];
        for (int f = 0; f < kFingers; ++f) {
            // Each finger has its own response speed, so transitions are not robotic.
            const float omega = 18.0f - 1.7f * static_cast<float>(f);
            for (int j = 0; j < kSegments; ++j)
                s.curl[f][j].update(target.finger[f].curl[j], omega - 1.5f * j, dt);
            s.spread[f].update(target.finger[f].spread, omega, dt);
        }
        s.wristPitch.update(target.wristPitch, 11.0f, dt);
        s.wristYaw.update(target.wristYaw, 11.0f, dt);
        s.wristRoll.update(target.wristRoll, 11.0f, dt);
        poseArm(arm, inspect);
    }
}

void ArmAnimator::poseArm(int arm, float inspect) {
    const ArmSkeleton& skeleton = skeletons_[arm];
    const ArmState& s = state_[arm];
    const float side = skeleton.side;
    const float phase = arm == 0 ? 0.0f : 0.9f;  // the two sides are not mirror images in time

    const float breath = std::sin(time_ * 1.6f + phase * 0.35f);
    const float weight = moveWeight_.value;
    const float bobY = std::sin(stride_ * 2.0f) * 0.022f * weight;
    const float bobX = std::sin(stride_ + (arm == 0 ? 0.0f : kPi)) * 0.045f * weight;

    // Inspect: the right hand turns over close to the face while the left drops away.
    const float lead = arm == 1 ? inspect : 0.0f;
    const float away = arm == 0 ? inspect : 0.0f;

    std::array<Quat, kBonesPerArm> local;
    local[kClavicle] = axisAngle(kZ, side * breath * 0.012f) * axisAngle(kX, breath * 0.008f);
    local[kUpperArm] =
        axisAngle(kY, -side * (0.10f - lead * 0.09f) + swayYaw_.value) *
        axisAngle(kX, -0.68f + breath * 0.012f + bobY + bobX - swayPitch_.value -
                          away * 0.35f + lead * 0.10f);
    // Inspect shows the palm first, then the back of the hand. Absolute targets within
    // the anatomical range, so the result does not depend on the current pose.
    const float showBack = smoothStep(1.4f, 2.1f, inspectTime_);
    const float inspectRoll = -2.25f + 2.35f * showBack;
    const float roll = side * (s.wristRoll.value + (inspectRoll - s.wristRoll.value) * lead);
    // The roll is shared by forearm, twist bone and hand to avoid a pinched wrist.
    local[kForearm] = axisAngle(kX, 1.40f - breath * 0.006f - bobX * 0.5f + lead * 0.12f) *
                      axisAngle(kY, side * (0.07f + lead * 0.28f)) * axisAngle(kZ, roll * 0.30f);
    local[kForearmTwist] = axisAngle(kZ, roll * 0.35f);
    local[kHand] = axisAngle(kY, side * s.wristYaw.value) *
                   axisAngle(kX, -0.28f + s.wristPitch.value * (1.0f - lead) + lead * 0.30f +
                                     std::sin(time_ * 1.1f + phase) * 0.018f) *
                   axisAngle(kZ, roll * 0.35f);

    for (int f = 0; f < kFingers; ++f) {
        // Subtle idle motion, plus a travelling ripple during inspection.
        const float idle = std::sin(time_ * 1.3f + phase * 2.0f + f * 1.7f) * 0.025f;
        const float ripple =
            showBack * lead * std::max(0.0f, std::sin(inspectTime_ * 7.0f - f * 0.85f)) * 0.45f;
        for (int j = 0; j < kSegments; ++j) {
            const int bone = fingerBone(f, j);
            // During inspection the fingers relax into a natural, slightly open hand.
            const float natural = f == 0 ? 0.10f : 0.18f + 0.04f * f;
            const float curl = s.curl[f][j].value + (natural - s.curl[f][j].value) * lead;
            local[bone] = axisAngle(skeleton.bones[bone].flexAxis, curl + idle + ripple);
            if (j == 0)
                local[bone] = axisAngle(kY, -side * s.spread[f].value) * local[bone];
        }
    }

    solvePose(skeleton, local.data(), &skin_[arm * kBonesPerArm], &joints_[arm * kBonesPerArm]);
}

}  // namespace fps
