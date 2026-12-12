#include "xCommon.h"
#include "zFrozoneIce.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xFX.h"
#include "xIM.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xutil.h"
#if IN_JUL19
#include "zCineFX.h"
#endif
#include "zCineFXShared.h"
#include "zCutsceneMgr.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zRenderState.h"
#include "zScene.h"

#if IN_JUL19
enum { MAX_SPIKES = 64 };
#else
enum { MAX_SPIKES = 128 };
#endif

namespace {

struct frobridge_spike
{
    xMat4x3 mat;
    F32 lower_scale;
    xColor upper_color;
    xColor lower_color;
    F32 path_dist;
    S32 animating;
    F32 age;
    F32 age_rate;
    F32 scale_down;
    F32 scale_out;
    F32 emit_rate;
    F32 emit_volume_scale;
    F32 emitted;
};

struct frobridge_spike_anim
{
    F32 alpha;
    F32 glow;
    F32 scale_xz;
    F32 scale_y;
    F32 emit_rate;
};

struct frobridge_spike_curve_node
{
    F32 t;
    frobridge_spike_anim anim;
};

struct frobridge_spike_ref
{
    S32 sort_value;
    frobridge_spike* spike;
};

struct spawn_particle
{
    xVec3 loc;
    F32 width;
    F32 age;
    F32 age_rate;
    xColor color;
    F32 height;
};

struct decay_particle
{
    F32 x;
    F32 z;
    F32 y0;
    F32 y1;
    F32 age;
    F32 age_rate;
    xColor color;
    F32 width;
};

struct frozone_data
{
#if !IN_JUL19
    bool was_active;
#endif
    bool active;
#if !IN_JUL19
    bool gap;
    bool force_gap;
#endif
    xVec3 lead_loc;
    xVec3 foot_loc;
    xVec3 last_lead_loc;
    xVec3 last_foot_loc;
    frobridge_spike spikes[MAX_SPIKES];
    S32 spikes_size;
    F32 spikes_emitted;
    xResponseCurve spike_curve[2];
    struct
    {
        F32 y0;
        F32 y1;
        F32 v;
        F32 a;
        F32 t;
        F32 tend;
        F32 trestart;
    } parabola;
    RwRaster* spike_raster;
    S32 spawn_system_id;
    S32 decay_system_id;
#if !IN_JUL19
    xIMLockContext lock;
#endif
};

namespace tweak {

xTWEAKABLE F32 lead_time = 0.3f;
#if IN_JUL19
xTWEAKABLE F32 spike_emit = 1.5f;
xTWEAKABLE F32 spike_width = 1.0f;
xTWEAKABLE F32 path_width = 2.5f;
#else
xTWEAKABLE F32 spike_emit = 2.5f;
xTWEAKABLE F32 spike_width = 0.8f;
xTWEAKABLE F32 path_width = 1.0f;
#endif
xTWEAKABLE F32 parabola_dist_min = 12.0f;
xTWEAKABLE F32 parabola_dist_max = 15.0f;
xTWEAKABLE F32 parabola_height_min = 2.0f;
#if IN_JUL19
xTWEAKABLE F32 parabola_height_max = 5.0f;
#else
xTWEAKABLE F32 parabola_height_max = 6.0f;
#endif
xTWEAKABLE F32 min_height = 0.75f;
xTWEAKABLE F32 rand_height = 0.2f;

namespace spike {

xTWEAKABLE bool anim_linear = true;
xTWEAKABLE bool anim_scurve = true;
xTWEAKABLE U32 texture = HASH_ice_crystals;
xTWEAKABLE S32 alpha_discard = 30;
xTWEAKABLE F32 rand_tilt = 0.02f;
xTWEAKABLE F32 rand_width = 0.5f;
xTWEAKABLE F32 rand_offset_y = 0.0f;
xTWEAKABLE F32 rand_offset_z = 0.0f;
xTWEAKABLE S32 rand_blue = 40;
xTWEAKABLE F32 test_lower_scale = 0.5f;
#if IN_JUL19
xTWEAKABLE xColor lower_color = { 0x64, 0x64, 0xFF, 0xFF };
#else
xTWEAKABLE xColor lower_color = { 0x78, 0x78, 0xFF, 0xFF };
#endif
xTWEAKABLE F32 pillar_width = 0.0f;
#if IN_JUL19
xTWEAKABLE F32 spawn_time = 0.3f;
#else
xTWEAKABLE F32 spawn_time = 0.4f;
#endif
xTWEAKABLE F32 decay_time = 0.5f;
xTWEAKABLE F32 decay_dist = 7.0f;
#if IN_JUL19
xTWEAKABLE F32 max_dist = 25.0f;
#else
xTWEAKABLE F32 max_dist = 35.0f;
#endif

} // namespace spike

namespace spawn {

xTWEAKABLE U32 texture = HASH_waterfall_water_sprite;
#if IN_JUL19
xTWEAKABLE F32 fade_in_time = 0.2f;
#else
xTWEAKABLE F32 fade_in_time = 0.3f;
#endif
xTWEAKABLE F32 fade_out_time = 0.5f;
#if IN_JUL19
xTWEAKABLE F32 emit_rate = 30.0f;
xTWEAKABLE F32 life_min = 0.2f;
xTWEAKABLE F32 life_max = 0.3f;
xTWEAKABLE F32 intensity_min = 0.8f;
#else
xTWEAKABLE F32 emit_rate = 100.0f;
xTWEAKABLE F32 life_min = 0.3f;
xTWEAKABLE F32 life_max = 0.5f;
xTWEAKABLE F32 intensity_min = 0.9f;
#endif
xTWEAKABLE F32 intensity_max = 1.0f;
#if IN_JUL19
xTWEAKABLE F32 width_min = 1.5f;
xTWEAKABLE F32 width_max = 2.0f;
#else
xTWEAKABLE F32 width_min = 0.9f;
xTWEAKABLE F32 width_max = 1.1f;
#endif
xTWEAKABLE F32 color_red = 0.0f;
#if IN_JUL19
xTWEAKABLE F32 color_green = 0.0f;
#else
xTWEAKABLE F32 color_green = 0.1f;
#endif
xTWEAKABLE F32 color_blue = 1.0f;
#if IN_JUL19
xTWEAKABLE F32 color_alpha = 0.8f;
xTWEAKABLE F32 add_color_red = 0.2f;
xTWEAKABLE F32 add_color_green = 0.2f;
#else
xTWEAKABLE F32 color_alpha = 0.6f;
xTWEAKABLE F32 add_color_red = 0.0f;
xTWEAKABLE F32 add_color_green = 0.1f;
#endif
xTWEAKABLE F32 add_color_blue = 0.0f;

} // namespace spawn

namespace decay {

xTWEAKABLE U32 texture = HASH_waterfall_water_sprite;
xTWEAKABLE F32 fade_in_time = 0.2f;
xTWEAKABLE F32 fade_out_time = 0.4f;
xTWEAKABLE F32 emit_rate = 50.0f;
xTWEAKABLE F32 life_min = 0.3f;
xTWEAKABLE F32 life_max = 0.4f;
xTWEAKABLE F32 intensity_min = 0.8f;
xTWEAKABLE F32 intensity_max = 1.0f;
xTWEAKABLE F32 width_min = 0.4f;
xTWEAKABLE F32 width_max = 0.5f;
xTWEAKABLE F32 start_height = 1.0f;
xTWEAKABLE F32 gravity_top = 10.0f;
xTWEAKABLE F32 gravity_bottom = 30.0f;
xTWEAKABLE F32 color_red = 1.0f;
xTWEAKABLE F32 color_green = 1.0f;
xTWEAKABLE F32 color_blue = 1.0f;
xTWEAKABLE F32 color_alpha = 0.8f;
xTWEAKABLE F32 add_color_red = 0.2f;
xTWEAKABLE F32 add_color_green = 0.2f;
xTWEAKABLE F32 add_color_blue = 0.0f;

} // namespace decay

namespace record {

xTWEAKABLE bool active = false;

} // namespace record

void add_tweaks()
{
}

} // namespace tweak

frozone_data* frodata;

const frobridge_spike_curve_node spike_appear_curve[] = {
#if IN_JUL19
    { 0.0f, { 0.0f, 0.0f, 0.7f, 0.7f, 1.0f } },
    { 0.1f, { 0.0f, 1.6f, 0.73f, 0.73f, 1.0f } },
    { 0.4f, { 1.0f, 1.3f, 0.82f, 0.82f, 0.0f } },
#else
    { 0.0f, { 0.0f, 0.0f, 0.1f, 0.77f, 1.0f } },
    { 0.4f, { 0.0f, 0.4f, 0.53f, 0.73f, 0.0f } },
    { 0.6f, { 0.6f, 0.6f, 0.72f, 0.82f, 0.0f } },
#endif
    { 1.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f } },
};

