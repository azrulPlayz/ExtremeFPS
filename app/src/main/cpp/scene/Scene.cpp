#include "scene/Scene.h"

namespace fps {

Scene::Scene() {
    const Vec3 concrete{0.22f, 0.23f, 0.24f};
    const Vec3 wall{0.35f, 0.33f, 0.30f};
    const Vec3 wood{0.36f, 0.19f, 0.07f};
    const Vec3 steel{0.55f, 0.57f, 0.60f};
    const Vec3 red{0.45f, 0.04f, 0.03f};

    // Floor (top surface at y = 0) and perimeter walls.
    boxes_.push_back({{0, -0.5f, 0}, {20, 0.5f, 20}, concrete, 0.85f, 0.0f});
    boxes_.push_back({{0, 2, -20}, {20, 2, 0.5f}, wall, 0.9f, 0.0f});
    boxes_.push_back({{0, 2, 20}, {20, 2, 0.5f}, wall, 0.9f, 0.0f});
    boxes_.push_back({{-20, 2, 0}, {0.5f, 2, 20}, wall, 0.9f, 0.0f});
    boxes_.push_back({{20, 2, 0}, {0.5f, 2, 20}, wall, 0.9f, 0.0f});

    // Crates.
    boxes_.push_back({{-3, 0.6f, -4}, {0.6f, 0.6f, 0.6f}, wood, 0.7f, 0.0f});
    boxes_.push_back({{-1.7f, 0.4f, -4.3f}, {0.4f, 0.4f, 0.4f}, wood, 0.7f, 0.0f});
    boxes_.push_back({{-3, 1.6f, -4}, {0.4f, 0.4f, 0.4f}, wood, 0.7f, 0.0f});
    boxes_.push_back({{5, 0.75f, -7}, {0.75f, 0.75f, 0.75f}, red, 0.45f, 0.0f});

    // Metal pillars.
    for (int i = -1; i <= 1; ++i) {
        boxes_.push_back({{i * 7.0f, 2, -11}, {0.35f, 2, 0.35f}, steel, 0.35f, 1.0f});
        boxes_.push_back({{i * 7.0f, 2, 9}, {0.35f, 2, 0.35f}, steel, 0.35f, 1.0f});
    }

    // Low cover.
    boxes_.push_back({{3.5f, 0.55f, -2}, {1.5f, 0.55f, 0.25f}, wall, 0.8f, 0.0f});
    boxes_.push_back({{-8, 0.55f, 1}, {0.25f, 0.55f, 2.0f}, wall, 0.8f, 0.0f});
}

}  // namespace fps
