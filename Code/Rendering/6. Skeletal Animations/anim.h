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
#ifndef ANIM_ASSERT
#include <assert.h>
#define ANIM_ASSERT(expr) assert(expr)
#endif

typedef struct Anim_Transform {
    Anim_Vec4 translation;
    Anim_Quat rotation;
    Anim_Vec4 scale;
} Anim_Transform;
typedef struct Bone {
    uint32_t parent; // UINT32_MAX = no parent.
    Anim_Mat4 local_bind_transform;
} Bone;
typedef struct Pose {
    Anim_Transform bone_transforms[ANIM_MAX_BONE_COUNT];
    uint32_t bone_count;
} Pose;
typedef struct Skeleton {
    Bone bones[ANIM_MAX_BONE_COUNT];
    uint32_t bone_count;
    Anim_Mat4 bind_pose[ANIM_MAX_BONE_COUNT];      // Global (parent-chain-composed) bind matrices, cached at add_bone time.
    Anim_Mat4 inv_bind_pose[ANIM_MAX_BONE_COUNT];
} Skeleton;
typedef struct Anim_Translation {
    Anim_Vec4 translation;
    float time;
    uint32_t bone_index;
} Anim_Translation;
typedef struct Anim_Rotation {
    Anim_Quat rotation;
    float time;
    uint32_t bone_index;
} Anim_Rotation;
typedef struct Anim_Scale {
    Anim_Vec4 scale;
    float time;
    uint32_t bone_index;
} Anim_Scale;
typedef struct Bone_Track {
    Anim_Translation* translations;
    uint32_t translations_count;
    uint32_t translations_size;
    Anim_Rotation* rotations;
    uint32_t rotations_count;
    uint32_t rotations_size;
    Anim_Scale* scales;
    uint32_t scales_count;
    uint32_t scales_size;
} Bone_Track;
typedef struct Animation {
    float length;
    Bone_Track bone_tracks[ANIM_MAX_BONE_COUNT];
    uint32_t bone_tracks_count;
} Animation;

Skeleton skeleton_create();
uint32_t skeleton_add_bone(Skeleton* skeleton, Anim_Mat4 transform, uint32_t parent); // returns bone index. parent = UINT32_MAX = no parent
const Anim_Mat4* skeleton_get_bind_pose(const Skeleton* skeleton);     // bone_count-length array of global bind matrices.
const Anim_Mat4* skeleton_get_inv_bind_pose(const Skeleton* skeleton);

Animation animation_create(const Skeleton* skeleton);
void animation_add_translation(Animation* animation, uint32_t bone_index, float time, Anim_Vec4 translation);
void animation_add_rotation(Animation* animation, uint32_t bone_index, float time, Anim_Quat rotation);
void animation_add_scale(Animation* animation, uint32_t bone_index, float time, Anim_Vec4 scale);
Pose animation_get_pose(const Animation* animation, float time);

Pose pose_interpolate(const Pose* pose_a, const Pose* pose_b, float delta);
Pose pose_convex_weighted_blend(const Pose* pose_array, const float* weight_array, uint32_t count); // weight_array must all add up to 1.0f
void pose_to_skinning_matrices(const Pose* pose, const Skeleton* skeleton, Anim_Mat4* out_matrices);

#ifdef __cplusplus
}
#endif

#endif /* ANIM_H */
