#include "xCommon.h"
#include "zLaserBeam.h"

#include "xCam.h"
#include "xDynAsset.h"
#include "xEnt.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFX.h"
#include "xFXHighDynamicRange.h"
#include "xHud.h"
#include "xIM.h"
#include "xMath.h"
#include "xMemory.h"
#include "xModel.h"
#include "xMovePoint.h"
#include "xRenderBuffer.h"
#include "xSpline.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zBase.h"
#include "zEntSimpleObj.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zMain.h"
#include "zNPCCommon.h"
#include "zOtherAsset.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"

namespace {

namespace tweak {

void add_tweaks()
{
    const char* prefix = "FX|Laser Beam|\001Globals|";
}

} // namespace tweak

// UNUSED: needed to match (code from Rat GC)
char* bm_labels[zLaserBeamAsset::MAX_BM] = { "Average", "Additive", "Opaque", "One-One" };
// UNUSED: needed to match (code from Rat GC)
char* mt_labels[zLaserBeamAsset::MAX_MT] = { "Loop", "Reverse", "Stop" };
// UNUSED: needed to match (code from Rat GC)
char* bv_labels[zLaserBeamAsset::MAX_BV] = { "Card", "Cone" };
// UNUSED: needed to match (code from Rat GC)
char* ro_labels[zLaserBeamAsset::MAX_RO] = { "Planar", "Tangent" };
// UNUSED: needed to match (code from Rat GC)
char* rc_labels[zLaserBeamAsset::MAX_RC] = { "Burn", "Fade" };
// UNUSED: needed to match (code from Rat GC)
char* ca_labels[zLaserBeamAsset::MAX_CA] = { "None", "Pulse", "Flicker" };
// UNUSED: needed to match (code from Rat GC)
char* fi_labels[zLaserBeamAsset::MAX_FI] = { "Immediate", "Linear", "Overshoot" };
// UNUSED: needed to match (code from Rat GC)
char* fo_labels[zLaserBeamAsset::MAX_FO] = { "Immediate", "Linear", "Blink" };

const U32 blend_modes[4][2] = {
    { 5, 6 },
    { 5, 2 },
    { 2, 1 },
    { 2, 2 }
};

const xFXRibbon::curve_node burn_ribbon_curve[] = {
    { 0.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 0.4f },
    { 0.05f, { 0xFF, 0xFF, 0x9B, 0xFF }, 0.2f },
    { 0.15f, { 0xCD, 0x9B, 0x37, 0xFF }, 0.2f },
    { 0.3f, { 0x9B, 0x37, 0x00, 0xFF }, 0.2f },
    { 0.45f, { 0x37, 0x00, 0x00, 0xFF }, 0.2f },
    { 0.65f, { 0x00, 0x00, 0x00, 0xFF }, 0.4f },
    { 1.0f, { 0x00, 0x00, 0x00, 0x00 }, 0.6f }
};

const xFXRibbon::curve_node fade_ribbon_curve[] = {
    { 0.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 1.0f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 1.0f }
};

struct fade_value
{
    F32 intensity;
    F32 glow;
};

struct fade_curve_node
{
    F32 t;
    fade_value value;
};

struct
{
    const xFXRibbon::curve_node* curve;
    S32 size;
} ribbon_curves[] = {
    { burn_ribbon_curve, ARRAY_LENGTH(burn_ribbon_curve) },
    { fade_ribbon_curve, ARRAY_LENGTH(fade_ribbon_curve) }
};

char* fade_value_labels[] = { "intensity", "glow" };

const fade_curve_node fade_in_curve_immediate[] = {
    { 0.0f, { 1.0f, 1.0f } },
    { 1.0f, { 1.0f, 1.0f } }
};

const fade_curve_node fade_in_curve_linear[] = {
    { 0.0f, { 0.0f, 0.0f } },
    { 1.0f, { 1.0f, 1.0f } }
};

const fade_curve_node fade_in_curve_overshoot[] = {
    { 0.0f, { 0.0f, 0.0f } },
    { 0.2f, { 2.0f, 2.0f } },
    { 1.0f, { 1.0f, 1.0f } }
};

xResponseCurve fade_in_curve[3];

RwIm3DVertex* vert_buffer;
RwIm3DVertex* end_vert_buffer;
S32 vert_indices_set;
bool brightening;
RwRaster* current_raster;

inline void set_vert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, xColor color)
{
    RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
    RwIm3DVertexSetU(&vert, u);
    RwIm3DVertexSetV(&vert, v);
    RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
}

inline void set_beam_verts(RwIm3DVertex* vert, const xVec3& loc0, const xVec3& loc1, const xVec3& loc2, const xVec3& loc3, xColor color0, xColor color1)
{
    set_vert(vert[0], loc0, 0.0f, 0.0f, color0);
    set_vert(vert[1], loc1, 0.0f, 1.0f, color1);
    set_vert(vert[2], loc2, 1.0f, 0.0f, color0);
    set_vert(vert[3], loc3, 1.0f, 1.0f, color1);
}

