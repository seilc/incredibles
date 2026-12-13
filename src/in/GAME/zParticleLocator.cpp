#include "xCommon.h"
#include "zParticleLocator.h"

#include "xBound.h"
#include "xEnt.h"
#include "xMath.h"
#include "xModel.h"
#include "xRand.h"
#include "xVec3.h"
#include "iModel.h"
#include "zParticleAsset.h"
#include "zPlayer.h"

namespace {

    enum { MAX_ACTIVE = 128 };

    struct volume_data
    {
        enum volume_type_enum
        {
            VOLUME_POINT,
            VOLUME_SPHERE,
            VOLUME_SPHERE_EDGE,
            VOLUME_CIRCLE,
            VOLUME_CIRCLE_EDGE,
            VOLUME_LINE,
            VOLUME_CAPSULE,
            VOLUME_CAPSULE_EDGE,
            VOLUME_CYLINDER,
            VOLUME_CYLINDER_EDGE,
            VOLUME_MODEL_VERT,
            VOLUME_MODEL_SURFACE,
            MAX_VOLUME
        };

        volume_type_enum type;
        F32 radius;
        union
        {
            struct
            {
                F32 ang_delta;
            } circle;
            struct
            {
                F32 length;
                U32 cap_weight;
            } line;
            struct
            {
                S32 vertices[8];
                xModelInstance* models[8];
                S32 models_size;
                S32 total_vertices;
            } model_vert;
            struct
            {
            } model_surface;
        };
    };

    struct attach_data
    {
        union
        {
            struct
            {
                xMat4x3 mat;
                S32 bone;
            } entity;
        };
    };

    // GUESSED NAMES
    typedef void (*update_attach_callback)(zParticleLocator::activity_data&, F32);
    typedef void (*get_offset_callback)(xVec3&, volume_data&);
    typedef bool (*setup_callback)(zParticleLocator::activity_data&, const zParticleAsset&);

} // namespace

struct zParticleLocator::activity_data
{
    zParticleLocator* owner;
    const zParticleAsset* asset;
    update_attach_callback update_attach;
    get_offset_callback get_offset;
    attach_data attach;
    volume_data volume;
    xEnt* attach_to;
    xMat4x3 buffer_mat;
    xMat4x3* attach_mat;
};

namespace {

    zParticleLocator::activity_data* activities;
    S32 activities_used;

    zParticleLocator::activity_data* alloc_activity()
    {
        zParticleLocator::activity_data* activity = activities + activities_used;
        activities_used++;
        return activity;
    }

    void free_activity(zParticleLocator::activity_data* activity)
    {
        activities_used--;
        zParticleLocator::activity_data* tail_activity = activities + activities_used;
        if (activity != tail_activity) {
            *activity = *tail_activity;
            activity->owner->activity = activity;
            if (tail_activity->attach_mat == &tail_activity->buffer_mat)
                activity->attach_mat = &activity->buffer_mat;
        }
    }

    bool setup_attach_fixed(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        activity.attach_mat = &activity.buffer_mat;
        xMat3x3Euler(activity.attach_mat, asset.axis.yaw, asset.axis.pitch, asset.axis.roll);
        activity.attach_mat->pos = asset.location;
        activity.update_attach = NULL;
        return true;
    }

    void update_attach_entity(zParticleLocator::activity_data& activity, F32)
    {
        xMat4x3Mul(activity.attach_mat, &activity.attach.entity.mat, (xMat4x3*)activity.attach_to->model->Mat);
    }

    void update_attach_entity_bone(zParticleLocator::activity_data& activity, F32)
    {
        xMat4x3 bone_mat;
        xModelGetBoneMat(bone_mat, *activity.attach_to->model, activity.attach.entity.bone);
        xMat4x3Mul(activity.attach_mat, &activity.attach.entity.mat, &bone_mat);
    }

    bool setup_attach_entity(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        xEnt* attach_to = activity.attach_to;
        if (!attach_to || !attach_to->model) {
            return setup_attach_fixed(activity, asset);
        }

        activity.attach_mat = (xMat4x3*)attach_to->model->Mat;

        U32 need_update = *(const U32*)&asset.location.x | *(const U32*)&asset.location.y | *(const U32*)&asset.location.z |
                          *(const U32*)&asset.axis.yaw | *(const U32*)&asset.axis.pitch | *(const U32*)&asset.axis.roll;

        if (need_update) {
            activity.attach.entity.bone = MIN(asset.attach.entity.bone, attach_to->model->BoneCount);
            if (activity.attach.entity.bone == 0)
                activity.update_attach = update_attach_entity;
            else
                activity.update_attach = update_attach_entity_bone;
            activity.attach_mat = &activity.buffer_mat;
            xMat3x3Euler(&activity.attach.entity.mat, asset.axis.yaw, asset.axis.pitch, asset.axis.roll);

            activity.attach.entity.mat.pos = asset.location;
        } else {
            activity.update_attach = NULL;
        }

        return true;
    }

    bool setup_attach_entity_tag(zParticleLocator::activity_data&, const zParticleAsset&)
    { return false; }

