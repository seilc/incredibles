#include "xCommon.h"
#include "zRubbleSystem.h"

#include "xCam.h"
#include "xClumpColl.h"
#include "xCollide.h"
#include "xCollideSweptSphere.h"
#include "xEvent.h"
#include "xGrid.h"
#include "xMath.h"
#include "xMemory.h"
#include "xModel.h"
#include "xQuickCull.h"
#include "xRand.h"
#include "xScrFx.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#if IN_JUL19
#include "zBomb.h"
#endif
#include "zCombat.h"
#include "zFire.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zMain.h"
#include "zParticleCustom.h"
#include "zPickup.h"
#include "zPlayer.h"
#include "zReactiveAnimation.h"
#include "zSurface.h"
#include "zThrowableSystem.h"

namespace
{
    xModelInstance* load_model(U32 id, F32 scale)
    {
        RpAtomic* atomic = xModelFindAtomic(id);
        if (!atomic) {
            return NULL;
        }

        xModelInstance* model = xModelInstanceAlloc(atomic, NULL, 0);
        if (scale == 1.0f) {
            scale = 0.0f;
        }
        model->Scale = scale;
        return model;
    }

    namespace tweak
    {
        namespace rubble_bomb
        {
            namespace blur
            {
                xModelBlur::config_data cfg = { 1, 1.5f, 1.5f, 1.5f, 1.5f, 0.2f, 0.3f, 0.0f, 32 };
            } // namespace blur
#if IN_JUL19
            const F32 gravity = 30.0f; // GUESSED NAME
#endif
        } // namespace rubble_bomb

#if !IN_JUL19
        namespace rubble_chunk
        {
            namespace burn
            {
                const zFire::property_set props = { 0.0f, 0.0f, ISND_INVALID_SND_GROUP_HANDLE };
            } // namespace burn
        } // namespace rubble_chunk
#endif
    } // namespace tweak

#if IN_JUL19
    struct cb_collide_sphere_statics
    {
        const xSphere& sphere;
        xCollis& coll;
        S32 hit_calc;
        z::rubble_system* rubsys;

        cb_collide_sphere_statics(const xSphere& sphere, xCollis& coll, z::rubble_system* rubsys)
            : sphere(sphere), coll(coll), hit_calc(coll.flags & ~k_HIT_IT), rubsys(rubsys)
        {
        }

        bool operator()(xEnt& ent)
        {
            if (!(ent.chkby & k_XENT_COLLTYPE_PC)) {
                return true;
            }

            if (!(ent.collType & (k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN))) {
                return true;
            }

            if (!rubsys->collide_with(ent)) {
                return true;
            }

            xCollis c; // GUESSED NAME
            c.flags = ent.collLev == k_XENT_COLLLEV_MODEL ? k_HIT_CALC_DIST : hit_calc;
            xSphereHitsBound(&sphere, &ent.bound, &c);
            if (!(c.flags & k_HIT_IT)) {
                return true;
            }

            if (c.dist > coll.dist) {
                return true;
            }

            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                c.flags = hit_calc;
                xSphereHitsModel(&sphere, ent.model, &c);
                if (!(c.flags & k_HIT_IT)) {
                    return true;
                }

                if (c.dist > coll.dist) {
                    return true;
                }
            }

            memcpy(&coll, &c, sizeof(xCollis));
            coll.oid = ent.id;
            coll.optr = &ent;
            coll.mptr = ent.model;
            return true;
        }
    };

    bool collide_sphere_statics(const xSphere& sphere, xCollis& coll, z::rubble_system* rubsys)
    {
        coll.dist = HUGE;
        coll.flags = (coll.flags & ~k_HIT_IT) | k_HIT_CALC_DIST;
        cb_collide_sphere_statics cb(sphere, coll, rubsys); // GUESSED NAME

        xBound bound; // GUESSED NAME
        bound.type = k_XBOUNDTYPE_SPHERE;
        bound.sph = sphere;
        xQuickCullForSphere(&bound.qcd, &sphere);
        xGridCheckBound(colls_grid, bound, bound.qcd, cb);
        xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);

        xCollis env_coll; // GUESSED NAME
        env_coll.flags = coll.flags;
        env_coll.dist = HUGE;
        xSphereHitsEnv(&sphere, globals.sceneCur->env, &env_coll);
        if (env_coll.dist < coll.dist) {
            xMemoryCopyUpA32(&coll, &env_coll, sizeof(xCollis));
            coll.optr = NULL;
            coll.mptr = NULL;
        }

        return coll.flags & k_HIT_IT;
    }
#else
    void collide_swept_sphere_statics_callback(xScene*, xRay3* ray, xQCData* qcd, xEnt* ent, void* context)
    {
        xSweptSphere* sws = (xSweptSphere*)context;
        if (xQuickCullIsects(qcd, &ent->bound.qcd)) {
            S32 type = ent->baseType;
            if ((type == eBaseTypeStatic || type == eBaseTypePlatform) && !(ent->moreFlags & k_MORE_FLAGS_HITTABLE)) {
                xSweptSphereToEnt(sws, ent, ray);
            }
        }
    }

    bool collide_swept_sphere_statics(xSweptSphere& sws)
    {
        xScene* scene = globals.sceneCur;
        xSweptSphereToEnv(&sws, scene->env);

        xRay3 ray;
        ray.dir = sws.dir;
        ray.origin.x = sws.start.x - sws.dir.x * sws.radius;
        ray.origin.y = sws.start.y - sws.dir.y * sws.radius;
        ray.origin.z = sws.start.z - sws.dir.z * sws.radius;
        ray.min_t = 0.0f;
        ray.max_t = sws.curdist + 2.0f * sws.radius;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xRayHitsGrid(&colls_grid, scene, &ray, collide_swept_sphere_statics_callback, &sws.qcd, &sws);
        xRayHitsGrid(&colls_oso_grid, scene, &ray, collide_swept_sphere_statics_callback, &sws.qcd, &sws);
        return sws.curdist < sws.dist;
    }
#endif

    void random_direction(xVec3& dir)
    {
        F32 yaw = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 z = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = xsqrt(1.0f - xsqr(z));
        dir.assign(r * icos(yaw), r * isin(yaw), z);
    }

