#include "xCommon.h"
#include "zDashPlayer.h"

#if IN_JUL19 || IN_AUG05 || IN_AUG10
#include "iScrFX.h"
#endif
#include "xCollideSweptSphere.h"
#include "xOneLinerManager.h"
#include "xRumbleManager.h"
#include "xScreenWarp.h"
#include "xSplineAsset.h"
#include "xSurface.h"
#include "xTRC.h"
#include "zCam.h"
#include "zCheat.h"
#include "zCombatLaser.h"
#include "zCombatSystem.h"
#include "zDashTrack.h"
#include "zFXFireTrail.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zHudIncredimeter.h"
#include "zMain.h"
#include "zNPCCar.h"
#include "zPickup.h"
#include "zSplash.h"
#include "zSurface.h"
#if !IN_JUL19
#include "zTimedSplashAsset.h"
#endif

#include "decomp.h"

#if !IN_JUL19
U8 DASH_LEVEL;
#endif

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
static F32 MIN_DPOS_DIFF_PERCENT = 0.4f;

inline void GetBonePos(xVec3& result, S32 index, const xMat4x3* matArray)
{
    result = matArray[index + 1].pos;
    if (index != -1) {
        xMat3x3RMulVec(&result, matArray, &result);
        xVec3Add(&result, &result, &matArray->pos);
    }
}
#endif

#if !IN_JUL19
void zTimedSplash::Init(xBase& data, xDynAsset& asset, size_t)
{
    ((zTimedSplash&)data).Init((zTimedSplashAsset*)&asset);
}

void zTimedSplash::Init(zTimedSplashAsset* asset)
{
    xBaseInit(this, asset);
    this->asset = asset;

    switch (asset->motion_type) {
    case HASH_Large_Splash:
        splash = zSplashFindType("Large Splash");
        break;
    case HASH_Default_Splash:
        splash = zSplashFindType("Default Splash");
        break;
    case HASH_Very_Large_Splash:
        splash = zSplashFindType("Very Large Splash");
        break;
    case HASH_Huge_Splash:
        splash = zSplashFindType("Huge Splash");
        break;
    }

    soundgroup = xSndMgrGetSoundGroup(asset->soundgroup);
    eventFunc = EventCB;
}

void zTimedSplash::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                           U32 toParamWidgetID)
{
    zTimedSplash& timed_splash = *(zTimedSplash*)to;

    switch (toEvent) {
    case eEventOn:
        zSplashEmit(timed_splash.splash, timed_splash.asset->position);
        if (timed_splash.soundgroup != -1) {
            xSndMgrPlay(timed_splash.soundgroup, 0, &timed_splash.asset->position);
        }
        break;
    }
}
#endif

namespace zDash
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    const xVec3 BOUND_OFFSET = { 0.0f, 0.24f, 0.0f };
#endif

#if !IN_JUL19
    namespace
    {
#if IN_AUG05 || IN_AUG10
        const S32 headBones[] = { 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, -1 };
#else
        const S32 headBones[] = { 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, -1 };
#endif
    }

    S32* player::GetHeadBones()
    {
        return (S32*)headBones;
    }
#endif

    void player::RegisterCollision(const SphereCollisionResults& scene_collide)
    {
        manager.register_collision(scene_collide);
    }

    bool player::CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                   xVec3& response_dpos)
    {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (scene_collide.collisionFlags & zPLAYER_COLLISION_DASH_TRACK) {
            response_dpos.y = MIN(response_dpos.y, 0.0f);
        }
#endif

        bool collision_is_on = zPlayer::CollisionResponse(current_dir, scene_collide, response_dpos);
#if IN_JUL19
        collision_is_on |= manager.collision_response(current_dir, scene_collide, response_dpos);
#else
        collision_is_on &= manager.collision_response(current_dir, scene_collide, response_dpos);
#endif
        return collision_is_on;
    }

#if !IN_JUL19
    void player::GiveHealth(S32 hitpoints, bool)
    {
        if (IsDead())
            return;

#if !IN_AUG05 && !IN_AUG10
        xColor black = { 0, 0, 0, 0 };
        xScrFxFade(&black, &black, 0.0f, 0);
#endif
        friction = MAX(0.0f, get_friction() - hitpoints / 100.0f);
    }

    void player::GiveIncrediPower(S16 amount, bool)
    {
        friction = MAX(0.0f, get_friction() - amount / 100.0f);
    }
#endif

    void player::Init(xEntAsset* asset)
    {
        zPlayer::Init(asset);
#if IN_AUG10
        upside_down_air = false;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        track_system::setup();
#endif
        dash_dead_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_DEAD_SGRP"));
#if !IN_JUL19
        DASH_LEVEL = 1;
#endif
        friction = 0.0f;
        floor_position = frame->mat.pos;
        last_floor_height = floor_position.y;
        impulse = g_O3;
        manager.init();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        arrived = false;
#endif
        cam.create();
        cam.attach(this);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        xSndGroupHandle handle = xSndMgrGetSoundGroup(xStrHash("DASH_WIND_SGRP"));
        xSndMgrPlay(handle, 0, NULL);
#endif
        manager.setup();
        dead = false;
        dpos_diff = 0.0f;
        GetParameter("SettleRate", &DASH_SETTLE_RATE, 30.0f);
        GetParameter("Scale", &scale, 1.33f);
        track_system::verify_track(frame->mat.pos);
    }

    void player::SetCamera()
    {
        zCamAdd(cam, true);
#if !IN_JUL19 && !IN_AUG05
        cam.aquire();
#endif
    }

    void player::Reset()
    {
        zPlayer::Reset();
#if IN_AUG10
        upside_down_air = false;
#elif !IN_JUL19 && !IN_AUG05
        arrived = false;
#endif

        for (xModelInstance* m = model; m; m = m->Next) {
            m->Scale.assign(scale);
        }

        if (lorezModel != hirezModel) {
            for (xModelInstance* m = lorezModel; m; m = m->Next) {
                m->Scale = hirezModel->Scale;
            }
        }

        manager.reset();
        dpos_diff = 0.0f;
        impulse = g_O3;
        friction = 0.0f;
        speed = 1.0f;
        dead = false;
        zCamAdd(cam, true);
        reset_blur();
    }

    void player::reset_blur()
    {
        mblur_set_config(1.0f, 1.5f, 1.5f, 1.5f, 1.0f, 0.07f, 500.0f, 32);
        mblur_activate(0.02f, 0.2f);
    }

    void player::refresh_blur()
    {
#if !IN_JUL19
        if (gCheats.scaleHead) {
            mblur->cfg.radius = 0.35f * zCheatGetHeadScale() + 0.65f;
            if (mblur->blur.active()) {
                mblur->blur.set_config(mblur->cfg);
            }
        }
#endif

        F32 lifetime, alpha;
        if (manager.current_behavior == &((dash*)this)->boost_state) {
            lifetime = 0.1f;
            alpha = 0.4f;
        } else {
            lifetime = 0.02f;
            alpha = 0.2f;
        }

        if (mblur_active() || mblur_activate(lifetime, alpha)) {
            if (lifetime != mblur_get_lifetime_goal()) {
                mblur_set_lifetime(lifetime, 0.05f);
            }
            if (alpha != mblur_get_alpha_goal()) {
                mblur_set_alpha(alpha, 0.05f);
            }
        }
    }

    bool player::IsDead() const
    {
        return dead;
    }

    void player::Exit()
    {
        track_system::exit();
        zPlayer::Exit();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        manager.exit();
#endif
    }

    void player::kill()
    {
#if !IN_JUL19 && !IN_AUG05
        if (!IsDead()) {
            xColor color = { 0xFF, 0, 0, 0 };
#if IN_AUG10
            xScrFxFade(&color, &color, 0.0f, 1);
#else
            xScrFxFade(&color, &color, 0.0f, 0);
            zEntEvent(this, eEventPlayerDeath);
            stats::add("Deaths", 1.0f);
#endif
        }
#endif

#if IN_AUG05 || IN_AUG10
        stats::add("Deaths", 1.0f);
#endif
        xSndMgrPlay(dash_dead_soundgroup, 0, NULL);
        dead = true;
    }

    void player::FindStaticCollisions(const xSphere& sphere)
    {
        zPlayer::FindStaticCollisions(sphere);

        xSphere track_sphere;
        track_sphere = sphere;
        track_sphere.r *= 2.0f;
        track_system::static_sphere_track(track_sphere, this);
    }

    bool player::FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby)
    {
        bool found = zPlayer::FindShortestCollision(sws, collisionFlags, penby);
        sws.radius *= 2.0f;

        F32 old_dist = sws.curdist;
        if (old_dist > EPSILON && track_system::swept_sphere_to_track(sws)) {
            found = true;
            if (sws.curdist < 0.0f) {
                sws.curdist = 0.0f;
            }

            if (sws.curdist < old_dist) {
                collisionFlags = zPLAYER_COLLISION_DASH_TRACK;
            } else {
                collisionFlags |= zPLAYER_COLLISION_DASH_TRACK;
            }
        }

        sws.radius *= 0.5f;
        return found;
    }

    void player::Render()
    {
        zPlayer::Render();
        manager.render();
    }

    bool player::CanTakeDamage() const
    {
        return globals.player.g.TakeDamage != 0;
    }

    void player::find_floor_position(F32 dt)
    {
        if (IsFloorColliding()) {
            floor_position = *zPlayer::GetFloorPosition();
            floor_height_v = 0.0f;
            last_floor_height = floor_position.y;
        } else {
            xRay3 ray;
            ray.origin = frame->mat.pos;
            ray.dir = -frame->mat.up;
            ray.min_t = 0.0f;
            ray.max_t = 1.5f;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            xCollis collision_record;
            collision_record.flags = 0;
            collision_record.dist = HUGE;
            collision_record.optr = NULL;
            collision_record.mptr = NULL;
            xRayHitsSceneFlags(globals.sceneCur, &ray, &collision_record, 0x10, 0x22);

            if (collision_record.flags & k_HIT_IT) {
                floor_position = frame->mat.pos - frame->mat.up * collision_record.dist;
                xCam::spring_interp(floor_position.y, floor_height_v, last_floor_height, floor_position.y, dt, 20.0f);
            } else {
                floor_position = frame->mat.pos;
                floor_position.y = last_floor_height;
                floor_height_v = 0.0f;
            }
        }

        last_floor_height = floor_position.y;
    }

    void player::Update(F32 dt)
    {
        if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_B)) {
            static bool in_tunnel = false;

            if (!in_tunnel) {
                get_camera().start_tunnel();
            } else {
                get_camera().end_tunnel();
            }

            in_tunnel = !in_tunnel;
        }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (xSndMgrIsPlaying(wind_sound)) {
            if (get_speed() <= 25.0f) {
                xSndMgrStop(wind_sound);
            }
        } else if (get_speed() > 25.0f) {
            wind_sound = xSndMgrPlay(xSndMgrGetSoundGroup(xStrHash("DASH_WIND_SGRP")), 0, NULL);
        }

        if (xSndMgrIsPlaying(wind_sound)) {
            xprintf("wind");
        }