    void get_offset_point(xVec3& offset, volume_data&)
    {
        offset = 0.0f;
    }

    bool setup_volume_point(zParticleLocator::activity_data& activity, const zParticleAsset&)
    {
        activity.get_offset = get_offset_point;
        return true;
    }

    void get_offset_sphere(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = xsqrt(1.0f - uz * uz);
        F32 rr = (1.0f / 4294967296.0f) * xrand_RandomInt32();
        rr = 1.0f - rr * rr * rr;
        rr *= data.radius;

        offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
    }

    void get_offset_sphere_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = data.radius * xsqrt(1.0f - uz * uz);
        offset.assign(r * icos(ang), r * isin(ang), uz * data.radius);
    }

    bool setup_volume_sphere(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        S32 edge_only = asset.volume_flags & k_PARTICLE_VOLUME_EDGE;
        activity.get_offset = edge_only ? get_offset_sphere_edge : get_offset_sphere;
        activity.volume.radius = asset.volume.sphere.radius;
        return true;
    }

    void get_offset_circle(xVec3& offset, volume_data& data)
    {
        F32 ang = data.circle.ang_delta * xrand_RandomInt32();
        F32 rr = data.radius * xsqrt((1.0f / 4294967296.0f) * xrand_RandomInt32());
        offset.assign(rr * icos(ang), rr * isin(ang), 0.0f);
    }

    void get_offset_circle_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = data.circle.ang_delta * xrand_RandomInt32();
        F32 rr = data.radius;
        offset.assign(rr * icos(ang), rr * isin(ang), 0.0f);
    }

    bool setup_volume_circle(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        activity.volume.radius = asset.volume.circle.radius;
        bool edge_only = (asset.volume_flags & k_PARTICLE_VOLUME_EDGE) ? true : false;

        activity.get_offset = edge_only ? get_offset_circle_edge : get_offset_circle;
        if (asset.volume.circle.arc_length >= 2.0f * M_PI - 0.001f)
            activity.volume.circle.ang_delta = 2.0f * M_PI / 4294967296.0f;
        else
            activity.volume.circle.ang_delta = (1.0f / 4294967296.0f) * asset.volume.circle.arc_length;
        return true;
    }

    void get_offset_line(xVec3& offset, volume_data& data)
    {
        F32 d = (1.0f / 4294967296.0f) * data.line.length * xrand_RandomInt32();
        offset.assign(0.0f, 0.0f, d);
    }

    void get_offset_capsule(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        if (xrand_RandomInt32() <= data.line.cap_weight) {
            F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
            F32 r = xsqrt(1.0f - uz * uz);
            F32 rr = (1.0f / 4294967296.0f) * xrand_RandomInt32();
            rr = 1.0f - rr * rr * rr;
            rr *= data.radius;

            offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
            if (uz > 0.0f)
                offset.z += data.line.length;
        } else {
            F32 d = (1.0f / 4294967296.0f) * xrand_RandomInt32();
            F32 rr = data.radius * xsqrt((1.0f / 4294967296.0f) * xrand_RandomInt32());
            F32 dx = rr * isin(ang), dy = rr * icos(ang);
            offset.assign(rr * isin(ang), rr * icos(ang), d * data.line.length);
        }
    }

    void get_offset_capsule_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        if (xrand_RandomInt32() <= data.line.cap_weight) {
            F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
            F32 r = xsqrt(1.0f - uz * uz);
            F32 rr = data.radius;
            offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
            if (uz > 0.0f)
                offset.z += data.line.length;
        } else {
            F32 d = (1.0f / 4294967296.0f) * xrand_RandomInt32();

            F32 rr = data.radius, dx = rr * isin(ang), dy = rr * icos(ang);
            offset.assign(rr * isin(ang), rr * icos(ang), d * data.line.length);
        }
    }

    void get_offset_cylinder(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 d = (1.0f / 4294967296.0f) * data.line.length * xrand_RandomInt32();
        F32 rr = data.radius * xsqrt((1.0f / 4294967296.0f) * xrand_RandomInt32());
        F32 dx = rr * isin(ang), dy = rr * icos(ang);
        offset.assign(rr * isin(ang), rr * icos(ang), d);
    }

    void get_offset_cylinder_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 d = (1.0f / 4294967296.0f) * data.line.length * xrand_RandomInt32();

        F32 rr = data.radius, dx = rr * isin(ang), dy = rr * icos(ang);
        offset.assign(rr * isin(ang), rr * icos(ang), d);
    }

    bool setup_volume_line(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        const zParticleAsset::volume_line_data& line = asset.volume.line;
        S32 edge_only = asset.volume_flags & k_PARTICLE_VOLUME_EDGE;
        volume_data& ovolume = activity.volume;
        ovolume.radius = line.radius;
        ovolume.line.length = line.length;

        if (line.radius <= 0.0f) {
            activity.get_offset = get_offset_line;
        }
        else if (line.flags & line.FLAG_CYLINDRICAL) {
            activity.get_offset = edge_only ? get_offset_cylinder_edge : get_offset_cylinder;
        } else {
            activity.get_offset = edge_only ? get_offset_capsule_edge : get_offset_capsule;

            F32 r = line.radius;
            F32 d = line.length;
            F32 rr = r * (edge_only ? 2.0f : 4.0f / 3.0f);
            ovolume.line.cap_weight = 4294967296.0f * (rr / (d + rr));
        }

        return true;
    }

    void get_offset_model_vert(xVec3& offset, volume_data& data)
    {
        S32 vert_index = xrand_RandomInt32() % data.model_vert.total_vertices;

        xModelInstance** models = data.model_vert.models;
        const S32* vertices = data.model_vert.vertices;
        while (true) {
            if (vert_index < *vertices)
                break;

            vert_index -= *vertices;

            models++;
            vertices++;
        }

        iModelVertEval((*models)->Data, vert_index, 1, (*models)->Mat, NULL, &offset);
    }

    void get_offset_model_vert_expand(xVec3&, volume_data&)
    {
    }

    bool setup_volume_model(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        xEnt* attach_to = activity.attach_to;
        const zParticleAsset::volume_model_data& model = asset.volume.model;
        if (model.flags & model.FLAG_SURFACE) {
            return false;
        } else {
            activity.get_offset = model.expand <= 0.0f ? get_offset_model_vert : get_offset_model_vert_expand;

            if (!attach_to) {
                return false;
            }

            S32 model_index = 0, models_size = 0, total_vertices = 0;
            for (xModelInstance* m = attach_to->model; m; m = m->Next, model_index++) {
                if (model.exclude & (1 << model_index))
                    continue;
                RpGeometry* geom = RpAtomicGetGeometry(m->Data);
                S32 size = RpGeometryGetNumVertices(geom);
                activity.volume.model_vert.models[models_size] = m;
                activity.volume.model_vert.vertices[models_size] = size;
                models_size++;
                total_vertices += size;
            }
            if (total_vertices <= 0)
                return false;
            activity.volume.model_vert.total_vertices = total_vertices;
            activity.volume.model_vert.models_size = models_size;
        }

        return true;
    }

} // namespace