#if !IN_JUL19
    void hit_entity(xBase& from, xEnt& ent, F32 damage, zHitSource source)
    {
        if (zReactiveIsReactive(ent)) {
            zReactiveDamage((zEntSimpleObj&)ent, source, damage);
        } else {
            F32 params[6] = { damage, source };
            zEntEvent(&from, &ent, eEventHit, params);
        }
    }

    struct cb_gather_sphere_hits
    {
        xEnt** hits;
        xEnt** end_hits;
        const xSphere& sphere;

        cb_gather_sphere_hits(xEnt** hits, S32 size, const xSphere& sphere)
            : hits(hits), end_hits(hits + size), sphere(sphere)
        {
        }

        bool operator()(xEnt& ent)
        {
            if (!xEntIsVisible(&ent)) {
                return true;
            }

            if (!(ent.moreFlags & k_MORE_FLAGS_HITTABLE)) {
                return true;
            }

            if (!xSphereHitsBound(sphere, ent.bound)) {
                return true;
            }

            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                xCollis coll;
                coll.flags = 0;
                if (!xSphereHitsModel(&sphere, ent.model, &coll)) {
                    return true;
                }
            }

            *hits = &ent;
            hits++;
            if (hits == end_hits) {
                return false;
            }
            return true;
        }
    };

    S32 gather_sphere_hits(xEnt** hits, S32 size, const xSphere& sphere)
    {
        xBound bound;
        bound.type = k_XBOUNDTYPE_SPHERE;
        bound.sph = sphere;
        xQuickCullForSphere(&bound.qcd, &sphere);

        cb_gather_sphere_hits cb(hits, size, sphere);
        xGridCheckBound(colls_grid, bound, bound.qcd, cb);
        xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
        return cb.hits - hits;
    }

    bool sphere_hits_player(const xSphere& sphere)
    {
        const xSphere* spheres[zPlayer::MAX_EXTRA_SPHERES];
        S32 spheres_size = ZPLAYER->GetCollisionSpheres(spheres);
        const xSphere** it = spheres;
        const xSphere** end = spheres + spheres_size;
        for (; it != end; ++it) {
            if (xSphereHitsSphere(**it, sphere)) {
                return true;
            }
        }
        return false;
    }

    void emit_dust(const z::rubble_dust_config& dust, const xVec3& center)
    {
        S32 amount = dust.spawn_min;
        if (dust.spawn_min < dust.spawn_max) {
            amount += xrand_RandomInt32() % (dust.spawn_max - dust.spawn_min);
        }

        if (amount <= 0) {
            return;
        }

        xVec3* loc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        xVec3* vel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        xRandUniformSpherePoints(loc, amount, -1.0f, 1.0f);

        F32 cx = center.x, cy = center.y, cz = center.z;
        F32 vel_min = dust.vel_min;
        F32 vel_range = (1.0f / 4294967296.0f) * (dust.vel_max - vel_min);
        F32 radius_range = (1.0f / 4294967296.0f) * dust.radius;
        for (S32 i = 0; i < amount; i++) {
            F32 velmag = vel_min + vel_range * xrand_RandomInt32();
            vel[i].assign(velmag * loc[i].x, velmag * loc[i].y, velmag * loc[i].z);

            F32 radius = radius_range * xrand_RandomInt32();
            loc[i].assign(cx + radius * loc[i].x, cy + radius * loc[i].y, cz + radius * loc[i].z);
        }

        zParticleCustomEmitDust(loc, vel, amount, dust.alpha, dust.life_min, dust.life_max - dust.life_min,
                                dust.size_min, dust.size_max - dust.size_min, 0.0f, dust.time_span);

        xMEMPOPTEMP(vel);
        xMEMPOPTEMP(loc);
    }

    struct cb_motivate_above
    {
        xVec3 center;
        F32 radius;
        const xEnt* owner_ent;
        z::rubble_system* rubsys;

        cb_motivate_above(z::rubble_chunk* owner)
        {
            rubsys = owner->get_rubble_sys();
            owner_ent = &owner->get_entity();
            center = owner_ent->bound.sph.center;
            radius = owner->get_radius();
        }

        bool operator()(xEnt& ent)
        {
            if (!rubsys->isachunk(ent)) {
                return true;
            }

            if (&ent == owner_ent) {
                return true;
            }

            F32 r = radius + z::rubble_chunk::get_chunk(&ent)->get_radius();
            if (ent.bound.sph.center.y - center.y < -r) {
                return true;
            }

            F32 dx = ent.bound.sph.center.x - center.x, dz = ent.bound.sph.center.z - center.z;
            if (xsqr(dx) + xsqr(dz) > xsqr(r)) {
                return true;
            }

            z::rubble_chunk::get_chunk(&ent)->motivate();
            return true;
        }
    };
#endif

} // namespace

namespace z
{
#if IN_JUL19
    bool rubble_system::collide_with(const xEnt& ent)
    {
        return &ent != config.owner;
    }

    void rubble_system::damage(const xVec3& loc, S32) // GUESSED NAME
    {
        sphere_damage(config.owner, loc, 1.5f, 1, 1, 20.0f, 10.0f);
    }
#endif

    void rubble_system::reset()
    {
#if !IN_JUL19
        visible = true;

        bomb_shrap_emitter.reset();
        if (bomb_shrap_cfg) {
            bomb_shrap_emitter.activate(*bomb_shrap_cfg);
        }

        chunk_shrap_emitter.reset();
        if (chunk_shrap_cfg) {
            chunk_shrap_emitter.activate(*chunk_shrap_cfg);
        }
#endif

        for (bomb_list::node_type *rb = rubble_bombs.begin(), *end_rb = rubble_bombs.end(); rb != end_rb;
             rb = rb->next) {
            rb->value.reset();
        }
        rubble_bombs.reset();

        for (chunk_list::node_type *rc = rubble_chunks.begin(), *end_rc = rubble_chunks.end(); rc != end_rc;
             rc = rc->next) {
            rc->value.reset();
        }
        rubble_chunks.reset();

        need_post_reset = true;
#if !IN_JUL19
        spawn_index = 0;
        pickup_time = 0.0f;
#endif
    }

    void rubble_system::post_reset()
    {
        xLightKit* kit = get_light_kit();

        bomb_list::node_type* rb = rubble_bombs.get_buffer();
        bomb_list::node_type* end_rb = rb + MAX_RUBBLE_BOMBS;
        for (; rb != end_rb; ++rb) {
            rb->value.post_reset(kit);
        }

        need_post_reset = false;
    }

    void rubble_system::update(F32 dt)
    {
#if !IN_JUL19
        U32 old_filter_flags;
        if (!config.collide_dynamic) {
            old_filter_flags = xClumpColl_SetFilterFlags(0, 0xc, 0xc);
        }
#endif

        if (need_post_reset) {
            post_reset();
        }

#if !IN_JUL19
        pickup_time += dt;
#endif

        bomb_list::node_type* rb = rubble_bombs.begin();
        bomb_list::node_type* end_rb = rubble_bombs.end();
        while (rb != end_rb) {
            bomb_list::node_type* next_rb = rb->next;
#if IN_JUL19
            rb->value.update(this, dt);
#else
            rb->value.update(dt);
#endif
            rb = next_rb;
        }

        chunk_list::node_type* rc = rubble_chunks.begin();
        chunk_list::node_type* end_rc = rubble_chunks.end();
        while (rc != end_rc) {
            chunk_list::node_type* next_rc = rc->next;
#if IN_JUL19
            rc->value.update(this, dt);
#else
            rc->value.update(dt);
#endif
            rc = next_rc;
        }

#if !IN_JUL19
        if (!config.collide_dynamic) {
            xClumpColl_RestoreFilterFlags(old_filter_flags);
        }
#endif
    }

    void rubble_system::render() const
    {
#if !IN_JUL19
        if (!visible) {
            return;
        }
#endif

        for (bomb_list::node_type *rb = rubble_bombs.begin(), *end_rb = rubble_bombs.end(); rb != end_rb;
             rb = rb->next) {
            rb->value.render();
        }

        for (chunk_list::node_type *rc = rubble_chunks.begin(), *end_rc = rubble_chunks.end(); rc != end_rc;
             rc = rc->next) {
            rc->value.render();
        }
    }

#if !IN_JUL19
    void rubble_system::post_render_3d() const
    {
        if (!visible) {
            return;
        }

        for (chunk_list::node_type *rc = rubble_chunks.begin(), *end_rc = rubble_chunks.end(); rc != end_rc;
             rc = rc->next) {
            rc->value.post_render();
        }
    }
#endif

