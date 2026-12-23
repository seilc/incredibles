#include "xCommon.h"
#include "zNPCWeapon.h"

#include "iAnim.h"
#include "iModel.h"
#include "xCam.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "xstransvc.h"
#include "zGlobals.h"
#include "zNPCMelee.h"
#include "zShrapnel.h"
#include "zShrapnelAsset.h"

#include <new>
#include <stdio.h>
#include <string.h>

namespace zNPC
{
    struct ElectricitySystem::Particle
    {
        const xVec3* start;
        const xVec3* end;
        F32 width;
#if IN_JUL19
        F32 height;
        F32 rot;
#endif
        F32 life;
        F32 width_delta;
#if IN_JUL19
        F32 height_delta;
        F32 u;
        F32 v;
#else
        F32 u0; // GUESSED NAME
        F32 v0; // GUESSED NAME
        F32 u1; // GUESSED NAME
        F32 v1; // GUESSED NAME
#endif
        F32 shift;
        const config* cfg;
        const xVec3* right;
        F32 offset;
#if IN_JUL19
        F32 pad1;
        F32 pad2;
#else
        U32 color; // GUESSED NAME
        F32 alpha_scale; // GUESSED NAME
#endif
    };

#if IN_JUL19
    void ElectricitySystem::scene_setup()
    {
        texture = (RwTexture*)xSTFindAsset(xStrHash("electricity"));

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.order_group = IDTAG('H','O','B','O');
        batch_system.order_index = 0;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(Particle);

        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);

        glow_texture = (RwTexture*)xSTFindAsset(xStrHash("cfg->beam"));

        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.order_group = IDTAG('H','O','B','O');
        batch_system.order_index = 10;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        batch_system.rs.texture = glow_texture;
        batch_system.stride = sizeof(Particle);

        glow_system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
#else
    void ElectricitySystem::setup()
    {
        need_setup = true;
#endif
        default_config.width = 0.2f;
        default_config.height = 0.2f;
        default_config.size_width_delta_min = 1.5f;
        default_config.size_width_delta_max = 2.0f;
        default_config.size_height_delta_min = 1.5f;
        default_config.size_height_delta_max = 2.0f;
        default_config.lifetime = 0.5f;
        default_config.emit_rate = 50.0f;
        default_config.alpha_start_fade = 0.5f;
        default_config.start_offset = 0.3f;
        default_config.end_offset = 1.0f;
        default_config.color_r = 116;
        default_config.color_g = 255;
        default_config.color_b = 255;
        default_config.glow_emit_rate = 1.0f;
        default_config.glow_fade = 0.2f;
        default_config.glow_lifetime = 1.5f;
        default_config.glow_width = 0.3f;
        default_config.glow_height = 1.0f;
        default_config.radius = 0.0f;
    }

#if !IN_JUL19
    void ElectricitySystem::scene_setup()
    {
        need_setup = false;
        texture = (RwTexture*)xSTFindAsset(xStrHash("electricity"));

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.order_group = IDTAG('H','O','B','O');
        batch_system.order_index = 0;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_UV2;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDONE;
        batch_system.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(Particle);

        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }
#endif

