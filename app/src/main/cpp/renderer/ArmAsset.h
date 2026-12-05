#pragma once
#include <cstddef>
#include <cstdint>

namespace fps {

// Layout of one vertex in models/arms.bin (see tools/convert_arms.py).
struct SkinVertex {
    float position[3];
    float normal[3];
    float tangent[4];
    float uv[2];
    uint8_t bones[4];
    uint8_t weights[4];  // normalized, sum = 255
};
static_assert(sizeof(SkinVertex) == 56, "vertex layout must match the converter");

// Non-owning view into the loaded file.
struct ArmAsset {
    const uint8_t* vertices = nullptr;  // vertexCount * sizeof(SkinVertex)
    const uint8_t* indices = nullptr;   // indexCount * uint16
    const uint8_t* textures[3] = {};    // RGB8: base color, normal, occlusion-roughness-metal
    uint32_t vertexCount = 0, indexCount = 0, textureSize = 0;
};

// Returns false if the header or the length is wrong.
bool parseArmAsset(const uint8_t* data, size_t size, ArmAsset& out);

}  // namespace fps