void flush_vert_buffer()
{
    S32 vert_size = vert_buffer - gRenderBuffer.m_vertex;
    if (vert_size > 0) {
        vert_buffer = gRenderBuffer.m_vertex;
        U16* index_buffer = gRenderBuffer.m_index;

        S32 index_size = vert_size + (vert_size >> 1);

        if (vert_indices_set < index_size) {
            U16* index = index_buffer + vert_indices_set;
            U16* end_index = index_buffer + index_size;
            S32 vi = vert_indices_set * 2 / 3;
            for (; index != end_index; vi += 4) {
                *index++ = vi;
                *index++ = vi + 1;
                *index++ = vi + 2;
                *index++ = vi + 2;
                *index++ = vi + 1;
                *index++ = vi + 3;
            }
            vert_indices_set = index_size;
        }

#if IN_JUL19
        RwIm3DTransform(vert_buffer, vert_size, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, index_buffer, index_size);
        RwIm3DEnd();
#else
        xIMRenderIndexedLegacy(vert_buffer, vert_size, NULL, rwPRIMTYPETRILIST, index_buffer, index_size);
#endif
    }
}

void begin_render()
{
    zRenderState(SDRS_LaserBeam);
    vert_buffer = gRenderBuffer.m_vertex;
    end_vert_buffer = vert_buffer + IRENDER_NUM_VERTEX;
    vert_indices_set = 0;
    current_raster = NULL;
    brightening = xFXHighDynamicRangeIsBright();
    xFXHighDynamicRangeSetGlowClamp(xFXHighDynamicRangeGetBackgroundGlow());
}

void end_render()
{
    flush_vert_buffer();
    xFXHighDynamicRangeResetGlowClamp();
    xFXHighDynamicRangeBrighten(false);
}

bool entity_moves(xEnt& ent)
{
    if (ent.baseType != eBaseTypeStatic) {
        return true;
    }

    zEntSimpleObj& simp = (zEntSimpleObj&)ent;
    if (simp.pflags & (k_XENT_IS_MOVING | k_XENT_HAS_VELOCITY | k_XENT_HAS_GRAVITY)) {
        return true;
    }

    if (simp.driver)
        return true;
    if (simp.anim_coll) {
        return true;
    }

    if (simp.sflags & 0x1C)
        return true;
    if (simp.destructible) {
        return true;
    }

    return false;
}

} // namespace

zLaserBeam* zLaserBeam::additional_lasers;

void zLaserBeam::scene_enter()
{
    fade_in_curve[0].reset(2, fade_in_curve_immediate, ARRAY_LENGTH(fade_in_curve_immediate));

    fade_in_curve[1].reset(2, fade_in_curve_linear, ARRAY_LENGTH(fade_in_curve_linear));

    fade_in_curve[2].reset(2, fade_in_curve_overshoot, ARRAY_LENGTH(fade_in_curve_overshoot));

    fade_in_curve[2].add_tweaks("FX|Laser Beam|\001Globals|Fade-In|Overshoot|", (const char**)fade_value_labels);

    tweak::add_tweaks();
}

void zLaserBeam::scene_exit()
{
}

void zLaserBeam::setup_all()
{
    zScene& s = *globals.sceneCur;
    zLaserBeam* it = (zLaserBeam*)s.baseList[eBaseTypeLaserBeam];
    zLaserBeam* end = it + s.baseCount[eBaseTypeLaserBeam];
    for (; it != end; it++)
        it->setup();
}

void zLaserBeam::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zLaserBeam&)data).load((asset_type&)asset, false);
}

void zLaserBeam::update_all(F32 dt)
{
    zScene& s = *globals.sceneCur;

    zLaserBeam* it = (zLaserBeam*)s.baseList[eBaseTypeLaserBeam];
    zLaserBeam* end = it + s.baseCount[eBaseTypeLaserBeam];
    for (; it != end; it++) {
        if (!it->flag.active) continue;
        if (it->flag.motionless) {
            it->update_motionless(dt);
        } else {
            it->update_motion(dt);
            if (it->ribbon)
                it->update_ribbon();
        }
        it->update_collision(dt);
        it->update_effects(dt);
    }

    for (it = additional_lasers; it; it = it->next) {
        if (!it->flag.active) continue;

        if (it->flag.motionless) {
            it->update_motionless(dt);
        } else {
            it->update_motion(dt);
            if (it->ribbon)
                it->update_ribbon();
        }
        it->update_collision(dt);
        it->update_effects(dt);
    }
}

void zLaserBeam::reset_all()
{
    zScene& s = *globals.sceneCur;
    zLaserBeam* it = (zLaserBeam*)s.baseList[eBaseTypeLaserBeam];
    zLaserBeam* end = it + s.baseCount[eBaseTypeLaserBeam];
    for (; it != end; it++)
        it->reset();
    for (it = additional_lasers; it; it = it->next)
        it->reset();
}

void zLaserBeam::render_all()
{
    begin_render();

    zScene& s = *globals.sceneCur;

    zLaserBeam* it = (zLaserBeam*)s.baseList[eBaseTypeLaserBeam];
    zLaserBeam* end = it + s.baseCount[eBaseTypeLaserBeam];
    for (; it != end; it++) {
        if (it->flag.active) {
            it->render();
        }
    }
    for (it = additional_lasers; it; it = it->next) {
        if (it->flag.active) {
            it->render();
        }
    }
    end_render();
}