    void ElectricitySystem::add_tweaks(const char*, config*)
    {
    }

#if IN_JUL19
    void ElectricitySystem::emit(const xVec3* start_pos, const xVec3* end_pos, F32& emit_remaining, F32 dt,
                                 const config* cfg, const xVec3* right)
#else
    void ElectricitySystem::emit(const xVec3* start_pos, const xVec3* end_pos, F32& emit_remaining, F32 dt, U8 r,
                                 U8 g, U8 b, const config* cfg, const xVec3* right)
#endif
    {
#if IN_JUL19
        if (!texture) {
            return;
        }
#else
        if (need_setup) {
            scene_setup();
        }
#endif

#if IN_JUL19
        F32 time_passed = (1.0f - emit_remaining) / cfg->emit_rate;
#else
        F32 inv_rate = 1.0f / cfg->emit_rate;
        F32 time_passed = (1.0f - emit_remaining) * inv_rate;
#endif
        emit_remaining = emit_remaining + cfg->emit_rate * dt;

        S32 emit = emit_remaining;

        while (emit > 0) {
            Particle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);
            if (count == 0) {
                emit_remaining = 0.0f;
                break;
            }

            Particle* end = p + count;

            while (p != end) {
                if (p == end) {
                    break;
                }

                p->cfg = cfg;
                p->shift = xurand();
                p->start = start_pos;
                p->offset = 2.0f * (cfg->radius * (xurand() - 0.5f));
                p->right = right;
                p->end = end_pos;
#if IN_JUL19
                p->rot = 2.0f * M_PI * xurand() - M_PI;
#endif
                p->life = cfg->lifetime - time_passed;
                p->width_delta = xurand() * (cfg->size_width_delta_max - cfg->size_width_delta_min) +
                                 cfg->size_width_delta_min;
#if IN_JUL19
                p->height_delta = xurand() * (cfg->size_height_delta_max - cfg->size_height_delta_min) +
                                  cfg->size_height_delta_min;
#endif
                p->width = p->width_delta * time_passed + cfg->width;
#if IN_JUL19
                p->height = p->height_delta * time_passed + cfg->height;

                F32 ru = xurand();
                F32 rv = xurand();
                p->u = ru < 0.333f ? 0.0f : (ru < 0.666f ? 0.3333f : 0.6666f);
                p->v = rv < 0.333f ? 0.0f : (rv < 0.666f ? 0.3333f : 0.6666f);
#else
                p->color = (b << 8) + (g << 16) + (r << 24);
                p->alpha_scale = 255.9f / cfg->lifetime;

                U32 rnd = xrand_RandomInt32();
                S32 u = (rnd & 3) % 3;
                rnd >>= 2;
                S32 v = (rnd & 3) % 3;

                if (rnd & 4) {
                    p->u0 = 1.0f / 3.0f * u;
                    p->u1 = 1.0f / 3.0f + p->u0;
                } else {
                    p->u1 = 1.0f / 3.0f * u;
                    p->u0 = 1.0f / 3.0f + p->u1;
                }

                if (rnd & 8) {
                    p->v0 = 1.0f / 3.0f * v;
                    p->v1 = 1.0f / 3.0f + p->v0;
                } else {
                    p->v1 = 1.0f / 3.0f * v;
                    p->v0 = 1.0f / 3.0f + p->v1;
                }
#endif

#if IN_JUL19
                time_passed += 1.0f / cfg->emit_rate;
#else
                time_passed += inv_rate;
#endif
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

#if IN_JUL19
    S32 ElectricitySystem::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;
        Particle* p = (Particle*)mem;
        Particle* end = p + count;

        while (p != end) {
            p->life -= dt;
            p->width += p->width_delta * dt;
            p->height += p->height_delta * dt;
            if (p->life < 0.0f) {
                // BUG: copies the next-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            xVec3 start_diff = *p->end - *p->start;

            static struct
            {
                xVec3 pos;
                F32 size;
            } temp_particle;

            temp_particle.pos = *p->start + start_diff * p->shift + *p->right * p->offset;
            temp_particle.size = p->width > p->height ? p->width : p->height;

            xIF_SPHERE_VISIBLE(temp_particle.pos.m_RwV3d, temp_particle.size) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = temp_particle.pos;
                pool.SetRot(p->rot);
                pool.color->b = p->cfg->color_b;
                pool.color->g = p->cfg->color_g;
                pool.color->r = p->cfg->color_r;
                if (p->life < p->cfg->alpha_start_fade) {
                    pool.color->a = 255.0f * p->life / p->cfg->alpha_start_fade;
                } else {
                    pool.color->a = 254;
                }
                pool.uv[0].assign(p->u, p->v);
                pool.uv[1].assign(0.333f + p->u, 0.333f + p->v);
                pool.size->assign(p->width, p->height);
            }

            p++;
        }

        return end - (Particle*)mem;
    }
#else
    S32 ElectricitySystem::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        FPTANK_BEGIN(pos_color_size_uv2, pool_);
        Particle* p = (Particle*)mem;
        Particle* end = p + count;

        while (p != end) {
            p->life -= dt;
            if (p->life < 0.0f) {
                // BUG: copies the next-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            p->width += p->width_delta * dt;

            F32 sx = p->start->x, sy = p->start->y, sz = p->start->z;
            F32 ex = p->end->x, ey = p->end->y, ez = p->end->z;
            F32 shift = p->shift;
            F32 offset = p->offset;

            struct
            {
                xVec3 pos;
                F32 size;
            } temp_particle;

            temp_particle.pos.x = sx + shift * (ex - sx) + p->right->x * offset;
            temp_particle.pos.y = sy + shift * (ey - sy) + p->right->y * offset;
            temp_particle.pos.z = sz + shift * (ez - sz) + p->right->z * offset;
            temp_particle.size = p->width;

            xIF_SPHERE_VISIBLE(temp_particle.pos.m_RwV3d, temp_particle.size) {
                FPTANK_NEXT(pos_color_size_uv2);

                *(U32*)pool_color = p->color | (U32)(p->life * p->alpha_scale);
                *pool_pos = temp_particle.pos;
                pool_uv[0].assign(p->u0, p->v0);
                pool_uv[1].assign(p->u1, p->v1);
                pool_size->assign(p->width, p->width);
            }

            p++;
        }

        FPTANK_END(pos_color_size_uv2);

        return p - (Particle*)mem;
    }
#endif

    ElectricitySystem::config ElectricitySystem::default_config;
#if !IN_JUL19
    bool ElectricitySystem::need_setup = true;
#endif
    S32 ElectricitySystem::system_id;
    S32 ElectricitySystem::glow_system_id;
    RwTexture* ElectricitySystem::glow_texture;
    RwTexture* ElectricitySystem::texture;

    xAnimFile* Weapon::animExpanding;
    xAnimFile* Weapon::animContracting;

    void Weapon::initial_scene_setup()
    {
#if IN_JUL19
        ElectricitySystem::scene_setup();
#else
        ElectricitySystem::setup();
#endif
    }

#if IN_JUL19
    Weapon* Weapon::AddWeapon(common* owner)
#else
    Weapon* Weapon::AddWeapon(common* owner, projectile& projectile_state)
#endif
    {
        ElectricitySystem::add_tweaks("FX|electricity|", &ElectricitySystem::default_config);

        S32 weaponBone;
        owner->get_parameter("WeaponBone1", &weaponBone, -1);
        if (weaponBone == -1) {
            return NULL;
        }

        const char* modelName;
        owner->get_parameter("WeaponModel1", &modelName, NULL);

        Weapon* newWeapon = new (xMEMALLOC(sizeof(Weapon), 0)) Weapon;
        owner->add_behavior(newWeapon, 127);

        char modelBaseName[100], parameterName[100];
        S32 bone = 0;
        while (true) {
#if !IN_JUL19
            newWeapon->projectile_state = &projectile_state;
#endif
            newWeapon->weaponInstance[bone].bone = weaponBone;

#if !IN_JUL19
            owner->get_parameter("WeaponGlowColorR", &newWeapon->glow_r, 116);
            owner->get_parameter("WeaponGlowColorG", &newWeapon->glow_g, 237);
            owner->get_parameter("WeaponGlowColorB", &newWeapon->glow_b, 239);
#endif

            strcpy(modelBaseName, modelName);
            strtok(modelBaseName, ".");
            RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash(modelBaseName));
            newWeapon->weaponInstance[bone].modelInstance = xModelInstanceAlloc(model, NULL, 0);
            newWeapon->weaponInstance[bone].modelInstance->Pipe.Flags |= eBRIGHT;
            newWeapon->weaponInstance[bone].modelInstance->Alpha = 0.999f;

            if (globals.sceneCur->zen->easset->objectLightKit) {
                xLightKit* objLightKit = (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit);
                xModelSetLightKit(newWeapon->weaponInstance[bone].modelInstance, objLightKit);
            }

            newWeapon->weaponInstance[bone].shrapnelAsset =
                (zShrapnelAsset*)xSTFindAsset(xStrHash("hench_NI_club_Weapon"));
            newWeapon->weaponInstance[bone].isActive = true;
            newWeapon->emit_remaining = 0.0f;
            newWeapon->emit_remaining_glow = 0.0f;

            sprintf(parameterName, "WeaponOffset%d", bone + 1);
            owner->get_parameter(parameterName, &newWeapon->offset, 1.0f);
            bone++;

            sprintf(parameterName, "WeaponBone%d", bone + 1);
            owner->get_parameter(parameterName, &weaponBone, -1);
            if (weaponBone == -1) {
                break;
            }

            sprintf(parameterName, "WeaponModel%d", bone + 1);
            owner->get_parameter(parameterName, &modelName, NULL);
            newWeapon->hasBeenSeen = false;
        }

        newWeapon->numWeapon = bone;
        newWeapon->reset();

        {
            void* file = xSTFindAsset(xStrHash("hench_ni_club_expanding.anm"));
            animExpanding = xAnimFileNew(file, "");
        }
        {
            void* file = xSTFindAsset(xStrHash("hench_ni_club_contracting.anm"));
            animContracting = xAnimFileNew(file, "");
        }
        newWeapon->SetAnim(animContracting);
        newWeapon->hasUpdated = false;

        return newWeapon;
    }

