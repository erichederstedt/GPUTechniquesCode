#include "anim.h"
#include <stdlib.h>
#include <string.h>

Skeleton skeleton_create()
{
    Skeleton skeleton = {0};
    return skeleton;
}

uint32_t skeleton_add_bone(Skeleton* skeleton, Anim_Mat4 transform, uint32_t parent)
{
    ANIM_ASSERT(skeleton->bone_count < ANIM_MAX_BONE_COUNT && "Bone count exceeds max bone constant");
    ANIM_ASSERT(parent == UINT32_MAX || parent < skeleton->bone_count && "Incorrect parent index");

    uint32_t index = skeleton->bone_count++;

    skeleton->bones[index].parent = parent;
    skeleton->bones[index].local_bind_transform = transform;

    Anim_Mat4 global_transform = (parent == UINT32_MAX) ? transform : MulM4(skeleton->bind_pose[parent], transform);

    skeleton->bind_pose[index] = global_transform;
    skeleton->inv_bind_pose[index] = InvGeneralM4(global_transform);

    return index;
}

const Anim_Mat4* skeleton_get_bind_pose(const Skeleton* skeleton)
{
    return skeleton->bind_pose;
}

const Anim_Mat4* skeleton_get_inv_bind_pose(const Skeleton* skeleton)
{
    return skeleton->inv_bind_pose;
}

Animation animation_create(const Skeleton* skeleton)
{
    Animation animation = {0};
    animation.bone_tracks_count = skeleton->bone_count;
    return animation;
}

void animation_add_translation(Animation* animation, uint32_t bone_index, float time, Anim_Vec4 translation)
{
    Bone_Track* bone_track = &animation->bone_tracks[bone_index];
    if (!bone_track->translations)
    {
        bone_track->translations_size = 8;
        bone_track->translations = calloc(8, sizeof(Anim_Translation));
    }

    if (bone_track->translations_count >= bone_track->translations_size)
    {
        Anim_Translation* old_ptr = bone_track->translations;
        bone_track->translations_size *= 2;
        bone_track->translations = calloc(bone_track->translations_size, sizeof(Anim_Translation));
        memcpy(bone_track->translations, old_ptr, bone_track->translations_count * sizeof(Anim_Translation));
        free(old_ptr);
    }

    bone_track->translations[bone_track->translations_count].time = time;
    bone_track->translations[bone_track->translations_count].bone_index = bone_index;
    bone_track->translations[bone_track->translations_count].translation = translation;
    bone_track->translations_count++;
}

void animation_add_rotation(Animation* animation, uint32_t bone_index, float time, Anim_Quat rotation)
{
    Bone_Track* bone_track = &animation->bone_tracks[bone_index];
    if (!bone_track->rotations)
    {
        bone_track->rotations_size = 8;
        bone_track->rotations = calloc(8, sizeof(Anim_Rotation));
    }

    if (bone_track->rotations_count >= bone_track->rotations_size)
    {
        Anim_Rotation* old_ptr = bone_track->rotations;
        bone_track->rotations_size *= 2;
        bone_track->rotations = calloc(bone_track->rotations_size, sizeof(Anim_Rotation));
        memcpy(bone_track->rotations, old_ptr, bone_track->rotations_count * sizeof(Anim_Rotation));
        free(old_ptr);
    }

    bone_track->rotations[bone_track->rotations_count].time = time;
    bone_track->rotations[bone_track->rotations_count].bone_index = bone_index;
    bone_track->rotations[bone_track->rotations_count].rotation = rotation;
    bone_track->rotations_count++;
}

void animation_add_scale(Animation* animation, uint32_t bone_index, float time, Anim_Vec4 scale)
{
    Bone_Track* bone_track = &animation->bone_tracks[bone_index];
    if (!bone_track->scales)
    {
        bone_track->scales_size = 8;
        bone_track->scales = calloc(8, sizeof(Anim_Scale));
    }

    if (bone_track->scales_count >= bone_track->scales_size)
    {
        Anim_Scale* old_ptr = bone_track->scales;
        bone_track->scales_size *= 2;
        bone_track->scales = calloc(bone_track->scales_size, sizeof(Anim_Scale));
        memcpy(bone_track->scales, old_ptr, bone_track->scales_count * sizeof(Anim_Scale));
        free(old_ptr);
    }

    bone_track->scales[bone_track->scales_count].time = time;
    bone_track->scales[bone_track->scales_count].bone_index = bone_index;
    bone_track->scales[bone_track->scales_count].scale = scale;
    bone_track->scales_count++;
}

// Tracks are assumed sorted by ascending `time` (the order animation_add_* calls are expected to arrive in).
// Missing/empty tracks fall back to identity, not the skeleton's bind pose.