#endif

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (globals.player.ControlOff) {
#else
        if (globals.player.ControlOff && !arrived) {
#endif
            set_velocity(frame->mat.at);
        }

        find_floor_position(dt);
        add_friction(-0.05f * dt);
        zPlayer::Update(dt);
        xEntDriveUpdate(GetDrive(), sc, dt);
        UpdatePlayerDrive(dt);
        xEntMove(this, sc, dt);
        xEntApplyPhysics(this, sc, dt);
        CollideTrigger(sc);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        F32 friction_2 = xsqr(get_friction());
        for (xModelInstance* m = model; m; m = m->Next) {
            m->RedMultiplier = 1.0f;
            m->BlueMultiplier = 1.0f - 0.3f * friction_2;
            m->GreenMultiplier = 1.0f - 0.3f * friction_2;
        }
#endif

        if (GetCombat()) {
            zCombatSystemUpdateEntity(this, dt);
        }

        if (globals.player.ControlOnEvent) {
            zPlayerControlOn(CONTROL_OWNER_EVENT);
            globals.player.ControlOnEvent = 0;
        }
    }

    void player::EndUpdate(F32 dt)
    {
        zPlayer::EndUpdate(dt);
        refresh_blur();
    }

    bool player::Damage(const zCombatDamageInfo& damageInfo)
    {
        zCombatDamageInfo newInfo = damageInfo;
        manager.damage(newInfo);
        return true;
    }

    void player::Move(xScene* s, F32 dt, xEntFrame* frame)
    {
        frame->setDpos() = g_O3;
        manager.update(dt);
        set_new_orientation(dt);
        zPlayer::Move(s, dt, frame);
        frame->mode |= k_XENT_SET_DPOS;
        frame->setDpos() += velocity * dt;

        F32 forward = frame->getDpos().dot(frame->mat.at);

#if IN_AUG10
        if (!is_cheating() && !upside_down_air) {
#else
        if (!is_cheating()) {
#endif
            if (Get_floor_interior()) {
                Collide(globals.sceneCur, dt, DASH_SETTLE_RATE, HUGE, 0.0f);
            } else {
                Collide(globals.sceneCur, dt, DASH_SETTLE_RATE, 0.0f, 0.0f);
            }
        }
#if IN_AUG10
        if (IsFloorColliding() && GetFloorNormal().y > 0.0f)
            upside_down_air = false;
#endif

        assign_floor_normal();

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (globals.player.ControlOff) {
#else
        if (globals.player.ControlOff && !arrived) {
#endif
            frame->setDpos() = g_O3;
        }

        if (!track_system::verify_track(frame->mat.pos + frame->getDpos())) {
            frame->setDpos() = g_O3;
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        F32 max_change = 200.0f;
        F32 change = CLAMP((forward - frame->getDpos().dot(frame->mat.at)) / dt - dpos_diff, -max_change * dt,
                           max_change * dt);
#else
        F32 max_change = 400.0f, change;
        if (frame->mat.up.y < 0.0f) {
            change = CLAMP((forward - frame->getDpos().length()) / dt - dpos_diff, -max_change * dt,
                           max_change * dt);
        } else {
            change = CLAMP((forward - frame->getDpos().dot(frame->mat.at)) / dt - dpos_diff,
                           -max_change * dt, max_change * dt);
        }
#endif

        dpos_diff += change;
    }

    void player::assign_floor_normal()
    {
        xVec3 old_floor_normal = GetFloorNormal();
        xVec3 up = { 0.0f, 1.0f, 0.0f };
        floor_normal = up;

#if IN_AUG10
        if (upside_down_air)
            return;
#endif

        xSurface* surface = GetFloorSurface();
        zSurfaceProps* prop;
        if (surface && surface->moprops && (prop = zSurfaceGetProps(surface)) && prop->asset &&
            prop->asset->dash_attach) {
            if (floor_bspTriangle) {
                xColor color[3];
                xVec3 normal[3] = { GetFloorNormal(), GetFloorNormal(), GetFloorNormal() };
                F32 uv[6];
                xVec3* vertex = xJSP_GetTriangleVertData(floor_jsp, floor_bspTriangle, color, normal, uv);
                floor_normal = calculate_normal(vertex, normal, *GetFloorPosition());
                floor_normal.safe_normalize(g_Y3);
            } else {
                floor_normal = old_floor_normal;
            }
        }
    }

    void player::set_new_orientation(F32 dt)
    {
        if (!IsFloorColliding()) {
            floor_normal.assign(0.0f, 1.0f, 0.0f);
        }

        F32 angle = xacos(GetFloorNormal().dot(frame->mat.up));
        if (xfeq0(angle)) {
            return;
        }

        xQuat old_orient;
        xQuatFromMat(&old_orient, &frame->mat);
        frame->mat.up = GetFloorNormal();
        frame->mat.right = frame->mat.up.cross(frame->mat.at);

        xQuat new_orient;
        xQuatFromMat(&new_orient, &frame->mat);
        xQuatSlerp(&old_orient, &old_orient, &new_orient, CLAMP(10.0f * dt / angle, 0.0f, 1.0f));
        xQuatToMat(&old_orient, &frame->mat);
    }

    void player::BoundUpdate(xVec3* pos)
    {
        bound.sph.r = 0.24f * scale;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        bound.sph.center = frame->mat.pos + BOUND_OFFSET;
#else
        bound.sph.center = frame->mat.pos + frame->mat.up * 0.24f;
#endif
        extraSpheres[0].center = get_bone_world_position(5);
        extraSpheres[0].r = 0.2f * scale;
        numExtraSpheres = 1;
    }

    void player::HandleEvent(xBase* from, U32 thisEvent, const F32* toParam, xBase* toParamWidget,
                             U32 toParamWidgetID)
    {
        manager.system_event(from, this, thisEvent, toParam, toParamWidget, toParamWidgetID);

        switch (thisEvent) {
        case eEventDashEnterTunnel:
            get_camera().start_tunnel();
            break;
        case eEventDashExitTunnel:
            get_camera().end_tunnel();
            break;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        case eEventArrive:
            arrived = true;
            break;
#endif
        default:
            zPlayer::HandleEvent(from, thisEvent, toParam, toParamWidget, toParamWidgetID);
            break;
        }
    }

    void player::add_states(xAnimTable* table)
    {
        manager.add_states(table);
    }

    void player::add_transitions(xAnimTable* table)
    {
        manager.add_transitions(table);
    }

#if !IN_JUL19
    void player::set_impulse(const xVec3& new_impulse)
    {
        if (track_system::unidirectional()) {
            impulse = new_impulse;
        } else {
            impulse = (cam.mat.at.dot(new_impulse) < 0.0f) ? -new_impulse : new_impulse;
        }
    }
#endif

    S32 water_spray::system_id = -1;
    bool water_spray::need_setup;
    water_spray::config water_spray::default_config;

    void water_spray::setup()
    {
        need_setup = true;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        default_config.emit_rate = 300.0f;
#else
        default_config.emit_rate = 100.0f;
#endif
        default_config.fade_start = 2.0f;
        default_config.g = 0xD7;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        default_config.glow = 0.2f;
#else
        default_config.glow = 0.3f;
#endif
        default_config.gravity = 3.0f;
        default_config.max_life = 0.4f;
        default_config.min_life = 2.0f;
        default_config.min_size = 0.2f;
        default_config.r = 0xD7;
        default_config.radius = 0.3f;
        default_config.size_delta = 2.0f;
        default_config.velocity = 1.5f;
        default_config.max_rot = 20.0f;
        default_config.max_size = 0.1f;
        default_config.min_rot = -20.0f;
        default_config.b = 0xFF;
        default_config.start_velocity.assign(0.0f, 0.0f, -3.0f);
    }

    void water_spray::scene_setup()
    {
        xParticleBatchSystem batch_system;
        batch_system.rs.texture = (RwTexture*)xSTFindAsset(xStrHash("waterfall_mist_sprite"));
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.flags = 0;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDONE;
        batch_system.stride = sizeof(particle);
        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }

    void water_spray::emit(xVec3 position, xVec3 normal, F32& emit_remaining, F32 dt, xMat4x3* mat, config* cfg)
    {
        if (need_setup) {
            need_setup = false;
            scene_setup();
        }

        if (mat) {
            xMat4x3Tolocal(&position, mat, &position);
            xMat3x3LMulVec(&normal, mat, &normal);
        }

        F32 time_passed = emit_remaining / cfg->emit_rate;
        emit_remaining = emit_remaining + cfg->emit_rate * dt;

        dt -= time_passed;

        S32 emit = (S32)emit_remaining;
        while (emit > 0) {
            particle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);
            if (!count) {
                emit_remaining = 0.0f;
                return;
            }

            particle* end = p + count;
            while (p != end) {
                if (p == end) {
                    break;
                }

                p->life = cfg->min_life + (cfg->max_life - cfg->min_life) * xurand() - dt;
                p->size = cfg->min_size + (cfg->max_size - cfg->min_size) * xurand();
                p->size += cfg->size_delta * dt / 2.0f;
                p->vel.assign(2.0f * cfg->velocity * (xurand() - 0.5f), 2.0f * cfg->velocity * (xurand() - 0.5f),
                              2.0f * cfg->velocity * (xurand() - 0.5f));
                p->vel += cfg->start_velocity;
                p->rot = M_PI * (xurand() - 0.5f);
                p->rot_delta = cfg->min_rot + (cfg->max_rot - cfg->min_rot) * xurand();

                F32 dot = p->vel.dot(normal);
                if (dot < 0.0f) {
                    p->vel -= normal * dot * 2.0f;
                }

                p->vel.length();
                p->vel.y += cfg->size_delta / 2.0f;
                p->vel.y -= cfg->gravity * dt / 2.0f;
                p->pos.assign(2.0f * cfg->radius * (xurand() - 0.5f), 2.0f * cfg->radius * (xurand() - 0.5f),
                              2.0f * cfg->radius * (xurand() - 0.5f));
                p->pos += position;
                p->pos.y += p->size / 2.0f;
                p->cfg = cfg;
                p->mat = mat;
                xVec3AddScaled(p->pos, p->pos, p->vel, dt / 2.0f);
                dt -= 1.0f / cfg->emit_rate;
                p++;
            }

            emit -= count;
            emit_remaining -= count;
        }
    }

    S32 water_spray::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;
        particle* p = (particle*)mem;
        particle* end = p + count;

        while (p != end) {
            p->life -= dt;
            if (p->life < 0.0f) {
                end--;
                // BUG: copies the next-to-last particle, not the last
                *p = end[-1];
                continue;
            }

            p->vel.y -= p->cfg->gravity * dt;
            p->pos += p->vel * dt;
            p->rot += p->rot_delta * dt;
            p->rot = xDangleClamp(p->rot);
            p->size += p->cfg->size_delta * dt;

            xVec3 oldpos = p->pos;
            if (p->mat) {
                xMat4x3Toworld(&p->pos, p->mat, &p->pos);
            }

            RwSphere sphere;
            sphere.center = *(RwV3d*)&p->pos;
            sphere.radius = p->size;
            if (RwCameraFrustumTestSphere(xglobals->screen->icam, &sphere)) {
                pool.next();
                if (!pool.valid()) {
                    p->pos = oldpos;
                    break;
                }

                *pool.pos = p->pos;
                pool.color->b = p->cfg->b;
                pool.color->g = p->cfg->g;
                pool.color->r = p->cfg->r;
                pool.SetRot(p->rot);
                F32 alpha = p->life < p->cfg->fade_start ? p->life / p->cfg->fade_start : 1.0f;
                pool.color->a = 255.0f * (alpha * p->cfg->glow);
                pool.size->assign(p->size, p->size);
            }

            p->pos = oldpos;
            p++;
        }

        return end - (particle*)mem;
    }

    static z::smoke_trail::smoke_config dash_smoke = {
        -10000.0f, -0.45f, 0.0f, 2.0f, { 0.0f, 0.0f, 0.0f }, 200.0f, -2.0f, 2.0f, 0.6f, 9.0f, 0.45f, false
    };

    void friction_effects::setup()
    {
        owner->GetParameter("NearDeathThreshold", &near_death_threshold, 0.7f);
        owner->GetParameter("FlashAlpha", &flash_alpha, 0x40);
        ahead_smoke_emit = 0.02f;
        dash_too_hot_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_TOO_HOT_SGRP"));
        dash_cool_down_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_COOL_DOWN_SGRP"));
        reset();
    }

    void friction_effects::reset()
    {
        smoke_emit_remaining = 0.0f;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        enabled = true;
#endif
    }

    bool friction_effects::runnable(F32 dt)
    {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        return !owner->IsDead();
#else
        return !owner->IsDead() && enabled;
#endif
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    void friction_effects::exit_state()
    {
        for (xModelInstance* m = owner->model; m; m = m->Next) {
            m->RedMultiplier = 1.0f;
            m->BlueMultiplier = 1.0f;
            m->GreenMultiplier = 1.0f;
        }
    }
#endif

    void friction_effects::update(F32 dt)
    {
        F32 friction_2 = xsqr(owner->get_friction());
#if IN_JUL19
        dash_smoke.START_ALPHA = 0.45f * friction_2;
        dash_smoke.SMOKE_ALPHA_DELTA = -0.45f * friction_2;
#else
        dash_smoke.START_ALPHA = 0.65f * friction_2;
        dash_smoke.SMOKE_ALPHA_DELTA = -0.65f * friction_2;
#endif

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        F32 color_scale = 1.0f - 0.3f * friction_2;
        for (xModelInstance* m = owner->model; m; m = m->Next) {
            m->RedMultiplier = 1.0f;
            m->BlueMultiplier = color_scale;
            m->GreenMultiplier = color_scale;
        }
#endif

        z::smoke_trail::emit(smoke_emit_remaining, owner->frame->mat.pos + owner->get_velocity() * ahead_smoke_emit,
                             owner->get_velocity(), dt, &dash_smoke);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (owner->get_friction() > near_death_threshold) {
#else
        if (owner->get_friction() > near_death_threshold && !globals.cmgr) {
#endif
            xColor color = { 0xFF, 0, 0, 0 };
            color.a = flash_alpha * (owner->get_friction() - near_death_threshold) / (1.0f - near_death_threshold);
            xScrFxFade(&color, &color, 0.0f, 1);
#if IN_AUG05
        } else {
            xColor color = { 0xFF, 0, 0, 0 };
            xScrFxFade(&color, &color, 0.0f, 1);
#endif
        }
    }

    static F32 DASH_ACCELERATION = 10.0f;
    static F32 DASH_SLOW_ACCELERATION = 5.0f;
    static F32 DASH_DECELERATION = 10.0f;
    F32 dash_move::GRAVITY = 50.0f;
    F32 dash_move::LOOK_AHEAD = 0.7f;
    F32 dash_move::time_since_start;
    F32 dash_move::SPEED_FAST = 27.0f;
    F32 dash_move::SPEED_NORMAL = 23.0f;
    F32 dash_move::SPEED_SLOW = 20.0f;

    void dash_move::setup()
    {
        owner->GetParameter("TrackCastLookAhead", &LOOK_AHEAD, LOOK_AHEAD);
        owner->GetParameter("Acceleration", &DASH_ACCELERATION, DASH_ACCELERATION);
        owner->GetParameter("Deceleration", &DASH_DECELERATION, DASH_DECELERATION);
        owner->GetParameter("FromSlowAcceleration", &DASH_SLOW_ACCELERATION, DASH_SLOW_ACCELERATION);
        owner->GetParameter("SpeedFast", &SPEED_FAST, SPEED_FAST);
        owner->GetParameter("SpeedNormal", &SPEED_NORMAL, SPEED_NORMAL);
        owner->GetParameter("SpeedSlow", &SPEED_SLOW, SPEED_SLOW);
        owner->GetParameter("Gravity", &GRAVITY, GRAVITY);
        time_since_start = 0.0f;
    }

    void dash_move::reset()
    {
        time_since_start = 0.0f;
    }

    void dash_move::set_rotation_delta(F32 dt)
    {
        xVec3 desired_direction = owner->get_velocity();
        if (!owner->IsFloorColliding()) {
            desired_direction.y = 0.0f;
        }

        if (owner->get_speed() < 0.01f) {
            desired_direction = owner->frame->mat.at;
        }

        desired_direction.safe_normalize(owner->frame->mat.at);
        desired_direction -= owner->frame->mat.up * desired_direction.dot(owner->frame->mat.up);
        desired_direction.safe_normalize(owner->frame->mat.at);

        F32 diff_angle = xacos(desired_direction.dot(owner->frame->mat.at));
        if (desired_direction.dot(owner->frame->mat.right) < 0.0f) {
            diff_angle = -diff_angle;
        }

        owner->frame->mode |= 0x40;

        xQuat new_orientation;
        xQuatFromMat(&new_orientation, &owner->frame->mat);

        xQuat temp;
        xQuatFromAxisAngle(&temp, &owner->frame->mat.up, 3.5f * -diff_angle * dt);
        xQuatMul(&new_orientation, &new_orientation, &temp);
        xQuatToMat(&new_orientation, &owner->frame->mat);
    }

    xVec3 dash_move::get_desired_direction(F32& controller_magnitude)
    {
        F32 x = -globals.pad0->analog1.x, y = -globals.pad0->analog1.y;

        if (gTrcPad[0].state != TRC_PadInserted) {
            x = 0.0f;
            y = 0.0f;
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (globals.player.ControlOff || (globals.pad0->on & k_XPAD_R2)) {
#else
        if (globals.player.ControlOff) {
#endif
            x = 0.0f;
            y = 0.0f;
        }

        F32 angle = xatan2(x, y);

        if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
            x = 0.0f;
        }

        if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
            y = 0.0f;
        }

        if (!x && !y) {
            angle = 0.0f;
        }

        if (angle > M_PI_2 && angle < 3.0f * M_PI / 2.0f) {
            if (angle > M_PI) {
                angle += 2.0f * (3.0f * M_PI / 2.0f - angle);
            } else {
                angle -= 2.0f * (angle - M_PI_2);
            }
        }

        if (angle > 3.0f * M_PI / 2.0f) {
            angle -= 2.0f * M_PI;
        }

        controller_magnitude = y;
        controller_magnitude =
            (controller_magnitude + globals.player.g.AnalogMax) / (2.0f * globals.player.g.AnalogMax);

        if (controller_magnitude < 0.0f) {
            controller_magnitude = 0.0f;
        }

        if (controller_magnitude > 1.0f) {
            controller_magnitude = 1.0f;
        }

        xQuat rot;
        xQuatFromAxisAngle(&rot, &owner->frame->mat.up, -angle);

        xMat3x3 mat;
        xQuatToMat(&rot, &mat);

        xVec3 direction = owner->frame->mat.at;
        xMat3x3RMulVec(&direction, &mat, &direction);
        return direction;
    }

    void dash_move::apply_gravity(F32 dt)
    {
        if (owner->is_cheating()) {
            return;
        }

        xVec3 velocity = owner->get_velocity();
        if (owner->GetJump()) {
            velocity.y = 0.0f;
        } else if (!owner->IsFloorColliding()) {
            velocity.y -= dt * GRAVITY;
        } else {
            velocity -= owner->GetFloorNormal() * MIN(0.0f, velocity.dot(owner->GetFloorNormal()));
        }

        owner->set_velocity(velocity);
    }

    void dash_move::adjust_desired_direction(xVec3& desired_direction, F32 dt)
    {
        xVec3 impulse;
        if (track_system::get_impulse(owner->frame->mat.pos, impulse)) {
            owner->set_impulse(impulse);

            F32 theta = xacos(desired_direction.dot(owner->get_impulse()));
            if (theta > M_PI / 3.0f) {
                F32 u = (M_PI / 3.0f) / theta;
                F32 sin_theta = isin(theta);
                F32 sin_u_theta = isin(u * theta);
                F32 sin_1_u_theta = isin((1.0f - u) * theta);
                desired_direction = owner->get_impulse() * (sin_1_u_theta / sin_theta) +
                                    desired_direction * (sin_u_theta / sin_theta);
            }
        }

        if (owner->get_impulse().dot(desired_direction) < 0.0f) {
            xQuat quat;
            if (owner->frame->mat.right.dot(owner->get_impulse()) > 0.0f) {
                xQuatFromAxisAngle(&quat, &owner->frame->mat.up, -M_PI_4);
            } else {
                xQuatFromAxisAngle(&quat, &owner->frame->mat.up, M_PI_4);
            }

            xMat3x3 mat;
            xQuatToMat(&quat, &mat);
            xMat3x3RMulVec(&desired_direction, &mat, &owner->frame->mat.at);
        }

#if IN_JUL19
        F32 horizontal = xsqrt(1.0f - xsqr(desired_direction.y));
        desired_direction = track_system::get_cast_direction(owner->frame->mat.pos, desired_direction,
                                                             LOOK_AHEAD * owner->get_speed() / MAX(0.1f, horizontal));
#endif
    }

    void dash_move::calculate_velocity(F32 dt)
    {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (globals.player.ControlOff) {
#else
        if (globals.player.ControlOff && !owner->arrived) {
#endif
            return;
        }

        apply_gravity(dt);

        F32 controller_magnitude;
        xVec3 desired_direction = get_desired_direction(controller_magnitude);
        adjust_desired_direction(desired_direction, dt);

        xVec3 velocity = owner->get_velocity();
        controller_magnitude = 2.0f * controller_magnitude - 1.0f;

        F32 speed, impulse;
        if (controller_magnitude > 0.0f) {
            speed = SPEED_FAST * controller_magnitude + SPEED_NORMAL * (1.0f - controller_magnitude);
            impulse = 40.0f * controller_magnitude + 50.0f * (1.0f - controller_magnitude);
        } else {
            speed = SPEED_SLOW * -controller_magnitude + SPEED_NORMAL * (1.0f + controller_magnitude);
            impulse = 60.0f * -controller_magnitude + 50.0f * (1.0f + controller_magnitude);
        }

        if (time_since_start > 0.0f && owner->get_speed() < 0.01f) {
            time_since_start = 0.0f;
        }

        if (!owner->IsFloorColliding()) {
            impulse *= 0.3f;
        }

        time_since_start += dt;

        F32 gravity_component = 0.0f;
        if (!owner->IsFloorColliding()) {
            gravity_component = velocity.y;
            velocity.y = 0.0f;
            owner->set_velocity(velocity);
        }

        if (owner->get_speed() < SPEED_SLOW) {
            speed = MIN(speed, owner->get_speed() + DASH_SLOW_ACCELERATION * dt);
        } else if (owner->get_speed() > speed) {
            speed = MAX(speed, owner->get_speed() - DASH_DECELERATION * dt);
        } else {
            speed = MIN(speed, owner->get_speed() + DASH_ACCELERATION * dt);
        }

        velocity += desired_direction * dt * impulse;
        velocity.safe_normalize(owner->frame->mat.at);
#if !IN_JUL19
        track_system::get_cast_direction(velocity, owner->frame->mat.pos, MAX(5.0f, speed * LOOK_AHEAD));

#if !IN_AUG05 && !IN_AUG10
        const xVec3& impulse_direction = owner->get_impulse();
        F32 impulse_dot = velocity.dot(impulse_direction);
        if (impulse_dot < 0.0f) {
            F32 theta = xacos(impulse_dot);
            F32 u = M_PI_2 / theta;
            F32 sin_theta = isin(theta);
            F32 sin_u_theta = isin(u * theta);
            F32 sin_1_u_theta = isin((1.0f - u) * theta);
            velocity = impulse_direction * (sin_1_u_theta / sin_theta) + velocity * (sin_u_theta / sin_theta);
            velocity.safe_normalize(impulse_direction);
        }
#endif

        xVec3 new_desired_direction = desired_direction;
#if IN_AUG05 || IN_AUG10
        track_system::get_cast_direction(new_desired_direction, owner->frame->mat.pos, MAX(5.0f, speed * LOOK_AHEAD));
#else
        track_system::get_cast_direction(new_desired_direction, owner->frame->mat.pos, 6.0f);
#endif

        xVec3 angle_change = new_desired_direction - desired_direction;
        if (angle_change.length2() < 0.000001f) {
            owner->set_track_cast(player::NONE);
        } else if (angle_change.dot(owner->frame->mat.right) > 0.0f) {
            owner->set_track_cast(player::RIGHT);
        } else {
            owner->set_track_cast(player::LEFT);
        }
#endif

        xVec3 forward = velocity;
        const xVec3& normal = owner->GetFloorNormal();
        xVec3AddScaled(&forward, &normal, -forward.dot(normal));
        forward.safe_normalize(g_Y3);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (owner->IsFloorColliding() && forward.y > velocity.y) {
#else
        if (owner->IsFloorColliding() && forward.dot(owner->frame->mat.up) > velocity.dot(owner->frame->mat.up)) {
#endif
            xVec3ScaleC(velocity, forward, speed);
        } else {
            xVec3ScaleC(velocity, velocity, speed);
        }

        velocity.y += gravity_component;
        owner->set_velocity(velocity);
    }

    void dash_jump::Update(F32 dt)
    {
        ::jump::Update(dt);

        if (State() != FALL_START && State() != FALL) {
            xEntFrame* frame = ZPLAYER->frame;
            F32 dy = y + ZPLAYER->GetFloorPosition()->y - frame->mat.pos.y;
            frame->setDpos().y = dy;
        }
    }

#if !IN_JUL19
    void dash_jump::setup()
    {
        old_fall_gravity = fall_gravity;
        old_fall_gravity_blend_time = fall_gravity_blend_time;
        old_height = height;
    }

    void dash_jump::reset()
    {
        fall_gravity = old_fall_gravity;
        fall_gravity_blend_time = old_fall_gravity_blend_time;
        height = old_height;
    }
#endif

    void dash_jump::set(F32 fall_gravity, F32 fall_gravity_blend_time, F32 height)
    {
        this->fall_gravity = fall_gravity;
        this->fall_gravity_blend_time = fall_gravity_blend_time;
        this->height = height;
    }

    void jump::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "JP_T_Start", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "JP_L_Fall", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.1f, NULL, NULL, NULL);
        xAnimTableNewState(table, "JP_T_Land", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void jump::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "JP_T_Start", "JP_T_Land", anlanded, NULL, AnimTransition_Default, 0, 0.0f, 0.0f,
                                1, 0, 0.05f);
        xAnimTableNewTransition(table, "JP_T_Start", "JP_L_Fall", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0,
                                0, 0.1f);
        xAnimTableNewTransition(table, "JP_L_Fall", "JP_T_Land", anlanded, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.1f);
    }

    bool jump::runnable(F32 dt)
    {
        if (in_state("JP_T_Start", 0.0f, NULL) || in_state("JP_L_Fall", 0.0f, NULL)) {
            return true;
        }

        if (normal_jump.Check()) {
            if (owner->get_current_behavior() == this) {
                enter_state(this);
            }
            return true;
        }

        return in_state("JP_T_Land", dt, NULL);
    }

    void jump::enter_state(const behavior* prev_behavior)
    {
#if !IN_JUL19
        owner->pOneLinerSys->Inform(eOL_JUMP, (void*)NULL, -1.0f);
#endif
        owner->SetJump(&normal_jump);
        set_state("JP_T_Start", 0.15f, NULL);
        stats::add("Jumps", 1.0f);
    }

    void jump::update(F32 dt)
    {
        calculate_velocity(dt);
        set_rotation_delta(dt);
    }

    void jump::setup()
    {
        dash_move::setup();
        normal_jump.Init(owner, "Normal");
#if !IN_JUL19
        normal_jump.setup();
#endif
    }

#if !IN_JUL19
    void jump::reset()
    {
        normal_jump.reset();
    }
#endif

    U32 jump::landed(xAnimTransition* tran, xAnimSingle* anim)
    {
        return owner->IsFloorColliding();
    }

    bool jump::system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                            U32 to_param_widget_id)
    {
        switch (to_event) {
        case eEventSetDashJumpParameters:
            normal_jump.set(to_param[0], to_param[1], to_param[2]);
            break;
        }

        return false;
    }

    static const xVec3 dust_start_offset = { 0.0f, 0.0f, -0.5f };

    void dust::setup()
    {
        texture = (RwTexture*)xSTFindAsset(xStrHash("dash_dust"));
        particle = (dust_particle*)xMEMALLOC(200 * sizeof(dust_particle), 16);

        dust_particle* p = particle;
        for (S32 i = 0; i < 200; i++, p++) {
            p->a = 0.0f;
        }
    }

    bool dust::runnable(F32 dt)
    {
        return !water_behavior.active() && owner->IsFloorColliding();
    }

    void dust::enter_state(const behavior* prev_behavior)
    {
    }

    void dust::update(F32 dt)
    {
        update_particles(dt);
        emit_particles(dt);
        add_particles_to_ptank();
    }

    void dust::update_particles(F32 dt)
    {
        F32 owner_x = owner->get_velocity().x, owner_z = owner->get_velocity().z;

        dust_particle* p = particle;
        dust_particle* end = p + 200;
        while (p != end) {
            if (p->a > 1.0f / 255.0f) {
                p->pos += p->vel * dt;
                p->a += -0.2f * dt;
                p->size += 5.0f * dt;
                p->rot += p->rot_change * dt;
                p->rot = xrmod(M_PI + p->rot) - M_PI;
                p->vel.y = MAX(0.0f, p->vel.y - p->vel_change * dt);
                p->vel.x = CLAMP(p->vel.x - p->vel_change * dt, 0.0f, owner_x);
                p->vel.z = CLAMP(p->vel.z - p->vel_change * dt, 0.0f, owner_z);
            }
            p++;
        }
    }

    void dust::emit_particles(F32 dt)
    {
        xVec3 current_position = owner->frame->mat.pos + owner->get_velocity() * dt;
        F32 remaining = emit_remaining + 100.0f * dt;
        xVec3 position_delta = (current_position - last_position) / dt;

        xVec3 inheret_velocity = position_delta;
        inheret_velocity -= owner->frame->mat.at * 7.0f;
        inheret_velocity.y = MIN(0.0f, inheret_velocity.y);

        xVec3 offset = dust_start_offset;
        xMat3x3RMulVec(&offset, &owner->frame->mat, &offset);

        F32 intensity = MIN(1.0f, (owner->get_speed() - 20.0f) / 14.0f);
        if (intensity < 0.0f) {
            return;
        }

        F32 time_offset = emit_remaining / 100.0f;
        F32 time_passed = dt - time_offset;

        dust_particle* p = particle;
        dust_particle* end = p + 200;
        while (remaining > 1.0f) {
            while (p != end && p->a > 1.0f / 255.0f) {
                p++;
            }

            if (p == end) {
                break;
            }

            p->a = 0.25f * intensity + -0.2f * time_passed;
            p->size = 0.6f * xurand() + 5.0f * time_passed;
            p->rot = 0.0f;
            p->vel_change = 50.0f;
            p->rot_change = -90.0f + 180.0f * xurand();

            F32 theta = M_PI_2 * (2.0f * xurand()) - M_PI_2;
            p->vel.assign(isin(theta), icos(theta), 0.0f);
            xMat3x3RMulVec(&p->vel, &owner->frame->mat, &p->vel);
            p->vel *= 8.0f * xurand();
            p->vel.y = MAX(2.5f, p->vel.y);
            xVec3Add(&p->vel, &p->vel, &inheret_velocity);
            xVec3AddScaled(p->pos, last_position, position_delta, time_offset);
            xVec3AddScaled(p->pos, p->pos, p->vel, time_passed);
            xVec3Add(p->pos, offset);
            p->pos.y += 0.3f;

            time_passed -= 0.01f;
            time_offset += 0.01f;
            remaining -= 1.0f;
            p++;
        }

        emit_remaining = remaining;
        last_position = current_position;
    }

    void dust::add_particles_to_ptank()
    {
        ptank_pool__pos_color_size_rot pool;
        pool.rs.texture = texture;
        pool.rs.src_blend = rwBLENDSRCALPHA;
        pool.rs.dst_blend = rwBLENDINVSRCALPHA;
        pool.rs.flags = 0;
        pool.reset();

        dust_particle* p = particle;
        dust_particle* end = p + 200;
        while (p != end) {
            if (p->a > 1.0f / 255.0f) {
                RwSphere sphere;
                sphere.center = *(RwV3d*)&p->pos;
                sphere.radius = p->size;
                if (RwCameraFrustumTestSphere(xglobals->screen->icam, &sphere)) {
                    pool.next();
                    if (!pool.valid()) {
                        break;
                    }

                    *pool.pos = p->pos;
                    pool.color->b = 0xFF;
                    pool.color->g = 0xFF;
                    pool.color->r = 0xFF;
                    pool.color->a = 255.0f * p->a;
                    pool.SetRot(p->rot);
                    pool.size->assign(p->size, p->size);
                }
            }
            p++;
        }

        pool.flush();
    }

    void run::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "RN_L_Run", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
        xAnimTableNewState(table, "RN_L_Run", AnimState_EndLoop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    }

    void run::enter_state(const behavior* prev_behavior)
    {
        set_state("RN_L_Run", 0.15f, NULL);
        owner->model->Anim->Single->BilinearLerp[0] = 1.0f;
        owner->model->Anim->Single->BilinearLerp[1] = get_target_y_lean();
        turn_lean_v = 0.0f;
        speed_lean_v = 0.0f;
    }

    bool run::runnable(F32 dt)
    {
        return true;
    }

    F32 run::get_target_x_lean()
    {
        F32 x = globals.pad0->analog1.x;
        if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
            x = 0.0f;
        }

        x /= globals.player.g.AnalogMax;

#if !IN_JUL19
        if (!in_ft01) {
            if ((x > 0.0f && owner->get_track_cast() == player::RIGHT) ||
                (x < 0.0f && owner->get_track_cast() == player::LEFT)) {
                x = 0.0f;
            }
        }
#endif

        return 1.0f + x;
    }

    F32 run::get_target_y_lean()
    {
        F32 y = -(F32)globals.pad0->analog1.y;
        if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
            y = 0.0f;
        }

        y /= globals.player.g.AnalogMax;
        return 2.0f + y;
    }

    void run::update(F32 dt)
    {
        calculate_velocity(dt);
        set_rotation_delta(dt);

        F32& turn_lean = owner->model->Anim->Single->BilinearLerp[0];
        xCam::spring_interp(turn_lean, turn_lean_v, turn_lean, get_target_x_lean(), dt, turn_lean_k);

        F32& speed_lean = owner->model->Anim->Single->BilinearLerp[1];
        F32 target_lean;
        if (owner->get_speed() < animation_very_slow_speed) {
            target_lean = slow_adjust_multiplier * (owner->get_speed() / animation_very_slow_speed);
        } else if (owner->get_speed() > animation_boost_speed) {
            target_lean = 3.0f;
        } else {
            target_lean = get_target_y_lean();
        }

        xCam::spring_interp(speed_lean, speed_lean_v, speed_lean, target_lean, dt, speed_lean_k);
    }

    void run::setup()
    {
        dash_move::setup();
        owner->GetParameter("AnimationVerySlowSpeed", &animation_very_slow_speed, 15.0f);
        owner->GetParameter("AnimationBoostSpeed", &animation_boost_speed, 30.0f);
        owner->GetParameter("SpeedLeanK", &speed_lean_k, 15.0f);
        owner->GetParameter("DirectionLeanK", &turn_lean_k, 7.0f);
        owner->GetParameter("VerySlowAdjustSpeed", &slow_adjust_multiplier, 0.2f);
#if !IN_JUL19
        owner->GetParameter("UseVelocipod", &in_ft01, false);
#endif
    }

    // UNUSED: needed to match (speculative code)
    void proximity::update(F32 dt)
    {
    }

    bool car_check::operator()(xEnt& ent)
    {
        xCollis coll;
        xBoundHitsBound(&bound, &ent.bound, &coll);
        if ((coll.flags & k_HIT_IT) && ent.baseType == eBaseTypeNPC) {
            zNPC::common& npc = (zNPC::common&)ent;
            if (npc.get_type() == NPC_TYPE_CAR) {
                zNPC::car& npc_car = (zNPC::car&)npc;
                if (xEntIsVisible(&npc_car) && xEntIsEnabled(&npc_car) && !npc_car.started()) {
                    xVec3 direction = npc_car.frame->mat.pos - owner->frame->mat.pos;
                    if (direction.dot(owner->frame->mat.at) > 0.0f) {
                        F32 distance = direction.length();
                        if (distance < npc_car.get_active_radius()) {
                            F32 toParam[1] = { 0.0f };
                            zEntEvent(owner, &npc_car, eEventCarStart, toParam);
                        }
                    }
                } else if (xEntIsVisible(&npc_car) && xEntIsEnabled(&npc_car) && npc_car.started()) {
                    xVec3 direction = npc_car.frame->mat.pos - owner->frame->mat.pos;
                    if (direction.dot(owner->frame->mat.at) < 0.0f &&
                        (*xEntGetPos(&npc_car) - *xEntGetPos(owner)).length2() > xsqr(100.0f)) {
                        npc_car.kill();
                    }
                }
            }
        }
        return true;
    }

    void car_check::update(F32 dt)
    {
        bound.type = k_XBOUNDTYPE_SPHERE;
        bound.sph.center = owner->frame->mat.pos + owner->frame->getDpos();
        bound.sph.r = 400.0f;
        xQuickCullForBound(&bound.qcd, &bound);
        xGridCheckBound(npcs_grid, bound, bound.qcd, *this);
    }

    DECOMP_FORCEACTIVE("stop1")

    void sink::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SK_S_Death", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void sink::enter_state(const behavior* prev_behavior)
    {
#if IN_JUL19
        owner->kill();
#endif
        set_state("SK_S_Death", 0.15f, NULL);
    }

    void sink::setup()
    {
        behavior::setup();
        sinking = false;
    }

    void sink::update(F32 dt)
    {
#if !IN_JUL19
        if (owner->CanTakeDamage() && in_state("SK_S_Death", 0.0f, NULL)) {
            owner->kill();
        }
#endif

        owner->set_velocity(g_O3);
    }

    void sink::reset()
    {
        behavior::reset();
        sinking = false;
    }

    void sink::start()
    {
        sinking = true;
    }

    bool sink::runnable(F32 dt)
    {
        return sinking && owner->CanTakeDamage();
    }

    bool chase_lasers::system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                    xBase* to_param_widget, U32 to_param_widget_id)
    {
        switch (to_event) {
        case eEventDashChaseLasersOff:
            shots_on = false;
            break;
        case eEventDashChaseLasersOn:
            shots_on = true;
            break;
        }

        return false;
    }

    bool chase_lasers::runnable(F32 dt)
    {
        return shots_on;
    }

    void chase_lasers::setup()
    {
#if IN_AUG10
        explosion[0] = zExplosion::find_type(xStrHash("Default Smoke Large"));
        explosion[1] = zExplosion::find_type(xStrHash("Default Smoke Large"));
        explosion[2] = zExplosion::find_type(xStrHash("Default Smoke Large"));
#elif !IN_JUL19 && !IN_AUG05
        explosion[0] = zExplosion::find_type(xStrHash("Dash Laser Fire"));
        explosion[1] = zExplosion::find_type(xStrHash("Dash Laser Fire"));
        explosion[2] = zExplosion::find_type(xStrHash("Dash Laser Fire"));
#endif
        reset();
    }

    void chase_lasers::reset()
    {
        shots_left = 0;
        next_burst_time = 0.0f;
        next_shot_time = 0.0f;
#if IN_AUG10
        rockets_left = 3;
#elif !IN_JUL19 && !IN_AUG05
        rockets_left = 2;
#endif
        shots_on = false;
    }

    xVec3 chase_lasers::get_random_offset(F32 t)
    {
        xVec3 offset = { 0.0f, 0.0f, 0.0f };
        offset.x = t * (xurand() - 0.5f);
        offset.y = t * (xurand() - 0.5f);
        offset.z = t * (xurand() - 0.5f);
        return offset;
    }

    static const xColor LASER_COLOR = { 0xFF, 0x9B, 0x00, 0xFF };

    void chase_lasers::update(F32 dt)
    {
        next_burst_time -= dt;
        next_shot_time -= dt;

        if (next_burst_time < 0.0f) {
#if !IN_JUL19 && !IN_AUG05
            while (rockets_left > 0) {
                rockets_left--;

                xVec3 start = owner->frame->mat.pos - owner->frame->mat.at * 5.0f + owner->frame->mat.up * 6.0f +
                              owner->frame->mat.right * 10.0f * (xurand() - 0.5f);
                rocket_point[rockets_left] = ZPLAYER->frame->mat.pos + ZPLAYER->frame->mat.at * 40.0f +
                                             ZPLAYER->frame->mat.right * 160.0f * (xurand() - 0.5f);

                z::rocket r(&rocket_point[rockets_left], 1.0f, owner, start, owner->frame->mat.at, 3.0f,
                            50.0f + owner->get_speed());
                z::rocket::add(r);
            }
#endif

            if (next_shot_time < 0.0f) {
                shots_left--;
                if (shots_left <= 0) {
                    random_start_offset = get_random_offset(5.0f) + owner->get_camera().mat.up * 2.0f +
                                          owner->get_camera().mat.at * (-5.0f + -7.0f * xurand());
                    random_end_offset = get_random_offset(5.0f);
                    shots_left = 6.0f + 6.0f * xurand();
#if !IN_JUL19 && !IN_AUG05
                    rockets_left = 2.0f * xurand();
#endif
                    next_burst_time = 1.5f * xurand();
                } else {
                    xVec3 start = owner->get_camera().mat.pos + random_start_offset;
                    xVec3 end = owner->frame->mat.pos + owner->frame->mat.at * 26.0f + random_end_offset;
                    xVec3 direction = end - start;
                    direction.safe_normalize(owner->frame->mat.at);

                    if (shots_left & 1) {
                        start += owner->get_camera().mat.right * 0.7f;
                    } else {
                        start -= owner->get_camera().mat.right * 0.7f;
                    }

                    z::laser new_laser(NULL, start, direction, 70.0f, 2.0f, 0.25f, 10, 0.2f, 150.0f, 5.0f, 0, true,
                                       LASER_COLOR);
#if !IN_JUL19 && !IN_AUG05
                    new_laser.make_explosive(explosion[(S32)(3.0f * xurand())]);
#endif
                    z::laser::add(new_laser);
                    next_shot_time = 0.05f;
                }
            }
        }
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    void timer::set_checkpoint()
    {
        if (time > 0.0f) {
            xSndMgrPlay(xSndMgrGetSoundGroup("CHECKPOINT_SGRP"), 0, NULL);
            if (zHud::DashMeter::pDashMeter) {
                zHud::DashMeter::pDashMeter->setCheckpoint();
            }
        }
    }
#endif

    void timer::set_offset(zHud::DashMeter::eDashMeterLayer layer, F32 offset)
    {
#if IN_JUL19
        F32 center = dash_position;
        if (center < inner_radius) {
            center = inner_radius;
        } else if (center > 1.0f - inner_radius) {
            center = 1.0f - inner_radius;
        }

        offset = (offset - center) / (2.0f * inner_radius);
        F32 min_offset = -outer_radius / (2.0f * inner_radius);
        F32 max_offset = outer_radius / (2.0f * inner_radius);
        if (offset < min_offset || offset > max_offset) {
            return;
        }

        dash_meter->setOffset(layer, CLAMP(0.5f + offset, 0.0f, 1.0f));
#else
        F32 relative_offset = (offset - dash_position) / (2.0f * inner_radius);
        offset = relative_offset + dash_position;
        if (offset > 0.0f && offset < 1.0f) {
            dash_meter->setOffset(layer, CLAMP(offset, 0.0f, 1.0f));
        }
#endif
    }

    void timer::update(F32 dt)
    {
        following_npc_position += dt * ((next_point - following_npc_position) / time);

#if IN_JUL19
        time -= dt;

        if (time < 10.0f) {
            xSndMgrPlay(dash_low_on_time_soundgroup, 0, NULL);
        }
#elif IN_AUG05 || IN_AUG10
        time -= dt;

        bool low_on_time = time < 10.0f;
        if (low_on_time)
            xSndMgrPlay(dash_low_on_time_soundgroup, 0, NULL);
        dash_meter->setCountdownFlashingRed(low_on_time);
#else
        if (!owner->IsDead()) {
            time -= dt;
        }

        if (time < 10.0f) {
            if (!xSndMgrIsPlaying(dash_low_on_time_sound)) {
                dash_meter->setCountdownFlashingRed(100.0f);
                dash_low_on_time_sound = xSndMgrPlay(dash_low_on_time_soundgroup, 0, NULL);
            }
        } else if (xSndMgrIsPlaying(dash_low_on_time_sound)) {
            xSndMgrStop(dash_low_on_time_sound);
            dash_meter->reset();
        }
#endif

        F32 relative_dash_position = 0.0f;
        if (spline) {
            F32 distance;
            spline->project_point(owner->frame->mat.pos, &u, &distance, u);
            if (direction == FORWARD) {
                relative_dash_position = (u - spline->start()) / (spline->end() - spline->start());
            } else {
                relative_dash_position = (spline->end() - u) / (spline->end() - spline->start());
            }
        }

        dash_position = reached_point + relative_dash_position * (next_point - reached_point);
#if IN_JUL19
        set_offset(zHud::DashMeter::DASH, dash_position);
        dash_meter->setOffset(zHud::DashMeter::VELOCIPOD, -1.0f);
        dash_meter->setOffset(zHud::DashMeter::BUS, -1.0f);
#else
        dash_meter->setOffset(zHud::DashMeter::DASH, dash_position);

        if (time < 0.0f && !owner->IsDead() && owner->CanTakeDamage()) {
#if IN_AUG05 || IN_AUG10
            owner->kill();
            owner->get_camera().freeze();
#else
            owner->add_friction(1.0f);
            friction_effects_state.disable();
            if (!use_velocipod) {
                friction_death_state.set_out_of_time();
                if (!use_velocipod) {
                    out_of_time = true;
                }
            }
#endif
            zEntEvent(owner, eEventDashOutOfTime);
        }
#endif

        if (use_velocipod) {
            shot_time -= dt;
#if IN_JUL19
            if (shots_left > 0 && shot_time <= 0.0f && following_npc_position > dash_position) {
#else
            if (shots_left > 0 && shot_time <= 0.0f && time < 0.0f) {
#endif
                owner->add_friction(1.0f);
                xVec3 start = owner->frame->mat.pos - owner->frame->mat.at * 5.0f + owner->frame->mat.up * 2.0f;
#if IN_JUL19
                z::rocket r(&ZPLAYER->frame->mat.pos, 1.0f, owner, start, owner->frame->mat.at, 1000.0f,
                            10.0f + owner->get_speed());
#else
                z::rocket r(&ZPLAYER->frame->mat.pos, 1.0f, owner, start, owner->frame->mat.at, 1000.0f,
                            owner->get_speed());
#endif
                z::rocket::add(r);
                shot_time = 0.3f;
                shots_left--;
            }

#if IN_JUL19
            set_offset(zHud::DashMeter::VELOCIPOD, CLAMP(following_npc_position, 0.0f, dash_position));
        } else {
            set_offset(zHud::DashMeter::BUS, CLAMP(following_npc_position, 0.0f, 1.0f));
#endif
        }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (out_of_time) {
            dash_meter->setSpeed(0);
            dash_meter->setTimeRemaining(8, 0, 0);
            return;
        }
#endif

        dash_meter->setOffset(zHud::DashMeter::STARTFINISH, -1.0f);
        set_offset(zHud::DashMeter::STARTFINISH, 0.0f);
        set_offset(zHud::DashMeter::STARTFINISH, 1.0f);
        dash_meter->setOffset(zHud::DashMeter::CHECKPOINT_NEXT, -1.0f);
#if IN_JUL19
        set_offset(zHud::DashMeter::CHECKPOINT_NEXT, reached_point);
        set_offset(zHud::DashMeter::CHECKPOINT_NEXT, next_point);
#else
        dash_meter->setOffset(zHud::DashMeter::CHECKPOINT_PREV, -1.0f);

        if (reached_point > 0.0f && reached_point < 1.0f) {
            set_offset(zHud::DashMeter::CHECKPOINT_PREV, reached_point);
        }

        if (next_point > 0.0f && next_point < 1.0f) {
            set_offset(zHud::DashMeter::CHECKPOINT_NEXT, next_point);
        }
#endif

        set_offset(zHud::DashMeter::PROGRESS, dash_position);
        dash_meter->setPercentText(100.0f * dash_position);

        F32 speed = 1.5f * (2.2369363f * owner->get_speed());
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (xSTGetLocalizationEnum() != eRegionUS) {
            speed *= 1.6f;
        }
#endif

        if (stats::get("Max Speed") < speed) {
            stats::set("Max Speed", speed);
        }

        stats::add("Total Speed", speed * dt);
        stats::add("Total Speed Time", dt);
        stats::set("Average Speed", stats::get("Total Speed") / stats::get("Total Speed Time"));

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (xSTGetLocalizationEnum() != eRegionUS) {
            speed *= 1.6f;
        }
#endif
        dash_meter->setSpeed(speed);

#if IN_JUL19
        U32 minutes = time / 60.0f;
        U32 seconds = time - 60.0f * minutes;
        dash_meter->setTimeRemaining(0, minutes, seconds);
#else
        if (use_velocipod) {
            S32 minutes = time / 60.0f;
            S32 seconds = time - 60.0f * minutes;
            dash_meter->setTimeRemaining(0, MAX(0, minutes), MAX(0, seconds));
        } else {
            F32 use_time = 28800.0f - MAX(0.0f, time);
            S32 hours = use_time / 3600.0f;
            S32 minutes = (use_time - 3600.0f * hours) / 60.0f;
            dash_meter->setTimeRemaining(hours, minutes, (S32)(use_time - 3600.0f * hours - 60.0f * minutes));
        }
#endif
    }

    void timer::reset()
    {
        dead = false;
        following_npc_position = reached_point - 0.02f;
#if IN_JUL19
        time = last_time;
#endif
        shot_time = 0.0f;
        shots_left = 3;
#if !IN_JUL19
        u = start_u;
#endif
#if IN_AUG05 || IN_AUG10
        if (use_velocipod)
            time = last_time;
#elif !IN_JUL19
        xSndMgrStop(dash_low_on_time_sound);
        dash_meter->reset();
        if (use_velocipod || out_of_time) {
            time = last_time;
        }
        out_of_time = false;
#endif
    }

    void timer::setup()
    {
        dash_meter = new (eMemStaticType_0, 0) zHud::DashMeter();
        zHud::hud_system::instance().add(dash_meter);
        owner->GetParameter("UseVelocipod", &use_velocipod, false);
        owner->GetParameter("InnerHUDRadius", &inner_radius, 10.0f);
        owner->GetParameter("OuterHUDRadius", &outer_radius, 13.0f);
        inner_radius /= 100.0f;
        outer_radius /= 100.0f;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        out_of_time = false;
#endif
        dead = false;
        following_npc_position = -0.02f;
        spline = NULL;
        shot_time = 0.0f;
        shots_left = 3;
#if !IN_JUL19
        time = 0.0f;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        dash_low_on_time_sound = XSNDMGR_INVALID_SND_HANDLE;
#endif
        dash_low_on_time_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_LOW_ON_TIME_SGRP"));
    }

    bool timer::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventDashTimerSet:
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            if (following_npc_position > dash_position) {
                dead = true;
                zEntEvent(owner, eEventDashOutOfTime);
            } else {
                zEntEvent(owner, eEventDashNotOutOfTime);
            }
#else
            if (!use_velocipod && toParam[1] == last_time)
                return false;
#endif

            spline = (x::NURBS*)toParamWidget;
            if (spline) {
                xVec3 start = spline->evaluate(spline->start());
                xVec3 end = spline->evaluate(spline->end());
                if ((owner->frame->mat.pos - start).length2() < (owner->frame->mat.pos - end).length2()) {
                    direction = FORWARD;
                    start_u = spline->start();
                } else {
                    direction = BACKWARD;
                    start_u = spline->end();
                }
                F32 distance;
                spline->project_point(owner->frame->mat.pos, &u, &distance, start_u);
            }

#if IN_JUL19
            time = toParam[1];
            last_time = time;
#else
            if (toParam[1] != 0.0f) {
#if IN_AUG05 || IN_AUG10
                time += toParam[1];
#else
                if (use_velocipod)
                    time += toParam[1];
                else
                    time = MAX(toParam[1], time);
#endif
                last_time = toParam[1];
            }
#endif

            if (xfeq0(toParam[0] / 100.0f - next_point))
                break;

            reached_point = next_point;
            next_point = toParam[0] / 100.0f;
            break;
        }

        return false;
    }

    static F32 WALL_HIT_FRICTION_ADD;
    static F32 MIN_SLOW_SPEED = 10.0f;
    static F32 HIT_SPEED_SLOW = 2.0f;
    static zNPC::light_dust::config dust_config;

    void wall_hit::reset()
    {
        behavior::reset();
        last_position = owner->frame->mat.pos;
        hit = false;
        last_collision_trip = false;
#if !IN_JUL19
        damage_wait_time = 0.0f;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        object_collision = true;
#endif
    }

    void wall_hit::setup()
    {
        behavior::setup();
        last_position = owner->frame->mat.pos;
        owner->GetParameter("WallHitFriction", &WALL_HIT_FRICTION_ADD, WALL_HIT_FRICTION_ADD);
        owner->GetParameter("MinSlowSpeed", &MIN_SLOW_SPEED, MIN_SLOW_SPEED);
        owner->GetParameter("HitSpeedSlow", &HIT_SPEED_SLOW, HIT_SPEED_SLOW);
        rumble_effect = (xRumble::effect*)zSceneFindObject(xStrHash("DASH_WALL_HIT_RUMBLE"));
        hit = false;
        last_collision_trip = false;
        dash_impact_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_IMPACT_SGRP"));
        dust_emit_time = 0.2f;

        zNPC::light_dust::setup();
        dust_config = zNPC::light_dust::default_config;
        dust_config.emit_rate = 100.0f;
        dust_config.fade_start = 0.4f;
        dust_config.max_life = 0.6f;
        dust_config.max_size = 0.4f;
        dust_config.min_life = 0.6f;
        dust_config.min_size = 0.3f;
        dust_config.size_delta = 2.0f;
        dust_config.size_delta = 2.0f;
        dust_config.slow = 20.0f;
        dust_config.velocity_min = 4.0f;
        dust_config.velocity_max = 4.0f;

#if !IN_JUL19
        damage_wait_time = 0.0f;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        object_collision = true;
#endif
    }