    void Weapon::add_states(xAnimTable*)
    {
    }

    void Weapon::add_transitions(xAnimTable*)
    {
    }

    void Weapon::setup()
    {
        electricity_enabled = false;
    }

    void Weapon::exit()
    {
        for (S32 i = 0; i < numWeapon; i++) {
            xModelInstanceFree(weaponInstance[i].modelInstance);
        }
    }

    void Weapon::init()
    {
        animCurrent = NULL;
    }

    void Weapon::reset()
    {
        electricity_enabled = false;

        for (S32 i = 0; i < numWeapon; i++) {
            weaponInstance[i].isActive = true;

#if !IN_JUL19
            for (xModelInstance* it = weaponInstance[i].modelInstance; it; it = it->Next) {
                it->Alpha = 1.0f;
                it->BlueMultiplier = 1.0f;
                it->RedMultiplier = 1.0f;
                it->GreenMultiplier = 1.0f;
                it->Scale.x = 1.0f;
                it->Scale.y = 1.0f;
                it->Scale.z = 1.0f;
                it->Pipe.Flags &= 0xFFFF;
            }
#endif
        }

        isExclusive = false;
        isEnabled = true;
        isWeaponAttached = true;
        emit_remaining = 0.0f;
        emit_remaining_glow = 0.0f;
        animCurrent = NULL;
    }