const frobridge_spike_curve_node spike_disappear_curve[] = {
    { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
    { 0.5f, { 0.5f, 0.5f, 1.0f, 1.0f, 1.0f } },
    { 1.0f, { 0.0f, 0.0f, 1.0f, 1.0f, 0.0f } },
};

RwRaster* load_raster(U32 id)
{
    if (!id)
        return NULL;

    RwTexture* texture = (RwTexture*)xSTFindAsset(id);
    return !texture ? NULL : RwTextureGetRaster(texture);
}

S32 create_particle_system(S32 old_system_id, U32 texture, U32 src_blend, U32 dst_blend, S32 stride,
                           xParticleBatchUpdateCallback update)
{
    xParticleBatchSystem system;
    system.pool_type = PGT_POS_COLOR_SIZE;
    system.rs.texture = !texture ? NULL : (RwTexture*)xSTFindAsset(texture);
    system.rs.src_blend = src_blend;
    system.rs.dst_blend = dst_blend;
    system.rs.flags = ptank_pool::FLAG_ORDERED;
    system.order_group = 'HOBO';
    system.order_index = 7;
    system.stride = stride;
    system.update = update;
    system.context = NULL;

    if (old_system_id == -1)
        return xPARTICLEBATCHADDSYSTEM(system);

    xParticleBatchReplaceSystem(old_system_id, system);
    return old_system_id;
}

S32 update_spawn_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);
S32 update_decay_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);

void load_assets()
{
    frodata->spike_raster = load_raster(tweak::spike::texture);
    frodata->spawn_system_id = create_particle_system(frodata->spawn_system_id, tweak::spawn::texture,
                                                      rwBLENDSRCALPHA, rwBLENDONE, sizeof(spawn_particle),
                                                      update_spawn_particles);
    frodata->decay_system_id = create_particle_system(frodata->decay_system_id, tweak::decay::texture,
                                                      rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, sizeof(decay_particle),
                                                      update_decay_particles);
}

frobridge_spike* alloc_spike()
{
    frobridge_spike* spike = &frodata->spikes[frodata->spikes_size];
    frodata->spikes_size++;
    return spike;
}

void free_spike(frobridge_spike* spike)
{
    frodata->spikes_size--;
    frobridge_spike* tail_spike = &frodata->spikes[frodata->spikes_size];
    if (spike != tail_spike)
        *spike = *tail_spike;
}

S32 reserve_spikes(S32 amount)
{
    S32 spikes_left = MAX_SPIKES - frodata->spikes_size;
    if (spikes_left >= amount)
        return amount;

    if (amount >= MAX_SPIKES) {
        frodata->spikes_size = 0;
        return MAX_SPIKES;
    }

    frobridge_spike* spikes = frodata->spikes;

    for (; spikes_left < amount; spikes_left++) {
        S32 eldest = 0;
        F32 eldest_age = spikes[eldest].age;

        for (S32 i = 1, endi = frodata->spikes_size; i < endi; i++)
            if (eldest_age < spikes[i].age) {
                eldest = i;
                eldest_age = spikes[i].age;
            }

        free_spike(&spikes[eldest]);
    }

    return amount;
}

void create_parabola(F32& v, F32& a, F32 y0, F32 y1, F32 t)
{
    v = -2.0f / t * (y0 + xsqrt(y0 * y1));
    a = 0.5f * v * v / y0;
}

F32 evaluate_parabola(F32 y0, F32 v, F32 a, F32 t)
{
    return y0 + (0.5f * a * t * t + v * t);
}

