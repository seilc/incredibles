#include "xCommon.h"
#include "zBomb.h"

#include "xBound.h"
#include "xCollide.h"
#include "xCollideSweptSphere.h"
#include "xGrid.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCombat.h"
#include "zEvent.h"
#if IN_JUL19 || IN_AUG05 || IN_AUG10
#include "zCommonPlayer.h"
#endif
#include "zEnt.h"
#include "zEnv.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zThrowableSystem.h"

#include <string.h>

namespace
{
    xModelInstance* get_model(const char* model_name)
    {
        void* info = xSTFindAsset(xStrHashCat(xStrHash(model_name), ".minf"));
        if (info) {
            return zEntRecurseModelInfo(info, NULL);
        }

        RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash(model_name));
        if (!model) {
            model = (RpAtomic*)xSTFindAsset(xStrHashCat(xStrHash(model_name), ".dff"));
        }

        if (!model) {
            return NULL;
        }

        return xModelInstanceAlloc(model, NULL, 0);
    }

    void free_model(xModelInstance* model)
    {
        if (model) {
            xModelInstanceFree(model);
        }
    }

#if IN_JUL19
    U32 DestroyCB(xEnt* object, void*)
#else
    U32 DestroyCB(xEnt* object, void*, bool)
#endif
    {
        ((z::bomb*)object)->detonate();
        return 0;
    }

    U32 CollideCB(xEnt* thrown, xEnt*, const xVec3* point, const xVec3*, void*)
    {
#if !IN_JUL19
        xVec3Copy(&thrown->frame->mat.pos, point);
#endif
        return 1;
    }

    void bomb_event_handler_func(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                 U32 toParamWidgetID)
    {
        ((z::bomb*)to)->handle_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
} // namespace

namespace z
{
    const xBallPhysicsProperties bomb::default_physics_properties = {
#if IN_JUL19
        0.7f, 1.0f, 10.0f, 0.85f, 35.0f, "Small Thrown Object Splash"
#else
        0.7f, 1.0f, 10.0f, 0.85f, 35.0f, 1.0f, "Small Thrown Object Splash", 0, 0, 0.0f, 0.0f
#endif
    };
    zNPC::light_dust::config bomb::dust_config;
    xModelBlur::config_data bomb::blur_config;
    smoke_trail::smoke_config bomb::smoke_config;
    xEntAsset bomb::ent_asset;
    zShrapnelAsset* bomb::shrapnel;
    xSndGroupHandle bomb::bounce_group;
    xSndGroupHandle bomb::tick_group;
    xSndGroupHandle bomb::warning_group;
    F32 bomb::speed = 15.0f;
    bool bomb::weak_bombs;

    void bomb::reset()
    {
        if (gridb.grid) {
            xGridRemove(&gridb);
        }
    }

    void bomb::scene_setup()
    {
        weak_bombs = false;
        shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("proj_ni_lobber_shrapnel"));

