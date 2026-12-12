#include "xCommon.h"
#include "zFXEnergySystem.h"

#include "iCamera.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xGlobals.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"

S32 energy_system::streak_system_id = -1;
S32 energy_system::point_system_id = -1;
bool energy_system::need_setup;

void energy_system::scene_setup()
{
    need_setup = true;
}

#if IN_JUL19
void energy_system::setup(xTWEAKABLE config* new_config)
#else
void energy_system::setup(xTWEAKABLE config* new_config, bool additive)
#endif
{
    static config default_config;

    if (new_config == NULL) {
        use_config = &default_config;
    } else {
        use_config = new_config;
    }

    if (need_setup) {
        need_setup = false;

        default_config.glow = 1.0f;
        default_config.color_r = 255;
#if IN_JUL19
        default_config.color_g = 255;
#else
        default_config.color_g = 219;
#endif
        default_config.color_b = 255;
        default_config.min_normal_offset = -2.0f;
        default_config.max_normal_offset = 2.0f;
        default_config.master_size_grow = 0.008f;
        default_config.start_distance_min = 1.5f;
        default_config.start_distance_max = 1.5f;
        default_config.min_distance = 0.1f;
        default_config.alpha_delta = 0.0f;
        default_config.master_lifetime = 1.0f;
#if IN_JUL19
        default_config.master_color_r = 105;
        default_config.master_color_g = 105;
#else
        default_config.master_color_r = 255;
        default_config.master_color_g = 219;
#endif
        default_config.master_color_b = 255;
        default_config.master_flash_size = 1.0f;
        default_config.master_flash_speed = 20.0f;

        default_config.points.max_size = 0.15f;
        default_config.points.min_size = 0.1f;
        default_config.points.approach_speed = 6.0f;
        default_config.points.speed_slow = 5.0f;
        default_config.points.min_speed = 1.5f;
        default_config.points.point_emit_rate = 80.0f;
        default_config.points.rotation_multiplier_min = 1.5f;
        default_config.points.rotation_multiplier_max = 1.5f;
        default_config.points.min_length_divide = 0.0f;
        default_config.points.min_rotation_mag = 0.0f;
        default_config.points.rot_slow = 0.0f;

        default_config.streaks.streak_length = 0.3f;
        default_config.streaks.streak_width = 0.15f;
        default_config.streaks.streak_emit_rate = 70.0f;
        default_config.streaks.streak_speed = 5.0f;
        default_config.streaks.speed_delta = 1.0f;

        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("energy"));

        xParticleBatchSystem batch_system;
        batch_system.context = this;
        batch_system.update = point_update;
        batch_system.order_group = 'HOBO';
        batch_system.order_index = 0;
        batch_system.pool_type = PGT_POS_COLOR_SIZE;
#if IN_JUL19
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
#else
        if (additive) {
            batch_system.rs.src_blend = rwBLENDONE;
            batch_system.rs.dst_blend = rwBLENDONE;
        } else {
            batch_system.rs.src_blend = rwBLENDSRCALPHA;
            batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        }
#endif
        batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(particle);

        point_system_id = xPARTICLEBATCHADDSYSTEM(batch_system);

        texture = (RwTexture*)xSTFindAsset(xStrHash("energy_streak"));

        batch_system.context = this;
        batch_system.update = streak_update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(particle);

        streak_system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }

    enabled = false;
    kill = false;
}

void energy_system::add_tweaks(const char* prefix)
{
    add_tweaks(prefix, use_config);
}

void energy_system::add_tweaks(const char* prefix, xTWEAKABLE config* energy)
{
}

void energy_system::emit(const xVec3& pos, const xMat3x3& mat, F32 dt, xVec3* new_target)
{
    if (!enabled) {
        return;
    }

#if IN_JUL19
    position = pos;
    normal = mat.at;

    if (new_target)
        target = *new_target;
    else
        target = pos;
#else
    xVec3Copy(&position, &pos);
    xVec3Copy(&normal, &mat.at);

    if (new_target)
        xVec3Copy(&target, new_target);
    else
        xVec3Copy(&target, &pos);
#endif

    emit_points(mat, dt);
    emit_streaks(mat, dt);
}