#if !IN_JUL19 && !IN_AUG05
    void wall_hit::exit_state()
    {
        hit = false;
    }
#endif

    void wall_hit::register_collision(const SphereCollisionResults& scene_collide)
    {
        if (scene_collide.optr) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            object_collision = true;
#endif

            bool is_sticky = false;
            xSurface* surface = owner->GetFloorSurface();
            zSurfaceProps* prop;
            if (surface && surface->moprops && (prop = zSurfaceGetProps(surface)) && prop->asset &&
                prop->asset->dash_attach) {
                is_sticky = true;
            }

            if (!is_sticky) {
                zCombatDamage((xEnt*)scene_collide.optr,
                              zCombatDamageInfo(owner, 20, zHS_THROW, zHT_GENERAL, owner->get_velocity(),
                                                scene_collide.contact, xVec3::m_Null));

#if IN_JUL19 || IN_AUG05 || IN_AUG10
                F32 current_speed = owner->get_speed();
                xVec3 velocity;
                if (current_speed) {
                    velocity = owner->get_velocity() / current_speed;
                }

                owner->set_velocity(velocity * MAX(MIN_SLOW_SPEED, owner->get_speed() - HIT_SPEED_SLOW));
#else
                if (((xEnt*)scene_collide.optr)->asset->modelInfoID == HASH_coneTraffic_ld_MINF) {
                    last_collision_trip = true;
                }
#endif
            }
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        last_collision_trip = false;
#endif
        xSurface* surface = zSurfaceGetSurface(scene_collide.oid, scene_collide.optr, scene_collide.mptr);
        if (zSurfaceGetProps(surface)) {
            zSurfAssetIN* asset = zSurfaceGetProps(surface)->asset;
            if (asset && (asset->dash_impact_type == 2 || asset->dash_impact_type == 3)) {
                last_collision_trip = true;
            }
        }
    }

    bool wall_hit::damage(zCombatDamageInfo& damageInfo)
    {
#if IN_JUL19
        impact_point = owner->frame->mat.pos + owner->frame->mat.up * 0.7f;
        impact_normal = owner->frame->mat.at;
        dust_emit_remaining = 0.0f;
        time = dust_emit_time;
        speed = -owner->get_speed();
        slow = speed;
        if (rumble_effect) {
            xRumble::Manager::Get().Add(xglobals->pad0, rumble_effect);
        }

        owner->add_friction(WALL_HIT_FRICTION_ADD);
        hit = true;
#else
#if IN_AUG05 || IN_AUG10
        if (damage_wait_time < 0.0f) {
#else
        if (damage_wait_time < 0.0f && owner->CanTakeDamage()) {
#endif
            damage_wait_time = 0.5f;

            F32 current_speed = owner->get_speed();
            xVec3 velocity;
            if (current_speed) {
                velocity = owner->get_velocity() / current_speed;
            }

            owner->set_velocity(velocity * MAX(MIN_SLOW_SPEED, owner->get_speed() - 10.0f));
            owner->add_friction(0.5f);
            xSndMgrPlay(dash_impact_soundgroup, 0, NULL);

#if !IN_AUG05 && !IN_AUG10
            speed = -MIN(15.0f, owner->get_speed());
            slow = speed;
            if (rumble_effect) {
                xRumble::Manager::Get().Add(xglobals->pad0, rumble_effect);
            }

            owner->add_friction(WALL_HIT_FRICTION_ADD);
            impact_point = owner->frame->mat.pos + owner->frame->mat.up * 0.7f;
            impact_normal = owner->frame->mat.at;
            dust_emit_remaining = 0.0f;
            time = dust_emit_time;
            if (damageInfo.source != zHS_FIRE) {
                hit = true;
            }
#endif
        }
#endif

        return true;
    }

    void wall_hit::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "WH_T_Smack", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "WH_T_SmackSink", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void wall_hit::enter_state(const behavior* prev_behavior)
    {
        if (water_state.active()) {
            set_state("WH_T_SmackSink", 0.15f, NULL);
        } else {
            set_state("WH_T_Smack", 0.15f, NULL);
        }

#if IN_JUL19
        if (owner->CanTakeDamage()) {
#else
        if (owner->CanTakeDamage() && !gCheats.noDashDamage &&
            (in_state("WH_T_Smack", 0.0f, NULL) || in_state("WH_T_SmackSink", 0.0f, NULL))) {
#endif
            owner->kill();
        }

        xSndMgrPlay(dash_impact_soundgroup, 0, NULL);
#if IN_JUL19 || IN_AUG05
        hit = false;
#endif
    }

    void wall_hit::update(F32 dt)
    {
#if !IN_JUL19 && !IN_AUG05
        if (in_state("WH_T_Smack", 0.0f, NULL) || in_state("WH_T_SmackSink", 0.0f, NULL)) {
            hit = false;
        }
#endif

        if (speed > 0.0f) {
            calculate_velocity(dt);
            set_rotation_delta(dt);
            speed += 5.0f * dt;
        } else {
            apply_gravity(dt);
            speed -= dt * slow;
            if (xabs(speed) < 2.0f) {
                speed = 0.0f;
            }

            F32 y_component = owner->get_velocity().y;
            xVec3 new_velocity = owner->frame->mat.at * speed;
            new_velocity.y = y_component;
            owner->set_velocity(new_velocity);
        }

        time -= dt;
        if (time > 0.0f) {
            zNPC::light_dust::emit(impact_point, impact_normal, dust_emit_remaining, g_O3, dt, &dust_config);
        }
    }

    bool wall_hit::runnable(F32 dt)
    {
#if !IN_JUL19
        damage_wait_time -= dt;
#endif

#if IN_JUL19 || IN_AUG05
        if (owner->get_speed() > 3.0f && !globals.player.ControlOff &&
            owner->get_dpos_diff() > 0.4f * owner->get_speed() && !last_collision_trip) {
#elif IN_AUG10
        if (owner->get_speed() > 3.0f && !globals.player.ControlOff &&
            (owner->get_dpos_diff() > 0.4f * owner->get_speed() || owner->get_dpos_diff() > 10.0f) &&
            !last_collision_trip) {
            if (owner->frame->mat.up.y < 0.0f) {
                owner->upside_down_air = true;
                return false;
            }
#else
        if (owner->get_speed() > 3.0f && !globals.player.ControlOff &&
            (owner->get_dpos_diff() > MIN_DPOS_DIFF_PERCENT * owner->get_speed() || owner->get_dpos_diff() > 10.0f) &&
            !last_collision_trip) {
#endif
            speed = -MIN(15.0f, owner->get_speed());
            slow = speed;
            if (rumble_effect) {
                xRumble::Manager::Get().Add(xglobals->pad0, rumble_effect);
            }

            owner->add_friction(WALL_HIT_FRICTION_ADD);
            impact_point = owner->frame->mat.pos + owner->frame->mat.up * 0.7f;
            impact_normal = owner->frame->mat.at;
            dust_emit_remaining = 0.0f;
            time = dust_emit_time;
            hit = true;
#if IN_JUL19 || IN_AUG05
            if (owner->get_current_behavior() == this) {
                enter_state(this);
            }
#endif
        }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        object_collision = false;
        last_collision_trip = false;
#endif

        return hit || in_state("WH_T_Smack", dt, NULL) || in_state("WH_T_SmackSink", dt, NULL) ||
               (owner->get_current_behavior() == this && owner->IsDead());
    }

    void friction_death::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "FD_S_Death", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        xAnimTableNewState(table, "FD_S_DeathOutOfTime", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
#endif
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    F32 friction_death::start_fade_time()
    {
        if (in_state("FD_S_DeathOutOfTime", 0.0f, NULL)) {
            return owner->model->Anim->Single->State->Data->Duration - 0.5f;
        }

        if (in_state("FD_S_Death", 0.0f, NULL)) {
            return 0.5f;
        }

        return 10000.0f;
    }

    void friction_death::setup()
    {
        reset();
    }

    void friction_death::reset()
    {
        out_of_time = false;
    }
#endif

    void friction_death::enter_state(const behavior* prev_behavior)
    {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        set_state("FD_S_Death", 0.15f, NULL);
#else
        if (out_of_time) {
            set_state("FD_S_DeathOutOfTime", 0.15f, NULL);
        } else {
            set_state("FD_S_Death", 0.15f, NULL);
        }
#endif

        speed = owner->get_speed();
        slow = speed / 1.4f;
#if IN_JUL19
        owner->kill();
#endif
    }

    void friction_death::update(F32 dt)
    {
#if IN_AUG05 || IN_AUG10
        if (in_state("FD_S_Death", 0.0f, NULL))
            owner->kill();
#elif !IN_JUL19
        if (in_state("FD_S_Death", 0.0f, NULL) || in_state("FD_S_DeathOutOfTime", 0.0f, NULL)) {
            owner->kill();
        }
#endif

        owner->set_velocity(owner->frame->mat.at * speed);
        apply_gravity(dt);
        speed = MAX(0.0f, speed - dt * slow);
    }

    bool friction_death::runnable(F32 dt)
    {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (in_state("FD_S_Death", 0.0f, NULL))
#else
        if (in_state("FD_S_Death", 0.0f, NULL) || in_state("FD_S_DeathOutOfTime", 0.0f, NULL))
#endif
            owner->add_friction(1.0f);

#if IN_JUL19
        return owner->get_friction() > 0.95f && ZPLAYER->CanTakeDamage();
#elif IN_AUG05 || IN_AUG10
        return owner->get_friction() > 0.95f && ZPLAYER->CanTakeDamage() && owner->Get_floor_collision();
#else
        return owner->get_friction() >= 0.95f && ZPLAYER->CanTakeDamage();
#endif
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    void cheat::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CH_L_Default", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    bool cheat::runnable(F32 dt)
    {
        if (((globals.pad0->on & k_XPAD_L2) && (globals.pad0->pressed & k_XPAD_R2)) ||
            ((globals.pad0->on & k_XPAD_R2) && (globals.pad0->pressed & k_XPAD_L2))) {
            if (globals.bAllowMasterCheats) {
                if (active) {
                    owner->collis->chk =
                        k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;
                    active = false;
                } else {
                    owner->collis->chk = k_XENT_COLLTYPE_NONE;
                    active = true;
                }
            }
        }

        return active;
    }

    void cheat::setup()
    {
        active = false;
    }

    xVec3 cheat::get_desired_direction(F32 dt)
    {
        F32 x = -globals.pad0->analog1.x, y = -globals.pad0->analog1.y;
        F32 angle = xatan2(x, y);

        if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
            x = 0.0f;
        }

        if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
            y = 0.0f;
        }

        if (!x && !y) {
            angle = 0.0f;
        }

        xQuat rot;
        xQuatFromAxisAngle(&rot, &globals.cam->mat.up, -angle);
        xMat3x3 rot_mat;
        xQuatToMat(&rot, &rot_mat);
        xVec3 direction = globals.cam->mat.at;
        xMat3x3RMulVec(&direction, &rot_mat, &direction);

        xMat3x3 basis;
        basis.up = owner->frame->mat.up;
        basis.right.assign(1.0f, 0.0f, 0.0f);
        if (xabs(basis.up.dot(globals.cam->mat.right)) > icos(M_PI_4)) {
            if (basis.up.dot(globals.cam->mat.right) > 0.0f) {
                basis.right.assign(0.0f, -1.0f, 0.0f);
            } else {
                basis.right.assign(0.0f, 1.0f, 0.0f);
            }
        }

        basis.right -= basis.up * basis.up.dot(basis.right);
        basis.right.normalize();
        basis.at = basis.right.cross(basis.up);
        xMat3x3RMulVec(&direction, &basis, &direction);
        return direction;
    }

    void cheat::update(F32 dt)
    {
        F32 x = -globals.pad0->analog1.x, y = -globals.pad0->analog1.y;

        if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
            x = 0.0f;
        }

        if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
            y = 0.0f;
        }

        F32 magnitude = xsqrt(xsqr(x) + xsqr(y));
        if (magnitude < 0.0f) {
            magnitude /= globals.player.g.AnalogMin;
        } else {
            magnitude /= globals.player.g.AnalogMax;
        }
        magnitude = CLAMP(magnitude, 0.0f, 1.0f);

        F32 speed = 30.0f;
        if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1)) {
            speed = 60.0f;
        }

        xVec3 direction = get_desired_direction(dt);
        speed = dt * speed;
        owner->frame->mode |= k_XENT_SET_DPOS;
        owner->frame->setDpos() = direction * MAX(0.0f, magnitude * speed);
        owner->frame->setDpos().y = 0.0f;

        if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_C)) {
            owner->frame->setDpos().y += speed;
        }

        if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_D)) {
            owner->frame->setDpos().y -= speed;
        }

        owner->set_velocity(g_O3);
        owner->frame->mat.at = direction;
        owner->frame->mat.up.assign(0.0f, 1.0f, 0.0f);
        owner->frame->mat.right = owner->frame->mat.up.cross(owner->frame->mat.at);
    }

    void cheat::enter_state(const behavior* prev_behavior)
    {
        set_state("CH_L_Default", 0.15f, NULL);
        owner->get_camera().disable_splines();
        owner->enable_cheat();
    }

    void cheat::exit_state()
    {
        set_state("CH_L_Default", 0.15f, NULL);
        owner->get_camera().enable_splines();
        owner->disable_cheat();
    }