void zLaserBeam::load(const asset_type& a, bool use_tag)
{
    asset = (asset_type*)&a;
    xBaseInit(this, asset);
    baseType = eBaseTypeLaserBeam;
    eventFunc = cb_dispatch;
    if (linkCount) link = (xLinkAsset*)(asset + 1);
    flag.use_tag = use_tag;
    debug_init();
    reload_asset();
    add_tweaks();
}

void zLaserBeam::setup()
{
    reload_asset();
    if (flag.active) {
        flag.active = false;
        activate(-1.0f);
    }
}

void zLaserBeam::reset()
{
    deactivate(-1.0f);
    if (asset->flags & asset_type::FLAG_ON)
        activate(-1.0f);
}

void zLaserBeam::update_motionless(F32)
{
    for (size_t i = 0; i < subdiv; i++) {
        motion[i].dist = motion[i].end_dist;
    }
}

void zLaserBeam::update_motion(F32 dt)
{
    S32 motion_flags;
    F32 ddist, start_subdist, subdist;

    update_target(dt);

    if (subdiv) {
        all_motion[0] = motion[subdiv - 1];
    }

    ddist = path.target_dist; motion_flags = 0;
    const F32 old_segment_dist = path.segment_dist; path.segment_dist += ddist; // FAKEMATCH: const, declaration order
    subdist = 0.0f;
    if (asset->flags & asset_type::FLAG_ONE_PER_FRAME) {
        path.segment_dist = 0.0f;
        start_subdist = ddist;
        subdiv = 1;
    } else {
        if (path.segment_dist < asset->segment_dist) {
            subdiv = 1; start_subdist = ddist;
            motion_flags = 1;
        } else {
            subdiv = path.segment_dist / asset->segment_dist;
            if (subdiv > MAX_SUBDIV) {
                subdiv = MAX_SUBDIV;
                subdist = path.segment_dist / MAX_SUBDIV;
            } else {
                subdist = asset->segment_dist;
            }
            start_subdist = subdist - old_segment_dist;
            path.segment_dist -= subdiv * subdist;
        }
    }

    switch (path.type) {
    case PT_DIRECT:
    case PT_ENTITY:
        apply_motion_direct(start_subdist, subdist, motion_flags);
        break;
    case PT_MOVEPOINT:
        apply_motion_movepoint(start_subdist, subdist, motion_flags);
    }

    if (flag.rotate_attach_to) {
        xMat4x3& model_mat = *(xMat4x3*)attach_ent->model->Mat;
        xMat3x3LookVec3(model_mat, motion[subdiv - 1].dir);
    }
}

void zLaserBeam::update_collision(F32)
{
    for (size_t i = 0; i < subdiv; i++)
        collide(motion[i]);
}

void zLaserBeam::update_effects(F32 dt)
{
    update_color_anim(dt);
    update_fade(dt);
    if (flag.active) {
        refresh_color();
    }
}

void zLaserBeam::activate(F32 time)
{
    bool was_active = flag.active;
    if (!flag.active) {
        reset_color_anim();
        load_target(asset->target);
        flag.rotate_attach_to = (asset->flags & asset_type::FLAG_ROTATE_ATTACH_TO) && attach_ent && attach_ent->model;

        subdiv = 1;
        isubdiv = 1.0f;
        motion[0].start = get_start_loc();
#if IN_JUL19
        if (path.type == PT_DIRECT) {
            update_target(0.0f);
            motion[0].end = path.target_loc;
            motion[0].heading = motion[0].end - motion[0].start;
            motion[0].heading.normalize();
            path.loc = path.target_loc;
        } else {
            motion[0].end = path.loc;
            motion[0].heading = path.heading;
        }
#else
        if (path.type == PT_MOVEPOINT) {
            next_point(0.0f);
            motion[0].end = path.loc;
            motion[0].heading = path.heading;
        } else {
            update_target(0.0f);
            motion[0].end = path.target_loc;
            motion[0].heading = motion[0].end - motion[0].start;
            motion[0].heading.safe_normalize(xVec3::m_UnitAxisZ);
            path.loc = path.target_loc;
        }
#endif

        prev_ribbon_flags = 0;
        ribbon_flags = 1;
        flag.active = true;
    }
    else if (fade_state == FADE_NONE) {
        return;
    }

    if (time == 0.0f) time = asset->fade_in_time;
    if (time <= 0.0f) {
        fade_state = FADE_NONE;
        return;
    }

    if (fade_state == FADE_IN) {
        return;
    }

    fade_state = FADE_IN;
    fade.in.age = 0.0f;
    fade.in.rate = 1.0f / time;
}

