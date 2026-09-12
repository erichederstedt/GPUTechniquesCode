// anim.h
#ifndef ANIM_H
#define ANIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#ifndef ANIM_MAX_BONE_COUNT
#define ANIM_MAX_BONE_COUNT 128
#endif

#if 0
typedef struct Anim_Vec4 {
    float xyzw[4];
} Anim_Vec4, Anim_Quat;
typedef struct Anim_Mat4 {
    Anim_Vec4 m[4];
} Anim_Mat4;
#else
#include <HandmadeMath.h>
typedef Vec4 Anim_Vec4;
typedef Quat Anim_Quat;
typedef Mat4 Anim_Mat4;
#endif
typedef struct Bone {
} Bone;
typedef struct Pose {
} Pose;
typedef struct Skeleton {
} Skeleton;
typedef struct Animation {
} Animation;

Skeleton skeleton_create();
uint32_t skeleton_add_bone(Skeleton* skeleton, Anim_Mat4 transform, uint32_t parent); // returns bone index. parent = UINT32_MAX = no parent
const Pose* skeleton_get_bind_pose(const Skeleton* skeleton);
const Pose* skeleton_get_inv_bind_pose(const Skeleton* skeleton);

Animation animation_create(const Skeleton* skeleton);
void animation_add_translation(Animation* animation, uint32_t bone_index, float time, Anim_Vec4 translation);
void animation_add_rotation(Animation* animation, uint32_t bone_index, float time, Anim_Quat rotation);
void animation_add_scale(Animation* animation, uint32_t bone_index, float time, Anim_Vec4 scale);
Pose animation_get_pose(const Animation* animation, float time);

Pose pose_interpolate(const Pose* pose_a, const Pose* pose_b, float delta);
void pose_to_skinning_matrices(const Pose* pose, const Skeleton* skeleton, Anim_Mat4* out_matrices);

#ifdef __cplusplus
}
#endif

#endif /* ANIM_H */