    void rubble_system::scene_setup()
    {
        for (S32 i = 0; i < config.chunk_type_count; i++) {
            const rubble_chunk_config& cfg = config.chunk_types[i];
#if IN_JUL19
            zThrowableSystemRegister(cfg.model, HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f,
                                     zThrowableSystemLongmediumCollideCB, NULL, rubble_chunk::throw_destroy_callback,
                                     NULL, NULL, cfg.physics.splash_name);
#else
            xVec3 prefer_offset = { cfg.prefer_offset.x * cfg.scale, cfg.prefer_offset.y * cfg.scale,
                                    cfg.prefer_offset.z * cfg.scale };
            zThrowableSystemRegister(cfg.model, HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f,
                                     zThrowableSystemLongmediumCollideCB, NULL, rubble_chunk::throw_destroy_callback,
                                     NULL, NULL, cfg.physics.splash_name, cfg.throwFlags, &prefer_offset,
                                     &cfg.prefer_up);
#endif
        }
    }

#if IN_JUL19
    void rubble_system::setup(const rubble_system_config& config)
#else
    void rubble_system::setup(const rubble_system_config& config,
                              const zShrapnelEmitterSphere::config_type* bomb_shrap_cfg,
                              const zShrapnelEmitterSphere::config_type* chunk_shrap_cfg)
#endif
    {
#if IN_JUL19
        this->config = config;
#else
        set_config(config);
#endif
        rubble_bombs.create(MAX_RUBBLE_BOMBS, NULL);
        rubble_chunks.create(MAX_RUBBLE_CHUNKS, NULL);

        bomb_list::node_type* rb = rubble_bombs.get_buffer();
        bomb_list::node_type* end_rb = rb + rubble_bombs.max_size();
        for (; rb != end_rb; ++rb) {
#if IN_JUL19
            rb->value.setup(config.bomb_model_id, config.bomb_scale);
#else
            rb->value.setup(this, config.bomb_model_id, config.bomb_scale);
#endif
        }

        S32 types = config.chunk_type_count;
#if !IN_JUL19
        if (types < 1) {
            rubble_chunk_assets = NULL;
        } else {
#endif
            rubble_chunk_assets = new (eMemStaticType_0, 0) xEntAsset[types];
            xMemorySetV32A32(rubble_chunk_assets, 0, types * sizeof(xEntAsset));
#if !IN_JUL19
        }
#endif

        for (S32 i = 0; i < types; i++) {
            rubble_chunk_assets[i].modelInfoID = config.chunk_types[i].model;
        }

        chunk_list::node_type* rc = rubble_chunks.get_buffer();
        chunk_list::node_type* end_rc = rc + rubble_chunks.max_size();
        for (; rc != end_rc; ++rc) {
            rc->value.setup(this);
        }

        lightweight_manager::register_lightweight(this);

#if !IN_JUL19
        this->bomb_shrap_cfg = bomb_shrap_cfg;
        bomb_shrap_emitter.create();
        this->chunk_shrap_cfg = chunk_shrap_cfg;
        chunk_shrap_emitter.create();
#endif

        reset();
    }

#if !IN_JUL19
    void rubble_system::set_config(const rubble_system_config& config)
    {
        this->config = config;
        smash_sound = !config.sound.smash ? ISND_INVALID_SND_GROUP_HANDLE : xSndMgrGetSoundGroup(config.sound.smash);
        burn_sound = !config.sound.burn ? ISND_INVALID_SND_GROUP_HANDLE : xSndMgrGetSoundGroup(config.sound.burn);
        bounce_sound = !config.sound.bounce ? ISND_INVALID_SND_GROUP_HANDLE : xSndMgrGetSoundGroup(config.sound.bounce);
    }

    void rubble_system::set_default_dust_config(rubble_dust_config& dust)
    {
        dust.spawn_min = 0;
        dust.spawn_max = 0;
        dust.vel_min = 1.0f;
        dust.vel_max = 2.0f;
        dust.radius = 1.0f;
        dust.alpha = 1.0f;
        dust.life_min = 1.0f;
        dust.life_max = 2.0f;
        dust.size_min = 1.0f;
        dust.size_max = 2.0f;
        dust.time_span = 1.0f;
    }

    void rubble_system::hurt_player(S32 damage, F32 knockback, F32 dx, F32 dz)
    {
        zCombatDamageInfo info;
        info.from = config.owner;
        info.damage = damage;
        info.source = zHS_KNOCKBACK;
        info.target = zHT_GENERAL;
        info.hitLocation = xEntGetFrame(ZPLAYER)->pos;

        F32 yaw = xatan2(dx, dz);
        F32 sin_yaw = isin(yaw);
        F32 cos_yaw = icos(yaw);
        F32 sin_pitch = isin(DEG2RAD(40.0f));
        F32 cos_pitch = icos(DEG2RAD(40.0f));
        info.knockback.assign(cos_pitch * (knockback * sin_yaw), knockback * sin_pitch,
                              cos_pitch * (knockback * cos_yaw));

        ZPLAYER->Damage(info);
    }

    bool rubble_system::damage_all(const xSphere& sphere, S32 damage, F32 knockback, F32 dx, F32 dz,
                                   zHitSource source)
    {
        bool hit_player = false;
        if (sphere_hits_player(sphere)) {
            hurt_player(damage, knockback, dx, dz);
            hit_player = true;
        }

        damage_scene(sphere, damage, source);
        return hit_player;
    }

    bool rubble_system::damage_all(const xSphere& sphere, S32 damage, F32 knockback, const xVec3& from,
                                   zHitSource source)
    {
        const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
        return damage_all(sphere, damage, knockback, player_loc.x - from.x, player_loc.z - from.z, source);
    }

    void rubble_system::damage_scene(const xSphere& sphere, S32 damage, zHitSource source)
    {
        xEnt* hits[32];
        S32 hits_size = gather_sphere_hits(hits, 32, sphere);
        for (xEnt **it = hits, **end = hits + hits_size; it != end; ++it) {
            hit_entity(*config.owner, **it, damage, source);
        }
    }

    void rubble_bomb::set_default_config(config_type& cfg)
    {
        cfg.explode_radius = 1.5f;
        cfg.explode_time = 0.0f;
        cfg.damage = 1;
        rubble_system::set_default_dust_config(cfg.dust);
    }
#endif

#if IN_JUL19
    void rubble_bomb::setup(U32 model_id, F32 scale)
#else
    void rubble_bomb::setup(rubble_system* rubsys, U32 model_id, F32 scale)
#endif
    {
#if !IN_JUL19
        this->rubsys = rubsys;
#endif
        model = load_model(model_id, 1.0f);
        mat = g_I3;
        this->scale = scale;
#if !IN_JUL19
        flags = 0;
#endif
        blur.create();
#if !IN_JUL19
        smash_ring_cfg = NULL;
        smash_ring.create();
        shadow_mat = g_I3;
        xShadowSimple_CacheInit_Expert(&shadow_cache, NULL, 150);
        shadow_cache.flags |= 0x8;
        refresh_shadow();
#endif
    }

    void rubble_bomb::post_reset(xLightKit* kit)
    {
        xModelSetLightKit(model, kit);
    }