#endif

    bool fall::collision_response(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                  xVec3& response_dpos, bool collide_on)
    {
        zSurfaceProps* prop = NULL;
        if (scene_collide.mptr && scene_collide.mptr->Surf && scene_collide.mptr->Surf->moprops) {
            prop = zSurfaceGetProps(scene_collide.mptr->Surf);
        } else if (!scene_collide.mptr) {
            xSurface* surface = zSurfaceGetSurface(scene_collide.oid);
            if (surface && surface->moprops) {
                prop = zSurfaceGetProps(surface);
            }
        }

        if (prop && prop->asset && prop->asset->dash_fall) {
            return false;
        }

        return true;
    }

    void fall::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "FL_S_Death", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void fall::enter_state(const behavior* prev_behavior)
    {
        set_state("FL_S_Death", 0.15f, NULL);
#if IN_JUL19
        if (owner->CanTakeDamage()) {
            owner->kill();
        }
#else
        owner->get_camera().freeze();
#endif
    }

#if !IN_JUL19
    void fall::update(F32 dt)
    {
#if !IN_AUG05 && !IN_AUG10
        apply_gravity(dt);
#endif
        if (owner->CanTakeDamage() && in_state("FL_S_Death", 0.0f, NULL)) {
            owner->kill();
        }
    }