void energy_system::emit_points(const xMat3x3& mat, F32 dt)
{
    F32 time_passed = (1.0f - emit_remaining_points) / use_config->points.point_emit_rate;
    emit_remaining_points = emit_remaining_points + use_config->points.point_emit_rate * dt;

    S32 emit = emit_remaining_points;

    while (emit > 0) {
        particle* p;
        S32 count = xParticleBatchEmit(point_system_id, emit, (U8**)&p);
        if (count == 0) {
            emit_remaining_points = 0.0f;
            break;
        }

        particle* end = p + count;

        while (p != end) {
            if (p == end) {
                break;
            }

            F32 angle = xurand() * 2.0f * M_PI;
            xVec3 direction = { icos(angle), isin(angle), 0.0f };
            xMat3x3RMulVec(&direction, &mat, &direction);

            F32 start_distance = xurand() * (use_config->start_distance_max - use_config->start_distance_min) + use_config->start_distance_min;
            p->system = this;
#if IN_JUL19
            p->position = position + direction * start_distance + mat.at * (xurand() * (use_config->max_normal_offset - use_config->min_normal_offset) + use_config->min_normal_offset);
#else
            xVec3AddScaled(p->position, position, direction, start_distance);
            xVec3AddScaled(p->position, mat.at, xurand() * (use_config->max_normal_offset - use_config->min_normal_offset) + use_config->min_normal_offset);
#endif

            p->speed = MAX(use_config->points.min_speed, use_config->points.approach_speed - use_config->points.speed_slow * time_passed);
            p->size = xurand() * (use_config->points.max_size - use_config->points.min_size) + use_config->points.min_size;

            p->rot_multiplier = xurand() * (use_config->points.rotation_multiplier_max - use_config->points.rotation_multiplier_min) + use_config->points.rotation_multiplier_min;
            p->a = use_config->glow;

            if (xabs(p->rot_multiplier) < use_config->points.min_rotation_mag) {
                if (p->rot_multiplier < 0.0f) {
                    p->rot_multiplier = -use_config->points.min_rotation_mag;
                } else {
                    p->rot_multiplier = use_config->points.min_rotation_mag;
                }
            }

            time_passed += 1.0f / use_config->points.point_emit_rate;
            p++;
        }

        emit_remaining_points -= count;
        emit -= count;
    }
}

void energy_system::emit_streaks(const xMat3x3& mat, F32 dt)
{
    if (use_config->streaks.streak_emit_rate == 0.0f) {
        return;
    }

    F32 time_passed = (1.0f - emit_remaining_streaks) / use_config->streaks.streak_emit_rate;
    emit_remaining_streaks = emit_remaining_streaks + use_config->streaks.streak_emit_rate * dt;

    S32 emit = emit_remaining_streaks;

    while (emit > 0) {
        particle* p;
        S32 count = xParticleBatchEmit(streak_system_id, emit, (U8**)&p);
        if (count == 0) {
            emit_remaining_streaks = 0.0f;
            break;
        }

        particle* end = p + count;

        while (p != end) {
            if (p == end) {
                break;
            }

            F32 angle = xurand() * 2.0f * M_PI;
            xVec3 direction = { isin(angle), icos(angle), 0.0f };
            xMat3x3RMulVec(&direction, &mat, &direction);

            F32 start_distance = xurand() * (use_config->start_distance_max - use_config->start_distance_min) + use_config->start_distance_min;
            p->system = this;
#if IN_JUL19
            p->position = position + direction * start_distance + mat.at * (xurand() * (use_config->max_normal_offset - use_config->min_normal_offset) + use_config->min_normal_offset);
#else
            xVec3AddScaled(p->position, position, direction, start_distance);
            xVec3AddScaled(p->position, mat.at, xurand() * (use_config->max_normal_offset - use_config->min_normal_offset) + use_config->min_normal_offset);
#endif

            p->speed = use_config->streaks.streak_speed + use_config->streaks.speed_delta * time_passed;
            p->size = use_config->streaks.streak_length;

            time_passed += 1.0f / use_config->streaks.streak_emit_rate;
            p++;
        }

        emit_remaining_streaks -= count;
        emit -= count;
    }
}

