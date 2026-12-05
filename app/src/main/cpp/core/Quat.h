#pragma once
#include "core/Math.h"

namespace fps {

struct Quat {
    float x = 0, y = 0, z = 0, w = 1;
};

inline Quat axisAngle(Vec3 axis, float angle) {
    const Vec3 a = normalize(axis);
    const float s = std::sin(angle * 0.5f);
    return {a.x * s, a.y * s, a.z * s, std::cos(angle * 0.5f)};
}

// a * b applies b first, then a.
inline Quat operator*(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

inline Vec3 rotate(Quat q, Vec3 v) {
    const Vec3 u{q.x, q.y, q.z};
    const Vec3 t = cross(u, v) * 2.0f;
    return v + t * q.w + cross(u, t);
}

inline Mat4 rigidTransform(Quat q, Vec3 t) {
    const Vec3 x = rotate(q, {1, 0, 0});
    const Vec3 y = rotate(q, {0, 1, 0});
    const Vec3 z = rotate(q, {0, 0, 1});
    Mat4 r;
    r.m[0] = x.x;  r.m[1] = x.y;  r.m[2] = x.z;
    r.m[4] = y.x;  r.m[5] = y.y;  r.m[6] = y.z;
    r.m[8] = z.x;  r.m[9] = z.y;  r.m[10] = z.z;
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; r.m[15] = 1.0f;
    return r;
}

}  // namespace fps