#endif

    bool fall::runnable(F32 dt)
    {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        return !owner->CollisionOn();
#else
        if (!owner->CollisionOn()) {
            return true;
        }

        if (owner->IsFloorColliding()) {
            xSurface* surface = owner->GetFloorSurface();
            zSurfaceProps* prop;
            if (surface && (prop = zSurfaceGetProps(surface)) && prop->asset && prop->asset->dash_fall) {
                owner->Clear_collisionOn();
                return true;
            }
        }

        return false;
#endif
    }

    bool incredimeter_hud::should_flash_static(void* context, zHud::TextureFlasher* pFlasher)
    {
        return ((incredimeter_hud*)context)->should_flash(pFlasher);
    }

    bool incredimeter_hud::should_flash(zHud::TextureFlasher* pFlasher)
    {
        F32 friction = owner->get_friction();
        if (friction > 0.6f) {
            pFlasher->setFlashingParams(0.9f - 0.89f * ((friction - 0.6f) / (1.0f - 0.6f)), 0.1f);
#if !IN_JUL19 && !IN_AUG05
            if (flash_sound_loop != (xSndGroupHandle)-1 && !xSndMgrIsPlaying(flash_sound_loop_handle)) {
                flash_sound_loop_handle = xSndMgrPlay(flash_sound_loop, 0, NULL);
            }
#endif
            return true;
        }

#if !IN_JUL19 && !IN_AUG05
        if (flash_sound_loop != (xSndGroupHandle)-1 && xSndMgrIsPlaying(flash_sound_loop_handle)) {
            xSndMgrStop(flash_sound_loop_handle);
        }
#endif
        return false;
    }

    void incredimeter_hud::setup()
    {
        behavior::setup();
        owner->pIncredimeter->m_DotFlasher.setCallback(should_flash_static, this);
        owner->pIncredimeter->m_HealthFlasher.setCallback(should_flash_static, this);
#if !IN_JUL19 && !IN_AUG05
        flash_sound_loop = xSndMgrGetSoundGroup(xStrHash("DANGER_LOOP_SGRP"));
        flash_sound_loop_handle = XSNDMGR_INVALID_SND_HANDLE;
#endif
    }

    void incredimeter_hud::update(F32 dt)
    {
        owner->pIncredimeter->set(1.0f, 0.0f, owner->get_friction(), true);
    }

    void airborne::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "AB_L_InAir", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
        xAnimTableNewState(table, "AB_L_InAir", AnimState_EndLoop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    }

    void airborne::enter_state(const behavior* prev_behavior)
    {
        set_state("AB_L_InAir", 0.15f, NULL);
    }

    void airborne::update(F32 dt)
    {
        calculate_velocity(dt);
        set_rotation_delta(dt);
    }

    bool airborne::runnable(F32 dt)
    {
        return !owner->IsFloorColliding() && !owner->GetJump();
    }

    void trip::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "TP_T_Start", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TP_L_Cycle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TP_T_Recover", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TP_T_NoRecover", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
