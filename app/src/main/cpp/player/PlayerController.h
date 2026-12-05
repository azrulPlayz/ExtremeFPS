#pragma once
#include "core/Math.h"
#include "input/InputSystem.h"
#include "scene/Scene.h"

namespace fps {

// Phase 1 movement: walk with acceleration, look, and box collision.
class PlayerController {
public:
    static constexpr float kEyeHeight = 1.65f;
    static constexpr float kRadius = 0.35f;
    static constexpr float kWalkSpeed = 3.8f;      // m/s
    static constexpr float kLookSpeed = 0.0045f;   // rad per dp

    void update(float dt, const InputFrame& input, const Scene& scene);

    Vec3 eye() const { return {position_.x, kEyeHeight, position_.z}; }
    Vec3 position() const { return position_; }
    Vec3 velocity() const { return velocity_; }
    float yaw() const { return yaw_; }
    float pitch() const { return pitch_; }

private:
    bool blocked(float x, float z, const Scene& scene) const;

    Vec3 position_{0, 0, 4};
    Vec3 velocity_{};
    float yaw_ = 0;
    float pitch_ = -0.05f;
};

}  // namespace fps