        U32 nameHash = xStrHash("proj_ni_lobber");
        if (!zThrowableSystemModelAdded(nameHash)) {
            zThrowableSystemRegister(nameHash, HASH_Small, 50.0f, 25.0f, 3.0f, 6.0f * M_PI, 25.0f, CollideCB, NULL,
#if IN_JUL19
                                     DestroyCB, NULL, NULL, default_physics_properties.splash_name);
#else
                                     DestroyCB, NULL, NULL, default_physics_properties.splash_name, 0, NULL, NULL);
#endif
        }
    }

    void bomb::setup()
    {
        ent_asset.baseFlags = 0;
        ent_asset.baseType = eBaseTypeProjBomb;
        ent_asset.flags = 0;
        ent_asset.modelInfoID = xStrHash("proj_ni_lobber");

        dust_config = zNPC::light_dust::default_config;
        dust_config.emit_rate = 300.0f;
        dust_config.size_delta = 0.5f;
        dust_config.slow = 70.0f;
        dust_config.glow = 0.05f;
        dust_config.max_life = 0.5f;
        dust_config.min_life = 0.3f;
        dust_config.velocity_max = 5.0f;
        dust_config.velocity_min = 8.0f;

        blur_config = xModelBlur::get_default_config();
        blur_config.card_dist = 0.2f;
        blur_config.color_alpha = 0.8f;
        blur_config.zbias = -0.2f;

        bounce_group = xSndMgrGetSoundGroup(xStrHash("BOMB_BOUNCE"));
        tick_group = xSndMgrGetSoundGroup(xStrHash("BOMB_TICK"));
        warning_group = xSndMgrGetSoundGroup(xStrHash("BOMB_WARNING"));

        smoke_config = smoke_trail::default_config;
        smoke_config.distance_emit = true;
        smoke_config.SMOKE_ALPHA_DELTA = -0.7f;
        smoke_config.SMOKE_EMIT_RATE = 20.0f;
        smoke_config.SMOKE_START_SIZE = 0.3f;
        smoke_config.START_ALPHA = 0.2f;
    }

    void bomb::destroy()
    {
        free_model(model);
        free_model(glow);
    }

    static void update_bomb_bounds(xEnt* ent, xVec3*)
    {
        ((bomb*)ent)->update_bounds();
    }

    void bomb::update_bounds()
    {
        if (is_used()) {
            bound.sph.center = frame->mat.pos;
            xQuickCullForBound(&bound.qcd, &bound);
            zGridUpdateEnt(this);
        }
    }

    bool bomb::collided(const xSweptSphere& sws)
    {
        if (!collided_last_frame) {
            collide_point = sws.worldContact;
            collide_normal = sws.worldNormal;
            dust_emit_time = 0.1f;

            if (velocity.dot(collide_normal) < -0.2f) {
                xSndMgrPlay(bounce_group, xSnd_FOLLOW, &frame->mat.pos, NULL, this);
            }
        }

        collided_last_frame = true;

        if (thrown || sws.optr == ZPLAYER || (sws.optr && ((xBase*)sws.optr)->baseType == eBaseTypeNPC)) {
            detonate();
            return false;
        }

        return true;
    }

    void bomb::update_alert(F32 dt)
    {
        F32 old_time = time;
        time -= dt;
        alert_time -= dt;

        if (time <= 0.15f && old_time > 0.15f) {
            alert_on = true;
            warning_sound = xSndMgrPlay(warning_group, xSnd_FOLLOW, &frame->mat.pos, NULL, this);
        } else if (alert_time < 0.0f) {
            alert_on = !alert_on;
            alert_time = MAX(0.03f, 0.8f * (time / max_timer));

            if (alert_on) {
                xSndMgrPlay(tick_group, xSnd_FOLLOW, &frame->mat.pos, NULL, this);
            }
        }
    }

    void bomb::update(F32 dt)
    {
        collided_last_frame = false;

        if (dust_emit_time > 0.0f) {
            zNPC::light_dust::emit(collide_point, collide_normal, dust_emit_remaining, g_O3, dt, &dust_config);
        } else {
            dust_emit_remaining = 0.0f;
        }

        dust_emit_time -= dt;
        blur_time -= dt;

        if (blur_time > 0.0f) {
            blur.move(frame->mat.pos);
        } else {
            blur.deactivate();
        }

        update_alert(dt);

        if (live) {
            xVec3 old_pos;
            xVec3Copy(&old_pos, &frame->mat.pos);
            update_rotation(frame->mat, frame->mat.pos, dt);
            update_position(this, frame->mat.pos, dt);
            update_bounds();

            if (!grounded) {
                smoke_trail::emit(emit_remaining, old_pos, velocity, dt, &smoke_config);
            }
        }

#if IN_JUL19
        if (time < 0.0f) {
#else
        if (time < 0.0f && zThrowableSystemFindRunningThrow(this) == -1) {
#endif
            detonate();
        }

        if (live || time < 0.15f) {
            glow->RedMultiplier = 1.0f;
            glow->GreenMultiplier = 0.0f;
            glow->BlueMultiplier = 0.0f;
            model->RedMultiplier = 1.0f;
            model->GreenMultiplier = 0.0f;
            model->BlueMultiplier = 0.0f;
        } else {
            glow->RedMultiplier = 0.0f;
            glow->GreenMultiplier = 1.0f;
            glow->BlueMultiplier = 0.0f;
            model->RedMultiplier = 0.0f;
            model->GreenMultiplier = 1.0f;
            model->BlueMultiplier = 0.0f;
        }

        if (weak_bombs) {
            glow->BlueMultiplier = 1.0f;
            model->BlueMultiplier = 1.0f;
        }
    }

    void bomb::handle_event(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
    {
        switch (toEvent) {
        case eEventPickup:
            time += 3.0f;
#if !IN_JUL19
            is_carried = true;
#endif
            break;
        }
    }

    void bomb::detonate()
    {
#if !IN_JUL19
        is_carried = false;
#endif
        xSndMgrStop(warning_sound);
        set_used(false);
        xGridRemove(&gridb);

#if !IN_JUL19
        S32 playerDamage = 10;
        if (weak_bombs) {
            playerDamage = 1;
        }
#endif

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (((zCommonPlayer*)ZPLAYER)->Carrying() == this) {
#else
        if (!globals.player.ControlOff && ZPLAYER->GetCarriedEntity() == this) {
#endif
            xVec3 knockback;
            xVec3Sub(&knockback, xEntGetPos(ZPLAYER), &frame->mat.pos);
            knockback.y = 0.0f;
            knockback.safe_normalize(xVec3::m_Null);
            xVec3ScaleC(knockback, 7.0f);
            knockback.y = 15.0f;
#if IN_JUL19
            zCombatDamage(ZPLAYER, zCombatDamageInfo(this, 10, zHS_THROW, zHT_GENERAL, knockback, frame->mat.pos,
                                                     xVec3::m_Null));
#else
            zCombatDamage(ZPLAYER, zCombatDamageInfo(this, playerDamage, zHS_THROW, zHT_GENERAL, knockback,
                                                     frame->mat.pos, xVec3::m_Null));
            playerDamage = 0;
#endif
        }

#if IN_JUL19
        sphere_damage(this, frame->mat.pos, 2.0f, 10, 20, 7.0f, 15.0f);
#else
        sphere_damage(this, frame->mat.pos, 2.0f, playerDamage, 20, 7.0f, 15.0f);
#endif

        if (shrapnel) {
            set_model_matrix();
            shrapnel->initCB(shrapnel, model, &velocity, NULL);
        }
    }

    void bomb::defuse()
    {
        live = false;
        blur_time = 0.0f;
        blur.deactivate();
    }

    void bomb::set_model_matrix() const
    {
        xMat4x3Copy((xMat4x3*)model->Mat, &frame->mat);
        xMat4x3Copy((xMat4x3*)glow->Mat, &frame->mat);
    }

    void bomb::render() const
    {
        if (model) {
            set_model_matrix();
            xModelBucket_Add(model);
        }
    }

    void bomb::post_render_3d() const
    {
        if (glow && alert_on) {
            xModelBucket_Add(glow);
        }
    }

    bomb::bomb(const xVec3& position, const xVec3& velocity, F32 time, const xBallPhysicsProperties& physics_properties)
        : xBallPhysics(physics_properties, velocity, g_O3, xVec3::m_UnitAxisY, 0.24f, true),
          lightweight<bomb, 20>(true), thrown(false), alert_on(false),
#if !IN_JUL19
          is_carried(false),
#endif
          alert_time(0.8f),
          max_timer(time), time(time), emit_remaining(0.0f), position(position), warning_sound(ISNDHANDLE_INVALID)
    {
        baseType = eBaseTypeProjBomb;
        bupdate = update_bomb_bounds;
        eventFunc = bomb_event_handler_func;
        flags = k_XENT_IS_VISIBLE | k_XENT_NO_SHADOW;
        moreFlags = k_MORE_FLAGS_THROWABLE;
        chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
        baseFlags |= k_XBASE_IS_ENABLED | k_XBASE_IS_ENTITY;
        frame = NULL;
        bound.type = k_XBOUNDTYPE_SPHERE;
        bound.sph.r = 0.24f;
        radius = 0.24f;
        asset = &ent_asset;
    }

    bomb& bomb::operator=(const bomb& b)
    {
        lightweight<bomb, 20>::operator=(b);

        dust_emit_time = 0.0f;
        dust_emit_remaining = 0.0f;
        blur_time = 0.7f;

        bool activated = blur.activate(0.15f, 0.5f, blur_config, model);
        if (!activated) {
            blur_time = 0.0f;
        }

        baseType = b.baseType;
        flags = b.flags;
        moreFlags = b.moreFlags;
        chkby = b.chkby;
        baseFlags = b.baseFlags;
        bound = b.bound;
        asset = b.asset;
        bupdate = b.bupdate;
        eventFunc = b.eventFunc;
        xGridBoundInit(&gridb, this);

        position = b.position;
        time = b.time;
        thrown = b.thrown;
#if !IN_JUL19
        is_carried = b.is_carried;
#endif
        alert_on = b.alert_on;
        alert_time = b.alert_time;
        max_timer = b.max_timer;
        warning_sound = ISNDHANDLE_INVALID;
        emit_remaining = b.emit_remaining;

        velocity = b.velocity;
        radius = b.radius;
        ground_normal = b.ground_normal;
        rotation_velocity = b.rotation_velocity;
        live = b.live;
        position = b.position;

        frame->mat.pos = b.position;
        frame->mat.at.assign(0.0f, 0.0f, 1.0f);
        frame->mat.up.assign(0.0f, 1.0f, 0.0f);
        frame->mat.right.assign(1.0f, 0.0f, 0.0f);

        return *this;
    }

    const char* bomb_model_name = "proj_ni_lobber";
    const char* bomb_glow_name = "proj_ni_lobber_glow";

    bomb::bomb() : xBallPhysics(default_physics_properties), lightweight<bomb, 20>(false)
    {
        frame = (xEntFrame*)xMEMALLOC(sizeof(xEntFrame), 0);
        memset(frame, 0, sizeof(xEntFrame));
        blur.create();

        model = get_model(bomb_model_name);
        glow = get_model(bomb_glow_name);
        glow->Flags |= ModelInstance_ExternalColor;
        model->Flags |= ModelInstance_ExternalColor;

        xEnvAsset* easset = globals.sceneCur->zen->easset;
        xModelSetLightKit(model, (xLightKit*)xSTFindAsset(easset->objectLightKit));
        xModelSetLightKit(glow, (xLightKit*)xSTFindAsset(easset->objectLightKit));
    }
} // namespace z

namespace
{
    inline bool boundHitsBound(const xBound& bound1, const xBound& bound2, xVec3& hitPos)
    {
        xCollis coll;
        memset(&coll, 0, sizeof(coll));
        coll.flags = k_HIT_CALC_TOHIT;
        xBoundHitsBound(&bound1, &bound2, &coll);
        if (coll.flags & k_HIT_IT) {
            hitPos = coll.tohit + *xBoundCenter(&bound1);
            return true;
        }
        return false;
    }

    xVec3 getKnockback(const xBound* explosion, const xVec3& target, F32 away_speed, F32 up_speed)
    {
        xVec3 knockback;
        xVec3Sub(knockback, target, explosion->sph.center);
        knockback.y = 0.0f;
        knockback.safe_normalize(xVec3::m_Null);
        xVec3ScaleC(knockback, away_speed);
        xVec3AddScaled(knockback, xVec3::m_UnitAxisY, up_speed);
        return knockback;
    }

    class damage_callback
    {
        xEnt* from;
        xBound* bound;
        S32 damage;
        const F32& away_speed;
        const F32& up_speed;

    public:
        damage_callback(xEnt* from, xBound* bound, S32 damage, const F32& away_speed, const F32& up_speed)
            : from(from), bound(bound), damage(damage), away_speed(away_speed), up_speed(up_speed) {}

        bool operator()(xEnt& ent)
        {
            xVec3 hit_pos;
#if IN_JUL19
            if (boundHitsBound(*bound, ent.bound, hit_pos)) {
#else
            if (from != &ent && boundHitsBound(*bound, ent.bound, hit_pos)) {
#endif
                xVec3 hit = getKnockback(bound, *xEntGetPos(&ent), away_speed, up_speed);
#if IN_JUL19
                zCombatDamage(&ent, zCombatDamageInfo(from, damage, zHS_THROW, zHT_GENERAL, hit, hit_pos, xVec3::m_Null));
#else
                zCombatDamage(&ent, zCombatDamageInfo(from, damage, zHS_EXPLOSION, zHT_GENERAL, hit, hit_pos, xVec3::m_Null));
#endif
            }
            return true;
        }
    };
} // namespace

#if IN_JUL19
void bound_damage(xBound& bound, xEnt* fromEnt, S32 player_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback)
#else
void bound_damage(xBound& bound, xEnt* fromEnt, S32 player_damage, S32 obj_damage, S32 npc_damage, F32 awayKnockback,
                  F32 upKnockback)
#endif
{
    xQuickCullForBound(&bound.qcd, &bound);

#if IN_JUL19
    damage_callback cb(fromEnt, &bound, npc_damage, awayKnockback, upKnockback);
    xGridCheckBound(colls_grid, bound, bound.qcd, cb);
    xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);

    if (npc_damage > 0) {
        xGridCheckBound(npcs_grid, bound, bound.qcd, cb);
    }

    if (player_damage) {
#else
    if (obj_damage > 0) {
        damage_callback cb(fromEnt, &bound, obj_damage, awayKnockback, upKnockback);

        xGridCheckBound(colls_grid, bound, bound.qcd, cb);
        xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
    }
    if (npc_damage > 0) {
        damage_callback cb(fromEnt, &bound, npc_damage, awayKnockback, upKnockback);
        xGridCheckBound(npcs_grid, bound, bound.qcd, cb);
    }
    if (player_damage > 0) {
#endif
        xVec3 hit_pos;
#if IN_JUL19
        if (boundHitsBound(bound, ZPLAYER->bound, hit_pos)) {
#else
        if (!globals.player.ControlOff && boundHitsBound(bound, ZPLAYER->bound, hit_pos)) {
#endif
            xVec3 hit = getKnockback(&bound, *xEntGetPos(ZPLAYER), awayKnockback, upKnockback);
#if IN_JUL19
            zCombatDamage(ZPLAYER, zCombatDamageInfo(fromEnt, player_damage, zHS_THROW, zHT_GENERAL, hit, hit_pos,
                                                     xVec3::m_Null));
#else
            zCombatDamage(ZPLAYER, zCombatDamageInfo(fromEnt, player_damage, zHS_EXPLOSION, zHT_GENERAL, hit, hit_pos,
                                                     xVec3::m_Null));
#endif
        }

        const xSphere* player_spheres[zPlayer::MAX_EXTRA_SPHERES];
        S32 num_spheres = ZPLAYER->GetCollisionSpheres(player_spheres);
        for (S32 i = 0; i < num_spheres; i++) {
            xBound test_bound;
            test_bound.type = k_XBOUNDTYPE_SPHERE;
            test_bound.sph = *player_spheres[i];
            xQuickCullForBound(&test_bound.qcd, &test_bound);
            xVec3 hit_pos;
#if IN_JUL19
            if (boundHitsBound(bound, test_bound, hit_pos)) {
#else
            if (!globals.player.ControlOff && boundHitsBound(bound, test_bound, hit_pos)) {
#endif
                xVec3 hit = getKnockback(&bound, *xEntGetPos(ZPLAYER), awayKnockback, upKnockback);
#if IN_JUL19
                zCombatDamage(ZPLAYER, zCombatDamageInfo(fromEnt, player_damage, zHS_THROW, zHT_GENERAL, hit,
                                                         hit_pos, xVec3::m_Null));
#else
                zCombatDamage(ZPLAYER, zCombatDamageInfo(fromEnt, player_damage, zHS_EXPLOSION, zHT_GENERAL, hit,
                                                         hit_pos, xVec3::m_Null));
#endif
            }
        }
    }
}

void cylinder_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, F32 blastHeight_2, S32 player_damage,
                     S32 npc_damage, F32 awayKnockback, F32 upKnockback)
{
    xBound bound;
    bound.type = k_XBOUNDTYPE_CYLINDER;
    bound.cyl.center = epicenter;
    bound.cyl.r = blastRadius;
    bound.cyl.h = blastHeight_2;
    bound_damage(bound, fromEnt, player_damage, npc_damage, awayKnockback, upKnockback);
}

#if IN_JUL19
void sphere_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, S32 player_damage, S32 npc_damage,
                   F32 awayKnockback, F32 upKnockback)
#else
void sphere_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, S32 player_damage, S32 obj_damage,
                   S32 npc_damage, F32 awayKnockback, F32 upKnockback)
#endif
{
    xBound bound;
    bound.type = k_XBOUNDTYPE_SPHERE;
    bound.sph.center = epicenter;
    bound.sph.r = blastRadius;
#if IN_JUL19
    bound_damage(bound, fromEnt, player_damage, npc_damage, awayKnockback, upKnockback);
#else
    bound_damage(bound, fromEnt, player_damage, obj_damage, npc_damage, awayKnockback, upKnockback);
#endif
}