static Anim_Vec4 sample_translation(const Anim_Translation* keys, uint32_t count, float time)
{
    if (count == 0)
        return V4(0.0f, 0.0f, 0.0f, 0.0f);
    if (count == 1 || time <= keys[0].time)
        return keys[0].translation;
    if (time >= keys[count - 1].time)
        return keys[count - 1].translation;

    for (uint32_t i = 0; i < count - 1; i++)
    {
        if (time < keys[i + 1].time)
        {
            float alpha = (time - keys[i].time) / (keys[i + 1].time - keys[i].time);
            return LerpV4(keys[i].translation, alpha, keys[i + 1].translation);
        }
    }

    return keys[count - 1].translation;
}

static Anim_Quat sample_rotation(const Anim_Rotation* keys, uint32_t count, float time)
{
    if (count == 0)
        return Q(0.0f, 0.0f, 0.0f, 1.0f);
    if (count == 1 || time <= keys[0].time)
        return keys[0].rotation;
    if (time >= keys[count - 1].time)
        return keys[count - 1].rotation;

    for (uint32_t i = 0; i < count - 1; i++)
    {
        if (time < keys[i + 1].time)
        {
            float alpha = (time - keys[i].time) / (keys[i + 1].time - keys[i].time);
            return SLerp(keys[i].rotation, alpha, keys[i + 1].rotation);
        }
    }

    return keys[count - 1].rotation;
}

static Anim_Vec4 sample_scale(const Anim_Scale* keys, uint32_t count, float time)
{
    if (count == 0)
        return V4(1.0f, 1.0f, 1.0f, 1.0f);
    if (count == 1 || time <= keys[0].time)
        return keys[0].scale;
    if (time >= keys[count - 1].time)
        return keys[count - 1].scale;

    for (uint32_t i = 0; i < count - 1; i++)
    {
        if (time < keys[i + 1].time)
        {
            float alpha = (time - keys[i].time) / (keys[i + 1].time - keys[i].time);
            return LerpV4(keys[i].scale, alpha, keys[i + 1].scale);
        }
    }

    return keys[count - 1].scale;
}

Pose animation_get_pose(const Animation* animation, float time)
{
    Pose pose = {0};
    pose.bone_count = animation->bone_tracks_count;
    for (uint32_t i = 0; i < pose.bone_count; i++)
    {
        const Bone_Track* bone_track = &animation->bone_tracks[i];

        pose.bone_transforms[i].translation = sample_translation(bone_track->translations, bone_track->translations_count, time);
        pose.bone_transforms[i].rotation = sample_rotation(bone_track->rotations, bone_track->rotations_count, time);
        pose.bone_transforms[i].scale = sample_scale(bone_track->scales, bone_track->scales_count, time);
    }

    return pose;
}

Pose pose_interpolate(const Pose* pose_a, const Pose* pose_b, float delta)
{
    ANIM_ASSERT(pose_a->bone_count == pose_b->bone_count && "Pose bone count does not match");
    
    Pose pose = {0};
    pose.bone_count = pose_a->bone_count;
    for (uint32_t i = 0; i < pose.bone_count; i++)
    {
        pose.bone_transforms[i].translation = LerpV4(pose_a->bone_transforms[i].translation, delta, pose_b->bone_transforms[i].translation);
        pose.bone_transforms[i].rotation = SLerp(pose_a->bone_transforms[i].rotation, delta, pose_b->bone_transforms[i].rotation);
        pose.bone_transforms[i].scale = LerpV4(pose_a->bone_transforms[i].scale, delta, pose_b->bone_transforms[i].scale);
    }
    
    return pose;
}

void pose_to_skinning_matrices(const Pose* pose, const Skeleton* skeleton, Anim_Mat4* out_matrices)
{
    ANIM_ASSERT(pose->bone_count == skeleton->bone_count && "Pose bone count does not match skeleton");

    Anim_Mat4 global_transforms[ANIM_MAX_BONE_COUNT];

    for (uint32_t i = 0; i < skeleton->bone_count; i++)
    {
        const Anim_Transform* transform = &pose->bone_transforms[i];
        Anim_Mat4 local_transform = MulM4(Translate(transform->translation.XYZ), MulM4(QToM4(transform->rotation), Scale(transform->scale.XYZ)));

        uint32_t parent = skeleton->bones[i].parent;
        global_transforms[i] = (parent == UINT32_MAX) ? local_transform : MulM4(global_transforms[parent], local_transform);

        out_matrices[i] = MulM4(global_transforms[i], skeleton->inv_bind_pose[i]);
    }
}