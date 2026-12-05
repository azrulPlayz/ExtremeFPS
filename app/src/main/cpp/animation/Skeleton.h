#pragma once
#include <array>

#include "core/Quat.h"

namespace fps {

// Per arm: clavicle, upper arm, forearm, forearm twist, hand, 5 fingers x 3.
enum BoneId { kClavicle = 0, kUpperArm, kForearm, kForearmTwist, kHand, kFirstFinger };
constexpr int kFingers = 5;  // 0 = thumb ... 4 = little finger
constexpr int kSegments = 3;
constexpr int kBonesPerArm = kFirstFinger + kFingers * kSegments;
constexpr int kBoneCount = kBonesPerArm * 2;  // left block, then right block

inline int fingerBone(int finger, int segment) {
    return kFirstFinger + finger * kSegments + segment;
}

struct Bone {
    int parent = -1;     // index within the same arm; always lower than the child
    Vec3 bind;           // joint position in bind pose (all rotations identity)
    Vec3 tip;            // end of the segment in bind pose
    Vec3 flexAxis;       // fingers: positive angle curls toward the palm
};

// Camera space: +X right, +Y up, -Z forward. Bind pose: arm straight ahead, palm down.
struct ArmSkeleton {
    explicit ArmSkeleton(float side);  // -1 = left, +1 = right
    float side;
    std::array<Bone, kBonesPerArm> bones;
};

// Local rotations in, skinning matrices (bind -> posed) and joint positions out.
void solvePose(const ArmSkeleton& skeleton, const Quat* local, Mat4* skin, Vec3* joints);

}  // namespace fps
