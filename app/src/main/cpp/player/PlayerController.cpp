#include "player/PlayerController.h"

#include <algorithm>

namespace fps {

bool PlayerController::blocked(float x, float z, const Scene& scene) const {
    for (const Box& b : scene.boxes()) {
        // Ignore the floor and anything entirely above the head.
        if (b.center.y + b.half.y <= 0.05f || b.center.y - b.half.y >= 1.8f) continue;
        const float dx = x - std::clamp(x, b.center.x - b.half.x, b.center.x + b.half.x);
        const float dz = z - std::clamp(z, b.center.z - b.half.z, b.center.z + b.half.z);
        if (dx * dx + dz * dz < kRadius * kRadius) return true;
    }
    return false;
}

void PlayerController::update(float dt, const InputFrame& input, const Scene& scene) {
    yaw_ = std::remainder(yaw_ + input.lookX * kLookSpeed, 2.0f * kPi);
    pitch_ = std::clamp(pitch_ - input.lookY * kLookSpeed, -1.45f, 1.45f);

    float mx = input.moveX;
    float my = input.moveY;
    const float len = std::sqrt(mx * mx + my * my);
    if (len > 1.0f) {
        mx /= len;
        my /= len;
    }

    const Vec3 forward{std::sin(yaw_), 0, -std::cos(yaw_)};
    const Vec3 right{std::cos(yaw_), 0, std::sin(yaw_)};
    const Vec3 target = (forward * my + right * mx) * kWalkSpeed;

    // Frame-rate independent exponential approach: accelerate and decelerate smoothly.
    const float rate = (len > 0.01f) ? 10.0f : 14.0f;
    velocity_ = velocity_ + (target - velocity_) * (1.0f - std::exp(-rate * dt));

    // Resolve each axis separately so the player slides along walls.
    const float nx = position_.x + velocity_.x * dt;
    if (!blocked(nx, position_.z, scene)) position_.x = nx;
    else velocity_.x = 0;

    const float nz = position_.z + velocity_.z * dt;
    if (!blocked(position_.x, nz, scene)) position_.z = nz;
    else velocity_.z = 0;
}

}  // namespace fps
