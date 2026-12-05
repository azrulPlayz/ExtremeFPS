#pragma once
#include <vector>

#include "core/Math.h"

namespace fps {

// Axis-aligned box: the only primitive in Phase 1 (render + collision).
struct Box {
    Vec3 center;
    Vec3 half;
    Vec3 color;  // linear albedo
    float roughness;
    float metallic;
};

class Scene {
public:
    Scene();  // builds the test range
    const std::vector<Box>& boxes() const { return boxes_; }

private:
    std::vector<Box> boxes_;
};

}  // namespace fps
