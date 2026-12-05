#include "renderer/ArmAsset.h"

#include <cstring>

namespace fps {

bool parseArmAsset(const uint8_t* data, size_t size, ArmAsset& out) {
    if (!data || size < 16 || std::memcmp(data, "ARM1", 4) != 0) return false;
    ArmAsset a;
    std::memcpy(&a.vertexCount, data + 4, 4);
    std::memcpy(&a.indexCount, data + 8, 4);
    std::memcpy(&a.textureSize, data + 12, 4);
    if (a.vertexCount > 65536 || a.indexCount > 600000 || a.textureSize > 4096) return false;

    const size_t vertexBytes = a.vertexCount * sizeof(SkinVertex);
    const size_t indexBytes = a.indexCount * sizeof(uint16_t);
    const size_t textureBytes = static_cast<size_t>(a.textureSize) * a.textureSize * 3;
    if (size != 16 + vertexBytes + indexBytes + 3 * textureBytes) return false;

    a.vertices = data + 16;
    a.indices = a.vertices + vertexBytes;
    for (int i = 0; i < 3; ++i) a.textures[i] = a.indices + indexBytes + i * textureBytes;
    out = a;
    return true;
}

}  // namespace fps
