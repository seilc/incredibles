#include "xCommon.h"
#include "zUberLaser.h"

#include "xCam.h"
#include "xCollide.h"
#include "xEvent.h"
#include "xFXHighDynamicRange.h"
#include "xIM.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xRenderBuffer.h"
#include "xstransvc.h"
#include "xString.h"
#include "zBase.h"
#include "zBomb.h"
#include "zCombat.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zUberLaserAsset.h"

#include "decomp.h"

void zUberLaser::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    zUberLaser& ulaser = (zUberLaser&)data;
    zUberLaserAsset& uasset = (zUberLaserAsset&)asset;

    U32 size;
    ulaser.start = (xVec3*)xSTFindAsset(uasset.marker_start_id, &size);
    ulaser.end = (xVec3*)xSTFindAsset(uasset.marker_end_id, &size);
    ulaser.time = uasset.time;

    xBaseInit(&ulaser, &asset);
    ulaser.baseType = eBaseTypeUberLaser;
    ulaser.eventFunc = handle_event;
}

void zUberLaser::handle_event(xBase*, xBase* to, U32 event, const F32*, xBase* widget_param, U32)
{
    zUberLaser* ulaser = (zUberLaser*)to;

    switch (event) {
    case eEventOn:
    {
        z::uber_laser new_ulaser((xEnt*)widget_param, *ulaser->start, *ulaser->end, ulaser->time, &z::uber_laser::default_config);
#if IN_JUL19
        z::uber_laser::add(new_ulaser);
#else
        ulaser->id = z::uber_laser::add(new_ulaser);
#endif
        break;
    }
    case eEventOff:
#if !IN_JUL19
        z::uber_laser* laser = z::uber_laser::get(ulaser->id);
        if (laser) {
            if (laser->get_state() != z::EXPLODE && laser->get_state() != z::FADE) {
                laser->stop_firing();
            }
        }
#endif
        break;
    }
}

namespace {

inline F32 distance(const xVec3& P, const xVec3& A, const xVec3& B)
{
    xVec3 D = B - A;

    F32 D_length = D.length();
    if (D_length < 0.001f) {
        return 0.0f;
    }

    D /= D_length;

    xVec3 PD = P - A;

    F32 dot = D.dot(PD);
    if (dot < 0.0f) {
        return (P - A).length();
    }

    if (dot > D_length) {
        return (P - B).length();
    }

    PD -= D * dot;

    return PD.length();
}

} // namespace