void reset_parabola_height()
{
    F32 y1 = tweak::parabola_height_min + (1.0f / 4294967296.0f) *
                                              (tweak::parabola_height_max - tweak::parabola_height_min) *
                                              xrand_RandomInt32();

    frodata->parabola.y1 = y1;
    frodata->parabola.t = 0.0f;
    frodata->parabola.tend = 0.0f;
    frodata->parabola.trestart = tweak::spike::pillar_width;
}

F32 get_parabola_height()
{
    if (frodata->parabola.t >= frodata->parabola.trestart) {
        F32 t = tweak::parabola_dist_min +
                (1.0f / 4294967296.0f) * (tweak::parabola_dist_max - tweak::parabola_dist_min) * xrand_RandomInt32();
        F32 y1 = tweak::parabola_height_min + (1.0f / 4294967296.0f) *
                                                  (tweak::parabola_height_max - tweak::parabola_height_min) *
                                                  xrand_RandomInt32();
        frodata->parabola.y0 = frodata->parabola.y1;
        frodata->parabola.y1 = y1;
        create_parabola(frodata->parabola.v, frodata->parabola.a, frodata->parabola.y0, y1, t);
        frodata->parabola.t -= frodata->parabola.trestart;
        frodata->parabola.tend = t;
        frodata->parabola.trestart = t + tweak::spike::pillar_width;
    }

    if (frodata->parabola.t >= frodata->parabola.tend)
        return frodata->parabola.y1;

    return evaluate_parabola(frodata->parabola.y0, frodata->parabola.v, frodata->parabola.a, frodata->parabola.t);
}

inline void refresh_spike(frobridge_spike& spike)
{
    const xResponseCurve& curve = frodata->spike_curve[spike.animating];
    F32 t = spike.age * spike.age_rate;
    if (t >= 1.0f) {
        t = 1.0f;
        spike.animating = -1;
    }

    frobridge_spike_anim value;
    if (tweak::spike::anim_scurve)
        t = xSCurve(t);

    if (tweak::spike::anim_linear)
        curve.eval_linear(t, (F32*)&value);
    else
        curve.eval_smooth(t, (F32*)&value);

    spike.upper_color.a = spike.lower_color.a = 255.9f * value.alpha;
    spike.scale_down = 1.0f - 2.0f * value.scale_y;
    spike.scale_out = value.scale_xz;
    spike.emit_rate = value.emit_rate;
}

void emit_spikes(const xVec3& A, const xVec3& B, F32 dt)
{
    F32 width = tweak::spike_width;
    F32 rand_offset_x = (1.0f / 4294967296.0f) * tweak::path_width;
    F32 ABx = B.x - A.x, ABy = B.y - A.y, ABz = B.z - A.z;
    F32 ABmag = xsqrt(xsqr(ABx) + xsqr(ABy) + xsqr(ABz));
    const F32 old_emitted = frodata->spikes_emitted;
    frodata->spikes_emitted += ABmag * tweak::spike_emit;

    S32 emit = frodata->spikes_emitted;
    if (emit == 0)
        return;

    frodata->spikes_emitted -= emit;
    emit = reserve_spikes(emit);

    F32 ABrmag = 1.0f / ABmag, xdir = ABx * ABrmag, ydir = ABy * ABrmag, zdir = ABz * ABrmag;

    xMat3x3 path_mat, path_imat;
    xVec3 path_at = { xdir, 0.0f, zdir };
    xMat3x3LookVec3(path_mat, path_at);
    xMat3x3Transpose(&path_imat, &path_mat);

    F32 iemit = 1.0f / emit;
    F32 dage = dt * iemit;
    F32 age = dage * (emit - (1.0f - old_emitted));
    F32 emit_dist = 1.0f / tweak::spike_emit;
    F32 start_dist = emit_dist * (1.0f - old_emitted);
    frodata->parabola.t += start_dist;
    F32 x = A.x + start_dist * xdir, y = A.y + start_dist * ydir, z = A.z + start_dist * zdir;
    F32 dx = emit_dist * xdir, dy = emit_dist * ydir, dz = emit_dist * zdir;

    while (emit > 0) {
        frobridge_spike* spike = alloc_spike();

        F32 parabola_height = get_parabola_height();
        F32 yscale = tweak::min_height + parabola_height +
                     (1.0f / 4294967296.0f) * tweak::rand_height * xrand_RandomInt32();
        F32 xscale = 1.0f + (1.0f / 4294967296.0f) * tweak::spike::rand_width * xrand_RandomInt32();
        F32 zscale = 1.0f + (1.0f / 4294967296.0f) * tweak::spike::rand_width * xrand_RandomInt32();

#if IN_JUL19
        spike->emit_volume_scale = yscale * xscale * zscale;
#else
        spike->emit_volume_scale = yscale * (width * xscale) * (width * zscale);
#endif

        xMat3x3 pre_scale_mat;
        xMat3x3ScaleC(&pre_scale_mat, width, yscale, width);

        F32 yaw = (1.0f / 4294967296.0f) * (2.0f * M_PI) * xrand_RandomInt32() - M_PI;
        F32 pitch = (1.0f / 4294967296.0f) * (M_PI * tweak::spike::rand_tilt) * xrand_RandomInt32() -
                    M_PI * (0.5f * tweak::spike::rand_tilt);
        F32 roll = (1.0f / 4294967296.0f) * (M_PI * tweak::spike::rand_tilt) * xrand_RandomInt32() -
                   M_PI * (0.5f * tweak::spike::rand_tilt);
        xMat3x3 rot_mat;
        xMat3x3Euler(&rot_mat, yaw, pitch, roll);

        xMat3x3 post_scale_mat;
        post_scale_mat.right.assign(xscale, 0.0f, 0.0f);
        post_scale_mat.up.assign(0.0f, 1.0f, 0.0f);
        post_scale_mat.at.assign(0.0f, 0.0f, zscale);

        xMat3x3 temp_mat;
        xMat3x3Mul(&temp_mat, &pre_scale_mat, &rot_mat);
        xMat3x3Mul(&spike->mat, &temp_mat, &path_imat);
        xMat3x3Mul(&temp_mat, &spike->mat, &post_scale_mat);
        xMat3x3Mul(&spike->mat, &temp_mat, &path_mat);

        xVec3 offset = {
            rand_offset_x * xrand_RandomInt32() - 0.5f * rand_offset_x,
            (1.0f / 4294967296.0f) * tweak::spike::rand_offset_y * xrand_RandomInt32() -
                0.5f * tweak::spike::rand_offset_y,
            (1.0f / 4294967296.0f) * tweak::spike::rand_offset_z * xrand_RandomInt32() -
                0.5f * tweak::spike::rand_offset_z
        };
        xMat3x3RMulVec(&offset, &path_mat, &offset);

        spike->mat.pos.assign(x, y, z);
        spike->mat.pos -= spike->mat.up;
        spike->mat.pos += offset;

        spike->animating = 0;
        spike->age = (emit == 1) ? 0.0f : age;
        spike->lower_scale = tweak::spike::test_lower_scale;
        spike->age_rate = 1.0f / tweak::spike::spawn_time;
        spike->emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();

        S32 dblue = xrand_RandomInt32() % tweak::spike::rand_blue;
        S32 upper_red = 255 - dblue, upper_green = 255 - dblue;
        S32 lower_red = (tweak::spike::lower_color.r - dblue < 0) ? 0 : tweak::spike::lower_color.r - dblue;
        S32 lower_green = (tweak::spike::lower_color.g - dblue < 0) ? 0 : tweak::spike::lower_color.g - dblue;
#if IN_JUL19
        *(U32*)&spike->upper_color = (255 << 16) + (upper_green << 8) + upper_red;
        *(U32*)&spike->lower_color = (tweak::spike::lower_color.b << 16) + (lower_green << 8) + lower_red;
#else
        *(U32*)&spike->upper_color = (255 << 8) + (upper_green << 16) + (upper_red << 24);
        *(U32*)&spike->lower_color = (tweak::spike::lower_color.b << 8) + (lower_green << 16) + (lower_red << 24);
#endif

        refresh_spike(*spike);

        emit--; age -= dage; x += dx; y += dy; z += dz; frodata->parabola.t += emit_dist;
    }
}