    void rubble_bomb::reset()
    {
    }

#if IN_JUL19
    void rubble_bomb::activate()
#else
    void rubble_bomb::activate(const config_type* cfg, const zSmashRingEmitter::config_type* smash_ring_cfg,
                               const xDecal::emit_context* explode_decal, explode_notify_callback explode_notify,
                               void* explode_notify_context)
#endif
    {
#if !IN_JUL19
        flags = 0;
#endif
        motion_state = MOTION_NONE;
#if !IN_JUL19
        loop_sound = XSNDMGR_INVALID_SND_HANDLE;

        if (cfg) {
            this->cfg = *cfg;
        } else {
            set_default_config(this->cfg);
        }

        this->smash_ring_cfg = smash_ring_cfg;
        this->explode_decal = explode_decal;
        this->explode_notify = explode_notify;
        this->explode_notify_context = explode_notify_context;
#endif
    }

    void rubble_bomb::deactivate()
    {
#if !IN_JUL19
        if (loop_sound != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrFadeOff(loop_sound, 0.1f);
        }
#endif

        if (blur.active()) {
            blur.deactivate();
        }

#if IN_JUL19
        flags = 0;
#endif
    }

#if IN_JUL19
    void rubble_bomb::update(rubble_system* rubsys, F32 dt)
#else
    void rubble_bomb::update(F32 dt)
#endif
    {
#if IN_JUL19
        if (flags & 0x20) {
#else
        if (flags & 0x40) {
#endif
            if (!blur.active()) {
                deactivate();
                rubble_system::bomb_list::node_type* it = rubsys->rubble_bombs.get_iterator(this);
                rubsys->rubble_bombs.erase(it);
            }
            return;
        }

        prev_mat = mat;

        switch (motion_state) {
        case MOTION_NONE:
            break;
        case MOTION_BIND:
            update_motion_bind(rubsys->config.owner, dt);
            break;
        case MOTION_PARABOLA:
#if IN_JUL19
            update_motion_parabola(rubsys, dt);
#else
            update_motion_parabola(dt);
#endif
            break;
        }

        if (motion_state != MOTION_NONE) {
            if (!(flags & 0x8)) {
                prev_mat = mat;
            }
            flags |= 0x8;
        }

#if !IN_JUL19
        if (flags & 0x10) {
            explode(ground_y);
        } else if (flags & 0x20) {
            splode_time += dt;
        }

        if ((flags & 0x20) && splode_time >= cfg.explode_time) {
            flags &= ~(0x20 | 0x4);
            flags |= 0x40;
        }
#endif

        if (flags & 0x8) {
            if ((flags & 0x2) && blur.active()) {
                blur.move(mat.pos);
            }

            if (flags & 0x4) {
                xSphere sphere;
#if IN_JUL19
                sphere.center = mat.pos;
                sphere.r = 1.5f;
                rubsys->damage(mat.pos, flags);
#else
                if (flags & 0x20) {
                    F32 t = splode_time / cfg.explode_time;
                    sphere.r = 1.5f * (1.0f - t) + t * cfg.explode_radius;
                } else {
                    sphere.r = 1.5f;
                }
                sphere.r *= scale;
                sphere.center = mat.pos;

                const xVec3& from = (flags & 0x80) ? xEntGetFrame(rubsys->config.owner)->pos : mat.pos;
                rubsys->damage_all(sphere, cfg.damage, 20.0f, from, zHS_KNOCKBACK);
#endif
            }
        }

#if IN_JUL19
        if (flags & 0x10) {
            explode(rubsys);
        }
#endif

        xMat4x3& model_mat = *(xMat4x3*)model->Mat;
        xMat3x3MulScaleC(&model_mat, &mat, scale, scale, scale);
        model_mat.pos = mat.pos;
        model->Data->worldBoundingSphere.radius = model->Data->boundingSphere.radius * scale;
        prev_dt = dt;
    }

    void rubble_bomb::render()
    {
        if (flags & 0x1) {
            xModelRender(model);
#if !IN_JUL19
            render_shadow();
#endif
        }
    }

    void rubble_bomb::track_bone(S32 bone, const xVec3& offset)
    {
        motion_state = MOTION_BIND;
        motion.bind.bone = bone;
        motion.bind.offset = offset;
    }

#if !IN_JUL19
    void rubble_bomb::show()
    {
        if (!(flags & 0x1)) {
            flags |= 0x1;
            shadow_cache.flags |= 0x1;
            if (cfg.sound.loop) {
                loop_sound = xSndMgrFadeOn(xSndMgrGetSoundGroup(cfg.sound.loop), 0.1f, 0x800, &mat.pos, NULL, NULL,
                                           NULL, NULL);
            }
        }
    }
#endif

    void rubble_bomb::damage_enable(bool knockback_from_boss)
    {
        flags |= 0x4;
        if (knockback_from_boss) {
#if IN_JUL19
            flags |= 0x40;
#else
            flags |= 0x80;
#endif
        }
    }

#if IN_JUL19
    void rubble_bomb::damage_disable()
    {
        flags &= ~0x4;
    }
#endif

    void rubble_bomb::blur_begin()
    {
        if (!(flags & 0x2)) {
            flags |= 0x2;
            tweak::rubble_bomb::blur::cfg.radius = model->Data->worldBoundingSphere.radius;
            blur.activate(0.2f, 1.0f, tweak::rubble_bomb::blur::cfg, model);
        }
    }

    void rubble_bomb::blur_end()
    {
        if (flags & 0x2) {
            flags &= ~0x2;
            if (blur.active()) {
                blur.set_lifetime(0.0f, 0.2f);
            }
        }
    }

    void rubble_bomb::launch(const xVec3& vel, const xVec3& rot_axis, F32 rot_vel)
    {
        motion_state = MOTION_PARABOLA;
        motion.parabola.age = 0.0f;
        motion.parabola.start_mat = mat;
        motion.parabola.start_vel = vel;
        motion.parabola.rot_axis = rot_axis;
        motion.parabola.rot_vel = rot_vel;
    }

    void rubble_bomb::launch_at(const xVec3& target, F32 xzvel)
    {
        xQuat q0, q1, dq;
        xQuatFromMat(&q0, &prev_mat);
        xQuatFromMat(&q1, &mat);
        xQuatDiff(&dq, &q0, &q1);

        xVec3 rot_axis;
        F32 rot_vel;
        xQuatToAxisAngle(&dq, &rot_axis, &rot_vel);
        rot_vel /= prev_dt;

        xVec3 vel;
#if IN_JUL19
        F32 g = -tweak::rubble_bomb::gravity;
#else
        F32 g = -rubsys->config.gravity;
#endif
        F32 dx = target.x - mat.pos.x, dy = target.y - mat.pos.y, dz = target.z - mat.pos.z;
        F32 det = xsqrt(xsqr(dx) + xsqr(dz));
        F32 t;
        if (det < 0.0001f) {
            vel.y = xzvel;
            vel.x = vel.z = 0.0f;
            xMATCH_SIGN(vel.y, dy);

            t = 2.0f * g * dy;
            if (xsqr(vel.y) < t) {
                vel.y = xsqrt(t);
                xMATCH_SIGN(vel.y, dy);
            }
        } else {
            t = det / xzvel;
            F32 rt = 1.0f / t;
            vel.x = dx * rt;
            vel.y = dy * rt - 0.5f * g * t;
            vel.z = dz * rt;
        }

        launch(vel, rot_axis, rot_vel);
    }

#if IN_JUL19
    void rubble_bomb::launch_at_player(F32 xzvel)
    {
        launch_at(*xEntGetCenter(ZPLAYER), xzvel);
    }
#endif

#if IN_JUL19
    void rubble_bomb::explode(rubble_system* rubsys)
#else
    void rubble_bomb::explode(F32 ground_y)
#endif
    {
        motion_state = MOTION_NONE;
        flags |= 0x20;
#if IN_JUL19
        flags &= ~0x1;
#else
        flags &= ~(0x10 | 0x1);
        splode_time = 0.0f;
#endif
        blur_end();

#if IN_JUL19
        spawn_chunks(rubsys);
#else
        xVec3 center = mat.pos;
        if (ground_y > -HUGE) {
            center.y = ground_y;

            if (smash_ring_cfg) {
                smash_ring.start(*smash_ring_cfg, center);
            }

            if (explode_decal) {
                F32 rot = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
                F32 sin_rot = isin(rot);
                F32 cos_rot = icos(rot);

                xMat4x3 decal_mat;
                decal_mat.right.assign(sin_rot, 0.0f, cos_rot);
                decal_mat.up.assign(-cos_rot, 0.0f, sin_rot);
                decal_mat.at.assign(0.0f, -1.0f, 0.0f);
                decal_mat.pos = center;
                decal_mat.pos.y += 0.2f;
                xDecal::emit_env(*explode_decal, decal_mat);
            }

            if (cfg.shake.time > 0.0f) {
                xCameraFXShake(cfg.shake.time, cfg.shake.mag, cfg.shake.cycle, cfg.shake.rot_mag, cfg.shake.radius,
                               &center, cfg.shake.player ? xEntGetCenter(ZPLAYER) : NULL, cfg.shake.y);
            }
        }

        if (rubsys->bomb_shrap_emitter.active()) {
            xMat4x3 shrap_mat;
            shrap_mat.right.assign(0.0f, 0.0f, 1.0f);
            shrap_mat.up.assign(1.0f, 0.0f, 0.0f);
            shrap_mat.at.assign(0.0f, 1.0f, 0.0f);
            shrap_mat.pos = mat.pos;
            rubsys->bomb_shrap_emitter.spawn(shrap_mat, -1);
        }

        emit_dust(cfg.dust, mat.pos);

        if (rubsys->config.chunk_types) {
            spawn_chunks();
        }

        U32 sound = ground_y > -HUGE ? cfg.sound.ground_explode : cfg.sound.explode;
        if (sound) {
            xSndMgrPlay(xSndMgrGetSoundGroup(sound), 0, &mat.pos);
        }

        if (explode_notify) {
            explode_notify(*this, ground_y, explode_notify_context);
        }
#endif
    }

    void rubble_bomb::update_motion_bind(xEnt* owner, F32)
    {
        xModelGetBoneMat((xMat3x3&)mat, *owner->model, motion.bind.bone);

        xMat4x3 bone_mat;
        xModelGetBoneMatScaled(bone_mat, *owner->model, motion.bind.bone);
        xMat4x3Toworld(&mat.pos, &bone_mat, &motion.bind.offset);
    }

#if IN_JUL19
    void rubble_bomb::update_motion_parabola(rubble_system* rubsys, F32 dt)
#else
    void rubble_bomb::update_motion_parabola(F32 dt)
#endif
    {
#if !IN_JUL19
        xVec3 last_loc = mat.pos;
#endif

        motion.parabola.age += dt;
        F32 t = motion.parabola.age;
        if (t >= 10.0f) {
            t = 10.0f;
            flags |= 0x10;
#if !IN_JUL19
            ground_y = -HUGE;
#endif
        }

        const xVec3& p = motion.parabola.start_mat.pos;
        const xVec3& v = motion.parabola.start_vel;
        mat.pos.x = p.x + v.x * t;
#if IN_JUL19
        mat.pos.y = p.y + v.y * t + -0.5f * tweak::rubble_bomb::gravity * t * t;
#else
        mat.pos.y = p.y + v.y * t + -0.5f * rubsys->config.gravity * t * t;
#endif
        mat.pos.z = p.z + v.z * t;

        F32 rot = motion.parabola.rot_vel * t;
        rot = xrmod(M_PI + rot) - M_PI;
        xMat3x3 rot_mat;
        xMat3x3Rot(&rot_mat, &motion.parabola.rot_axis, rot);
        xMat3x3Mul(&mat, &motion.parabola.start_mat, &rot_mat);

#if IN_JUL19
        xSphere sphere;
        sphere.center = mat.pos;
        sphere.r = 1.0f;
        xCollis coll;
        coll.flags = k_HIT_CALC_DEPEN;
        if (collide_sphere_statics(sphere, coll, rubsys)) {
            mat.pos += coll.depen;
            flags |= 0x10;
        }
#else
        xSweptSphere sws;
        xSweptSpherePrepare(&sws, &last_loc, &mat.pos, scale);
        if (collide_swept_sphere_statics(sws)) {
            xSweptSphereGetResults(&sws);
            mat.pos = sws.worldPos;
            ground_y = sws.worldContact.y;
            flags |= 0x10;
        }
#endif
    }

#if IN_JUL19
    void rubble_bomb::spawn_chunks(rubble_system* rubsys)
    {
        S32 emit = 7 + xrand_RandomInt32() % 2;
        if (emit <= 0) {
            return;
        }

        F32 dyaw = 2.0f * M_PI / emit;
        F32 rscale_yaw = (1.0f / 4294967296.0f) * (dyaw * 0.5f);
        F32 yaw_min = 0.0f;
        for (; emit > 0; emit--) {
            F32 yaw = yaw_min + rscale_yaw * xrand_RandomInt32();
            F32 pitch = DEG2RAD(20.0f) + (1.0f / 4294967296.0f) * (DEG2RAD(50.0f) - DEG2RAD(20.0f)) * xrand_RandomInt32();
            F32 radius = 1.2f + (1.0f / 4294967296.0f) * (1.5f - 1.2f) * xrand_RandomInt32();
            F32 velmag = 10.0f + (1.0f / 4294967296.0f) * (20.0f - 10.0f) * xrand_RandomInt32();
            F32 rot_vel = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();

            F32 sin_yaw = isin(yaw);
            F32 cos_yaw = icos(yaw);
            F32 sin_pitch = isin(pitch);
            F32 cos_pitch = icos(pitch);
            xVec3 dir = { sin_yaw * cos_pitch, sin_pitch, cos_yaw * cos_pitch };
            xVec3 loc = { mat.pos.x + radius * dir.x, mat.pos.y + radius * dir.y, mat.pos.z + radius * dir.z };
            xVec3 vel = { velmag * dir.x, velmag * dir.y, velmag * dir.z };
            xVec3 rot_axis;
            random_direction(rot_axis);
            rubsys->spawn_rubble_chunk(loc, vel, rot_axis, rot_vel);

            yaw_min += dyaw;
        }
    }
#else
    void rubble_bomb::spawn_chunks()
    {
        rubsys->spawn_chunks(mat.pos);
    }

    void rubble_system::spawn_chunks(const xVec3& center)
    {
        spawn_index++;

        const rubble_system_config& cfg = config;
        F32 pitch_min = DEG2RAD(cfg.pitch_min);
        F32 rot_vel_min = DEG2RAD(cfg.rot_vel_min);
        F32 rscale_pitch = DEG2RAD(cfg.pitch_max);
        rscale_pitch = (1.0f / 4294967296.0f) * (rscale_pitch - pitch_min);
        F32 rscale_radius = (1.0f / 4294967296.0f) * (cfg.radius_max - cfg.radius_min);
        F32 rscale_vel = (1.0f / 4294967296.0f) * (cfg.vel_max - cfg.vel_min);
        F32 rscale_rot_vel = DEG2RAD(cfg.rot_vel_max);
        rscale_rot_vel = (1.0f / 4294967296.0f) * (rscale_rot_vel - rot_vel_min);

        S32 emit_max = cfg.emit_max;
        S32 emit_min = cfg.emit_min;
        if (emit_max <= 0) {
            return;
        }

        S32 emit = emit_min >= emit_max ? emit_max : emit_min + xrand_RandomInt32() % (emit_max - emit_min);
        if (emit <= 0) {
            return;
        }

        F32 dyaw = 2.0f * M_PI / emit;
        F32 rscale_yaw = (1.0f / 4294967296.0f) * (dyaw * cfg.yaw_variance);
        F32 yaw_min = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        for (; emit > 0; emit--) {
            F32 yaw = xrmod(yaw_min + rscale_yaw * xrand_RandomInt32()) - M_PI;
            F32 pitch = pitch_min + rscale_pitch * xrand_RandomInt32();
            F32 radius = cfg.radius_min + rscale_radius * xrand_RandomInt32();
            F32 velmag = cfg.vel_min + rscale_vel * xrand_RandomInt32();
            F32 rot_vel = rot_vel_min + rscale_rot_vel * xrand_RandomInt32();

            F32 sin_yaw = isin(yaw);
            F32 cos_yaw = icos(yaw);
            F32 sin_pitch = isin(pitch);
            F32 cos_pitch = icos(pitch);
            xVec3 dir = { sin_yaw * cos_pitch, sin_pitch, cos_yaw * cos_pitch };
            xVec3 loc = { center.x + radius * dir.x, center.y + radius * dir.y, center.z + radius * dir.z };
            xVec3 vel = { velmag * dir.x, velmag * dir.y, velmag * dir.z };
            xVec3 rot_axis;
            random_direction(rot_axis);
            spawn_rubble_chunk(loc, vel, rot_axis, rot_vel);

            yaw_min += dyaw;
        }
    }

    void rubble_bomb::refresh_shadow()
    {
        RwTexture* texture = (RwTexture*)xSTFindAsset(HASH_omni_shadow_big);
        shadow_cache.ptr_raster = !texture ? NULL : texture->raster;
        shadow_cache.flags |= 0x10;
    }

    void rubble_bomb::render_shadow()
    {
        shadow_mat.pos = mat.pos;
        xShadowSimple_Add_Expert(&shadow_cache, &shadow_mat, 150, 2.5f * scale, 50.0f, 1.0f);
    }
#endif

    bool rubble_chunk::ball_physics::collided(const xSweptSphere&)
    {
        return true;
    }

    void rubble_chunk::setup(rubble_system* rubsys)
    {
#if !IN_JUL19
        this->rubsys = rubsys;
#endif
        cfg = NULL;
        physics = new (eMemStaticType_0, 0) ball_physics;
        physics->use_cheaper_collision = true;

        rubble_system::chunk_list::node_type* it = rubsys->rubble_chunks.get_iterator(this);
        S32 index = rubsys->rubble_chunks.get_buffer_index(it);
        memset(&ent, 0, sizeof(xEnt));
        ent.id = index;
#if IN_JUL19
        ent.baseType = eBaseTypeOmnidroidal;
#else
        ent.baseType = eBaseTypeRubbleChunk;
#endif
#if IN_JUL19
        ent.collType = k_XENT_COLLTYPE_STAT;
        ent.chkby = k_XENT_COLLTYPE_PC;
#else
        ent.collType = k_XENT_COLLTYPE_DYN;
        ent.chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
#endif
        ent.penby = k_XENT_COLLTYPE_PC;
        ent.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_ENTITY;
        ent.moreFlags = k_MORE_FLAGS_HITTABLE;
        ent.model = NULL;
        ent.collModel = NULL;
        ent.bupdate = bound_update_callback;
        ent.eventFunc = event_handler_callback;
        ent.collLev = k_XENT_COLLLEV_MODEL;
        ent.bound.type = k_XBOUNDTYPE_SPHERE;
        xGridBoundInit(&ent.gridb, &ent);
    }

    void rubble_chunk::reset()
    {
        deactivate();
    }

#if IN_JUL19
    void rubble_chunk::update(rubble_system* rubsys, F32 dt)
#else
    void rubble_chunk::update(F32 dt)
#endif
    {
        if (flags & 0x2) {
#if IN_JUL19
            remove(rubsys);
#else
            motivate_above();
            remove();
#endif
            return;
        }

#if !IN_JUL19
        bounce_time += dt;
#endif
        if (physics->live) {
#if IN_JUL19
            xMat4x3& mat = *xEntGetFrame(&ent); // GUESSED NAME
            physics->update_rotation(mat, mat.pos, dt);
            physics->update_position(&ent, mat.pos, dt);
            ent.bound.sph.center = mat.pos;
#else
            physics->update_rotation(mat, *xBoundCenter(&ent.bound), dt);
            physics->update_position(&ent, mat.pos, dt);
            if (check_surface_damage()) {
                return;
            }

            xMat4x3& model_mat = *(xMat4x3*)ent.model->Mat;
            xMat3x3MulScaleC(&model_mat, &mat, cfg->scale, cfg->scale, cfg->scale);
            model_mat.pos = mat.pos;
#endif
            xBoundUpdate(&ent.bound);
            zGridUpdateEnt(&ent);

            if (physics->live) {
                F32 dx = mat.pos.x - settle_loc.x;
                F32 dy = mat.pos.y - settle_loc.y;
                F32 dz = mat.pos.z - settle_loc.z;
                if (xsqr(dx) + xsqr(dy) + xsqr(dz) < xsqr(0.2f)) {
                    settle_time += dt;
                    if (settle_time > 0.3f) {
#if IN_JUL19
                        physics->live = false;
#else
                        physics->die();
#endif
                    }
                } else {
                    settle_loc = mat.pos;
                    settle_time = 0.0f;
                }
#if IN_JUL19
            } else {
                ent.moreFlags |= k_MORE_FLAGS_THROWABLE;
            }
        }

        if (!(flags & 0x1) && xEntGetFrame(&ent)->pos.y < rubsys->config.ymin) {
            remove(rubsys);
        }
#else
            } else if (bounce_time < 0.3f) {
                F32 t = bounce_time;
                motivate();
                bounce_time = t;
            }
        }