void zLaserBeam::deactivate(F32 time)
{
    if (!flag.active) {
        return;
    }

    if (time == 0.0f) time = asset->fade_out_time;
    if (time <= 0.0f) {
        flag.active = false;
        fade_state = FADE_NONE;
        return;
    }

    switch (fade_state) {
    case FADE_IN:
        fade_value value;
        fade_in_curve[asset->fade_in_type].eval_linear(fade.in.age, (F32*)&value);
        fade.out.intensity = value.intensity;
        fade.out.glow = value.glow;
        break;
    case FADE_OUT:
        return;
    default:
        fade.out.intensity = 1.0f;
        fade.out.glow = 1.0f;
    }

    fade_state = FADE_OUT;
    fade.out.intensity_vel = -1.0f / time;
    fade.out.glow_vel = -1.0f / time;
}

void zLaserBeam::reload_asset()
{
    load_ribbon();
    load_attach_to(asset->attach_to);
    load_target(asset->target);

    load_beam_raster();

    flag.active = asset->flags & asset_type::FLAG_ON;

    if (asset->segment_dist < 0.01f) asset->segment_dist = 0.01f;

    origin = attach_loc + asset->origin;
    attach_bone = -1;
    if (attach_ent && attach_ent->model) {
        if (flag.use_tag) {
            xModelTagSetup(&origin_tag, attach_ent->model, &asset->origin);
        }
        attach_bone = asset->attach_bone;
        if (attach_bone != 0) attach_bone++;
        if (attach_bone > attach_ent->model->BoneCount) attach_bone = 0;
    }

    flag.motionless = !((attach_ent && (attach_bone != 0 || flag.use_tag || entity_moves(*attach_ent))) ||
                        (path.type == PT_ENTITY && entity_moves(*path.ent)) ||
                        (path.type == PT_MOVEPOINT && xMovePointGetNumPoints(path.initial_mp)));

    refresh_ribbon();

    if (flag.motionless)
        update_motion(0.0f);
}

void zLaserBeam::refresh_ribbon()
{
    if (!ribbon) return;

    // BUG: resets every valid curve
    if (asset->ribbon.response_curve <= asset_type::MAX_RC)
        asset->ribbon.response_curve = asset_type::RC_DEFAULT;
    U8 rc = asset->ribbon.response_curve;

    ribbon_cfg.life_time = asset->ribbon.life_time;
    ribbon_cfg.blend_src = blend_modes[asset->ribbon.blend_mode][0];
    ribbon_cfg.blend_dst = blend_modes[asset->ribbon.blend_mode][1];
    ribbon_cfg.pivot = 0.5f;
    ribbon_cfg.flags = 0;
    ribbon_cfg.curve = ribbon_curves[rc].curve;
    ribbon_cfg.curve_size = ribbon_curves[rc].size;
    if (asset->ribbon.glow)
        ribbon_cfg.flags |= 4;
    ribbon_cfg.raster = xFXRibbon::get_raster(asset->ribbon.texture);
    ribbon->set_config(&ribbon_cfg);
}

void zLaserBeam::load_attach_to(U32 id)
{
    attach_ent = NULL;
    attach_loc = 0.0f;
    if (!id) {
        return;
    }

    U32 size;
    location_asset* location = (location_asset*)xSTFindAsset(id, &size);
    if (location && location->valid()) { attach_loc = location->loc; return; }

    xBase* ent = zSceneFindObject(id);
    if (!ent || !xEntValidType(ent->baseType)) return;
    attach_ent = (xEnt*)ent;
}

void zLaserBeam::load_target(U32 id)
{
    xBase* obj = zSceneFindObject(id);
    if (!obj)
        load_target_direct();
    else if (obj->baseType == eBaseTypeMovePoint)
        load_target_movepoint((xMovePoint*)obj);
    else if ((obj->baseFlags & k_XBASE_IS_ENTITY) && ((xEnt*)obj)->model)
        load_target_entity((xEnt*)obj);
    else
        load_target_direct();
    path.segment_dist = 0.0f;
}

void zLaserBeam::load_target_direct()
{
    path.type = PT_DIRECT;
}

void zLaserBeam::load_target_movepoint(xMovePoint* mp)
{
    path.type = PT_MOVEPOINT;
    path.initial_mp = mp;
    path.start_mp = NULL;
    path.end_mp = mp;
    path.spline = NULL;
    path.dist = 0.0f;
    path.max_dist = 0.0f;
    path.imax_dist = 1.0f;
    path.segment_dist = 0.0f;
}

void zLaserBeam::load_target_entity(xEnt* ent)
{
    path.type = PT_ENTITY;
    path.ent = ent;
}

void zLaserBeam::load_beam_raster()
{
    beam_raster = NULL;
    if (!asset->beam.texture) return;

    RwTexture* texture = (RwTexture*)xSTFindAsset(asset->beam.texture);
    if (!texture) return;
    beam_raster = RwTextureGetRaster(texture);
    xFXHighDynamicRangeTunePalette(beam_raster, 1.0f);
}

void zLaserBeam::load_ribbon()
{
    ribbon = NULL;
    if (!asset->ribbon.texture) return;
    RwTexture* texture = (RwTexture*)xSTFindAsset(asset->ribbon.texture);
    if (!texture) return;

    if (asset->ribbon.life_time <= 0.0f) return;
    if (asset->ribbon.scale <= 0.0f) return;
    if (asset->ribbon.blend_mode >= asset_type::MAX_BM) return;

    ribbon = (xFXRibbon*)xMEMALLOC(sizeof(xFXRibbon), 0);
    if (!ribbon) return;
    ribbon->create();
    refresh_ribbon();
}

