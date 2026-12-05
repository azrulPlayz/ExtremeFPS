#pragma once
#include <GLES3/gl3.h>

#include <vector>

#include "core/Math.h"
#include "scene/Scene.h"

namespace fps {

// Forward renderer: one instanced draw call, GGX lighting, fog, tone mapping.
class Renderer {
public:
    // Call whenever a new GL context exists. Old handles died with the old context,
    // so they are overwritten, not deleted.
    bool init(size_t maxInstances);
    void resize(int width, int height);
    void draw(const Scene& scene, Vec3 eye, float yaw, float pitch);

    int visibleCount() const { return static_cast<int>(instances_.size()); }

private:
    struct Instance {
        float center[3];
        float half[3];
        float color[3];
        float material[2];
    };

    GLuint program_ = 0, vao_ = 0, vertexBuffer_ = 0, instanceBuffer_ = 0;
    GLint uViewProj_ = -1, uEye_ = -1;
    int width_ = 1, height_ = 1;
    std::vector<Instance> instances_;  // reserved once, no per-frame allocation
};

}  // namespace fps