        if (!physics->live) {
            if (physics->get_splashed()) {
                remove();
                return;
            }

            ent.moreFlags |= k_MORE_FLAGS_THROWABLE;
        }

        if (!(flags & 0x1) && mat.pos.y < rubsys->config.ymin) {
            remove();
        }
#endif
    }

    void rubble_chunk::render()
    {
        if (!(flags & 0x2)) {
            xModelRender(ent.model);
        }
    }

#if !IN_JUL19
    void rubble_chunk::post_render()
    {
    }
#endif

    void rubble_chunk::activate(xLightKit* kit, const rubble_chunk_config& cfg, xEntAsset& asset)
    {
        flags = 0;
        this->cfg = &cfg;
#if IN_JUL19
        physics->properties = &cfg.physics;
        physics->radius = cfg.radius;
#endif
        settle_time = 0.0f;
        ent.asset = &asset;
        ent.moreFlags = k_MORE_FLAGS_HITTABLE;
#if IN_JUL19
        ent.model = load_model(cfg.model, cfg.scale);
        ent.model->Object = &ent;
        xModelSetLightKit(ent.model, kit);
        ent.collModel = ent.model;
        ent.bound.sph.r = cfg.radius;
        xGridBoundInit(&ent.gridb, &ent);
#else
        ent.model = load_model(cfg.model, 1.0f);
        ent.model->Object = &ent;
        ent.collModel = ent.model;
        xModelSetLightKit(ent.model, kit);

        xMat4x3& model_mat = *(xMat4x3*)ent.model->Mat;
        ent.bound.type = k_XBOUNDTYPE_OBB;
        ent.bound.mat = &model_mat;
        xBoxForModelLocal(ent.bound.box.box, ent.model, true);
        xGridBoundInit(&ent.gridb, &ent);

        physics->properties = &cfg.physics;
        physics->radius = cfg.radius;
        if (physics->radius < 0.0f) {
            xVec3 corner_dist = ent.bound.box.box.upper - ent.bound.box.box.lower;
            F32 radius = MIN(corner_dist.x, corner_dist.y);
            radius = MIN(radius, corner_dist.z);
            physics->radius = 0.5f * radius * cfg.scale;
        }
#endif
    }

    void rubble_chunk::deactivate()
    {
        cfg = NULL;
        xGridRemove(&ent.gridb);
        xModelInstanceFree(ent.model);
    }

    void rubble_chunk::launch(const xVec3& loc, const xVec3& vel, const xVec3& rot_axis, F32 rot_vel)
    {
#if IN_JUL19
        physics->live = true;
        physics->splashed = false;
        physics->ground_normal.assign(0.0f, 1.0f, 0.0f);
#else
        bounce_time = 0.0f;
        physics->reset_physics();
#endif
        physics->velocity = vel;
        physics->rotation_velocity.cross_ypos(rot_axis);
        physics->rotation_velocity.right_normalize();
        physics->rotation_velocity *= cfg->radius * rot_vel;

        ent.flags = k_XENT_IS_VISIBLE;
#if IN_JUL19
        ent.chkby = k_XENT_COLLTYPE_PC;
#else
        ent.chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
#endif
        ent.penby = k_XENT_COLLTYPE_PC;
#if IN_JUL19
        xMat4x3& mat = *xEntGetFrame(&ent); // GUESSED NAME
#endif
        mat = g_I3;
        mat.pos = loc;

#if IN_JUL19
        ent.bound.sph.center = mat.pos;
#else
        xMat4x3& model_mat = *(xMat4x3*)ent.model->Mat;
        xMat3x3MulScaleC(&model_mat, &mat, cfg->scale, cfg->scale, cfg->scale);
        model_mat.pos = mat.pos;
#endif
        xBoundUpdate(&ent.bound);
        zGridUpdateEnt(&ent);

        settle_loc = mat.pos;
        settle_time = 0.0f;
#if !IN_JUL19
        spawn_index = rubsys->spawn_index;
#endif
    }