#else
        xAnimTableNewState(table, "TP_T_Start", AnimState_EndTransition, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "TP_L_Cycle", AnimState_EndLoop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TP_T_Recover", AnimState_EndTransition, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "TP_T_NoRecover", AnimState_EndTransition, 0x200, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
#endif
    }

    void trip::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "TP_T_Start", "TP_L_Cycle", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f,
                                0, 0, 0.1f);
        xAnimTableNewTransition(table, "TP_L_Cycle", "TP_T_NoRecover", andeath, anno_recover_cb, 0, 0, 0.0f, 0.0f, 0,
                                0, 0.1f);
        xAnimTableNewTransition(table, "TP_L_Cycle", "TP_T_Recover", anrecover, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.2f);
        xAnimTableNewTransition(table, "TP_T_Start", "TP_T_Recover", anrecover, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.3f);
        xAnimTableNewTransition(table, "TP_T_Start", "TP_T_Recover", anrecover, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 1, 0, 0.2f);
    }

    U32 trip::death(xAnimTransition* tran, xAnimSingle* anim)
    {
        return time > 0.4f && button_count <= 1;
    }

    U32 trip::recover(xAnimTransition* tran, xAnimSingle* anim)
    {
        return button_count >= 1;
    }

    U32 trip::no_recover_cb(xAnimTransition* tran, xAnimSingle* anim)
    {
        tripping = false;
        return 0;
    }

    void trip::reset()
    {
        dash_move::reset();
        tripping = false;
        time_ignore_button = 0.0f;
    }

    void trip::setup()
    {
        dash_move::setup();
        tripping = false;
        time_ignore_button = 0.0f;
    }

    void trip::register_collision(const SphereCollisionResults& scene_collide)
    {
        if (tripping || owner->get_current_behavior() == this) {
            return;
        }

        xSurface* surface = zSurfaceGetSurface(scene_collide.oid, scene_collide.optr, scene_collide.mptr);
        if (zSurfaceGetProps(surface)) {
            zSurfAssetIN* asset = zSurfaceGetProps(surface)->asset;
            if (asset && (asset->dash_impact_type == 2 || asset->dash_impact_type == 3)) {
                tripping = true;
            }
        }
    }

    void trip::enter_state(const behavior* prev_behavior)
    {
        time = 0.0f;
        button_count = 0;
        set_state("TP_T_Start", 0.15f, NULL);
        tripping = false;
        stats::add("Trips", 1.0f);
        zEntEvent(owner, eEventDashTrip);
#if !IN_JUL19
        owner->pOneLinerSys->Inform(eOL_TRIPPED, (void*)NULL, -1.0f);
#endif
    }

    bool trip::runnable(F32 dt)
    {
        return tripping || in_state("TP_T_Start", 0.0f, NULL) || in_state("TP_T_NoRecover", dt, NULL) ||
               in_state("TP_T_Recover", dt, NULL) || in_state("TP_L_Cycle", 0.0f, NULL);
    }

    void trip::update(F32 dt)
    {
        time += dt;
        if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A)) {
            button_count++;
        }

        if (in_state("TP_S_Death", 0.0f, NULL)) {
            owner->set_velocity(owner->frame->mat.at * speed);
            speed = MAX(0.0f, speed - dt * slow);
            return;
        }

        if (in_state("TP_L_Cycle", 0.0f, NULL) || in_state("TP_T_Recover", 0.0f, NULL)) {
            calculate_velocity(dt);
            set_rotation_delta(dt);
        } else {
            apply_gravity(dt);
        }

        if (in_state("TP_T_NoRecover", 0.0f, NULL)) {
            owner->set_velocity(owner->get_velocity() * 5.0f / owner->get_speed());
        } else if (!in_state("TP_L_Recover", 0.0f, NULL)) {
            owner->set_velocity(owner->get_velocity() * 15.0f / owner->get_speed());
        }
    }

    bool water::check_for_water(xEnt* ent, zSurfaceProps* props)
    {
        if (props->asset && props->asset->swimmable_surface) {
            if (props->asset->dash_ramp_key_speed > owner->get_speed()) {
                sink_behavior.start();
            }

            if (last_entity != ent) {
                owner->add_friction(-props->asset->dash_cool_amount);
                last_entity = ent;
            }
            return true;
        }
        return false;
    }

    bool water::operator()(xEnt& ent)
    {
        xCollis coll;
        memset(&coll, 0, sizeof(coll));
        xBoundHitsBound(&ent.bound, &bound, &coll);
        if ((coll.flags & k_HIT_IT) && ent.model && xSphereHitsModel(&bound.sph, ent.model, &coll) && ent.model->Surf &&
            zSurfaceGetProps(ent.model->Surf) && check_for_water(&ent, zSurfaceGetProps(ent.model->Surf))) {
            in_water = true;
            return false;
        }
        return true;
    }

    bool water::active() const
    {
        return in_water;
    }

    void water::setup()
    {
        dash_move::setup();
        bound.sph.center = owner->frame->mat.pos;
        bound.sph.r = 0.5f;
        bound.type = k_XBOUNDTYPE_SPHERE;
        residual_cool_time = 0.0f;
#if !IN_JUL19
        water_run_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_WATERRUN_SGRP"));
#endif

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash("fx_dash_water_feet"));
        if (model) {
            feet_uv.init(model);
            feet_uv.offset_vel.assign(0.0f, -15.0f);
            feet_model = xModelInstanceAlloc(model, NULL, 0);
        } else {
            feet_model = NULL;
        }

        model = (RpAtomic*)xSTFindAsset(xStrHash("fx_dash_water_hand"));
        if (model) {
            hand_uv.init(model);
            hand_uv.offset_vel.assign(0.0f, -15.0f);
            hand_model = xModelInstanceAlloc(model, NULL, 0);
        } else {
            hand_model = NULL;
        }