S32 energy_system::point_update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)pool_;
    particle* p = (particle*)mem;
    particle* end = p + count;

    while (p != end) {
        energy_system* system = p->system;
        xVec3& system_position = system->position;
        xVec3& system_target = system->target;
        xTWEAKABLE config* use_config = system->use_config;

        if (p->speed == -1.0f) {
            p->master_lifetime -= dt;

            if (p->master_lifetime < 0.0f) {
                if (system->master_size >= use_config->master_flash_size) {
                    // BUG: Should be *p = *--end
                    *p = (--end)[-1];

                    if (system->kill) {
                        system->kill = false;
                        return 0;
                    }

                    continue;
                }

                system->master_size += use_config->master_flash_speed * dt;
            }

#if IN_JUL19
            p->position = system_target;
#else
            xVec3Copy(&p->position, &system_target);
#endif
            p->size = system->master_size;
            p->a = system->master_alpha;
            goto render;
        }

        p->a += use_config->alpha_delta * dt;
        if (p->rot_multiplier > 0.0f)
            p->rot_multiplier = MAX(0.0f, p->rot_multiplier - use_config->points.rot_slow * dt);
        else
            p->rot_multiplier = MIN(0.0f, p->rot_multiplier + use_config->points.rot_slow * dt);

        p->speed = MAX(use_config->points.min_speed, p->speed - use_config->points.speed_slow * dt);

        {
            xVec3 particle_to_position;
#if IN_JUL19
            particle_to_position = p->position - system_target;
#else
            xVec3Sub(particle_to_position, p->position, system_target);
#endif

            F32 length = xVec3Length(&particle_to_position);

            F32 distance_along_normal = xabs(system->normal.dot(particle_to_position));
            if (distance_along_normal <= use_config->min_distance || p->a < 0.0f) {
                // BUG: Should be *p = *--end
                *p = (--end)[-1];

                system->master_size += use_config->master_size_grow;
                continue;
            }

#if IN_JUL19
            xVec3 rotation = system->normal.cross(particle_to_position) * p->rot_multiplier * dt / MAX(length, use_config->points.min_length_divide);
#else
            xVec3 rotation;
            xVec3ScaleC(rotation, system->normal.cross(particle_to_position), p->rot_multiplier * dt / MAX(length, use_config->points.min_length_divide));
#endif
            F32 multiplier = MAX(0.0f, length - p->speed * dt);
            if (multiplier == 0.0f) {
                // BUG: Should be *p = *--end
                *p = (--end)[-1];

                system->master_size += use_config->master_size_grow;
                continue;
            }

#if IN_JUL19
            particle_to_position *= multiplier / length;

            p->position = system_target + rotation + particle_to_position;
#else
            xVec3ScaleC(particle_to_position, multiplier / length);

            xVec3Add(p->position, system_target, rotation);
            xVec3Add(p->position, particle_to_position);
#endif
        }

        xIF_SPHERE_VISIBLE(p->position.m_RwV3d, p->size) {
        render:
            pool.next();
            if (!pool.valid()) {
                break;
            }

            *pool.pos = p->position;
            pool.size->assign(p->size);
            pool.color->a = 255.0f * p->a;

            if (p->speed == -1.0f) {
                F32 u = p->master_lifetime / use_config->master_lifetime;

                // BUG: blends to color_r in all three channels
                F32 r = use_config->color_r * u + use_config->master_color_r * (1.0f - u);
                F32 g = use_config->color_r * u + use_config->master_color_g * (1.0f - u);
                F32 b = use_config->color_r * u + use_config->master_color_b * (1.0f - u);

                pool.color->r = r;
                pool.color->g = g;
                pool.color->b = b;
            } else {
                pool.color->r = use_config->color_r;
                pool.color->g = use_config->color_g;
                pool.color->b = use_config->color_b;
            }
        }

        p++;
    }

    return end - (particle*)mem;
}