xVec3 zLaserBeam::get_start_loc() const
{
    if (attach_ent && attach_ent->model) {
        xVec3 loc;
        if (flag.use_tag) {
            xModelTagEval(attach_ent->model, &origin_tag, &loc);
        } else {
            if (attach_bone > 0)
                xModelGetBoneLocation(loc, *attach_ent->model, attach_bone);
            else
                loc = *xEntGetPos(attach_ent);

            loc += origin;
        }
        return loc;
    }
    return origin;
}

void zLaserBeam::next_point(F32 ddist)
{
    if (!path.initial_mp) {
        xVec3 direction;

        if (aim_bone != -1) {
            direction = *(xVec3*)&attach_ent->model->Mat[aim_bone + 1].at;
            xMat3x3RMulVec(&direction, (xMat3x3*)attach_ent->model->Mat, &direction);
        }

        path.loc = get_start_loc() + direction * asset->beam.max_dist;
        return;
    }

    path.dist += ddist;
    while (path.dist >= path.max_dist) {
        path.dist -= path.max_dist;

        xMovePoint* next_mp;
        path.max_dist = xMovePointGetNext(path.end_mp, path.start_mp, &next_mp, &path.heading);
        path.start_mp = path.end_mp;
        path.end_mp = next_mp;
        if (path.end_mp->spl) {
            path.spline = path.end_mp->spl;
            path.max_dist = xSpline3_ArcTotal(path.spline);

            xMovePoint* prev_mp = path.start_mp;
            while (path.end_mp->asset->bezIndex) {
                xMovePointGetNext(path.end_mp, prev_mp, &next_mp, NULL);
                prev_mp = path.end_mp;
                path.end_mp = next_mp;
            }
        } else
            path.spline = NULL;
        path.imax_dist = 1.0f / path.max_dist;
    }

    if (!path.spline) {
        path.loc = *path.start_mp->pos + path.heading * path.dist;
        return;
    }

    F32 u = path.dist * path.imax_dist;
    xSpline3_EvalSeg(path.spline, u, 0, &path.loc);
    u = range_limit(u, 0.001f, 0.999f);
    xSpline3_EvalSeg(path.spline, u, 1, &path.heading);
}

void zLaserBeam::apply_motion_direct(F32 start_subdist, F32 subdist, S32 motion_flags)
{
    if (path.target_dist <= 0.001f) {
        path.heading.assign(0.0f, 1.0f, 0.0f);
        path.loc = path.target_loc;
        for (size_t i = 0; i < subdiv; i++) {
            store_motion(motion[i]);
            motion[i].flags = motion_flags;
        }
        return;
    }

    path.heading = path.offset;
    path.heading /= path.target_dist;

    F32 ddist = start_subdist;
    for (size_t i = 0; i < subdiv; i++) {
        path.loc.x += path.heading.x * ddist;
        path.loc.y += path.heading.y * ddist;
        path.loc.z += path.heading.z * ddist;
        ddist = subdist;
        store_motion(motion[i]);
        motion[i].flags = motion_flags;
    }
}

void zLaserBeam::apply_motion_movepoint(F32 start_subdist, F32 subdist, S32 motion_flags)
{
    F32 offset = start_subdist;
    for (size_t i = 0; i < subdiv; i++) {
        next_point(offset);
        offset = subdist;
        store_motion(motion[i]);
        motion[i].flags = motion_flags;
    }
}

void zLaserBeam::update_target(F32 dt)
{
    switch (path.type) {
    case PT_MOVEPOINT:
        path.target_dist = dt * asset->speed;
        break;
    case PT_ENTITY: {
        path.target_loc = xEntGetFrame(path.ent)->pos;
        path.offset = path.target_loc;
        path.offset -= path.loc;
        path.target_dist = path.offset.length();
        break;
    }
    case PT_DIRECT: {
        xModelInstance* model = attach_ent->model;
        S32 bone = aim_bone != -1 ? aim_bone + 1 : asset->attach_bone;
        if (bone < 0 || bone > model->BoneCount)
            bone = 0;
        const xVec3& bone_dir = *(xVec3*)&attach_ent->model->Mat[bone].at;
        xVec3 dir;
        if (bone != 0)
            xMat3x3RMulVec(&dir, (xMat3x3*)model->Mat, &bone_dir);
        else
            dir = bone_dir;
        xVec3 start_loc = get_start_loc();
        path.target_loc.x = start_loc.x + dir.x * asset->beam.max_dist;
        path.target_loc.y = start_loc.y + dir.y * asset->beam.max_dist;
        path.target_loc.z = start_loc.z + dir.z * asset->beam.max_dist;
        path.offset = path.target_loc;
        path.offset -= path.loc;
        path.target_dist = path.offset.length();
    }
    }
}