void transform_spikes(xVec3* pos, xVec2* uv, U32* color, U32*, const frobridge_spike_ref* sspikes, S32 spikes_size)
{
    const frobridge_spike_ref* sspike;
    const frobridge_spike_ref* const end_sspike = sspikes + spikes_size;

    for (sspike = sspikes; sspike != end_sspike; sspike++) {
        const frobridge_spike& spike = *sspike->spike;
        const xMat4x3& mat = spike.mat;
        F32 tx = mat.pos.x + mat.up.x, ty = mat.pos.y + mat.up.y, tz = mat.pos.z + mat.up.z;
        F32 bscale = spike.scale_down;
        F32 bx = mat.pos.x + mat.up.x * bscale;
        F32 by = mat.pos.y + mat.up.y * bscale;
        F32 bz = mat.pos.z + mat.up.z * bscale;
        F32 lower_scale = spike.lower_scale;
        F32 oscale = spike.scale_out;
        F32 tox = mat.right.x * oscale, toy = mat.right.y * oscale, toz = mat.right.z * oscale;
        F32 box = lower_scale * tox, boy = lower_scale * toy, boz = lower_scale * toz;
        pos->x = tx - tox; pos->y = ty - toy; pos->z = tz - toz; pos++;
        pos->x = tx + tox; pos->y = ty + toy; pos->z = tz + toz; pos++;
        pos->x = bx - box; pos->y = by - boy; pos->z = bz - boz; pos++;
        *pos = pos[-2]; pos++;
        *pos = pos[-2]; pos++;
        pos->x = bx + box; pos->y = by + boy; pos->z = bz + boz; pos++;
        tox = mat.at.x * oscale; toy = mat.at.y * oscale; toz = mat.at.z * oscale;
        box = lower_scale * tox; boy = lower_scale * toy; boz = lower_scale * toz;

        pos->x = tx - tox; pos->y = ty - toy; pos->z = tz - toz; pos++;
        pos->x = tx + tox; pos->y = ty + toy; pos->z = tz + toz; pos++;
        pos->x = bx - box; pos->y = by - boy; pos->z = bz - boz; pos++;
        *pos = pos[-2]; pos++;
        *pos = pos[-2]; pos++;
        pos->x = bx + box; pos->y = by + boy; pos->z = bz + boz; pos++;

        U32 upper_color = *(U32*)&spike.upper_color;
        U32 lower_color = *(U32*)&spike.lower_color;
        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = lower_color; color++;
        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = lower_color; color++;
    }

    for (sspike = sspikes; sspike != end_sspike; sspike++) {
        uv->x = 0.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 1.0f; uv->y = 1.0f; uv++;
        uv->x = 0.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 1.0f; uv->y = 1.0f; uv++;
    }
}

void im_lock(xVec3*& pos, xVec2*& uv, U32*& color, U32*& glow_color, S32 verts_size)
{
#if IN_JUL19
    pos = (xVec3*)xMEMPUSHTEMP(verts_size * sizeof(xVec3));
    uv = (xVec2*)xMEMPUSHTEMP(verts_size * sizeof(xVec2));
    color = (U32*)xMEMPUSHTEMP(verts_size * sizeof(U32));
    glow_color = NULL;
#else
    xIMLock(frodata->lock, XIM_TRILIST, verts_size);
    glow_color = NULL;

    pos = frodata->lock.pos;
    uv = frodata->lock.uv;
    color = (U32*)frodata->lock.color;
#endif
}

#if IN_JUL19
// GUESSED NAMES: args
void im_unlock(xVec3* pos, xVec2* uv, U32* color, U32*, S32)
#else
void im_unlock(xVec3*, xVec2*, U32*, U32*, S32)
#endif
{
#if IN_JUL19
    xMEMPOPTEMP(color);
    xMEMPOPTEMP(uv);
    xMEMPOPTEMP(pos);
#else
    xIMUnlock(frodata->lock);
#endif
}