namespace z {

uber_laser::config uber_laser::default_config = {
    10.0f, 1.0f, 1.5f, 40, 70.0f, -7.0f,
    { 0.12f, 0.5f, 0.12f },
    0.5f, 0.25f, -1.0f, 15.0f, -1.0f, 5.0f, 7.0f, 1.0f, 0.46f, 0.46f, -1.0f,
    1.2f, 0.3f, 20.0f, 0.0f, 0.0f, 4.0f, 100.0f, 2.5f, 0.2f, 45.0f, 1.0f, 40.0f, 1.0f, 1.35f, 100.0f,
#if !IN_JUL19
    25, 25, 25,
#endif
    { 180, 180, 255, 255 },
#if IN_JUL19
    { 180, 180, 255, 0 },
#endif
    {
        0, 0, 0, 255, 255, 255,
        1.0f, -6.0f, 3.0f, 0.002f, 3.0f, 3.0f, 0.3f, 0.0f, 3.7f, 0.0f, 0.0f,
        { 0.2f, 0.1f, 8.0f, 4.0f, 1.5f, 200.0f, 5.0f, 5.0f, 1.0f, 0.0f, 0.0f },
        { 0.5f, 0.2f, 110.0f, 5.0f, 3.0f }
    },
    {
        0, 0, 0, 255, 255, 255,
        1.0f, -6.0f, 0.0f, 0.0f, 0.7f, 0.1f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f,
        { 0.4f, 0.15f, 65.0f, 0.0f, 1.5f, 200.0f, -100.0f, 100.0f, 15.0f, 80.0f, 0.0f },
        { 0.5f, 0.2f, 1.0f, 5.0f, 3.0f }
    }
};

S32 uber_laser::ring_explosion;
xSndGroupHandle uber_laser::shoot_charge;
xSndGroupHandle uber_laser::shoot;
xSndGroupHandle uber_laser::shoot_end;
xSndGroupHandle uber_laser::explode;
RwRaster* uber_laser::beam_raster;
RwIm3DVertex* uber_laser::vert;

void uber_laser::setup()
{
    energy_system::scene_setup();
    ring_explosion = zExplosion::find_type(xStrHash("Ring Explosion"));

    shoot_charge = xSndMgrGetSoundGroup("BFL_FIRE_START");
    shoot = xSndMgrGetSoundGroup("BFL_FIRE_LOOP");
    shoot_end = xSndMgrGetSoundGroup("BFL_FIRE_END");
    explode = xSndMgrGetSoundGroup("BFL_EXPLOSION");

    void* mem;
    DECOMP_FORCEREGISTER(mem);
    vert = (RwIm3DVertex*)gRenderBuffer.m_vertex;

    U32 LASER_TEXTURE_ID = xStrHash("uber_laser");

    RwTexture* beam_texture = (RwTexture*)xSTFindAsset(LASER_TEXTURE_ID);
    if (!beam_texture) {
        beam_raster = NULL;
        return;
    }

    beam_raster = RwTextureGetRaster(beam_texture);
}

void uber_laser::destroy()
{
    if (model) {
        xModelInstanceFree(model);
    }
    if (state == FADE) {
        stop_ring();
    }
#if !IN_JUL19
    charge.end();
    fire.end();
#endif
}

uber_laser::uber_laser() : lightweight<uber_laser, MAX_UBER_LASERS>(false), cfg(NULL)
{
    U32 ball_model_id = xStrHash("orb_white");
    U32 size;
    RpAtomic* imodel = (RpAtomic*)xSTFindAsset(ball_model_id, &size);
    if (!imodel) {
#if IN_JUL19
        orb_model = NULL;
#else
        orb_model_outer = NULL;
        orb_model_inner = NULL;
#endif
        model = NULL;
        return;
    }
#if IN_JUL19
    orb_model = xModelInstanceAlloc(imodel, NULL, 0);
    orb_model->Pipe.Flags |= eBRIGHT;
#else
    orb_model_inner = xModelInstanceAlloc(imodel, NULL, 0);
    orb_model_outer = xModelInstanceAlloc(imodel, NULL, 0);
    orb_model_inner->Pipe.Flags |= eBRIGHT;
#endif

    U32 beam_model_id = xStrHash("fx_bfl_cylinder");
    imodel = (RpAtomic*)xSTFindAsset(beam_model_id, &size);
    if (!imodel) {
        model = NULL;
        return;
    }

    model = xModelInstanceAlloc(imodel, NULL, 0);
#if IN_JUL19
    model->Pipe.Flags |= eBRIGHT;
#endif
}

void uber_laser::orient(const xVec3& start_pos, const xVec3& end_pos)
{
    start = start_pos;
    end = end_pos;
    direction = end - start;
    length = direction.length();
    if (length < 0.01f) {
        direction = g_Z3;
    } else {
        direction /= length;
    }
}

uber_laser::uber_laser(xEnt* owner, const xVec3& start, const xVec3& end, F32, xTWEAKABLE config* cfg)
    : lightweight<uber_laser, MAX_UBER_LASERS>(true), cfg(cfg), start(start), end(end), direction(end - start),
      time(0.0f), explosion_grow(cfg->explode_grow), owner(owner)
{
    alpha = 0.0f;
    length = direction.length();

    width = cfg->width_start;
    explosion_alpha = 0.999f;
    state = CHARGE_START;

    if (length < 0.01f) {
        direction = g_Z3;
    } else {
        direction /= length;
    }

    F32 distance_to_laser = distance(ZPLAYER->frame->mat.pos, start, end);
    laser_render_type = CARD;
    if (distance_to_laser < cfg->switch_to_cylinder_distance) {
        laser_render_type = CYLINDER;
    }

#if IN_JUL19
    charge.setup(&cfg->charge_config);
    fire.setup(&cfg->fire_config);
#else
    charge.setup(&cfg->charge_config, false);
    fire.setup(&cfg->fire_config, false);
#endif
}

void uber_laser::start_ring()
{
    static S32 trail_type = zExplosion::find_type(xStrHash("Ring Trail"));

    ring_size = 0.0f;
    ring_delta = cfg->start_ring_velocity;
    xVec3 ring_start = end;
    ring_start.y += cfg->ring_offset;

    for (S32 i = 0; i < cfg->use_num_trails; i++) {
        trail[i].start(trail_type, ring_start);
    }
}

void uber_laser::stop_ring()
{
    for (S32 i = 0; i < cfg->use_num_trails; i++) {
#if !IN_JUL19
        if (trail[i].type != -1) {
#endif
            trail[i].stop();
#if !IN_JUL19
        }
#endif
    }
}

void uber_laser::update_ring(F32 dt)
{
    if (ring_delta < cfg->ring_speed_min) {
        return;
    }

    ring_size += ring_delta * dt;
    ring_delta = MAX(0.0f, ring_delta + dt * (cfg->ring_accel * ring_delta));

    xVec3 ring_start = end;
    ring_start.y += cfg->ring_offset;

    F32 angle_delta = 2.0f * M_PI / cfg->use_num_trails;
    F32 intensity = CLAMP(ring_delta / cfg->ring_fade_speed, 0.0f, 1.0f);
    F32 angle = 0.0f;
    for (S32 i = 0; i < cfg->use_num_trails; i++) {
        xVec3 direction = { icos(angle), 0.0f, isin(angle) };
        xVec3 trail_position = ring_start + direction * ring_size;
#if JAPANESE && IN_RETAIL
        if (trail[i].type != -1) {
            trail[i].update(trail_position, dt, intensity);
        }
#else
        trail[i].update(trail_position, dt, intensity);
#endif
        angle += angle_delta;
    }
}

void uber_laser::update(F32 dt)
{
#if IN_JUL19
    if (!model || !orb_model || !beam_raster) {
#else
    if (!model || !orb_model_inner || !beam_raster) {
#endif
        set_used(false);
    }

    time -= dt;

    xMat3x3 mat;
    xMat3x3LookAt(&mat, &g_O3, &direction);

#if !IN_JUL19
    bool damage = false;
#endif
    switch (state) {
    case CHARGE_EMIT:
        charge.emit(start, mat, dt, NULL);
        break;
    case FIRE:
        width += cfg->fire_grow * dt;
    case TARGET:
        fire.emit(start, mat, dt, &end);
        if (time < cfg->target_time_grow) {
            explosion_size = CLAMP(explosion_size + cfg->target_grow * dt, 0.0f, cfg->target_max_size);
#if IN_JUL19
        } else {
            F32 falpha = (time - cfg->target_time_grow) / (cfg->target_time - cfg->target_time_grow);
            alpha = (U8)(254.0f * CLAMP(falpha * falpha, 0.0f, 0.999f));
#endif
        }
#if !IN_JUL19
        alpha = 0.6f; damage = true;
#endif
        break;
    case FADE:
        update_ring(dt);
        explosion_alpha = CLAMP(explosion_alpha + cfg->explode_alpha_delta * dt, 0.0f, 0.999f);
        fire.set_master_alpha(explosion_alpha);
    case EXPLODE:
#if !IN_JUL19
        if (explosion_alpha >= cfg->min_alpha) {
            damage = true;
        }
#endif
        explosion_size = CLAMP(explosion_size + explosion_grow * dt, 0.0f, cfg->explode_grow_max_size);
        explosion_grow += cfg->explode_accel * dt;
        fire.set_master_size(cfg->explosion_size_multiplier * explosion_size);
        break;
    }

#if !IN_JUL19
    if (damage) {
        sphere_damage(
            owner, end, cfg->explosion_size_multiplier * (explosion_size * cfg->damage_sphere_multiplier),
            cfg->target_damage, 20.0f, 10.0f);
    }
#endif

    if (state_change(time)) {
        switch (state) {
        case CHARGE_START:
            state = CHARGE_EMIT;
            time = cfg->charge_emit_time;
            charge.start();
            shoot_sound_charge = xSndMgrPlay(shoot_charge, 0, &end);
            break;
        case CHARGE_EMIT:
            state = CHARGE;
            time = cfg->charge_time;
            charge.end();
            break;
        case CHARGE:
            state = TARGET;
            time = cfg->target_time;
            shoot_sound = xSndMgrPlay(shoot, 0, &end);
            charge.hide();
            fire_config = cfg->fire_config;
            fire.set_config(&fire_config);
            fire.start();
            break;
        case TARGET:
            state = FIRE;
            time = cfg->fire_time;
            break;
        case FIRE:
            state = EXPLODE;
            time = cfg->explode_time;
            xSndMgrStop(shoot_sound);
            shoot_sound_end = xSndMgrPlay(shoot_end, 0, &end);
            fire.end();
            fire_config.points.speed_slow = cfg->fire_slow;
            fire_config.points.min_speed = 0.0f;
            fire_config.points.rot_slow = cfg->rot_slow;
            fire_config.alpha_delta = cfg->fire_alpha_delta;
            break;
        case EXPLODE:
            state = FADE;
            time = cfg->fade_time;
            explode_sound = xSndMgrPlay(explode, 0, &end);
#if IN_JUL19
            sphere_damage(owner, end, MAX(ring_size, explosion_size * cfg->damage_sphere_multiplier), 25, 20.0f, 0.0f);
#endif
            start_ring();
            break;
        case FADE:
            fire.hide();
            stop_ring();
            set_used(false);
            break;
        }
    }

    F32 distance_to_laser = distance(ZPLAYER->frame->mat.pos, start, start + direction * length);
    if (laser_render_type == CARD) {
        if (distance_to_laser < cfg->switch_to_cylinder_distance) {
            laser_render_type = CYLINDER;
        }
    }

    if (laser_render_type == CYLINDER) {
        if (distance_to_laser > cfg->switch_to_card_distance) {
            laser_render_type = CARD;
        }
    }

    if (time < 0.0f) {
        set_used(false);
        fire.hide();
        charge.hide();
    }

#if !IN_JUL19
    if (state == TARGET) {
        xRay3 ray;
        xCollis collision_record;

        ray.origin = start;
        ray.dir = direction;
        ray.min_t = 0.0f;
        ray.max_t = length;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        collision_record.flags = 0;
        collision_record.dist = HUGE;
        collision_record.optr = NULL;
        collision_record.mptr = NULL;

        const xSphere* player_spheres[zPlayer::MAX_EXTRA_SPHERES];
        S32 num_spheres = ZPLAYER->GetCollisionSpheres(player_spheres);
        for (S32 i = 0; i < num_spheres; i++) {
            xBound bound;
            bound.type = k_XBOUNDTYPE_SPHERE;
            bound.sph = *player_spheres[i];
            xRayHitsBound(&ray, &bound, &collision_record);
        }

        if (collision_record.flags & k_HIT_IT) {
            zCombatDamageInfo info;
            info.from = owner;
            info.damage = cfg->beam_damage;
            info.hitLocation = ray.origin + ray.dir * collision_record.dist;
            info.source = zHS_LASER;
            info.target = zHT_GENERAL;

            xVec3 knockback = ZPLAYER->frame->mat.pos - start;
            knockback -= direction * direction.dot(knockback);
            knockback.safe_normalize(g_X3);
            info.knockback = knockback;

            zCombatDamage(ZPLAYER, info);
        }
    }
#endif
}

uber_laser& uber_laser::operator=(const uber_laser& ulaser)
{
    set_used(ulaser.is_used());

    explosion_alpha = ulaser.explosion_alpha;
    explosion_grow = ulaser.explosion_grow;
    state = ulaser.state;
    length = ulaser.length;
    start = ulaser.start;
    end = ulaser.end;
    direction = ulaser.direction;
    time = ulaser.time;
    laser_render_type = ulaser.laser_render_type;
    explosion_size = 0.0f;
    width = ulaser.width;
    alpha = ulaser.alpha;
    owner = ulaser.owner;
    cfg = ulaser.cfg;
    memcpy(&charge, &ulaser.charge, sizeof(energy_system));
    memcpy(&fire, &ulaser.fire, sizeof(energy_system));

    return *this;
}

void uber_laser::render() const
{
    if ((state == FIRE || state == TARGET) && laser_render_type == CYLINDER) {
        xMat4x3& mat = *(xMat4x3*)model->Mat;

        xMat3x3LookAt(&mat, &g_O3, &direction);

        xMat3x3 rot;
        xMat3x3Rot(&rot, &g_X3, M_PI_2);
        xMat3x3Mul(&mat, &rot, &mat);

        xVec3 s = cfg->scale;
        s.y *= length;
        s.x *= width;
        s.z *= width;

        xMat3x3 scale_mat;
        xMat3x3Scale(&scale_mat, &s);

        xMat3x3Mul(&mat, &scale_mat, &mat);

        mat.pos = start + direction * length * 0.5f;

        model->Alpha = alpha;
#if IN_JUL19
        model->RedMultiplier = cfg->color.r;
        model->BlueMultiplier = cfg->color.b;
        model->GreenMultiplier = cfg->color.g;
#else
        model->RedMultiplier = cfg->color.r / 255.0f;
        model->GreenMultiplier = cfg->color.g / 255.0f;
        model->BlueMultiplier = cfg->color.b / 255.0f;
#endif

        xModelBucket_Add(model);
    }

    if (state == TARGET || state == FIRE || state == EXPLODE || state == FADE) {
#if IN_JUL19
        xMat4x3& mat = *(xMat4x3*)orb_model->Mat;
#else
        xMat4x3& mat = *(xMat4x3*)orb_model_inner->Mat;
#endif
        mat = g_I3;
        mat.pos = end;

#if IN_JUL19
        mat.pos.y += explosion_size * (cfg->explosion_size_multiplier * (cfg->orb_y_offset * cfg->orb_size_multiplier));
#endif
        F32 orb_scale = explosion_size * (cfg->orb_size_multiplier * cfg->explosion_size_multiplier);
#if !IN_JUL19
        mat.pos.y += cfg->orb_y_offset * orb_scale;
#endif

        xVec3 size = { orb_scale, orb_scale, orb_scale };
        xMat3x3 scale;
        xMat3x3Scale(&scale, &size);

        xMat3x3Mul(&mat, &mat, &scale);

        if (explosion_alpha >= cfg->min_alpha) {
#if IN_JUL19
            orb_model->RedMultiplier = cfg->explosion_color.r / 255.0f;
            orb_model->GreenMultiplier = cfg->explosion_color.g / 255.0f;
            orb_model->BlueMultiplier = cfg->explosion_color.b / 255.0f;
            orb_model->Alpha = explosion_alpha;
            xModelBucket_Add(orb_model);
#else
            xMat4x3Copy((xMat4x3*)orb_model_outer->Mat, (xMat4x3*)orb_model_inner->Mat);

            size.assign(0.9f);

            xMat3x3 scale;
            xMat3x3Scale(&scale, &size);

            xMat3x3Mul(&mat, &mat, &scale);

            orb_model_inner->Alpha = explosion_alpha;
            xModelBucket_Add(orb_model_inner);

            orb_model_outer->RedMultiplier = cfg->color.r / 255.0f;
            orb_model_outer->GreenMultiplier = cfg->color.g / 255.0f;
            orb_model_outer->BlueMultiplier = cfg->color.b / 255.0f;
            orb_model_outer->Alpha = 0.5f;
            xModelBucket_Add(orb_model_outer);
#endif
        }
    }
}

static S32 laser_count;
static U32 oldsrcblend;
static U32 olddestblend;
static U32 oldcullmode;

void uber_laser::post_render_start()
{
    laser_count = 0;
#if IN_JUL19
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &oldsrcblend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &olddestblend);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &oldcullmode);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
#else
    zRenderState(SDRS_UberLaser);
#endif
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)beam_raster);

    xFXHighDynamicRangeBrighten(true);
}