#if IN_JUL19
inline xVec3 world_to_screen(const xVec3& loc)
#else
static void world_to_screen(xVec3& screen_loc, const xVec3& loc)
#endif
{
    xMat4x3 view_mat;
    iCamGetViewMatrix(xglobals->screen->icam, &view_mat);

    xVec3 view_loc;
    xMat4x3Toworld(&view_loc, &view_mat, &loc);

    F32 iz = 1.0f / view_loc.z;
#if IN_JUL19
    xVec3 screen_loc;
#endif
    screen_loc.assign(view_loc.x * iz, view_loc.y * iz, 1.0f);
#if IN_JUL19
    return screen_loc;
#endif
}

S32 energy_system::streak_update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;
    particle* p = (particle*)mem;
    particle* end = p + count;

    while (p != end) {
        energy_system* system = p->system;
        xVec3& system_position = system->position;
        xTWEAKABLE config* use_config = system->use_config;
        xVec3& normal = system->normal;

        p->speed += use_config->streaks.speed_delta * dt;

#if IN_JUL19
        xVec3 particle_to_position = p->position - system_position;
#else
        xVec3 particle_to_position;
        xVec3Sub(particle_to_position, p->position, system_position);
#endif
        F32 length = xVec3Length(&particle_to_position);

        if (length <= use_config->min_distance) {
            --end;
            // BUG: Should be *p = *end
            *p = end[-1];
            system->master_size += use_config->master_size_grow;
            continue;
        }

#if IN_JUL19
        xVec3 screen_space_position = world_to_screen(p->position);
        xVec3 screen_space_system_position = world_to_screen(system_position);

        xVec3 screen_space_direction = screen_space_position - screen_space_system_position;
#else
        xVec3 screen_space_position, screen_space_system_position;
        world_to_screen(screen_space_position, p->position);
        world_to_screen(screen_space_system_position, system_position);

        xVec3 screen_space_direction;
        xVec3Sub(screen_space_direction, screen_space_position, screen_space_system_position);
#endif
        F32 rot = std::atan2f(screen_space_direction.y, screen_space_direction.x) + M_PI_2;
        if (rot > M_PI) {
            rot -= 2.0f * M_PI;
        }

        F32 multiplier = MAX(0.0f, length - p->speed * dt);
#if IN_JUL19
        particle_to_position *= multiplier / length;

        p->position = system_position + particle_to_position;
#else
        xVec3ScaleC(particle_to_position, multiplier / length);

        xVec3Add(p->position, system_position, particle_to_position);
#endif

        xIF_SPHERE_VISIBLE(p->position.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                break;
            }

            *pool.pos = p->position;
            pool.SetRot(rot);
            pool.size->assign(use_config->streaks.streak_width, use_config->streaks.streak_length);
            pool.color->a = 255.0f * use_config->glow;
            pool.color->r = use_config->color_r;
            pool.color->g = use_config->color_g;
            pool.color->b = use_config->color_b;
        }

        p++;
    }

    return end - (particle*)mem;
}

void energy_system::start()
{
    emit_remaining_points = 0.0f;
#if !IN_JUL19
    emit_remaining_streaks = 0.0f;
#endif
    master_size = 0.0f;
    master_alpha = 1.0f;
    kill = false;

    particle* p;
    S32 count = xParticleBatchEmit(point_system_id, 1, (U8**)&p);
    if (count) {
        p->position = position;
        p->size = 0.0f;
        p->speed = -1.0f;
        p->a = 1.0f;
        p->master_lifetime = use_config->master_lifetime;
        p->system = this;
    }

    enabled = true;
}

void energy_system::end()
{
    enabled = false;
}

void energy_system::hide()
{
    end();
    kill = true;
}