#if IN_JUL19
    void rubble_chunk::remove(rubble_system* rubsys)
#else
    void rubble_chunk::remove()
#endif
    {
        deactivate();
        rubble_system::chunk_list::node_type* it = rubsys->rubble_chunks.get_iterator(this);
        rubsys->rubble_chunks.erase(it);
    }

#if !IN_JUL19
    void rubble_chunk::vanish()
    {
        if (!(flags & 0x2)) {
            flags |= 0x2;
            ent.flags = 0;
            ent.moreFlags = 0;
        }
    }

    void rubble_chunk::hitby(const xBase* from)
    {
        if (flags & 0x2) {
            return;
        }

        if (physics->live && from == rubsys->config.owner && spawn_index == rubsys->spawn_index) {
            return;
        }

        smash(true);
    }
#endif

#if IN_JUL19
    void rubble_chunk::smash()
#else
    void rubble_chunk::smash(bool reward)
#endif
    {
        if (flags & 0x2) {
            return;
        }

        flags |= 0x2;
        ent.flags = 0;
#if !IN_JUL19
        ent.moreFlags = 0;
        ent.chkby = k_XENT_COLLTYPE_NONE;
        ent.penby = k_XENT_COLLTYPE_NONE;
        zGridUpdateEnt(&ent);

        const xVec3& center = *xEntGetCenter(&ent);
        if (rubsys->chunk_shrap_emitter.active()) {
            xMat4x3 shrap_mat;
            shrap_mat.right.assign(0.0f, 0.0f, 1.0f);
            shrap_mat.up.assign(1.0f, 0.0f, 0.0f);
            shrap_mat.at.assign(0.0f, 1.0f, 0.0f);
            shrap_mat.pos = center;
            rubsys->chunk_shrap_emitter.spawn(shrap_mat, -1);
        }

        emit_dust(cfg->dust, center);
        if (rubsys->smash_sound != ISND_INVALID_SND_GROUP_HANDLE) {
            xSndMgrPlay(rubsys->smash_sound, 0, &center);
        }

        if (reward) {
            rubsys->try_spawn_pickup(center, cfg->radius == -1.0f ? 0.5f : cfg->radius);
        }
#endif
    }

