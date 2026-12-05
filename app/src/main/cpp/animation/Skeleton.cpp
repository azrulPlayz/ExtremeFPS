#include "animation/Skeleton.h"

#include "animation/SkeletonData.h"

namespace fps {

ArmSkeleton::ArmSkeleton(float s) : side(s) {
    const int arm = s < 0 ? 0 : 1;
    auto vec = [](const float* v) { return Vec3{v[0], v[1], v[2]}; };
    for (int i = 0; i < kBonesPerArm; ++i) {
        int parent = i - 1;  // arm chain and finger segments follow their predecessor
        if (i >= kFirstFinger && (i - kFirstFinger) % kSegments == 0) parent = kHand;
        const BoneData& d = kBoneData[arm][i];
        bones[i] = {parent, vec(d.bind), vec(d.tip), vec(d.flex)};
    }
}

void solvePose(const ArmSkeleton& skeleton, const Quat* local, Mat4* skin, Vec3* joints) {
    std::array<Quat, kBonesPerArm> rotation;
    for (int i = 0; i < kBonesPerArm; ++i) {
        const Bone& bone = skeleton.bones[i];
        if (bone.parent < 0) {
            rotation[i] = local[i];
            joints[i] = bone.bind;
        } else {
            const Bone& parent = skeleton.bones[bone.parent];
            rotation[i] = rotation[bone.parent] * local[i];
            joints[i] = joints[bone.parent] +
                        rotate(rotation[bone.parent], bone.bind - parent.bind);
        }
        // skin = T(joint) * R * T(-bind)
        skin[i] = rigidTransform(rotation[i], joints[i] - rotate(rotation[i], bone.bind));
    }
}

}  // namespace fps