#if IN_JUL19
// GUESSED NAMES: args, locals
void im_render(xVec3* pos, xVec2* uv, U32* color, U32*, S32 verts_size)
#else
void im_render(xVec3*, xVec2*, U32*, U32*, S32)
#endif
{
#if IN_JUL19
    RwIm3DVertex* verts = (RwIm3DVertex*)xMEMPUSHTEMP(verts_size * sizeof(RwIm3DVertex));
    RwIm3DVertex* vert = verts;
    RwIm3DVertex* end_vert = verts + verts_size;

    for (; vert != end_vert; vert++) {
        RwIm3DVertexSetPos(vert, pos->x, pos->y, pos->z);
        pos++;
        RwIm3DVertexSetU(vert, uv->x);
        RwIm3DVertexSetV(vert, uv->y);
        uv++;
        xColor c = *(xColor*)color;
        color++;
        RwIm3DVertexSetRGBA(vert, c.r, c.g, c.b, c.a);
    }

    RwIm3DTransform(verts, verts_size, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
    RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
    RwIm3DEnd();

    xMEMPOPTEMP(verts);
#else
    xRenderStateSetAlphaDiscard(tweak::spike::alpha_discard);
    xIMRender(frodata->lock, NULL);
    xRenderStateResetAlphaDiscard();
#endif
}

void render_spikes()
{
    S32 spikes_size = frodata->spikes_size;
    if (spikes_size <= 0)
        return;

    frobridge_spike* unsorted_spikes = frodata->spikes;
    frobridge_spike_ref* sspikes =
        (frobridge_spike_ref*)xMEMPUSHTEMP(spikes_size * sizeof(frobridge_spike_ref));
    frobridge_spike_ref* sspike;

    const xMat4x3& cam_mat = *(xMat4x3*)RwFrameGetMatrix(RwCameraGetFrame(RwCameraGetCurrentCamera()));
    F32 ax = cam_mat.at.x, ay = cam_mat.at.y, az = cam_mat.at.z;
    F32 cam_dist = cam_mat.pos.dot(cam_mat.at);
    sspike = sspikes;

    for (S32 i = 0; i < spikes_size; i++) {
        sspike->spike = &unsorted_spikes[i];
        const xVec3& center = unsorted_spikes[i].mat.pos;
        F32 depth = center.x * ax + center.y * ay + center.z * az - cam_dist;
        if (depth < -10.0f)
            continue;

        S32 sort_value = 1024.0f * depth;
        sspike->sort_value = 1024 - (S32)(1024.0f * depth);
        sspike++;
    }

    spikes_size = sspike - sspikes;

    if (spikes_size > 0) {
        quicksort_int(sspikes, spikes_size, sizeof(frobridge_spike_ref), 0);

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frodata->spike_raster);

        S32 verts_size = spikes_size * 12;

        xVec3* pos;
        xVec2* uv;
        U32* color;
        U32* glow_color;

        im_lock(pos, uv, color, glow_color, verts_size);
        transform_spikes(pos, uv, color, glow_color, sspikes, spikes_size);
        im_render(pos, uv, color, glow_color, verts_size);
        im_unlock(pos, uv, color, glow_color, verts_size);
    }

    xMEMPOPTEMP(sspikes);
}

S32 update_spawn_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
{
    ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)apool;

    spawn_particle *p = (spawn_particle*)mem, *end = p + count;
    while (p != end) {
        p->age += dt;

        F32 t1 = p->age * p->age_rate;
        if (t1 >= 1.0f) {
            end--;
            *p = *end;
            continue;
        }

        F32 width = p->width;
        p->width = xabs(p->width);

        xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->width) {
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            F32 alpha;
            if (t1 < tweak::spawn::fade_in_time)
                alpha = t1 * (1.0f / tweak::spawn::fade_in_time);
            else if (t1 > 1.0f - tweak::spawn::fade_out_time)
                alpha = (1.0f - t1) * (1.0f / tweak::spawn::fade_out_time);
            else
                alpha = 1.0f;

#if IN_JUL19
            *(U32*)pool.color = (*(U32*)&p->color & 0xFFFFFF) | ((U32)(p->color.a * alpha) << 24);
#else
            *(U32*)pool.color = (*(U32*)&p->color & 0xFFFFFF00) | (U32)(p->color.a * alpha);
#endif
            *pool.pos = p->loc;
            pool.size->assign(width, p->height);
        }

        p->width = width;
        ++p;
    }

    return end - (spawn_particle*)mem;
}

void emit_spawn_particles(frobridge_spike& spike, F32 dt)
{
    F32 rate = tweak::spawn::emit_rate * spike.emit_rate * spike.emit_volume_scale;
    spike.emitted += rate * dt;
    S32 emit = spike.emitted;
    if (emit <= 0)
        return;

    spike.emitted -= emit;

    F32 life_min = tweak::spawn::life_min;
    F32 life_range = (1.0f / 4294967296.0f) * (tweak::spawn::life_max - life_min);
    F32 width_min = tweak::spawn::width_min;
    F32 width_range = (1.0f / 4294967296.0f) * (tweak::spawn::width_max - width_min);
    F32 intensity_min = tweak::spawn::intensity_min;
    F32 intensity_range = (1.0f / 4294967296.0f) * (tweak::spawn::intensity_max - intensity_min);
    F32 xzscale_max = spike.lower_scale;
    F32 xzscale_range = xzscale_max - 1.0f;
    F32 y_min = spike.scale_down;
    F32 y_range = 1.0f - y_min;
    F32 xz_min = -spike.scale_out;
    F32 xz_max = spike.scale_out;
    F32 xz_range = (1.0f / 4294967296.0f) * (xz_max - xz_min);

    F32 red_upper = tweak::spawn::color_red * spike.upper_color.r + 255.0f * tweak::spawn::add_color_red;
    F32 red_lower = tweak::spawn::color_red * spike.lower_color.r + 255.0f * tweak::spawn::add_color_red;
    if (red_upper > 255.9f)
        red_upper = 255.9f;
    if (red_lower > 255.9f)
        red_lower = 255.9f;
    F32 red_range = red_upper - red_lower;

    F32 green_upper = tweak::spawn::color_green * spike.upper_color.g + 255.0f * tweak::spawn::add_color_green;
    F32 green_lower = tweak::spawn::color_green * spike.lower_color.g + 255.0f * tweak::spawn::add_color_green;
    if (green_upper > 255.9f)
        green_upper = 255.9f;
    if (green_lower > 255.9f)
        green_lower = 255.9f;
    F32 green_range = green_upper - green_lower;

    F32 blue_upper = tweak::spawn::color_blue * spike.upper_color.b + 255.0f * tweak::spawn::add_color_blue;
    F32 blue_lower = tweak::spawn::color_blue * spike.lower_color.b + 255.0f * tweak::spawn::add_color_blue;
    if (blue_upper > 255.9f)
        blue_upper = 255.9f;
    if (blue_lower > 255.9f)
        blue_lower = 255.9f;
    F32 blue_range = blue_upper - blue_lower;

    S32 system_id = frodata->spawn_system_id;
    while (emit > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id, emit, &mem);
        if (!have)
            break;

        spawn_particle *p = (spawn_particle*)mem, *endp = p + have;
        for (; p != endp; ++p) {
            F32 life = life_min + life_range * xrand_RandomInt32();
            F32 size = width_min + width_range * xrand_RandomInt32();
            p->age = 0.0f;
            p->age_rate = 1.0f / life;

            U32 r = xrand_RandomInt32();
            p->width = (r & 0x8) ? -size : size;
            p->height = (r & 0x10) ? -size : size;

            F32 yrand = (1.0f / 4294967296.0f) * r;
            F32 xzscale = 1.0f + xzscale_range * yrand;
            p->loc.x = xzscale * (xz_min + xz_range * xrand_RandomInt32());
            p->loc.y = y_min + y_range * yrand;
            p->loc.z = xzscale * (xz_min + xz_range * xrand_RandomInt32());
            xMat4x3Toworld(&p->loc, &spike.mat, &p->loc);
            F32 red = red_lower + red_range * yrand;
            F32 green = green_lower + green_range * yrand;
            F32 blue = blue_lower + blue_range * yrand;
            F32 intensity = intensity_min + intensity_range * xrand_RandomInt32();
            p->color.r = red * intensity + 0.5f;
            p->color.g = green * intensity + 0.5f;
            p->color.b = blue * intensity + 0.5f;
            p->color.a = 255.0f * tweak::spawn::color_alpha + 0.5f;
        }

        emit -= have;
    }
}

