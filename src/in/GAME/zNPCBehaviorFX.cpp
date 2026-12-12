#include "xCommon.h"
#include "zNPCBehaviorFX.h"

#include "xCam.h"
#include "xEvent.h"
#include "xIm3DHelper.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xScrPulseGlare.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zCombatLaser.h"
#if !IN_JUL19
#include "zExplosion.h"
#endif
#include "zFlameThrower.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zNPCTypes.h"
#if !IN_JUL19
#include "zReactiveAnimation.h"
#endif
#include "zShrapnelAsset.h"
#include "zTurretSmoke.h"

#include <stdio.h>

#include "decomp.h"

namespace zNPC
{
    static F32 zNPC_PULSE_GLARE_SIZE = 0.2f;
    static F32 zNPC_FLASH_GLARE_SIZE = 0.5f;

    inline void swap_model(xModelInstance** model, xModelInstance* new_model)
    {
        new_model->LightKit = (*model)->LightKit;
        *new_model->Mat = *(*model)->Mat;
        *model = new_model;
    }

    void shrapnel_death::setup()
    {
        RpAtomic* destroyed_model_file = NULL;
        const char* name;
        const char* deathShrapnelName;

        base_model = owner->model;
        destroyed_model = NULL;

        owner->get_parameter("DestroyedModel", &name, NULL);
        if (name) {
            destroyed_model_file = (RpAtomic*)xSTFindAsset(xStrHash(name));
        }

        if (destroyed_model_file) {
            destroyed_model = xEntLoadModel(NULL, destroyed_model_file);
            *destroyed_model->Mat = *owner->model->Mat;
            destroyed_model->Flags &= (U16)~ModelInstance_NoRender;
#if !IN_JUL19
            owner->get_parameter("DestroyedCollidable", &destroyed_collidable, false);
#endif
        }

        owner->get_parameter("DeathShrapnel", &deathShrapnelName, NULL);
        if (deathShrapnelName) {
            shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(deathShrapnelName));
        }
    }

    bool shrapnel_death::runnable(F32 dt)
    {
        old_pos[1] = old_pos[0];
        old_pos[0] = owner->frame->oldmat.pos;
        old_dt[1] = old_dt[0];
        old_dt[0] = dt;
        return owner->get_combat()->currentHitPoints <= 0;
    }

    void shrapnel_death::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        if (owner->get_type() == NPC_TYPE_TURRET) {
            xVec3 dir = { 0.0f, 1.0f, 0.0f };
            zTurretSmokeSystem turretSmoke(owner->frame->mat.pos, dir);
            zTurretSmokeSystem::add(turretSmoke);
        }

#if IN_JUL19
        owner->kill();
#else
        owner->kill(destroyed_collidable);
#endif

        if (destroyed_model) {
#if IN_JUL19
            xEntShow(owner);
#else
            if (!destroyed_collidable) {
                xEntShow(owner);
            }
#endif
            swap_model(&owner->model, destroyed_model);
        }

#if IN_JUL19
        if (shrapnel && old_dt[1] > 0.0001f) {
            xVec3 velocity = (old_pos[0] - old_pos[1]) / old_dt[1];
#else
        if (shrapnel) {
            xVec3 velocity = old_dt[1] > 0.0001f ? (old_pos[0] - old_pos[1]) / old_dt[1] : g_O3;
#endif
            shrapnel->initCB(shrapnel, owner->model, &velocity, NULL);
        }
    }

    void shrapnel_death::reset()
    {
        if (owner->model != base_model) {
            swap_model(&owner->model, base_model);
        }
    }

    DECOMP_FORCEACTIVE("Destructible", "\0")
    DECOMP_FORCEBLOCK((common* npc, void* mem, S32 value, F32* result) {
        *result = value;
        npc->add_behavior(new (mem) destructible_behavior, -1);
    })

    // UNUSED: needed to match (speculative code)
    void destructible_behavior::setup()
    {
    }

    void flame_bone::setup()
    {
        owner->get_parameter("FlameInvert", index, &invert, false);
        setup_base("Flame");
    }

    void flame_bone::reset()
    {
        turn_off();
    }

    void flame_bone::turn_on()
    {
        if (!flamethrower) {
            flamethrower = new zFlameThrower(false, false, *cfg);
        }
    }

    void flame_bone::turn_off()
    {
        if (flamethrower) {
            flamethrower->ShutDown();
            flamethrower->DoMgrUpdate(true);
            flamethrower->DoMgrRender(true);
            flamethrower = NULL;
        }
    }

#if IN_JUL19
    void flame_bone::update(F32 dt)
#else
    void flame_bone::render()