#endif

        water_spray::setup();
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    void water::exit()
    {
        if (feet_model) {
            xModelInstanceFree(feet_model);
        }
        if (hand_model) {
            xModelInstanceFree(hand_model);
        }
    }
#endif

    void water::reset()
    {
        dash_move::reset();
        residual_cool_time = 0.0f;
    }

    void water::enter_state(const behavior* prev_behavior)
    {
        distance = 0.0f;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (!owner->IsDead()) {
            xColor color = { 0xFF, 0, 0, 0 };
            xScrFxFade(&color, &color, 0.0f, 0);
        }
#endif
#if !IN_JUL19
        water_run_sound = xSndMgrPlay(water_run_soundgroup, 0, NULL);
#endif
        set_state("WA_L_Run", 0.15f, NULL);
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    void water::render()
    {
        if (feet_model && hand_model) {
            xMat4x3Copy((xMat4x3*)feet_model->Mat, (xMat4x3*)owner->model->Mat);
            ((xMat4x3*)feet_model->Mat)->pos =
                owner->frame->mat.pos +
                owner->frame->mat.right * 0.35f * (owner->model->Anim->Single->BilinearLerp[0] - 1.0f);
            xModelBucket_Add(feet_model);

            F32 lerp = owner->model->Anim->Single->BilinearLerp[0];
            if (xabs(lerp - 1.0f) > 0.7f) {
                xMat4x3Copy((xMat4x3*)hand_model->Mat, (xMat4x3*)owner->model->Mat);
                xVec3& pos = ((xMat4x3*)hand_model->Mat)->pos;
                if (lerp < 1.0f) {
                    GetBonePos(pos, 23, (xMat4x3*)owner->model->Mat);
                    pos += owner->frame->mat.right * 0.15f;
                } else {
                    GetBonePos(pos, 36, (xMat4x3*)owner->model->Mat);
                    pos -= owner->frame->mat.right * 0.15f;
                }
                pos.y = ((xMat4x3*)owner->model->Mat)->pos.y;
                xModelBucket_Add(hand_model);
            }
        }
    }
#endif

#if !IN_JUL19
    void water::exit_state()
    {
        xSndMgrStop(water_run_sound);
    }
#endif

    void water::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "WA_L_Run", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
        xAnimTableNewState(table, "WA_L_Run", AnimState_EndLoop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    }

    void water::update(F32 dt)
    {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        feet_uv.offset_vel.assign(0.0f, -15.0f);
        feet_uv.update(dt);
        hand_uv.offset_vel.assign(0.0f, -15.0f);
        hand_uv.update(dt);
#endif
        calculate_velocity(dt);
        set_rotation_delta(dt);
        stats::add("Water Time", dt);

        F32 x = globals.pad0->analog1.x;
        if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
            x = 0.0f;
        }
        x /= globals.player.g.AnalogMax;

#if !IN_JUL19
        if ((x > 0.0f && owner->get_track_cast() == player::RIGHT) ||
            (x < 0.0f && owner->get_track_cast() == player::LEFT)) {
            x = 0.0f;
        }
#endif

        F32 diff = 1.0f + x - owner->model->Anim->Single->BilinearLerp[0];
        owner->model->Anim->Single->BilinearLerp[0] += CLAMP(diff, -3.0f * dt, 3.0f * dt);
        residual_cool_time = 0.5f;
        owner->add_friction(-0.3f * dt);
        stats::add("Water Lost Friction", -0.3f * dt);
    }

    bool water::runnable(F32 dt)
    {
        in_water = false;
        bound.sph.center = owner->frame->mat.pos + owner->get_velocity() * dt;
        bound.sph.r = 0.5f;
        xQuickCullForBound(&bound.qcd, &bound);
        xGridCheckBound(colls_grid, bound, bound.qcd, *this);
        xGridCheckBound(colls_oso_grid, bound, bound.qcd, *this);

        if (!in_water) {
            xCollis coll;
            coll.flags = k_HIT_CALC_DIST;
            coll.oid = 0;
            xSphereHitsEnv(&bound.sph, ((xScene*)xglobals->sceneCur)->env, &coll);
            if (coll.flags & k_HIT_IT) {
                xSurface* surface = zSurfaceGetSurface(coll.oid);
                if (surface) {
                    zSurfaceProps* prop = zSurfaceGetProps(surface);
                    if (prop) {
                        in_water = check_for_water((xEnt*)coll.optr, prop);
                    }
                }
            }
        }

        residual_cool_time -= dt;
        if (!in_water && residual_cool_time > 0.0f) {
            owner->add_friction(-0.3f * dt);
        }
        return in_water;
    }

    void loop::enter_state(const behavior* prev_behavior)
    {
        if (owner->frame->mat.right.dot(owner->get_impulse()) < 0.0f) {
            right_loop = false;
            set_state("LP_L_Left", 0.15f, NULL);
        } else {
            right_loop = true;
            set_state("LP_L_Right", 0.15f, NULL);
        }
    }

    void loop::exit_state()
    {
    }

    void loop::adjust_desired_direction(xVec3& desired_direction, F32 dt)
    {
        xVec3 impulse;
        if (!track_system::get_impulse(owner->frame->mat.pos, impulse)) {
            return;
        }

        owner->set_impulse(impulse);
        F32 theta = xacos(desired_direction.dot(owner->get_impulse()));
        if (theta < DEG2RAD(25.0f) || (!right_loop && owner->frame->mat.right.dot(owner->get_impulse()) < 0.0f) ||
            (right_loop && owner->frame->mat.right.dot(owner->get_impulse()) > 0.0f)) {
            xQuat quat;
            if (!right_loop) {
                xQuatFromAxisAngle(&quat, &owner->frame->mat.up, -DEG2RAD(25.0f));
            } else {
                xQuatFromAxisAngle(&quat, &owner->frame->mat.up, DEG2RAD(25.0f));
            }
            xMat3x3 mat;
            xQuatToMat(&quat, &mat);
            xMat3x3RMulVec(&desired_direction, &mat, &owner->frame->mat.at);
        } else if (theta > DEG2RAD(50.0f)) {
            F32 u = DEG2RAD(50.0f) / theta;
            F32 sin_theta = isin(theta);
            F32 sin_u_theta = isin(u * theta);
            F32 sin_1_u_theta = isin((1.0f - u) * theta);
            desired_direction = owner->get_impulse() * (sin_1_u_theta / sin_theta) +
                                desired_direction * (sin_u_theta / sin_theta);
        }

        if (owner->get_impulse().dot(desired_direction) < 0.0f) {
            xQuat quat;
            if (owner->frame->mat.right.dot(owner->get_impulse()) > 0.0f) {
                xQuatFromAxisAngle(&quat, &owner->frame->mat.up, -M_PI_4);
            } else {
                xQuatFromAxisAngle(&quat, &owner->frame->mat.up, M_PI_4);
            }
            xMat3x3 mat;
            xQuatToMat(&quat, &mat);
            xMat3x3RMulVec(&desired_direction, &mat, &owner->frame->mat.at);
        }
    }

    void loop::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "LP_L_Left", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "LP_L_Right", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
        xAnimTableNewState(table, "LP_L_Left", AnimState_EndLoop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "LP_L_Right", AnimState_EndLoop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    }

    void loop::add_transitions(xAnimTable* table)
    {
    }

    bool loop::runnable(F32 dt)
    {
#if IN_JUL19
        return owner->GetFloorNormal().y < 0.0f;
#else
        return owner->GetFloorNormal().y < 0.2f;
#endif
    }

    void loop::update(F32 dt)
    {
        calculate_velocity(dt);
        set_rotation_delta(dt);
    }

    static fire_trail::config fire_emit_config;

    void boost::enter_state(const behavior* prev_behavior)
    {
        fire_emit_remaining = 0.0f;
#if IN_JUL19
        owner->add_friction(BOOST_FRICTION_CONSTANT);
#else
        if (!gCheats.noFriction) {
            owner->add_friction(BOOST_FRICTION_CONSTANT);
        }
#endif

        if (!xSndMgrIsPlaying(start_sound)) {
            start_sound = xSndMgrPlay(boost_start_soundgroup, 0, NULL);
        }
        playing_loop_sound = false;

        const xSphere* extra_spheres[10];
        owner->GetCollisionSpheres(extra_spheres);
        time = 0.0f;
        wait_time = 0.0f;
        xScreenWarp::emit(extra_spheres[0]->center, WARP_RADIUS, WARP_DURATION, xScreenWarp::TYPE_SHOCKWAVE,
                          WARP_INTENSITY, 1.0f, 1);
        owner->get_camera().start_boost();
    }

    void boost::setup()
    {
        wait_time = 0.0f;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        owner->GetParameter("WarpIntensity", &WARP_INTENSITY, 8.0f);
#else
        WARP_INTENSITY = 4.0f;
#endif
        owner->GetParameter("WarpDuration", &WARP_DURATION, 1.0f);
        owner->GetParameter("WarpRadius", &WARP_RADIUS, 1.0f);
        owner->GetParameter("BoostSpeed", &BOOST_SPEED, 50.0f);
        owner->GetParameter("FrictionRate", &BOOST_FRICTION_RATE, 0.25f);
        owner->GetParameter("FrictionConstant", &BOOST_FRICTION_CONSTANT, 0.1f);
        owner->GetParameter("LevelTime", &BOOST_LEVEL_TIME, 0.75f);
        owner->GetParameter("StartSpeed", &BOOST_START_SPEED, -30.0f);
        owner->GetParameter("WaitTime", &BOOST_WAIT_TIME, 0.1f);
        owner->GetParameter("BoostBlur", &boost_blur, 0.7f);

        boost_start_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_SPRINT_SGRP"));
        boost_loop_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_SPRINT_LOOP_SGRP"));
        boost_end_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_SPRINT_DEACT_SGRP"));

        fire_trail::setup();
        fire_emit_config = fire_trail::default_config;
        fire_emit_config.emit_rate = 500.0f;
        fire_emit_config.glow = 0.4f;
        fire_emit_config.max_size = 0.2f;
        fire_emit_config.min_size = 0.2f;
        fire_emit_config.size_delta = 0.0f;

        start_sound = XSNDMGR_INVALID_SND_HANDLE;
        loop_sound = XSNDMGR_INVALID_SND_HANDLE;
        end_sound = XSNDMGR_INVALID_SND_HANDLE;
    }

    void boost::reset()
    {
        wait_time = 0.0f;
    }

    void boost::exit_state()
    {
        owner->get_camera().end_boost();
        wait_time = MAX(BOOST_WAIT_TIME, 0.1f);
        if (playing_loop_sound) {
            xSndMgrStop(loop_sound);
            end_sound = xSndMgrPlay(boost_end_soundgroup, 0, NULL);
        }
    }

    bool boost::runnable(F32 dt)
    {
        if (wait_time > 0.0f) {
            wait_time -= dt;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            F32 u = wait_time / MAX(BOOST_WAIT_TIME, 0.1f);
            iCameraSetBlurriness(boost_blur * MIN(1.0f, xsqr(u)));
#endif
            return false;
        }

#if IN_JUL19
        return !owner->is_cheating() &&
               ((!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_C)) ||
                (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_C)));