void start_spike_decay(frobridge_spike& spike)
{
    spike.animating = 1;
    spike.age = 0.0f;
    spike.age_rate = 1.0f / tweak::spike::decay_time;
    spike.emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();
}

S32 update_decay_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
{
    ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)apool;
    F32 yaccel0 = -0.5f * tweak::decay::gravity_top;
    F32 yaccel1 = -0.5f * tweak::decay::gravity_bottom;

    decay_particle *p = (decay_particle*)mem, *end = p + count;
    while (p != end) {
        p->age += dt;

        F32 t1 = p->age * p->age_rate;
        if (t1 >= 1.0f) {
            end--;
            *p = *end;
            continue;
        }

        F32 age2 = xsqr(p->age);
        F32 y0 = p->y0 + yaccel0 * age2;
        F32 y1 = p->y1 + yaccel1 * age2;
        F32 height = y0 - y1;
        F32 size = MAX(height, xabs(p->width));

        xVec4 loc;
        loc.x = p->x;
        loc.y = 0.5f * (y0 + y1);
        loc.z = p->z;
        loc.w = size;

        xIF_SPHERE_VISIBLE(*(RwV3d*)&loc, loc.w) {
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            F32 alpha;
            if (t1 < tweak::decay::fade_in_time)
                alpha = t1 * (1.0f / tweak::decay::fade_in_time);
            else if (t1 > 1.0f - tweak::decay::fade_out_time)
                alpha = (1.0f - t1) * (1.0f / tweak::decay::fade_out_time);
            else
                alpha = 1.0f;

#if IN_JUL19
            *(U32*)pool.color = (*(U32*)&p->color & 0xFFFFFF) | ((U32)(p->color.a * alpha) << 24);
#else
            *(U32*)pool.color = (*(U32*)&p->color & 0xFFFFFF00) | (U32)(p->color.a * alpha);
#endif
            *pool.pos = *(xVec3*)&loc;
            pool.size->assign(p->width, height);
        }

        ++p;
    }

    return end - (decay_particle*)mem;
}

void emit_decay_particles(frobridge_spike& spike, F32 dt)
{
    F32 rate = tweak::decay::emit_rate * spike.emit_rate * spike.emit_volume_scale;
    spike.emitted += rate * dt;
    S32 emit = spike.emitted;
    if (emit <= 0)
        return;

    spike.emitted -= emit;

    F32 life_min = tweak::decay::life_min;
    F32 life_range = (1.0f / 4294967296.0f) * (tweak::decay::life_max - life_min);
    F32 width_min = tweak::decay::width_min;
    F32 width_range = (1.0f / 4294967296.0f) * (tweak::decay::width_max - width_min);
    F32 intensity_min = tweak::decay::intensity_min;
    F32 intensity_range = (1.0f / 4294967296.0f) * (tweak::decay::intensity_max - intensity_min);
    F32 xzscale_max = spike.lower_scale;
    F32 xzscale_range = xzscale_max - 1.0f;
    F32 y_min = spike.scale_down;
    F32 y_range = 1.0f - y_min;
    F32 xz_min = -spike.scale_out;
    F32 xz_max = spike.scale_out;
    F32 xz_range = (1.0f / 4294967296.0f) * (xz_max - xz_min);

    F32 red_upper = tweak::decay::color_red * spike.upper_color.r + 255.0f * tweak::decay::add_color_red;
    F32 red_lower = tweak::decay::color_red * spike.lower_color.r + 255.0f * tweak::decay::add_color_red;
    if (red_upper > 255.9f)
        red_upper = 255.9f;
    if (red_lower > 255.9f)
        red_lower = 255.9f;
    F32 red_range = red_upper - red_lower;

    F32 green_upper = tweak::decay::color_green * spike.upper_color.g + 255.0f * tweak::decay::add_color_green;
    F32 green_lower = tweak::decay::color_green * spike.lower_color.g + 255.0f * tweak::decay::add_color_green;
    if (green_upper > 255.9f)
        green_upper = 255.9f;
    if (green_lower > 255.9f)
        green_lower = 255.9f;
    F32 green_range = green_upper - green_lower;

    F32 blue_upper = tweak::decay::color_blue * spike.upper_color.b + 255.0f * tweak::decay::add_color_blue;
    F32 blue_lower = tweak::decay::color_blue * spike.lower_color.b + 255.0f * tweak::decay::add_color_blue;
    if (blue_upper > 255.9f)
        blue_upper = 255.9f;
    if (blue_lower > 255.9f)
        blue_lower = 255.9f;
    F32 blue_range = blue_upper - blue_lower;

    S32 system_id = frodata->decay_system_id;
    while (emit > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id, emit, &mem);
        if (!have)
            break;

        decay_particle *p = (decay_particle*)mem, *endp = p + have;
        for (; p != endp; ++p) {
            F32 life = life_min + life_range * xrand_RandomInt32();
            p->width = width_min + width_range * xrand_RandomInt32();
            p->age = 0.0f;
            p->age_rate = 1.0f / life;

            U32 r = xrand_RandomInt32();
            if (r & 0x8)
                p->width = -p->width;

            F32 yrand = (1.0f / 4294967296.0f) * r;
            F32 xzscale = 1.0f + xzscale_range * yrand;
            xVec3 offset = {
                xzscale * (xz_min + xz_range * xrand_RandomInt32()),
                y_min + y_range * yrand,
                xzscale * (xz_min + xz_range * xrand_RandomInt32())
            };
            xMat4x3Toworld(&offset, &spike.mat, &offset);
            p->x = offset.x;
            p->z = offset.z;
            p->y0 = offset.y;
            p->y1 = offset.y - tweak::decay::start_height;
            F32 red = red_lower + red_range * yrand;
            F32 green = green_lower + green_range * yrand;
            F32 blue = blue_lower + blue_range * yrand;
            F32 intensity = intensity_min + intensity_range * xrand_RandomInt32();
            p->color.r = red * intensity + 0.5f;
            p->color.g = green * intensity + 0.5f;
            p->color.b = blue * intensity + 0.5f;
            p->color.a = 255.0f * tweak::decay::color_alpha + 0.5f;
        }

        emit -= have;
    }
}

