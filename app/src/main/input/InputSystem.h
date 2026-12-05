#pragma once
#include <mutex>

namespace fps {

struct InputFrame {
    float moveX = 0, moveY = 0;  // joystick, each in [-1, 1]; +y = forward
    float lookX = 0, lookY = 0;  // accumulated drag in dp since last frame
    int pose = 0;                // selected hand pose (persists)
    bool inspect = false;        // one-shot
};

// Written by the Android UI thread, consumed once per frame by the GL thread.
class InputSystem {
public:
    void setMove(float x, float y);
    void addLook(float dx, float dy);
    void setPose(int pose);
    void requestInspect();
    void reset();  // releases touch state, keeps the selected pose
    InputFrame consume();

private:
    std::mutex mutex_;
    InputFrame state_;
};

}  // namespace fps