    void Weapon::exit_state()
    {
        for (S32 i = 0; i < numWeapon; i++) {
            if (weaponInstance[i].isActive) {
                zShrapnelAsset* shrapnelAsset = weaponInstance[i].shrapnelAsset;
                if (shrapnelAsset && shrapnelAsset->initCB) {
                    ((zFragProjectileAsset*)(shrapnelAsset + 1))->modelFile = weaponInstance[i].modelInstance->Data;
                    shrapnelAsset->initCB(shrapnelAsset, weaponInstance[i].modelInstance, NULL, NULL);
                }

                weaponInstance[i].isActive = false;
            }
        }
    }

    void Weapon::before_anim_matrices(xAnimPlay*, xQuat*, xVec3*, S32)
    {
    }

    void Weapon::update(F32 dt)
    {
#if !IN_JUL19
        if (!xEntIsVisible(owner) || (owner->model->Flags & ModelInstance_NoRender)) {
            return;
        }
#endif

        if (!hasBeenSeen && owner->senses.HasTarget()) {
            hasBeenSeen = true;
            SetAnim(animExpanding);
        }

        for (S32 i = 0; i < numWeapon; i++) {
            if (weaponInstance[i].isActive) {
#if IN_JUL19
                xMat4x3Mul(&weaponInstance[i].mat, (xMat4x3*)&owner->model->Mat[weaponInstance[i].bone + 1],
                           (xMat4x3*)owner->model->Mat);
#endif
                weaponInstance[i].start =
                    weaponInstance[i].mat.pos + weaponInstance[i].mat.at * ElectricitySystem::default_config.start_offset;
                weaponInstance[i].end =
                    weaponInstance[i].mat.pos + weaponInstance[i].mat.at * ElectricitySystem::default_config.end_offset;

                if (electricity_enabled) {
#if IN_JUL19
                    ElectricitySystem::emit(&weaponInstance[i].start, &weaponInstance[i].end, emit_remaining, dt,
                                            &ElectricitySystem::default_config, &g_O3);
#else
                    ElectricitySystem::emit(&weaponInstance[i].start, &weaponInstance[i].end, emit_remaining, dt,
                                            glow_r, glow_g, glow_b, &ElectricitySystem::default_config, &g_O3);
#endif
                }
            }

#if !IN_JUL19
            if (projectile_state->flags & 0x20) {
                F32 percent = projectile_state->koTimer / projectile_state->koTime;
                for (xModelInstance* it = weaponInstance[i].modelInstance; it; it = it->Next) {
                    it->Alpha = percent;
                    it->BlueMultiplier = percent;
                    it->RedMultiplier = percent;
                    it->GreenMultiplier = percent;
                    it->Scale.x = 1.0f;
                    it->Scale.y = percent;
                    it->Scale.z = 1.0f;
                    it->Flags |= ModelInstance_ExternalColor;
                    it->Pipe.Flags |= eBRIGHT | ePIPEZBUFFER_ZFIRST;
                }
            }
#endif
        }

        static S32 counter;
        counter++;

        Animate(dt);
        hasUpdated = true;
    }