inline void lerp(xVec3& v, const xVec3& a, const xVec3& b, F32 s)
{
    v.x = (1.0f - s) * a.x + s * b.x;
    v.y = (1.0f - s) * a.y + s * b.y;
    v.z = (1.0f - s) * a.z + s * b.z;
}

struct cb_compare_records
{
    S32 operator()(F32 time, const zFrozoneIceRecordEntry& e) const
    {
        F32 d;
        if (e.time < 0.0f) {
            d = time - (&e - 1)->time;
        } else {
            d = time - e.time;
        }

        if (d < 0.0f)
            return -1;
        if (d > 0.0f)
            return 1;
        return 0;
    }
};

} // namespace

void zFrozoneIceSceneEnter()
{
    bool enabled = globals.sceneCur->sceneID == IDTAG('O','M','0','1') ||
#if !IN_JUL19
                   globals.sceneCur->sceneID == IDTAG('O','M','0','3') ||
#endif
                   globals.sceneCur->sceneID == IDTAG('H','S','0','1');
    if (!enabled) {
        frodata = NULL;
        return;
    }

    frodata = new (eMemStaticType_0, 0) frozone_data;
    frodata->decay_system_id = -1;

    load_assets();

    frodata->spike_curve[0].reset(sizeof(frobridge_spike_anim) / sizeof(F32), spike_appear_curve,
                                  ARRAY_LENGTH(spike_appear_curve));
    frodata->spike_curve[1].reset(sizeof(frobridge_spike_anim) / sizeof(F32), spike_disappear_curve,
                                  ARRAY_LENGTH(spike_disappear_curve));

    tweak::add_tweaks();
}

void zFrozoneIceSceneExit()
{
}

void zFrozoneIceUpdate(F32 dt)
{
    if (!frodata || !frodata->active)
        return;

    F32 cx = frodata->foot_loc.x, cy = frodata->foot_loc.y, cz = frodata->foot_loc.z;
    F32 max_dist2 = xsqr(tweak::spike::max_dist);
    F32 decay_dist2 = xsqr(tweak::spike::decay_dist);
    frobridge_spike* spike = frodata->spikes;
    frobridge_spike* end_spike = spike + frodata->spikes_size;

    while (spike != end_spike) {
        spike->age += dt;

        F32 dx = spike->mat.pos.x - cx;
        F32 dy = spike->mat.pos.y - cy;
        F32 dz = spike->mat.pos.z - cz;
        F32 dist2 = xsqr(dx) + xsqr(dy) + xsqr(dz);
        if (dist2 > max_dist2) {
            free_spike(spike);
            end_spike--;
            continue;
        }

        if (spike->animating == -1) {
            if (dist2 >= decay_dist2) {
                start_spike_decay(*spike);
            } else {
                spike++;
                continue;
            }
        }

        S32 was_animating = spike->animating;
        refresh_spike(*spike);

        if (spike->animating == 0)
            emit_spawn_particles(*spike, dt);
        else if (spike->animating == 1)
            emit_decay_particles(*spike, dt);

        if (spike->animating == -1 && was_animating == 1) {
            free_spike(spike);
            end_spike--;
            continue;
        }

        spike++;
    }

#if IN_JUL19
    emit_spikes(frodata->last_lead_loc, frodata->lead_loc, dt);
#endif
}

void zFrozoneIceRender()
{
    if (!frodata || !frodata->active)
        return;

    zRenderState(SDRS_Frozone);

    render_spikes();
}

#if IN_JUL19
void zFrozoneIceBridgeStart()
#else
void zFrozoneIceBridgeStart(bool force_gap)
#endif
{
#if !IN_JUL19
    frodata->gap = false;
    frodata->force_gap = force_gap;
    if (frodata->active)
        return;
#endif

    frodata->active = true;
#if !IN_JUL19
    frodata->was_active = false;
#endif
    frodata->spikes_size = 0;
    frodata->spikes_emitted = 0.0f;
    reset_parabola_height();
}

#if IN_JUL19
void zFrozoneIceBridgeMove(const xVec3& lead_loc, const xVec3& foot_loc)
#else
void zFrozoneIceBridgeMove(const xVec3& lead_loc, const xVec3& foot_loc, bool gap)
#endif
{
#if !IN_JUL19
    if (!frodata->was_active) {
        frodata->was_active = true;
        frodata->last_lead_loc = lead_loc;
        frodata->last_foot_loc = foot_loc;
    } else {
#endif
        frodata->last_lead_loc = frodata->lead_loc;
        frodata->last_foot_loc = frodata->foot_loc;
#if !IN_JUL19
    }
#endif

    frodata->lead_loc = lead_loc;
    frodata->foot_loc = foot_loc;
#if !IN_JUL19
    frodata->gap = gap || frodata->force_gap;
    frodata->force_gap = false;

    if (!frodata->gap)
        emit_spikes(frodata->last_lead_loc, frodata->lead_loc, globals.update_dt);

    frodata->last_lead_loc = frodata->lead_loc;
    frodata->last_foot_loc = frodata->foot_loc;
#endif
}