#endif
    {
        if (flamethrower) {
            xMat4x3 mat;
            xMat3x3Copy(&mat, (xMat3x3*)&owner->model->Mat[aim_bone + 1]);
            if (invert) {
                xVec3Inv(mat.at);
            }
            xMat3x3Mul(&mat, &mat, (xMat3x3*)owner->model->Mat);
            mat.pos = get_position();
#if IN_JUL19
            flamethrower->Update(dt, mat);
#else
            flamethrower->Update(globals.update_dt, mat,
                                 (owner->frame->mat.pos - owner->frame->oldmat.pos) / globals.update_dt);
#endif
        }
    }

    bool flame_bone::runnable(F32)
    {
        return flamethrower != NULL;
    }

    void glare_bone::add_glare_bones(common* owner)
    {
        U32 number = 1;
        bool should_continue = true;

        while (should_continue) {
            char position_parameter_name[96], bone_position_parameter_name[96];
            char aim_parameter_name[96], texture_parameter_name[96], size_parameter_name[96];
            xVec3 position;
            S32 position_bone, aim_bone;
            F32 texture_size;
            const char* texture_name;

            sprintf(bone_position_parameter_name, "GlareBone%d", number);
            sprintf(position_parameter_name, "GlarePosition%d", number);
            sprintf(aim_parameter_name, "GlareAimBone%d", number);
            sprintf(texture_parameter_name, "GlareTexture");
            sprintf(size_parameter_name, "GlareTextureSize");

            owner->get_parameter(position_parameter_name, &position, g_O3);
            owner->get_parameter(bone_position_parameter_name, &position_bone, -1);
            owner->get_parameter(aim_parameter_name, &aim_bone, -1);
            owner->get_parameter(texture_parameter_name, &texture_name, NULL);
            owner->get_parameter(size_parameter_name, &texture_size, zNPC_PULSE_GLARE_SIZE);

            if (aim_bone != -1) {
                glare_bone* bone = new (xMEMALLOC(sizeof(glare_bone), 0)) glare_bone;
                iModelTagSetup(&bone->tag, owner->model->Data, position.x, position.y, position.z);
                bone->position_bone = position_bone;
                bone->position = position;
                bone->aim_bone = aim_bone;
                bone->owner = owner;
                bone->aim_bone = aim_bone;
                bone->glareID = xStrHash(texture_name);
                bone->glareSize = texture_size;
                owner->add_behavior(bone, -1);
            } else {
                should_continue = false;
            }

            number++;
        }
    }

    bool glare_bone::system_event(xBase*, xBase*, U32, const F32*, xBase*, U32)
    {
        return false;
    }

    void glare_bone::setup()
    {
        glareIdx = xScrFX_PulseGlaresAdd(glareID);
        xScrFX_PulseGlaresUpdateSize(glareIdx, glareSize);
        xScrFX_PulseGlaresSetFlag(glareIdx, 0x100, false);
        xScrFX_PulseGlaresSetFlag(glareIdx, 0x1, true);
        reset();
    }

    void glare_bone::reset()
    {
    }

    void glare_bone::update(F32 dt)
    {
        if (position_bone != -1) {
            position = owner->get_bone_world_position(position_bone);
        } else {
            iModelTagEval(owner->model->Data, &tag, owner->model->Mat, &position);
        }

        xVec3 direction = *(xVec3*)&owner->model->Mat[position_bone + 1].at;
        xMat3x3RMulVec(&direction, (xMat3x3*)owner->model->Mat, &direction);
        xScrFX_PulseGlaresUpdateDir(glareIdx, &direction);
        xScrFX_PulseGlaresUpdatePos(glareIdx, &position);
    }

    void flash_bone::add_flash_bones(common* owner, array<flash_bone>& bones)
    {
        S32 number = 0;
        char position_parameter_name[96], bone_position_parameter_name[96], aim_parameter_name[96];
        char texture_parameter_name[96], size_parameter_name[96], aim_offset_name[96];
        xVec3 position;
        S32 position_bone, aim_bone;
        F32 texture_size, aim_offset;
        const char* texture_name;

        do {
            number++;
            sprintf(aim_parameter_name, "FlashAimBone%d", number);
            owner->get_parameter(aim_parameter_name, &aim_bone, -1);
        } while (aim_bone != -1);

        if (number == 1) {
            return;
        }

        bones.create(number - 1);

        for (S32 i = 0; i < bones.size(); i++) {
            number = i + 1;
            sprintf(bone_position_parameter_name, "FlashBone%d", number);
            sprintf(position_parameter_name, "FlashPosition%d", number);
            sprintf(aim_parameter_name, "FlashAimBone%d", number);
            sprintf(aim_offset_name, "FlashAimOffset%d", number);
            sprintf(texture_parameter_name, "FlashTexture");
            sprintf(size_parameter_name, "FlashTextureSize");

            owner->get_parameter(position_parameter_name, &position, g_O3);
            owner->get_parameter(bone_position_parameter_name, &position_bone, -2);
            owner->get_parameter(aim_parameter_name, &aim_bone, -1);
            owner->get_parameter(texture_parameter_name, &texture_name, NULL);
            owner->get_parameter(size_parameter_name, &texture_size, zNPC_FLASH_GLARE_SIZE);
            owner->get_parameter(aim_offset_name, &aim_offset, 0.0f);

            flash_bone& bone = bones[i];
            if (position_bone == -2) {
                iModelTagSetup(&bone.tag, owner->model->Data, position.x, position.y, position.z);
            } else {
                bone.position = position;
            }
            bone.position_bone = position_bone;
            bone.aim_bone = aim_bone;
            bone.owner = owner;
            bone.aim_bone = aim_bone;
            bone.glareID = xStrHash(texture_name);
            bone.glareSize = texture_size;
            bone.offset_size = aim_offset;
            owner->add_behavior(&bone, -1);
        }
    }

    bool flash_bone::system_event(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
    {
        switch (toEvent) {
        case eEventFire:
            flash();
            break;
        }
        return false;
    }

    void flash_bone::setup()
    {
        glareIdx = xScrFX_PulseGlaresAdd(glareID);
        xScrFX_PulseGlaresUpdateSize(glareIdx, glareSize);
        if (!xfeq0(offset_size)) {
            xScrFX_PulseGlaresSetScale(glareIdx, offset_size);
        } else {
            xScrFX_PulseGlaresSetFlag(glareIdx, 0x20, true);
        }
        xScrFX_PulseGlaresSetFlag(glareIdx, 0x100, false);
        xScrFX_PulseGlaresSetFlag(glareIdx, 0x1, true);
        reset();
    }

    void flash_bone::reset()
    {
    }

    void flash_bone::flash()
    {
        xScrFX_PulseGlaresSetFlag(glareIdx, 0x1, false);
        xScrFX_PulseGlaresSetFlag(glareIdx, 0x2, false);
        xScrFX_PulseGlaresSetFlag(glareIdx, 0x4, false);
    }

    void flash_bone::update(F32 dt)
    {
        if (xScrFX_PulseGlaresCheckFlag(glareIdx, 0x2)) {
            xVec3 flash_pos;
            if (position_bone == -2) {
                iModelTagEval(owner->model->Data, &tag, owner->model->Mat, &flash_pos);
            } else if (position_bone == -1) {
                xMat4x3Toworld(&flash_pos, (xMat4x3*)owner->model->Mat, &position);
            } else {
                flash_pos = owner->get_bone_world_position(position_bone);
                if (!xfeq0(offset_size)) {
                    xVec3 direction = *(xVec3*)&owner->model->Mat[aim_bone + 1].at;
                    xMat3x3RMulVec(&direction, (xMat3x3*)owner->model->Mat, &direction);
                    xScrFX_PulseGlaresUpdateDir(glareIdx, &direction);
                }
            }
            xScrFX_PulseGlaresUpdatePos(glareIdx, &flash_pos);
        }
    }

    void firing_bone::setup_base(const char* prefix)
    {
        char buffer[256];
        xVec3 position;

        sprintf(buffer, "%sDirection", prefix);
        owner->get_parameter(buffer, index, &fire_direction, xVec3::m_UnitAxisZ);
        sprintf(buffer, "%sPosition", prefix);
        owner->get_parameter(buffer, index, &position, xVec3::m_Null);
        sprintf(buffer, "%sBone", prefix);
        owner->get_parameter(buffer, index, &position_bone, -1);
        sprintf(buffer, "%sAimBone", prefix);
        owner->get_parameter(buffer, index, &aim_bone, -1);
        sprintf(buffer, "%sPositionAtomic", prefix);
        owner->get_parameter(buffer, index, &atomic_num, 0);

        if (position_bone == -1) {
            xModelInstance* atomic = owner->model;
            for (S32 i = 0; i < atomic_num; i++) {
                atomic = atomic->Next;
            }
            xModelTagSetup(&tag, atomic, &position);
        } else {
            sprintf(buffer, "%sOffset", prefix);
            owner->get_parameter(buffer, index, &bone_offset, xVec3::m_Null);
        }
    }

    xVec3 firing_bone::get_position()
    {
        xVec3 position;

        if (position_bone != -1) {
            position = owner->get_bone_world_position_offset(position_bone, bone_offset);
        } else {
            xModelInstance* atomic = owner->model;
            for (S32 i = 0; i < atomic_num; i++) {
                atomic = atomic->Next;
            }
            iModelTagEval(atomic->Data, &tag, owner->model->Mat, &position);
        }

        return position;
    }

    xVec3 firing_bone::get_direction()
    {
        xVec3 direction;
        xMat3x3RMulVec(&direction, (xMat3x3*)&owner->model->Mat[aim_bone + 1], &fire_direction);
        xMat3x3RMulVec(&direction, (xMat3x3*)owner->model->Mat, &direction);
        return direction;
    }

#if !IN_JUL19
    bool muzzel_flash::need_setup = true;
#endif
    muzzel_flash::config muzzel_flash::default_config;
    S32 muzzel_flash::system_id;

    void muzzel_flash::setup()
    {
#if IN_JUL19
        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("ExplosionFlash_Tan_64"));
        if (!texture) {
            return;
        }

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.texture = texture;
        batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDONE;
        batch_system.stride = sizeof(particle);
        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
#else
        need_setup = true;
#endif
        default_config.color_r = 255;
        default_config.color_g = 255;
        default_config.color_b = 255;
        default_config.color_a = 254;
        default_config.size = 0.6f;
        default_config.emit_rate = 400.0f;
        default_config.life = 0.15f;
        default_config.speed = 20.0f;
        default_config.min_rot = -5.0f;
        default_config.max_rot = 5.0f;
        default_config.fade_time = 0.05f;
    }