#if !IN_JUL19
    void rubble_chunk::motivate()
    {
        if (!(flags & 0x3)) {
            bounce_time = 0.0f;
            physics->live = true;
            settle_loc = mat.pos;
            settle_time = 0.0f;
            ent.moreFlags &= (U16)~k_MORE_FLAGS_THROWABLE;
        }
    }

    F32 rubble_chunk::time_to_target() const
    {
        if (!throw_locked()) {
            return 0.0f;
        }

        S32 index = zThrowableSystemFindRunningThrow(&ent);
        if (index == -1) {
            return 0.0f;
        }

        return zThrowableSystemTimeToTarget(index);
    }

    void rubble_chunk::motivate_above()
    {
        xVec3 lower = ent.bound.sph.center;
        xVec3 upper = ent.bound.sph.center;
        lower -= cfg->radius;
        upper += cfg->radius;

        xBound bound;
        xBoundFromBox(bound, lower, upper);
        cb_motivate_above cb(this);
        xGridCheckBound(colls_grid, bound, bound.qcd, cb);
    }

    bool rubble_chunk::check_surface_damage()
    {
        if (!physics->had_collision()) {
            return false;
        }

        xSurface* surf = physics->get_collision_surface();
        if (!surf) {
            return false;
        }

        zSurfAssetIN* surfass = ((zSurfaceProps*)surf->moprops)->asset;
        if (surfass->damage_amount <= 0) {
            return false;
        }

        xMat4x3& model_mat = *(xMat4x3*)ent.model->Mat;
        model_mat.pos = physics->get_impact_location();
        smash(false);

        if (surfass->damage_type == zHS_FIRE) {
            zFire::spawn_data hellspawn;
            hellspawn.flags = 0x261;
            hellspawn.loc = physics->get_impact_location();
            hellspawn.up = g_Y3;
            hellspawn.radius = 0.6f;
            hellspawn.fuel = 6.0f;
            hellspawn.heat = 0.0f;
            hellspawn.heat_absorb = 0.0f;
            hellspawn.driver = NULL;
            hellspawn.props = &tweak::rubble_chunk::burn::props;
            ((zFire::property_set*)hellspawn.props)->sound_group = xSndMgrGetSoundGroup(xStrHash("FIRE_SGRP"));
            zFire::emit(hellspawn);

            if (rubsys->burn_sound != ISND_INVALID_SND_GROUP_HANDLE) {
                xSndMgrPlay(rubsys->burn_sound, 0, &model_mat.pos);
            }
        }

        remove();
        return true;
    }