void zParticleLocator::scene_enter()
{
    activities = new (eMemStaticType_0, 0) activity_data[MAX_ACTIVE];
    activities_used = 0;
}

void zParticleLocator::create()
{
    activity = NULL;
}

void zParticleLocator::restart()
{
}

bool zParticleLocator::activate(const zParticleAsset& asset, xEnt* attach_to)
{
    static const setup_callback setup_attach_table[] =
    {
        setup_attach_fixed,
        setup_attach_entity,
        setup_attach_entity_tag
    };

    static const setup_callback setup_volume_table[] =
    {
        setup_volume_point,
        setup_volume_sphere,
        setup_volume_circle,
        setup_volume_line,
        setup_volume_model
    };

    if (activity) {
        return true;
    }

    if (activities_used >= MAX_ACTIVE)
        return false;
    activity = alloc_activity();
    activity->owner = this;
    activity->asset = &asset;
    activity->attach_to = attach_to;

    if (setup_attach_table[asset.attach_type](*activity, asset)) {
        if (setup_volume_table[asset.volume_type](*activity, asset)) {
            return true;
        }
    }

    free_activity(activity);
    activity = NULL;
    return false;
}

void zParticleLocator::deactivate()
{
    if (!activity) {
        return;
    }

    free_activity(activity);
    activity = NULL;
}

void zParticleLocator::update(F32 dt)
{
    if (activity->update_attach) {
        activity->update_attach(*activity, dt);
    }
}

void zParticleLocator::make_locations(void* data, S32 stride, S32 elements, S32 loc_offset)
{
    const xMat4x3& amat = *activity->attach_mat;
    const get_offset_callback get_offset = activity->get_offset;
    volume_data& volume = activity->volume;
    U8* p = (U8*)data, *endp = p + stride * elements;
    for (; p != endp; p += stride) {
        xVec3& loc = *(xVec3*)(p + loc_offset);

        xVec3 offset;

        get_offset(offset, volume);

        xMat4x3Toworld(&loc, &amat, &offset);
    }
}

xMat4x3& zParticleLocator::get_frame() const
{
    return *activity->attach_mat;
}

void zParticleLocator::get_center(xVec3& center) const
{
    const xMat4x3& mat = *activity->attach_mat;
    switch (activity->asset->volume_type) {
    case zParticleAsset::VOLUME_LINE:
    {
        F32 hlen = 0.5f * activity->volume.line.length;
        center.x = mat.at.x * hlen + mat.pos.x;
        center.y = mat.at.y * hlen + mat.pos.y;
        center.z = mat.at.z * hlen + mat.pos.z;
    }
        break;
    case zParticleAsset::VOLUME_MODEL:
        center = !activity->attach_to ? mat.pos : *xBoundCenter(&activity->attach_to->bound);
        break;
    case zParticleAsset::VOLUME_POINT:
    case zParticleAsset::VOLUME_SPHERE:
    case zParticleAsset::VOLUME_CIRCLE:
    default:
        center = mat.pos;
        break;
    }
}