void zLaserBeam::reset_color_anim()
{
    switch (asset->color_anim_type) {
    case asset_type::CA_PULSE:
        // BUG: xurand() is already scaled to [0, 1)
        color_anim.pulse.phase =
            (asset->flags & asset_type::FLAG_RANDOM_COLOR_ANIM_TIME) ? (2.0f * M_PI / 4294967296.0f) * xurand() : 0.0f;
        break;
    case asset_type::CA_FLICKER:
        break;
    }
}

void zLaserBeam::update_color_anim(F32 dt)
{
    switch (asset->color_anim_type) {
    case asset_type::CA_PULSE:
    {
        F32 frequency = 2.0f * M_PI * asset->color_anim.pulse.frequency;
        F32& phase = color_anim.pulse.phase;
        phase = xrmod(phase + frequency * dt + M_PI) - M_PI;
        break;
    }
    case asset_type::CA_FLICKER:
        break;
    }
}

void zLaserBeam::get_color_anim(F32& intensity, F32& glow)
{
    switch (asset->color_anim_type) {
    case asset_type::CA_PULSE:
    {
        F32 intensity_min = asset->color_anim.pulse.intensity_min;
        F32 intensity_delta = asset->color_anim.pulse.intensity_max - asset->color_anim.pulse.intensity_min;
        F32 glow_min = asset->color_anim.pulse.glow_min;
        F32 glow_delta = asset->color_anim.pulse.glow_max - asset->color_anim.pulse.glow_min;
        F32 phase = color_anim.pulse.phase;
        F32 t = 0.5f * isin(phase) + 0.5f;
        intensity = intensity_min + intensity_delta * t;
        glow = glow_min + glow_delta * t;
        break;
    }
    case asset_type::CA_FLICKER:
        break;
    default:
        intensity = 1.0f;
        glow = 1.0f;
    }
}

void zLaserBeam::update_fade(F32 dt)
{
    switch (fade_state) {
    case FADE_IN:
        fade.in.age += fade.in.rate * dt;
        if (fade.in.age >= 1.0f)
            activate(-1.0f);
        break;
    case FADE_OUT:
        fade.out.intensity += fade.out.intensity_vel * dt;
        fade.out.glow += fade.out.glow_vel * dt;
        if (fade.out.intensity <= 0.0f)
            fade.out.intensity = 0.0f;
        if (fade.out.glow <= 0.0f)
            fade.out.glow = 0.0f;
        if (fade.out.intensity == 0.0f && fade.out.glow == 0.0f) {
            deactivate(-1.0f);
        }
    }
}

void zLaserBeam::get_fade(F32& intensity, F32& glow)
{
    switch (fade_state) {
    case FADE_IN:
        fade_value value;
        fade_in_curve[asset->fade_in_type].eval_linear(fade.in.age, (F32*)&value);
        intensity = value.intensity;
        glow = value.glow;
        break;
    case FADE_OUT:
        intensity = fade.out.intensity;
        glow = fade.out.glow;
        break;
    default:
        intensity = 1.0f;
        glow = 1.0f;
    }
}

void zLaserBeam::refresh_color()
{
    F32 intensity, glow;
    get_color_anim(intensity, glow);
    F32 fade_intensity, fade_glow;
    get_fade(fade_intensity, fade_glow);
    intensity *= fade_intensity;
    glow *= fade_glow;
    S32 r = intensity * asset->beam.color.r + 0.5f;
    S32 g = intensity * asset->beam.color.g + 0.5f;
    S32 b = intensity * asset->beam.color.b + 0.5f;
    S32 a = glow * asset->beam.color.a + 0.5f;
    beam_color.r = r <= 255 ? r : 255;
    beam_color.g = g <= 255 ? g : 255;
    beam_color.b = b <= 255 ? b : 255;
    beam_color.a = a <= 255 ? a : 255;
}

void zLaserBeam::update_ribbon()
{
    if (!ribbon) return;
    xVec3 norm = { 0.0f, 1.0f, 0.0f };

    if (motion[0].dist < motion[0].end_dist)
        ribbon_flags = 1;
    else if (!(ribbon_flags & prev_ribbon_flags & 1)) {
        xVec3 safety = { 0.0f, 1.0f, 0.0f };
        xVec3 tan = norm.cross(motion[0].heading);
        tan.safe_normalize(safety);

        if ((motion[0].flags & 1) && (prev_ribbon_flags & 1)) {
            ribbon->insert(motion[0].end, tan, asset->ribbon.scale, 1.0f, ribbon_flags);
        }
        if (!(ribbon_flags & 1) && (all_motion[0].flags & 1) && !ribbon->empty()) {
            xFXRibbon::joint_data& joint = *ribbon->begin();
            joint.loc = motion[0].end;
        } else {
            ribbon->insert(motion[0].end, tan, asset->ribbon.scale, 1.0f, ribbon_flags);
        }

        prev_ribbon_flags = ribbon_flags;
        ribbon_flags = 0;
    } else {
        prev_ribbon_flags = ribbon_flags;
        ribbon_flags = 0;
    }

    for (size_t i = 1; i < subdiv; i++) {
        if (ribbon_flags & prev_ribbon_flags & 1) {
            prev_ribbon_flags = ribbon_flags;
            ribbon_flags = 0;
        }
        else if (motion[i].dist < motion[i].end_dist)
            ribbon_flags = 1;
        else {
            xVec3 tan = norm.cross(motion[i].heading).normal();
            ribbon->insert(motion[i].end, tan, asset->ribbon.scale, 1.0f, ribbon_flags);
            prev_ribbon_flags = ribbon_flags;
            ribbon_flags = 0;
        }
    }
}