#endif

#if IN_JUL19
    void rubble_chunk::bound_update_callback(xEnt* ent, xVec3* pos) // GUESSED NAME
#else
    void rubble_chunk::bound_update_callback(xEnt* ent, xVec3*)
#endif
    {
        get_chunk(ent);
#if IN_JUL19
        ent->bound.sph.center = *pos;
#endif
        xBoundUpdate(&ent->bound);
        zGridUpdateEnt(ent);
    }

#if IN_JUL19
    U32 rubble_chunk::throw_destroy_callback(xEnt* ent, void*)
#else
    U32 rubble_chunk::throw_destroy_callback(xEnt* ent, void*, bool impact)
#endif
    {
        rubble_chunk* chunk = get_chunk(ent);
        chunk->flags &= ~0x1;
#if IN_JUL19
        chunk->smash();
#else
        if (impact) {
            chunk->smash(false);
        } else {
            chunk->vanish();
        }
#endif
        return 0;
    }

#if IN_JUL19
    void rubble_chunk::event_handler_callback(xBase*, xBase* to, U32 event, const F32*, xBase*, U32)
#else
    void rubble_chunk::event_handler_callback(xBase* from, xBase* to, U32 event, const F32*, xBase*, U32)
#endif
    {
        rubble_chunk* chunk = get_chunk(to);
        switch (event) {
        case eEventHit:
            if (chunk->flags & 0x1) {
#if IN_JUL19
                zThrowableSystemDestroy(&chunk->ent);
#else
                zThrowableSystemDestroy(&chunk->ent, true);
#endif
            } else {
#if IN_JUL19
                chunk->smash();
#else
                chunk->hitby(from);
#endif
            }
            break;
        case eEventPickup:
            chunk->flags |= 0x1;
#if !IN_JUL19
            chunk->motivate_above();
#endif
            break;
        }
    }

    rubble_system::chunk_list::node_type* rubble_system::find_stale_chunk() const
    {
        const xMat4x3& cam_mat = globals.cam->mat;
#if IN_JUL19
        F32 px = cam_mat.at.x, py = cam_mat.at.y, pz = cam_mat.at.z;
        F32 pdist = cam_mat.pos.x * px + cam_mat.pos.y * py + cam_mat.pos.z * pz;
#else
        F32 px = cam_mat.pos.x, py = cam_mat.pos.y, pz = cam_mat.pos.z;
#endif
        chunk_list::node_type* farthest = rubble_chunks.end();
        F32 farthest_dist2 = -HUGE;

        chunk_list::node_type* it = rubble_chunks.begin();
        chunk_list::node_type* end = rubble_chunks.end();
        for (; it != end; it = it->next) {
            rubble_chunk& chunk = it->value;
            if (chunk.deaths_door()) {
                break;
            }

#if IN_JUL19
            if (chunk.locked() || chunk.moving()) {
#else
            if (chunk.throw_locked() || chunk.moving()) {
#endif
                continue;
            }

            const xVec3& center = chunk.get_center();
#if IN_JUL19
            F32 dist2 = center.x * px + center.y * py + center.z * pz;
            if (dist2 < pdist) {
                break;
            }
#else
            F32 radius = chunk.get_radius();
            RwSphere sphere;
            sphere.center = (const RwV3d&)center;
            sphere.radius = radius;
            if (!RwCameraFrustumTestSphere(xglobals->screen->icam, &sphere)) {
                break;
            }

            F32 dx = center.x - px, dy = center.y - py, dz = center.z - pz;
            F32 dist2 = xsqr(dx) + xsqr(dy) + xsqr(dz);
#endif
            if (dist2 > farthest_dist2) {
                farthest = it;
                farthest_dist2 = dist2;
            }
        }

        if (it == end) {
            it = farthest;
        }
        return it;
    }

    xLightKit* rubble_system::get_light_kit()
    {
        if (config.owner) {
            return config.owner->model->LightKit;
        }
        return (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit);
    }

    void rubble_system::spawn_rubble_chunk(const xVec3& loc, const xVec3& vel, const xVec3& rot_axis, F32 rot_vel)
    {
        if (rubble_chunks.full()) {
            chunk_list::node_type* it = find_stale_chunk();
            if (it == rubble_chunks.end()) {
                return;
            }

            it->value.deactivate();
            rubble_chunks.erase(it);
        }

        rubble_chunks.push_back();
        rubble_chunk& chunk = rubble_chunks.back();
        S32 type = config.chunk_type_count == 1 ? 0 : xrand_RandomInt32() % config.chunk_type_count;
        chunk.activate(get_light_kit(), config.chunk_types[type], rubble_chunk_assets[type]);
        chunk.launch(loc, vel, rot_axis, rot_vel);
    }

#if !IN_JUL19
    void rubble_system::count_pickups(S32& health_pickups, S32& power_pickups) const
    {
        health_pickups = power_pickups = 0;
        S32 extras_used = zPickup::ExtrasUsed();
        for (S32 i = 0; i < extras_used; i++) {
            U8 health, power;
            zPickup::GetExtra(i, health, power);
            if (health) {
                health_pickups++;
            } else if (power) {
                power_pickups++;
            }
        }
    }

    void rubble_system::try_spawn_pickup(const xVec3& center, F32 radius)
    {
        bool have_health = config.pickup.health_types_size > 0;
        bool have_power = config.pickup.power_types_size > 0;
        if (!have_health && !have_power) {
            return;
        }

        if (zPickup::ExtrasUsed() >= config.pickup.max_active) {
            return;
        }

        F32 y = center.y - radius;
        F32 yupper = config.pickup.ground_y + 0.5f;
        if (y < config.pickup.ground_y + -0.1f || y > yupper) {
            return;
        }

        F32 spawn_delay, probability, health_ratio;
        zCombat* combat = ZPLAYER->GetCombat();
        if ((F32)combat->currentHitPoints / combat->maximumHitPoints <= config.pickup.er.threshold) {
            spawn_delay = config.pickup.er.spawn_delay;
            probability = config.pickup.er.probability;
            health_ratio = config.pickup.er.health_ratio;
        } else {
            spawn_delay = config.pickup.spawn_delay;
            probability = config.pickup.probability;
            health_ratio = config.pickup.health_ratio;
        }

        if (pickup_time < spawn_delay) {
            return;
        }

        F32 r = xurand();
        if (r >= probability) {
            return;
        }

        if (have_health && have_power) {
            S32 half_active = (config.pickup.max_active + 1) / 2;
            S32 health_pickups, power_pickups;
            count_pickups(health_pickups, power_pickups);
            if (health_pickups > half_active) {
                health_ratio = 0.0f;
            } else if (power_pickups > half_active) {
                health_ratio = 1.0f;
            }
        }

        const U32* types;
        S32 types_size;
        if (r < probability * health_ratio) {
            types = config.pickup.health_types;
            types_size = config.pickup.health_types_size;
        } else {
            types = config.pickup.power_types;
            types_size = config.pickup.power_types_size;
        }

        if (types_size <= 0) {
            return;
        }

        xVec3 loc = { center.x, y, center.z };
        if (config.pickup.allow_spawn && !config.pickup.allow_spawn(loc)) {
            return;
        }

        if (zPickup::SpawnExtra(types[types_size <= 1 ? 0 : xrand_RandomInt32() % types_size], loc)) {
            pickup_time = 0.0f;
        }
    }
#endif

} // namespace z
