#pragma once
#include <GLES3/gl3.h>

#include "core/Math.h"
#include "renderer/ArmAsset.h"

namespace fps {

// GPU-skinned first-person arms, drawn over the world with their own FOV.
class ArmRenderer {
public:
    bool init(const ArmAsset& asset);  // call for every new GL context
    // `skin` holds kBoneCount matrices in camera space. The viewport must already be set.
    void draw(const Mat4* skin, float aspect, float yaw, float pitch);

private:
    GLuint program_ = 0, vao_ = 0, vertexBuffer_ = 0, indexBuffer_ = 0;
    GLint uProjection_ = -1, uBones_ = -1, uSun_ = -1, uUp_ = -1;
    GLuint textures_[3] = {};
    GLsizei indexCount_ = 0;
};

}  // namespace fps