namespace {

struct cb_beam_hits_ent
{
    xRay3* ray;
    xCollis* coll;
    U32 owner_id;
    U8 chkby;

    cb_beam_hits_ent(xRay3& ray, xCollis& coll, U32 owner_id, U8 chkby) : ray(&ray), coll(&coll), owner_id(owner_id), chkby(chkby) {}

    bool operator()(xEnt& ent)
    {
        if (ent.id == owner_id) return true;
        if (!(ent.chkby & chkby)) return true;
        if (!(ent.collType & k_XENT_COLLTYPE_NPC)) return true;

        xCollis temp_coll;
        temp_coll.flags = coll->flags;
        xRayHitsBound(ray, &ent.bound, &temp_coll);
        if (!(temp_coll.flags & k_HIT_IT)) return true;
        if (temp_coll.dist > coll->dist) return true;

        if (ent.collLev == k_XENT_COLLLEV_MODEL) {
            xRayHitsModel(ray, ent.model, &temp_coll);
            if (!(temp_coll.flags & k_HIT_IT)) return true;
            if (temp_coll.dist > coll->dist) return true;
        }

        xMemoryCopyUpA32(coll, &temp_coll, sizeof(xCollis));
        coll->optr = &ent;
        ray->max_t = coll->dist;

        return true;
    }
};

} // namespace

void zLaserBeam::store_motion(motion_data& m)
{
    m.start = get_start_loc();
    m.end = path.loc;
    m.heading = path.heading;

    xVec3 offset = m.end - m.start;
    F32 dist2 = offset.length2();
    if (xfeq0(dist2)) {
        m.end_dist = 0.0f;
        m.dir.assign(0.0f, 1.0f, 0.0f);
    } else {
        m.end_dist = xsqrt(dist2);
        m.dir = offset * (1.0f / m.end_dist);
    }
    m.dist = m.end_dist;
}

void zLaserBeam::collide(motion_data& m)
{
    xRay3 ray;
    ray.origin = m.start;
    ray.dir = m.dir;
    ray.min_t = 0.0f;
    ray.max_t = m.dist;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

    xCollis coll = { 0 };
    coll.dist = HUGE;
    coll.flags = k_HIT_CALC_DIST;

    xBound bound;
    bound.type = k_XBOUNDTYPE_BOX;
    xBoxFromRay(bound.box.box, ray);
    xVec3Add(&bound.box.center, &bound.box.box.lower, &bound.box.box.upper); xVec3SMul(&bound.box.center, &bound.box.center, 0.5f);
    xQuickCullForRay(&bound.qcd, &ray);

    if ((asset->flags & asset_type::FLAG_COLLIDE_PLAYER) || asset->damage.player > 0.0f) {
        if (xQuickCullIsects(&bound.qcd, &ZPLAYER->bound.qcd)) {
            xRayHitsBound(&ray, &ZPLAYER->bound, &coll);
            if (coll.flags & k_HIT_IT) {
                coll.optr = ZPLAYER;
                ray.max_t = coll.dist;
            }

            if (ZPLAYER->numExtraSpheres > 0) {
                xCollis temp_coll = { 0 };
                temp_coll.flags = coll.flags;
                xBound secondBound;
                xBoundFromSphere(secondBound, ZPLAYER->extraSpheres[0]);
                xRayHitsBound(&ray, &secondBound, &temp_coll);
                if ((temp_coll.flags & k_HIT_IT) && (!(coll.flags & k_HIT_IT) || temp_coll.dist < coll.dist)) {
                    coll.flags |= k_HIT_IT;
                    coll.optr = ZPLAYER;
#if !IN_JUL19
                    coll.dist = temp_coll.dist;
#endif
                    ray.max_t = temp_coll.dist;
                }
            }
        }
    }

    U8 chkby = 0;
    if ((asset->flags & asset_type::FLAG_COLLIDE_NPC) || asset->damage.npc > 0.0f) {
        chkby |= k_XENT_COLLTYPE_NPC;
    }
    if (asset->flags & asset_type::FLAG_COLLIDE_OTHER)
        chkby |= k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN;
    if (asset->damage.other > 0.0f) {
        chkby |= k_XENT_COLLTYPE_DYN;
    }

    if (chkby) {
        cb_beam_hits_ent cb(ray, coll, asset->attach_to, chkby);

        if (chkby & (k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN)) {
            xGridCheckBound(colls_grid, bound, bound.qcd, cb);
            xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
        }
        if (chkby & k_XENT_COLLTYPE_NPC) {
            xGridCheckBound(npcs_grid, bound, bound.qcd, cb);
        }
    }

    if (asset->flags & asset_type::FLAG_COLLIDE_ENV) {
        xCollis temp_coll;
        temp_coll.flags = coll.flags;
        xRayHitsEnv(&ray, globals.sceneCur->env, &temp_coll);
        if (temp_coll.dist < coll.dist) {
            xMemoryCopyUpA32(&coll, &temp_coll, sizeof(xCollis));
            coll.optr = NULL;
        }
    }

    if (coll.flags & k_HIT_IT) {
#if IN_JUL19
        m.dist = coll.dist;
        m.end = m.start + m.dir * m.dist;
#endif
        apply_damage(m, (xEnt*)coll.optr);
    }
}