void zFrozoneIceBridgeStop()
{
    frodata->active = false;
}

bool zFrozoneIceEvalRecord(xVec3& v0, xVec3& v1, F32 t0, F32 t1, const zFrozoneIceRecordEntry* record,
                           S32 record_size)
{
    if (record_size == 1) {
        v0 = v1 = record->loc;
        return false;
    }

    const zFrozoneIceRecordEntry* e0;
    const zFrozoneIceRecordEntry* e1;
    const zFrozoneIceRecordEntry* end = record + record_size;
    const zFrozoneIceRecordEntry* tail = end - 1;
    e0 = binary_find_partial(record, end, t0, cb_compare_records());
    e1 = binary_find_partial(record, end, t1, cb_compare_records());
    if (e0 > record)
        e0--;
    if (e1 > record)
        e1--;

    if (e0 >= tail) {
        v0 = v1 = record[record_size - 1].loc;
        return false;
    }
    if (e1 == end)
        e1--;

    if (e0->time < 0.0f) {
        e0++;
    }

    for (const zFrozoneIceRecordEntry* e = e0 + 1; e <= e1; e++)
        if (e->time < 0.0f) {
            e1 = e - 1;
            break;
        }

    if (e0 > e1 || e0 >= tail) {
        v0 = v1 = e0->loc;
        return false;
    }

    const zFrozoneIceRecordEntry* enext = e0 + 1;
    if (enext->time - e0->time < EPSILON || t0 <= e0->time)
        v0 = e0->loc;
    else if (t0 >= enext->time)
        v0 = enext->loc;
    else
        lerp(v0, e0->loc, enext->loc, (t0 - e0->time) / (enext->time - e0->time));

    enext = e1 + 1;
    if (enext >= end || enext->time < 0.0f || enext->time - e1->time < EPSILON || t1 <= e1->time)
        v1 = e1->loc;
    else if (t1 >= enext->time)
        v1 = enext->loc;
    else
        lerp(v1, e1->loc, enext->loc, (t1 - e1->time) / (enext->time - e1->time));

    return true;
}

#if IN_JUL19
namespace {
#endif

void cinfx_frobridge_update(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
#if !IN_JUL19
    const cinfx_frobridge_context& context = *(const cinfx_frobridge_context*)fxrec->input.fxparm;
#endif

    if (killit) {
#if IN_JUL19
        zFrozoneIceBridgeStop();
#else
        if (!tweak::record::active) {
            if (!(context.flags & CINFX_FROBRIDGE_KEEP_ACTIVE))
                zFrozoneIceBridgeStop();
        }
#endif

        fxrec->flg_stat |= NCIN_FXF_DONE;
    }

    if (fxrec->flg_stat & NCIN_FXF_START) {
        PosInput* pi = &fxrec->basic;
#if IN_JUL19
        zFrozoneIceBridgeStart();
#else
        zFrozoneIceBridgeStart(true);
#endif
    }
}

#if IN_JUL19
void cinfx_frobridge_animate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex, U32)
#else
void cinfx_frobridge_animate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex, U32,
                             U32&)
#endif
{
    if (animIndex != fxrec->index.idx_anim)
        return;

#if IN_JUL19
    const xMat4x3& root_mat = *(const xMat4x3*)animMat;
    const xMat4x3& lead_bone_mat = *(const xMat4x3*)(animMat + fxrec->index.idx_bone);
    const xMat4x3& foot_bone_mat = *(const xMat4x3*)(animMat + fxrec->index.idx_boneA);

    xMat4x3 lead_mat;
    if (fxrec->index.idx_bone == 0)
        lead_mat = root_mat;
    else
        xMat4x3Mul(&lead_mat, &lead_bone_mat, &root_mat);

    xMat4x3 foot_mat;
    if (fxrec->index.idx_boneA == 0)
        foot_mat = root_mat;
    else
        xMat4x3Mul(&foot_mat, &foot_bone_mat, &root_mat);

    xVec3 foot_loc, lead_loc;
    xMat4x3Toworld(&lead_loc, &lead_mat, &fxrec->basic.pos_A[0]);
    xMat4x3Toworld(&foot_loc, &foot_mat, &fxrec->basic.pos_A[1]);

    zFrozoneIceBridgeMove(lead_loc, foot_loc);
#else
    const cinfx_frobridge_context& context = *(const cinfx_frobridge_context*)fxrec->input.fxparm;
    const zFrozoneIceRecordEntry* record = context.record;
    F32 t0 = globals.cmgr->csn->Time;
    F32 t1 = t0 + tweak::lead_time;

    xVec3 foot_loc, lead_loc;
    bool gap = !zFrozoneIceEvalRecord(foot_loc, lead_loc, t0, t1, context.record, context.record_size);

    zFrozoneIceBridgeMove(lead_loc, foot_loc, gap);
#endif
}

void cinfx_frobridge_render(const zCutsceneMgr*, NCINEntry*)
{
}

void cinfx_frobridge_add_tweaks(const char*, NCINEntry*)
{
}

#if IN_JUL19
NCINEntry cinfx_om01_heli_escape[] = {
    { { 1, 0.0f, CINFX_FRAMES(1000000000), "om01_heli_escape Ice" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 1, 51 } },
    { 0 }
};

NCINEntry cinfx_om01_frozone_chase[] = {
    { { 1, 0.0f, CINFX_FRAMES(1000000000), "om01_frozone_chase Ice" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 1, 51 } },
    { 0 }
};

} // namespace

void zCineFX_Register_FrozoneBridge()
{
    static NCINMap cutmap[] = {
        { "om01_heli_escape", cinfx_om01_heli_escape, 0 },
        { "om01_frozone_chase", cinfx_om01_frozone_chase, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}
#endif
