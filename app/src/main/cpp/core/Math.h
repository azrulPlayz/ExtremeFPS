#pragma once
#include <cmath>

namespace fps {

constexpr float kPi = 3.14159265358979f;

struct Vec3 {
    float x = 0, y = 0, z = 0;
};
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline Vec3 normalize(Vec3 v) {
    const float len = std::sqrt(dot(v, v));
    return len > 1e-6f ? v * (1.0f / len) : Vec3{};
}

// Column-major, matches OpenGL: element(row, col) = m[col * 4 + row].
struct Mat4 {
    float m[16] = {0};
};

inline Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k) r.m[c * 4 + row] += a.m[k * 4 + row] * b.m[c * 4 + k];
    return r;
}

inline Mat4 perspective(float fovY, float aspect, float zNear, float zFar) {
    const float f = 1.0f / std::tan(fovY * 0.5f);
    Mat4 r;
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (zFar + zNear) / (zNear - zFar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
    return r;
}

// yaw = 0 looks down -Z, positive yaw turns right; positive pitch looks up.
inline Vec3 forwardFrom(float yaw, float pitch) {
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
}

inline Mat4 viewMatrix(Vec3 eye, float yaw, float pitch) {
    const Vec3 f = forwardFrom(yaw, pitch);
    const Vec3 s = normalize(cross(f, {0, 1, 0}));
    const Vec3 u = cross(s, f);
    Mat4 r;
    r.m[0] = s.x;  r.m[4] = s.y;  r.m[8] = s.z;   r.m[12] = -dot(s, eye);
    r.m[1] = u.x;  r.m[5] = u.y;  r.m[9] = u.z;   r.m[13] = -dot(u, eye);
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] = dot(f, eye);
    r.m[15] = 1.0f;
    return r;
}

// View frustum planes extracted from a view-projection matrix (Gribb-Hartmann).
struct Frustum {
    float p[6][4];

    explicit Frustum(const Mat4& vp) {
        for (int i = 0; i < 6; ++i) {
            const int axis = i / 2;
            const float sign = (i % 2 == 0) ? 1.0f : -1.0f;
            for (int c = 0; c < 4; ++c) p[i][c] = vp.m[c * 4 + 3] + sign * vp.m[c * 4 + axis];
        }
    }

    bool intersectsBox(Vec3 center, Vec3 half) const {
        for (const auto& pl : p) {
            const float radius = std::fabs(pl[0]) * half.x + std::fabs(pl[1]) * half.y +
                                 std::fabs(pl[2]) * half.z;
            if (pl[0] * center.x + pl[1] * center.y + pl[2] * center.z + pl[3] < -radius)
                return false;
        }
        return true;
    }
};

}  // namespace fps
