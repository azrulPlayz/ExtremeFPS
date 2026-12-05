#include "core/Engine.h"

#include <algorithm>

#include "core/Log.h"

namespace fps {

void Engine::setArmModel(std::vector<uint8_t> data) {
    armData_ = std::move(data);
    if (!parseArmAsset(armData_.data(), armData_.size(), armAsset_)) LOGE("Invalid arms.bin");
}

bool Engine::onSurfaceCreated() {
    LOGI("GL_RENDERER: %s", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    resetClock_ = true;
    const bool world = renderer_.init(scene_.boxes().size());
    const bool arms = armRenderer_.init(armAsset_);
    return world && arms;
}

void Engine::onSurfaceChanged(int width, int height) {
    renderer_.resize(width, height);
    aspect_ = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
}

void Engine::onDrawFrame() {
    const Clock::time_point now = Clock::now();
    float dt = std::chrono::duration<float>(now - last_).count();
    last_ = now;
    if (resetClock_.exchange(false)) dt = 0;
    dt = std::min(dt, 0.05f);  // no tunnelling after a hitch

    const InputFrame input = input_.consume();
    const float yaw = player_.yaw();
    const float pitch = player_.pitch();
    player_.update(dt, input, scene_);

    if (input.pose >= 0 && input.pose < kPoseCount) arms_.setPose(static_cast<PoseId>(input.pose));
    if (input.inspect) arms_.startInspect();
    const Vec3 v = player_.velocity();
    arms_.update(dt, {std::sqrt(v.x * v.x + v.z * v.z),
                      std::remainder(player_.yaw() - yaw, 2.0f * kPi), player_.pitch() - pitch});

    renderer_.draw(scene_, player_.eye(), player_.yaw(), player_.pitch());
    armRenderer_.draw(arms_.skin(), aspect_, player_.yaw(), player_.pitch());
}

}  // namespace fps