    void Weapon::render()
    {
        if (hasUpdated && isWeaponAttached) {
            for (S32 i = 0; i < numWeapon; i++) {
                if (weaponInstance[i].modelInstance && weaponInstance[i].isActive) {
#if !IN_JUL19
                    xMat4x3Mul(&weaponInstance[i].mat, (xMat4x3*)&owner->model->Mat[weaponInstance[i].bone + 1],
                               (xMat4x3*)owner->model->Mat);
#endif
                    *(xMat4x3*)weaponInstance[i].modelInstance->Mat = weaponInstance[i].mat;
                    xModelEval(weaponInstance[i].modelInstance);
                    xModelRender(weaponInstance[i].modelInstance);
                }
            }
        }
    }

    void Weapon::render_extra()
    {
    }

    bool Weapon::runnable(F32)
    {
        return isEnabled;
    }

    void Weapon::SetAnim(xAnimFile* anim)
    {
        animCurrent = anim;
        time = 0.0f;
    }

    void Weapon::Animate(F32 dt)
    {
        if (animCurrent) {
            xQuat* q0 = (xQuat*)g_iAnim_workBuffer;
            xVec3* t0 = (xVec3*)(q0 + IANIM_MAX_BONES + 1);

            xAnimFileEval(animCurrent, time, NULL, 0, &t0[1], &q0[1]);
            memset(&t0[1], 0, sizeof(xVec3));
            memset(&q0[1], 0, sizeof(xQuat));
            iModelAnimMatrices(weaponInstance[0].modelInstance->Data, &q0[1], &t0[1],
                               &weaponInstance[0].modelInstance->Mat[1]);

            time += dt;
            if (time >= animCurrent->Duration) {
                time = 0.0f;
                animCurrent = NULL;
            }
        }
    }
} // namespace zNPC