#else
        return !owner->is_cheating() &&
               (owner->get_current_behavior() == &run_state || owner->get_current_behavior() == &water_state) &&
               ((!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_C)) ||
                (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_C)));
#endif
    }

    void boost::update(F32 dt)
    {
        stats::add("Time Boosting", dt);
        if (!xSndMgrIsPlaying(start_sound) && !xSndMgrIsPlaying(loop_sound)) {
            loop_sound = xSndMgrPlay(boost_loop_soundgroup, 0, NULL);
            playing_loop_sound = true;
        }

        time += dt;
        F32 u = time / BOOST_LEVEL_TIME;
        F32 speed = BOOST_START_SPEED * MAX(0.0f, 1.0f - xsqr(u)) + BOOST_SPEED;
        if (owner->get_speed()) {
            owner->set_velocity(owner->get_velocity() * speed / owner->get_speed());
        }

#if IN_JUL19
        owner->add_friction(BOOST_FRICTION_RATE * dt);
#else
        if (!gCheats.noFriction) {
            owner->add_friction(BOOST_FRICTION_RATE * dt);
        }
#endif
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        iCameraSetBlurriness(boost_blur * MIN(1.0f, xsqr(u)));
#endif

        if (owner->IsFloorColliding() && !water_state.active() && owner->get_current_behavior() == &run_state) {
            fire_trail::emit(owner->frame->mat.pos, owner->frame->mat.up, fire_emit_remaining, owner->get_velocity(),
                             dt, NULL, &fire_emit_config);
        }
    }

    dash::dash()
        : boost_state(water_state, run_state), water_state(sink_state), wall_hit_state(water_state),
#if IN_AUG05 || IN_AUG10
          timer_state(boost_state),
#elif !IN_JUL19
          timer_state(boost_state, friction_effects_state, friction_death_state),
#endif
          dust_state(water_state)
    {
        add_behavior(&friction_effects_state);
        add_behavior(&dust_state);
        add_behavior(&boost_state);
        add_behavior(&timer_state);
        add_behavior(&run_state);
        add_behavior(&jump_state);
        add_behavior(&airborne_state);
        add_behavior(&water_state);
        add_behavior(&loop_state);
        add_behavior(&trip_state);
        add_behavior(&car_check_state);
        add_behavior(&friction_death_state);
        add_behavior(&wall_hit_state);
        add_behavior(&fall_state);
        add_behavior(&incredimeter_state);
        add_behavior(&chase_lasers_state);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        add_behavior(&cheat_state);
#endif

        lean_water_emit_offset = 0.35f;
#if !IN_JUL19
        footstep_delay[0] = 0.25f;
        footstep_delay[1] = 0.15f;
        footstep_delay[2] = 0.1f;
        footstep_delay[3] = 0.05f;
#endif
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    F32 dash::StartScreenFadeAt()
    {
        if (get_current_behavior() == &friction_death_state) {
            return friction_death_state.start_fade_time();
        }
        return 0.5f;
    }
#endif

#if !IN_JUL19
    void dash::Init(xEntAsset* asset)
    {
        player::Init(asset);
#if !IN_AUG05 && !IN_AUG10
        updated = false;
#endif
        footstep_soundgroup = xSndMgrGetSoundGroup(xStrHash("DASH_FOOTSTEP_SGRP"));
#if IN_AUG10
        checkpoint_soundgroup = xSndMgrGetSoundGroup(xStrHash("CHECKPOINT_SGRP"));
#endif
    }

    void dash::Reset()
    {
        player::Reset();
        footstep_time = 0.0f;

#if !IN_AUG05
        xAnimTransition* transition = xAnimTempTransitionAlloc();
        transition->BlendRecip = 0.0f;
        transition->Dest = xAnimTableGetState(model->Anim->Table, "RN_L_Run");
#if !IN_AUG10
        updated = false;
#endif
        if (transition->Dest) {
            xAnimPlayStartTransition(model->Anim, transition);
        }
#endif
    }
#endif

    void dash::Update(F32 dt)
    {
        player::Update(dt);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        updated = true;
#endif
#if !IN_JUL19
        stats::add("Distance", dt * get_speed());
        stats::add("Calories", dt * (dt * get_speed()));
#endif

        if (get_current_behavior() == &water_state) {
            xVec3 position = frame->mat.pos + frame->mat.right * lean_water_emit_offset *
                                                  (model->Anim->Single->BilinearLerp[0] - 1.0f);
            water_spray::emit(position, g_Y3, emit_remaining, dt, &frame->mat, &water_spray::default_config);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            zEmitSwimRings(rings_emit_remaining, position, get_velocity(), dt, 1.5f);
#endif
        } else {
            emit_remaining = 0.0f;
            rings_emit_remaining = 0.0f;
        }

#if !IN_JUL19
        pOneLinerSys->Inform(eOL_DASH_SPEED, (S32)get_speed(), -1.0f);
        pOneLinerSys->Inform(eOL_DASH_FRICTION, (S32)(100.0f * get_friction()), -1.0f);
        zPickup::TryBeGrabbedAll();

        if (get_current_behavior() == &run_state) {
            footstep_time -= dt;
            if (footstep_time < 0.0f) {
                xSndMgrPlay(footstep_soundgroup, 0, NULL);
            }

            if (footstep_time < 0.0f) {
                F32 u = model->Anim->Single->BilinearLerp[1];
                S32 i = u;
                u -= i;
                footstep_time =
                    MAX(0.0f, footstep_time + (footstep_delay[i] * (1.0f - u) + footstep_delay[i + 1] * u));
            }
        }
#endif
    }

    void dash::LoadCheckPoint()
    {
        floor_position = frame->mat.pos;
        last_floor_height = floor_position.y;
        velocity = frame->mat.at;
        track_system::reset();
        track_system::verify_track(frame->mat.pos);
        bupdate(this, &frame->mat.pos);
#if IN_JUL19 || IN_AUG05
        cam.mat = frame->mat;
#else
        cam.aquire();
#endif
    }

    void dash::StoreCheckPoint()
    {
#if !IN_JUL19
        pOneLinerSys->Inform(eOL_CHECKPOINT, (void*)NULL, -1.0f);
#endif
#if IN_AUG10
        xSndMgrPlay(checkpoint_soundgroup, 0, NULL);
#elif !IN_JUL19 && !IN_AUG05
        if (updated) {
            timer_state.set_checkpoint();
        }
#endif
    }
} // namespace zDash

xVec3 calculate_normal(xVec3* vertex, xVec3* normal, const xVec3& point)
{
    xVec3 vb1 = vertex[1] - vertex[0];
    xVec3 vb2 = vertex[2] - vertex[0];
    xVec3 c = point - vertex[0];
    F32 b11 = vb1.dot(vb1);
    F32 b12 = vb1.x * vb2.x + vb1.y * vb2.y + vb1.z * vb2.z;
    F32 b22 = vb2.dot(vb2);
    F32 det = b11 * b22 - xsqr(b12);
    xVec2 inverse[2];
    inverse[0].x = b22 / det;
    inverse[0].y = -b12 / det;
    inverse[1].x = -b12 / det;
    inverse[1].y = b11 / det;
    xVec2 pre_mult = { c.dot(vb1), c.dot(vb2) };
    xVec2 point_in_triangle = { inverse[0].dot(pre_mult), inverse[1].dot(pre_mult) };
    F32 b1 = point_in_triangle.x, b2 = point_in_triangle.y;
    F32 b0 = 1.0f - b2 - b1;
    xVec3 result = normal[0] * b0 + normal[1] * b1 + normal[2] * b2;
    return result;
}
