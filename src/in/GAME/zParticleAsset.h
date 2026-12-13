#ifndef ZPARTICLEASSET_H
#define ZPARTICLEASSET_H

#include "xDynAsset.h"
#include "xVec3.h"

// zParticleAsset::volume_flags
#define k_PARTICLE_VOLUME_EDGE ((U8)(1 << 0)) // GUESSED NAME

struct zParticleAsset : xDynAsset
{
    static const char* type_name() { return "Effect:particle_generator"; }

    enum
    {
        // GUESSED NAMES, except MAX_ATTACH
        ATTACH_FIXED,
        ATTACH_ENTITY,
        ATTACH_ENTITY_TAG,
        MAX_ATTACH
    };

    enum
    {
        // GUESSED NAMES, except MAX_SYSTEM
        SYSTEM_DUMMY,
        SYSTEM_WATERFALL,
        SYSTEM_WATERFALL_MIST,
        SYSTEM_WATERFALL_SPLASH,
        MAX_SYSTEM
    };

    enum volume_type_enum
    {
        VOLUME_POINT,
        VOLUME_SPHERE,
        VOLUME_CIRCLE,
        VOLUME_LINE,
        VOLUME_MODEL, // GUESSED NAME
        MAX_VOLUME
    };

    struct attach_fixed_data
    {
    };

    struct attach_entity_data
    {
        U32 entity;
        U8 bone;
        U8 pad1;
        U8 pad2;
        U8 pad3;
    };

    struct attach_entity_tag_data
    {
        U32 entity;
        xVec3 tag;
    };

    union attach_data
    {
        attach_fixed_data fixed;
        attach_entity_data entity;
        attach_entity_tag_data entity_tag;
    };

    struct motion_none_data
    {
    };

    struct motion_spiral_data
    {
        U8 flags;
        U8 points;
        U8 pad1;
        U8 pad2;
        F32 radius_inner;
        F32 radius_outer;
        F32 duration;
        F32 frequency;
    };

    union motion_data
    {
        motion_none_data none;
        motion_spiral_data spiral;
    };

    struct volume_point_data
    {
    };

    struct volume_sphere_data
    {
        F32 radius;
    };

    struct volume_circle_data
    {
        F32 radius;
        F32 arc_length;
    };

    struct volume_line_data
    {
        // flags
        enum { FLAG_CYLINDRICAL = 0x1 };

        U8 flags;
        U8 pad1;
        U8 pad2;
        U8 pad3;
        F32 radius;
        F32 length;
    };

    struct volume_model_data
    {
        // flags
        enum { FLAG_SURFACE = 0x1 };

        U8 flags;
        U8 exclude;
        U8 pad1;
        U8 pad2;
        F32 expand;
    };

    union volume_data
    {
        volume_point_data point;
        volume_sphere_data sphere;
        volume_circle_data circle;
        volume_line_data line;
        volume_model_data model;
    };

    U8 flags;
    U8 attach_flags;
    U8 motion_flags;
    U8 volume_flags;
    F32 rate;
    U32 texture;
    U8 attach_type;
    U8 motion_type;
    U8 volume_type;
    U8 system_type;
    xVec3 location;
    struct
    {
        F32 yaw;
        F32 pitch;
        F32 roll;
    } axis;
    attach_data attach;
    motion_data motion;
    volume_data volume;
};

#endif