inline void set_vert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, const xColor& color)
{
    RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
    RwIm3DVertexSetU(&vert, u);
    RwIm3DVertexSetV(&vert, v);
    RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
}

void uber_laser::post_render_2d() const
{
    if ((state == FIRE || state == TARGET) && laser_render_type == CARD) {
        xVec3 end_loc = start + direction * length;
        const xMat4x3& cam_mat = globals.cam->mat;
        const xVec3& dir = direction;
        xVec3 right = dir.cross(cam_mat.at);
        F32 right_mag2 = right.length2();

        if (right_mag2 < 0.01f)
            right.assign(1.0f, 0.0f, 0.0f);
        else
            right *= 1.0f / xsqrt(right_mag2);

        xVec3 half_right = right * (0.5f * cfg->thickness * width);

        set_vert(vert[laser_count * 6], start - half_right, 0.001f, 0.001f, cfg->color);
        set_vert(vert[laser_count * 6 + 1], end_loc - half_right, 0.001f, 0.999f, cfg->color);
        set_vert(vert[laser_count * 6 + 2], start + half_right, 0.999f, 0.001f, cfg->color);

        vert[laser_count * 6 + 3] = vert[laser_count * 6 + 2];
        vert[laser_count * 6 + 4] = vert[laser_count * 6 + 1];

        set_vert(vert[laser_count * 6 + 5], end_loc + half_right, 0.999f, 0.999f, cfg->color);

        laser_count++;
    }
}

void uber_laser::post_render_end()
{
    if (laser_count > 0) {
#if IN_JUL19
        RwIm3DTransform(vert, laser_count * 6, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwError error;
        RwErrorGet(&error);
        RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
        RwIm3DEnd();
#else
        size_t size = laser_count * 6;
        xIMRenderLegacy(vert, size, NULL, rwPRIMTYPETRILIST);
#endif
    }

#if IN_JUL19
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)oldsrcblend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)olddestblend);
    // BUG: restores DESTBLEND from oldsrcblend, not the cull mode
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)oldsrcblend);
#endif

    xFXHighDynamicRangeBrighten(false);
}

} // namespace z
