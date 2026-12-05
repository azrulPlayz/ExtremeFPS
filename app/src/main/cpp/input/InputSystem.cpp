#include "input/InputSystem.h"

namespace fps {

void InputSystem::setMove(float x, float y) {
    std::lock_guard<std::mutex> lock(mutex_);
    state_.moveX = x;
    state_.moveY = y;
}

void InputSystem::addLook(float dx, float dy) {
    std::lock_guard<std::mutex> lock(mutex_);
    state_.lookX += dx;
    state_.lookY += dy;
}

void InputSystem::setPose(int pose) {
    std::lock_guard<std::mutex> lock(mutex_);
    state_.pose = pose;
}

void InputSystem::requestInspect() {
    std::lock_guard<std::mutex> lock(mutex_);
    state_.inspect = true;
}

void InputSystem::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    const int pose = state_.pose;
    state_ = {};
    state_.pose = pose;
}

InputFrame InputSystem::consume() {
    std::lock_guard<std::mutex> lock(mutex_);
    const InputFrame frame = state_;
    state_.lookX = 0;
    state_.lookY = 0;
    state_.inspect = false;
    return frame;
}

}  // namespace fps