void zLaserBeam::apply_damage(const motion_data& m, xEnt* ent)
{
    xVec3 knockback_vel = m.dir;
    knockback_vel.y = 0.0f;
    knockback_vel.safe_normalize(xVec3::m_Null);
    xVec3SMul(knockback_vel, knockback_vel, asset->knockback);

    if (!ent) {
        return;
    }

    if (ent->baseType == eBaseTypePlayer) {
        if (asset->damage.player > 0.0f) {
            if (asset->flags & asset_type::FLAG_PERP_DAMAGE) {
                xVec3 knockback_perp;
                knockback_perp.x = knockback_vel.z;
                knockback_perp.y = 0.0f;
                knockback_perp.z = -knockback_vel.x;

                if (!(asset->flags & asset_type::FLAG_DAMAGE_DIR_LEFT)) {
                    xVec3 perpDisp;
                    xVec3Sub(&perpDisp, (xVec3*)&ent->model->Mat->pos, &m.start);
                    F32 parallelComp = xVec3Dot(&m.dir, &perpDisp);
                    xVec3AddScaled(&perpDisp, &m.dir, -parallelComp);
                    if (xVec3Dot(&perpDisp, &knockback_perp) < 0.0f || (asset->flags & asset_type::FLAG_DAMAGE_DIR_RIGHT)) {
                        xVec3Inv(&knockback_perp, &knockback_perp);
                    }
                }

                zCombatDamageInfo params(this, asset->damage.player, zHS_LASERBEAM, zHT_GENERAL, knockback_perp, xVec3::m_Null, xVec3::m_Null);
                zCombatDamage(ent, params);
            } else {
                zCombatDamageInfo params(this, asset->damage.player, zHS_LASERBEAM, zHT_GENERAL, knockback_vel, xVec3::m_Null, xVec3::m_Null);
                zCombatDamage(ent, params);
            }
        }
    }
    else if (asset->damage.other > 0.0f) {
        zCombatDamageInfo params(this, asset->damage.other, zHS_LASERBEAM, zHT_GENERAL, knockback_vel, xVec3::m_Null, xVec3::m_Null);
        zCombatDamage(ent, params);
    }
}

void zLaserBeam::render_beam_card(const motion_data& beam, xColor color)
{
    const xMat4x3& cam_mat = globals.cam->mat;
    xVec3 right, perp;

    xVec3Sub(&perp, &cam_mat.pos, &beam.start);
    F32 dirComp = xVec3Dot(&perp, &beam.dir);
    xVec3AddScaled(&perp, &beam.dir, -dirComp);
    xVec3Cross(&right, &perp, &beam.dir);
    F32 right_mag2 = right.length2();
    if (xfeq0(right_mag2)) {
        right.assign(1.0f, 0.0f, 0.0f);
    } else {
        right *= 1.0f / xsqrt(right_mag2);
    }

    xVec3 half_right = right * (0.5f * asset->beam.thickness);

    if (vert_buffer == end_vert_buffer) {
        flush_vert_buffer();
    }

    set_beam_verts(vert_buffer, beam.start - half_right, beam.start + half_right, beam.end - half_right, beam.end + half_right, color, color);

    vert_buffer += 4;
}

void zLaserBeam::render()
{
    if (!beam_raster) return;

    bool bright = asset->beam.color.a != 0;
    if (bright != brightening) {
        flush_vert_buffer();
        xFXHighDynamicRangeBrighten(bright);
        brightening = bright;
    }

    if (current_raster != beam_raster) {
        flush_vert_buffer();
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)beam_raster);
        current_raster = beam_raster;
    }

    if (subdiv) {
        for (size_t i = 0, end = subdiv; i < end; i++) {
            break;
        }
    }

    F32 isubdiv = 1.0f / subdiv;
    xColor color = { beam_color.r * isubdiv + 0.5f, beam_color.g * isubdiv + 0.5f, beam_color.b * isubdiv + 0.5f,
                     beam_color.a };

    for (size_t i = 0; i < subdiv; i++) {
        render_beam_card(all_motion[i], color);
    }
}

void zLaserBeam::dispatch(xBase*, U32 event, const F32* argf, xBase*, U32)
{
    switch (event) {
    case eEventReset:
        reset();
        break;
    case eEventOn:
        activate(argf[0]);
        break;
    case eEventOff:
        deactivate(argf[0]);
    }
}

void zLaserBeam::cb_dispatch(xBase* from, xBase* to, U32 event, const F32* argf, xBase* argw, U32 argwi)
{
    zLaserBeam& e = *(zLaserBeam*)to;
    e.dispatch(from, event, argf, argw, argwi);
}
