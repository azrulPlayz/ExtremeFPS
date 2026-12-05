#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <vector>

#include "animation/ArmAnimator.h"
#include "input/InputSystem.h"
#include "player/PlayerController.h"
#include "renderer/ArmRenderer.h"
#include "renderer/Renderer.h"
#include "scene/Scene.h"

namespace fps {

// Owns all systems. Game state lives in CPU memory and survives GL context loss.
class Engine {
public:
    // Call once, before the GL thread starts. Kept in memory for context loss.
    void setArmModel(std::vector<uint8_t> data);
    bool hasArmModel() const { return armAsset_.vertices != nullptr; }
    bool onSurfaceCreated();
    void onSurfaceChanged(int width, int height);
    void onDrawFrame();
    void onPause() {
        input_.reset();
        resetClock_ = true;
    }
    InputSystem& input() { return input_; }

private:
    using Clock = std::chrono::steady_clock;

    InputSystem input_;
    Scene scene_;
    PlayerController player_;
    Renderer renderer_;
    ArmAnimator arms_;
    ArmRenderer armRenderer_;
    std::vector<uint8_t> armData_;
    ArmAsset armAsset_;
    float aspect_ = 1;
    Clock::time_point last_{};
    std::atomic<bool> resetClock_{true};
};

}  // namespace fps