#if !IN_JUL19
    void muzzel_flash::static_setup()
    {
        need_setup = false;

        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("ExplosionFlash_Tan_64"));

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.texture = texture;
        batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDONE;
        batch_system.stride = sizeof(particle);
        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }
#endif

    void muzzel_flash::emit(const xVec3& position, const xVec3& normal, F32& emit_remaining, F32 dt, config* cfg)
    {
#if !IN_JUL19
        if (need_setup) {
            static_setup();
        }
#endif

        F32 true_dt = dt;
        F32 time_passed = (1.0f - emit_remaining) / cfg->emit_rate;
        emit_remaining += cfg->emit_rate * dt;
        S32 emit = emit_remaining;

        while (emit > 0) {
            particle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);
            if (count == 0) {
                emit_remaining = 0.0f;
                break;
            }

            particle* end = p + count;
            while (p != end) {
                if (p == end) {
                    break;
                }

                p->life = cfg->life + true_dt - dt;
                p->vel = normal * cfg->speed;
                p->rot = M_PI * (xurand() - 0.5f);
                p->rot_delta = cfg->min_rot + xurand() * (cfg->max_rot - cfg->min_rot);
                p->cfg = cfg;
                xVec3AddScaled(p->pos, position, p->vel, dt);
                time_passed += 1.0f / cfg->emit_rate;
                dt -= 1.0f / cfg->emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

    S32 muzzel_flash::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;
        particle* p = (particle*)mem;
        particle* end = p + count;

        while (p != end) {
            p->life -= dt;
            if (p->life < 0.0f) {
                // BUG: copies the next-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            p->pos += p->vel * dt;
            p->rot += p->rot_delta * dt;
            p->rot = xDangleClamp(p->rot);

            F32 u = p->life / p->cfg->life;
            p->size = u * (u * (p->cfg->size * u));

            if (!p->cfg->on) {
                p++;
                continue;
            }

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = p->pos;
                pool.color->b = p->cfg->color_b;
                pool.color->g = p->cfg->color_g;
                pool.color->r = p->cfg->color_r;

                F32 alpha = p->cfg->color_a;
                if (p->life < p->cfg->fade_time) {
                    alpha *= p->life / p->cfg->fade_time;
                }
                pool.color->a = alpha;

                pool.SetRot(p->rot);
                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (particle*)mem;
    }

    void laser_bone::reset()
    {
        muzzel_flash_time = 0.0f;
    }

    void laser_bone::setup()
    {
        const char* hit_mark_texture;
        const char* explosion_name;
        xVec3 color_vec;

        owner->get_parameter("LaserSpeed", &laser_speed, 50.0f);
        owner->get_parameter("LaserLength", &laser_length, 0.5f);
        owner->get_parameter("LaserDamage", &laser_damage, 10);
        owner->get_parameter("LaserThickness", &laser_thickness, 0.1f);
        owner->get_parameter("LaserShake", &laser_shake, 0.5f);
        owner->get_parameter("FireShake", &fire_shake, 1.0f);
        owner->get_parameter("FireShakeRadius", &fire_shake_radius, 10.0f);
        owner->get_parameter("MaxLaserDistance", &max_laser_distance, 50.0f);
        owner->get_parameter("HitMarkTexture", index, &hit_mark_texture, "");
        owner->get_parameter("MuzzelFlashTime", &flash_time, 0.5f);
        owner->get_parameter("FlashDelay", &flash_delay, 0.15f);
        owner->get_parameter("MuzzelFlash", &has_muzzel_flash, false);
#if !IN_JUL19
        owner->get_parameter("LaserExplosion", &explosion_name, "");

        if (*explosion_name != '\0') {
            explosion_type = zExplosion::find_type(xStrHash(explosion_name));
        } else {
            explosion_type = -1;
        }
#endif

        xVec3 color_vec_black = { 1.0f, 1.0f, 1.0f };
        owner->get_parameter("LaserColor", &color_vec, color_vec_black);
        color.r = 255.0f * color_vec.x;
        color.g = 255.0f * color_vec.y;
        color.b = 255.0f * color_vec.z;
        color.a = 255;

        muzzel_flash_config = muzzel_flash::default_config;

        if (hit_mark_texture) {
            hitmarktextureid = xStrHash(hit_mark_texture);
        } else {
            hitmarktextureid = 0;
        }

        setup_base("Fire");
        muzzel_flash_time = 0.0f;
    }

    void laser_bone::fire(F32 dt)
    {
        xVec3 direction = get_direction();
        fire(direction, dt);
    }

    void laser_bone::fire(const xVec3& direction, F32 dt)
    {
        xVec3 position = get_position();

        if (owner->frame->getDpos().length() > 0.01f) {
            direction.dot(owner->frame->getDpos());
        }

        if (dt > 0.0f) {
            position += direction * (laser_speed * dt);
        }

        z::laser new_laser(owner, position, direction, laser_speed, laser_length, laser_thickness, laser_damage,
                           laser_shake, max_laser_distance, 7.0f, hitmarktextureid, true, color);
#if !IN_JUL19
        if (explosion_type != -1) {
            new_laser.make_explosive(explosion_type);
        }
#endif
        z::laser::add(new_laser);

        muzzel_flash_time = flash_time;
        muzzel_flash_emit = 0.0f;
    }

    void laser_bone::update(F32 dt)
    {
        if (muzzel_flash_time > 0.0f && has_muzzel_flash) {
            muzzel_flash_time -= dt;

            xVec3 position = get_position();
            xVec3 direction = get_direction();

            if (muzzel_flash_time < flash_time) {
                if (!muzzel_flash_config.on) {
                    muzzel_flash::emit(position, direction, muzzel_flash_emit, flash_delay, &muzzel_flash_config);
                } else {
                    muzzel_flash::emit(position, direction, muzzel_flash_emit, dt, &muzzel_flash_config);
                }
                muzzel_flash_config.on = true;
            } else {
                muzzel_flash_config.on = false;
                muzzel_flash::emit(position, direction, muzzel_flash_emit, dt, &muzzel_flash_config);
            }
        }
    }

    void auto_laser_bone::setup()
    {
        owner->get_parameter("RoundDelay", index, &round_delay, 0.1f);
        timer = 0.0f;
        firing = false;
        laser_bone::setup();
    }

    void auto_laser_bone::update(F32 dt)
    {
        if (firing) {
            timer += dt;
            if (timer >= round_delay) {
                timer -= round_delay;
                fire(0.0f);
            }
        }
    }

    static const F32 UBER_RAY_CHECK_FREQUENCY = 0.1f;

    void uber_laser_bone::setup()
    {
#if !IN_JUL19
        U8 color_r, color_g, color_b;
#endif

        owner->get_parameter("MaxUberLaserDistance", &max_laser_distance, 50.0f);
#if !IN_JUL19
        owner->get_parameter("UberLaserColorR", &color_r, (U8)255);
        owner->get_parameter("UberLaserColorG", &color_g, (U8)255);
        owner->get_parameter("UberLaserColorB", &color_b, (U8)255);

        cfg.color.r = color_r;
        cfg.color.g = color_g;
        cfg.color.b = color_b;
        cfg.charge_config.color_r = color_r;
        cfg.charge_config.color_g = color_g;
        cfg.charge_config.color_b = color_b;
        cfg.fire_config.color_r = color_r;
        cfg.fire_config.color_g = color_g;
        cfg.fire_config.color_b = color_b;
#endif

        uber_laser_handle = 0;
        setup_base("UberLaser");
    }

    void uber_laser_bone::fire()
    {
        xVec3 pos = get_position();
        xVec3 dest;
        xVec3Copy(&dest, &pos);
        current_target_dist = max_laser_distance;
        xVec3AddScaled(dest, get_direction(), current_target_dist);
#if IN_JUL19
        z::uber_laser ul(owner, pos, dest, 0.0f, cfg);
#else
        fire(dest);
    }

    void uber_laser_bone::fire(const xVec3& dest)
    {
        z::uber_laser ul(owner, get_position(), dest, 0.0f, &cfg);
#endif
        uber_laser_handle = z::uber_laser::add(ul);
        timer = HUGE;
    }

    void uber_laser_bone::stop_firing()
    {
        z::uber_laser* laser = z::uber_laser::get(uber_laser_handle);
        if (!laser) {
            uber_laser_handle = 0;
        } else {
            laser->stop_firing();
        }
    }

    void uber_laser_bone::update(F32 dt)
    {
        z::uber_laser* laser = z::uber_laser::get(uber_laser_handle);
        if (!laser) {
            uber_laser_handle = 0;
            return;
        }

        timer -= dt;
        if (timer < 0.0f || (laser->get_state() == z::CHARGE && z::uber_laser::state_change(laser->get_time() - dt))) {
            timer = UBER_RAY_CHECK_FREQUENCY;

            xRay3 ray;
            ray.dir = get_direction();
            ray.origin = get_position();
            ray.min_t = 0.0f;
            ray.max_t = max_laser_distance;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            xCollis collisionRecord;
            collisionRecord.flags = 0;
            collisionRecord.dist = HUGE;
            collisionRecord.optr = NULL;
            collisionRecord.mptr = NULL;

            xRayHitsSceneFlags(globals.sceneCur, &ray, &collisionRecord, k_XENT_COLLTYPE_NPC,
                               k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);

            current_target_dist = MIN(ray.max_t, collisionRecord.dist);
        }

        xVec3 pos = get_position();
        xVec3 dest;
        xVec3Copy(&dest, &pos);
        xVec3AddScaled(dest, get_direction(), current_target_dist);
        laser->orient(pos, dest);
    }

    DECOMP_FORCEACTIVE("BeamThickness", "BeamGrow", "BeamFade", "BeamMaxDist", "BeamSpeed", "BeamSegmentDist",
                       "BeamKnockback", "BeamColor", "BeamAlpha", "BeamAimBone", "BeamPosition", "BeamFireBone",
                       "BeamPlayerDamage", "BeamNPCDamage", "BeamTexture", "RibbonTexture", "RibbonLife")
#if IN_JUL19
    DECOMP_FORCEBLOCK((common* npc, U8* value) { npc->get_parameter("BeamColor", 0, value, (U8)0); })
#else
    DECOMP_FORCEBLOCK((common* npc, xDynAsset* dst, const xDynAsset* src, U8* value) {
        *dst = *src;
        npc->get_parameter("BeamColor", 0, value, (U8)0);
    })
#endif

    // UNUSED: needed to match (speculative code)
    void laser_beam_bone::setup()
    {
    }
} // namespace zNPC

namespace {

    xTWEAKABLE F32 spark_emit_rate = 200.0f;

    class SparkParticleSystem
    {
    public:
        struct SparkParticle
        {
            xVec3 pos;
            F32 size;
            xVec3 vel;
            F32 life;
        };

        static S32 system_id;

        static void setup()
        {
            RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("spark_single"));
            if (texture) {
                xParticleBatchSystem batch_system;
                batch_system.context = NULL;
                batch_system.update = update;
                batch_system.pool_type = PGT_POS_COLOR_SIZE;
                batch_system.rs.texture = texture;
                batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
                batch_system.rs.src_blend = rwBLENDSRCALPHA;
                batch_system.rs.dst_blend = rwBLENDONE;
                batch_system.stride = sizeof(SparkParticle);
                system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
            }
        }

        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
        {
            ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)pool_;
            SparkParticle* p = (SparkParticle*)mem;
            SparkParticle* end = p + count;

            while (p != end) {
                p->vel.y -= 0.1f * p->life;

                F32 vel_length = p->vel.length();
                p->vel = p->vel * (MAX(vel_length - 20.0f * dt, 0.0f) / vel_length);

                p->pos += p->vel * dt;

                p->life -= dt;
                if (p->life < 0.0f) {
                    // BUG: copies the next-to-last particle, not the last
                    *p = (--end)[-1];
                    continue;
                }

                xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                    pool.next();
                    if (!pool.valid()) {
                        break;
                    }

                    *pool.pos = p->pos;
                    pool.color->b = 255;
                    pool.color->g = 255;
                    pool.color->r = 255;

                    F32 alpha = MIN((p->life - 0.1f) / 0.1f, 1.0f);
                    pool.color->a = 255.0f * alpha;

                    pool.size->assign(p->size, p->size);
                }

                p++;
            }

            return end - (SparkParticle*)mem;
        }

        static void emit(const xVec3& loc, const xVec3& dir, F32& emit_remaining, F32 dt)
        {
            F32 time_passed = (1.0f - emit_remaining) / spark_emit_rate;
            emit_remaining += spark_emit_rate * dt;

            S32 emit = emit_remaining;

            while (emit > 0) {
                SparkParticle* p;
                S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);
                if (count == 0) {
                    emit_remaining = 0.0f;
                    break;
                }

                SparkParticle* end = p + count;

                while (p != end) {
                    if (p == end) {
                        break;
                    }

                    p->life = 0.4f * xurand() + 0.1f - time_passed;
                    p->size = 0.15f * xurand() + 0.05f;
                    p->vel.x = 10.0f * (xurand() - 0.5f);
                    p->vel.y = 10.0f * (xurand() - 0.5f);
                    p->vel.z = 10.0f * (xurand() - 0.5f);

                    F32 dir_dot = p->vel.dot(dir);
                    if (dir_dot < 0.0f) {
                        p->vel -= dir * dir_dot * 2.0f;
                    }

                    F32 vel_length = p->vel.length();
                    p->vel = p->vel * (MAX(vel_length - 20.0f * dt, 0.0f) / vel_length);

                    p->pos = loc;
                    xVec3AddScaled(p->pos, p->pos, p->vel, time_passed);

                    time_passed += 1.0f / spark_emit_rate;
                    p++;
                }

                emit_remaining -= count;
                emit -= count;
            }
        }
    };

    S32 SparkParticleSystem::system_id;
} // namespace

namespace zNPC
{

    EnergyStream::config energy_bone::energy_config;
    xDecal::emit_context energy_bone::context;

    void energy_bone::static_scene_setup()
    {
        energy_config.speed = 10.0f;
        energy_config.distance_min = 0.0f;
        energy_config.distance_max = 0.4f;
        energy_config.ribbon_texture_repeat = 5.0f;
        energy_config.rot_change_distance = M_PI;
        energy_config.ribbon_segments = 10;
        energy_config.t_change = 0.2f;
        energy_config.alpha = 0.999f;
        energy_config.rot_change = M_PI_2;
        energy_config.max_width = 0.2f;
        energy_config.min_width = 0.1f;
        energy_config.speed = 10.0f;
        energy_config.frequency_min = 10.0f;
        energy_config.frequency_max = 20.0f;
        energy_config.target_velocity = 40.0f;
        energy_config.velocity_blend_k = 1000.0f;
        energy_config.change_distance = 1.0f;

        SparkParticleSystem::setup();

        static const xDecal::curve_node burn_curve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.6f, 1.0f, 1.0f } },
            { 0.7f, { 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
        };
        static xResponseCurve curve;
        curve.reset(6, burn_curve, ARRAY_LENGTH(burn_curve));

        context.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        context.curve = &curve;
        context.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
        context.life = 1.0f;
        context.max_dist = 1.0f;
        context.size.assign(0.4f, 1.0f);

        RwTexture* burn_mark_texture = (RwTexture*)xSTFindAsset(xStrHash("fx_bot_burn"));
        context.texture = burn_mark_texture;
        context.uv[0].x = 0.0f;
        context.uv[0].y = 0.0f;
        context.uv[1].x = 1.0f;
        context.uv[1].y = 1.0f;
    }

    void energy_bone::setup()
    {
        emit_remaining = 0.0f;
        on = false;
        setup_base("Energy");
        owner->get_parameter("EnergyBoneDamage", &damage, 10);
        burn_mark_size = 1.0f;
#if !IN_JUL19
        active_streams = false;
#endif
    }

    void energy_bone::reset()
    {
        emit_remaining = 0.0f;
        on = false;
#if !IN_JUL19
        active_streams = false;
#endif
    }

    void energy_bone::enter_state(const behavior_implementation<common>*)
    {
        active_streams = false;
        had_last_point = false;
    }

    void energy_bone::exit_state()
    {
        for (S32 i = 0; i < 3; i++) {
            EnergyStream* stream = EnergyStream::get(stream_handles[i]);
            if (stream) {
                stream->remove();
            }
        }
#if !IN_JUL19
        active_streams = false;
#endif
    }

    void energy_bone::recalculate_streams()
    {
        for (S32 i = 0; i < 3; i++) {
            EnergyStream* stream = EnergyStream::get(stream_handles[i]);
            if (stream) {
                stream->recalculate();
            }
        }
    }

    void energy_bone::emit_decal(const xVec3& point, const xVec3& direction)
    {
        xMat4x3 mat;
        xMat3x3LookAt(&mat, &direction, &g_O3);
        mat.pos = point - direction * 0.55f;
        xDecal::emit(context, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    }

    void energy_bone::update(F32 dt)
    {
        xVec3 dpos = owner->frame->mat.pos - last_position;
        last_position = owner->frame->mat.pos;

        for (S32 i = 0; i < 3; i++) {
            EnergyStream* stream = EnergyStream::get(stream_handles[i]);
            if (stream) {
                stream->add_dpos(dpos);
            }
        }

        stream_start = get_position();
        xVec3 direction = get_direction();

        if (on) {
            energy_config.velocity_blend_k = 1000.0f;
            energy_config.change_distance = 1.0f;
            energy_config.distance_max = 0.4f;
            energy_config.t_change = 0.2f;

            xRay3 ray;
            ray.origin = stream_start;
            ray.dir = direction;
            ray.min_t = 0.0f;
            ray.max_t = 20.0f;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            xCollis collision_record;
#if IN_JUL19
            collision_record.flags = 0;
#else
            collision_record.flags = k_HIT_CALC_NORM;
#endif
            collision_record.dist = HUGE;
            collision_record.optr = NULL;
            collision_record.mptr = NULL;

            xRayHitsSceneFlags(globals.sceneCur, &ray, &collision_record, k_XENT_COLLTYPE_NPC,
                               k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV | k_XENT_COLLTYPE_UNK_0x80);

            xCollis coll_record_player;
#if IN_JUL19
            coll_record_player.flags = 0;
            coll_record_player.dist = HUGE;
            coll_record_player.optr = NULL;
#else
            coll_record_player.flags = k_HIT_CALC_NORM;
            coll_record_player.optr = NULL;
            coll_record_player.dist = HUGE;
#endif
            coll_record_player.mptr = NULL;
            xRayHitsBound(&ray, &ZPLAYER->bound, &coll_record_player);

            if ((coll_record_player.flags & k_HIT_IT) && coll_record_player.dist < collision_record.dist) {
                collision_record = coll_record_player;
                collision_record.optr = ZPLAYER;
            }

            if (collision_record.flags & k_HIT_IT) {
                stream_end = ray.origin + ray.dir * collision_record.dist;

                if (had_last_point) {
                    xVec3 decal_direction = stream_end - last_decal_point;
                    F32 length = decal_direction.length();
                    if (length > 0.0f) {
                        decal_direction = decal_direction / length;
                    }

                    S32 step = length / 0.9f;
                    for (S32 i = 0; i < step; i++) {
                        xVec3 point = last_decal_point + decal_direction * (0.9f * i);
                        context.life = 1.0f - dt * (1.0f - (F32)i / step);
                        emit_decal(point, ray.dir);
                    }

                    last_decal_point = last_decal_point + decal_direction * (0.9f * step);
                } else {
                    had_last_point = true;
                    last_decal_point = stream_end;
                }

                SparkParticleSystem::emit(stream_end, collision_record.norm, emit_remaining, dt);

                if (collision_record.optr && xBaseIsEntity((xBase*)collision_record.optr)) {
                    zCombatDamageInfo info;
                    info.from = owner;
                    info.damage = damage;
                    info.hitLocation = stream_end;
                    info.source = zHS_LASER;
                    info.target = zHT_GENERAL;
                    info.knockback = direction;
                    zCombatDamage((xEnt*)collision_record.optr, info);

#if !IN_JUL19
                    zEntSimpleObj* reactive_hits[8];
                    S32 reactive_hits_size = zReactiveHitTestRay(reactive_hits, 8, ray);
                    for (S32 i = 0; i < reactive_hits_size; i++) {
                        zReactiveDamage(*reactive_hits[i], zHS_LASER, damage);
                    }
#endif
                }
            } else {
                stream_end = ray.origin + ray.dir * 20.0f;
            }

            if (!last_frame_on) {
                recalculate_streams();
            }

#if IN_JUL19
        } else {
            had_last_point = false;
            energy_config.velocity_blend_k = 30.0f;
            energy_config.change_distance = 0.3f;
            energy_config.t_change = 0.0f;
            energy_config.distance_max = 0.0f;
            stream_end = stream_start + direction * 0.5f;
            if (last_frame_on) {
                recalculate_streams();
            }
        }

        if (!active_streams) {
#else
            if (!active_streams && owner->commonFlags.active) {
#endif
                for (S32 i = 0; i < 3; i++) {
                    EnergyStream stream(&stream_start, &stream_end, &energy_config);
                    stream_handles[i] = EnergyStream::add(stream);
                }
                active_streams = true;
            }
#if !IN_JUL19
        } else {
            had_last_point = false;
            if (active_streams) {
                for (S32 i = 0; i < 3; i++) {
                    EnergyStream* stream = EnergyStream::get(stream_handles[i]);
                    if (stream) {
                        stream->remove();
                    }
                }
                active_streams = false;
            }
        }
#endif

        last_frame_on = on;
    }

    xVec3 aim_bone::bone_pos()
    {
        xVec3 pos;
        if (aim_position_bone == -1) {
            xModelTagEval(owner->model, &tag, &pos);
            return pos;
        }
        return owner->get_bone_world_position(affect);
    }

    bool aim_bone::aim_reset(F32 dt)
    {
        xMat3x3 rot;
        current_rotation += CLAMP(-current_rotation, -rotation_speed * dt, rotation_speed * dt);
        current_rotation = xDangleClamp(current_rotation);
        xMat3x3Rot(&rot, &axis, current_rotation);
        xQuatFromMat(&rotation, &rot);
        return xfeq0(current_rotation);
    }

#if IN_JUL19
    bool aim_bone::aim_at(const xVec3& target, F32 dt)
#else
    F32 aim_bone::aim_at(const xVec3& target, F32 dt)
#endif
    {
#if IN_JUL19
        xVec3 direction = target - bone_pos();
#else
        xVec3 direction;
        xVec3Sub(direction, target, bone_pos());
#endif
        xVec3 forward = { 0.0f, 0.0f, 1.0f };
        direction.safe_normalize(forward);
        return aim(direction, dt);
    }

    F32 aim_bone::angle_diff_model_space(xVec3 direction)
    {
        if (!owner || !owner->model) {
            return 0.0f;
        }

        xVec3 translated_axis;
        xMat3x3RMulVec(&translated_axis, (xMat3x3*)&owner->model->Mat[affect + 1], &axis);
        xVec3 current_facing;
        xMat3x3RMulVec(&current_facing, (xMat3x3*)&owner->model->Mat[affect + 1], &aim_direction);

        direction -= translated_axis * translated_axis.dot(direction);
        direction.safe_normalize(current_facing);

        F32 angle = xacos(current_facing.dot(direction));
        xVec3 right = current_facing.cross(translated_axis);
        if (direction.dot(right) < 0.0f) {
            angle = -angle;
        }
        return angle;
    }

    F32 aim_bone::angle_diff(xVec3 direction)
    {
        if (!owner || !owner->model) {
            return 0.0f;
        }

        xMat3x3LMulVec(&direction, (xMat3x3*)owner->model->Mat, &direction);
        return angle_diff_model_space(direction);
    }

    bool aim_bone::is_aimed(const xVec3& direction)
    {
        return xabs(angle_diff(direction)) < 0.1f;
    }

    bool aim_bone::is_aimed(F32 angle)
    {
        return xabs(angle - current_rotation) < 0.1f;
    }

    bool aim_bone::is_aimed_model_space(const xVec3& direction)
    {
        return xabs(angle_diff_model_space(direction)) < 0.1f;
    }

#if IN_JUL19
    bool aim_bone::aim(F32 angle, F32 dt)
#else
    F32 aim_bone::aim(F32 angle, F32 dt)
#endif
    {
        xMat3x3 rot;

        if (do_reset) {
            do_reset = false;
        }

        angle = xDangleClamp(angle);

        F32 diff_positive = max_rotation - angle;
        F32 diff_negative = min_rotation - angle;
        if (diff_positive < 0.0f || diff_negative > 0.0f) {
            if (xabs(diff_positive) < xabs(diff_negative)) {
                angle = max_rotation;
            } else {
                angle = min_rotation;
            }
        }

        current_rotation += CLAMP(xDangleClamp(angle - current_rotation), -rotation_speed * dt, rotation_speed * dt);
        current_rotation = xDangleClamp(current_rotation);
        xMat3x3Rot(&rot, &axis, current_rotation);
        xQuatFromMat(&rotation, &rot);
#if IN_JUL19
        return is_aimed(angle);
#else
        return angle - current_rotation;
#endif
    }

    void aim_bone::update(F32 dt)
    {
        if (do_reset) {
            aim_reset(dt);
            if (xfeq0(current_rotation)) {
                do_reset = false;
            }
        }
    }

    void aim_bone::reset()
    {
        xQuatInit(&rotation, 1.0f, &g_O3);
        current_rotation = 0.0f;
    }

    void aim_bone::setup()
    {
        owner->get_parameter("RotationSpeed", &rotation_speed, 45.0f);

        xVec3 y_axis = { 0.0f, 1.0f, 0.0f };
        xVec3 z_axis = { 0.0f, 0.0f, 1.0f };
        owner->get_parameter("AimAffectBone", index, &affect, -1);
        owner->get_parameter("AimPositionBone", index, &aim_position_bone, affect);
        owner->get_parameter("AimAxis", index, &axis, y_axis);
        owner->get_parameter("AimDirection", index, &aim_direction, z_axis);

        owner->get_parameter("MaxNegativeRotation", index, &min_rotation, -180.0f);
        min_rotation = CLAMP(DEG2RAD(min_rotation), -M_PI, M_PI);
        owner->get_parameter("MaxPositiveRotation", index, &max_rotation, 180.0f);
        max_rotation = CLAMP(DEG2RAD(max_rotation), -M_PI, M_PI);

        owner->get_parameter("RotationSpeed", index, &rotation_speed, rotation_speed);
        rotation_speed = DEG2RAD(rotation_speed);

        xVec3 pos;
        xVec3 sentinel_no_pos = { -1234.0f, -1234.0f, -1234.0f };
        owner->get_parameter("AimPosition", index, &pos, sentinel_no_pos);
        if (pos.x != -1234.0f || pos.y != -1234.0f || pos.z != -1234.0f) {
            xModelTagSetup(&tag, owner->model, &pos);
            aim_position_bone = -1;
        }

        reset();
    }

    void aim_bone::before_anim_matrices(xAnimPlay*, xQuat* pQuat, xVec3*, S32)
    {
        if (!xfeq0(pQuat[affect].v.length2())) {
            xQuatMul(&pQuat[affect], &pQuat[affect], &rotation);
        } else {
            pQuat[affect] = rotation;
        }
    }

    DECOMP_FORCEACTIVE("TranslateBone%d", "TranslateMaxOffset%d")
    DECOMP_FORCEBLOCK((common* npc, void* mem) { npc->add_behavior(new (mem) translate_bone, -1); })

#if IN_JUL19
    xIm3DHelperQuadBuffer flashing_light_bone::quad_buffer;
#else
    static xIm3DHelperQuadBuffer quad_buffer;
#endif

    void flashing_light_bone::setup()
    {
        xVec3 position;
        owner->get_parameter("FlashingLightPosition", index, &position, xVec3::m_Null);
        xModelTagSetup(&tag, owner->model, &position);

        owner->get_parameter("FlashingLightRed", index, &color.r, (U8)255);
        owner->get_parameter("FlashingLightGreen", index, &color.g, (U8)255);
        owner->get_parameter("FlashingLightBlue", index, &color.b, (U8)255);
        owner->get_parameter("FlashingLightAlpha", index, &color.a, (U8)255);
        owner->get_parameter("FlashingLightSize", index, &half_size, 0.3f);
        half_size *= 0.5f;
        owner->get_parameter("FlashingLightPeriod", index, &period, 1.0f);
        timer = 0.0f;

        if (!quad_buffer.created()) {
            quad_buffer.create(8, "flashing_light", true);
        }
    }

    void flashing_light_bone::reset()
    {
        timer = 0.0f;
    }

    void flashing_light_bone::update(F32 dt)
    {
        timer += dt;
        if (timer < 0.5f * period) {
            xVec3 center;
            xModelTagEval(owner->model, &tag, &center);
            xVec3 halfWidth;
            xVec3ScaleC(halfWidth, globals.cam->mat.right, half_size);
            xVec3 halfHeight;
            xVec3ScaleC(halfHeight, globals.cam->mat.up, half_size);
            quad_buffer.add(center, halfWidth, halfHeight, color);
        } else if (timer > period) {
            timer -= period;
        }
    }

    void flashing_light_bone::render_extra()
    {
        quad_buffer.render();
    }

    void flashing_light_bone::exit()
    {
        quad_buffer.destroy();
    }
} // namespace zNPC
