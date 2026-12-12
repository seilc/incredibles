#include "xCommon.h"
#include "zNPCVelocipod.h"

#include "xCam.h"
#include "xCollide.h"
#include "xCollideSweptSphere.h"
#include "xEvent.h"
#include "xRand.h"
#include "xMath.h"
#include "xSplineAsset.h"
#include "xstransvc.h"
#include "zAssetTypes.h"
#include "zBomb.h"
#include "zDashPlayer.h"
#include "zGlobals.h"
#include "zHudBossMeter.h"
#include "zIncrediBallPlayer.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zShrapnelAsset.h"
#include "zSurface.h"
#include "zSurfAsset.h"
#include "zTurret.h"

#include <string.h>

namespace zNPC
{
    light_dust::config hover_effect::dust_config;

    void hover_bob::setup()
    {
        owner->get_parameter("HoverBobMaxOffset", &max_offset, 1.0f);
        owner->get_parameter("HoverBobMaxSpeed", &max_speed, 10.0f);
        owner->get_parameter("HoverBobMaxAngle", &max_angle, 20.0f);
        owner->get_parameter("HoverBobMaxAngleSpeed", &max_angle_speed, 20.0f);
        max_angle_speed = DEG2RAD(max_angle_speed);
        max_angle = DEG2RAD(max_angle);
        owner->get_parameter("HoverBobAngleVelocityK", &angle_velocity_blend_k, 3.0f);
        owner->get_parameter("HoverBobVelocityK", &velocity_blend_k, 3.0f);
        reset();
    }

    void hover_bob::reset()
    {
        target_offset = 0.0f;
        offset = 0.0f;
        velocity = 0.0f;
        velocity_v = 0.0f;
        up = g_Y3;
        target_up = g_Y3;
        angle_velocity_v = 0.0f;
        angle_velocity = g_O3;
    }

    void hover_bob::before_anim_matrices(xAnimPlay* play, xQuat* model_quat, xVec3* tran,
                                         S32 boneCount)
    {
        tran->y = offset;
        xMat3x3 mat;
        mat.up = up;
        mat.right = g_X3;
        mat.at = g_Z3;
        xMat3x3Normalize(&mat, &mat);
        xQuatFromMat(model_quat, &mat);
    }

    void hover_bob::update(F32 dt)
    {
        F32 target_velocity = target_offset > offset ? max_speed : -max_speed;
        xCam::spring_interp(velocity, velocity_v, velocity, target_velocity, dt, velocity_blend_k);

        F32 old_offset = offset;
        offset += velocity * dt;
        if ((old_offset >= target_offset && offset <= target_offset) ||
            (old_offset <= target_offset && offset >= target_offset)) {
            target_offset = 2.0f * max_offset * (xurand() - 0.5f);
        }

        xVec3 target_angle_velocity = target_up - up;
        target_angle_velocity.safe_normalize(g_O3);
        target_angle_velocity *= max_angle_speed;
        xCam::spring_interp(angle_velocity, angle_velocity_v, angle_velocity, target_angle_velocity, dt,
                            angle_velocity_blend_k);

        F32 angle = xacos(up.dot(target_up));
        up += angle_velocity * dt;
        up.safe_normalize(target_up);
        if (angle <= dt * angle_velocity.length()) {
            F32 axis_angle = 2.0f * M_PI * (xurand() - 0.5f);
            xVec3 axis = { icos(axis_angle), 0.0f, isin(axis_angle) };
            xMat3x3 mat;
            xMat3x3Rot(&mat, &axis, max_angle * xurand());
            target_up = mat.up;
        }
    }

    bool hover_effect::runnable(F32 dt)
    {
        zCombat* combat = owner->get_combat();
        return hover_effect_height > 0.0f && (!combat || combat->currentHitPoints > 0);
    }

    void hover_effect::update(F32 dt)
    {
        xRay3 ray;
        ray.origin = *xEntGetPos(owner);
        ray.dir = -(xVec3&)owner->model->Mat->up;
        ray.min_t = 0.0f;
        ray.max_t = hover_effect_height;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis collision_record;
        collision_record.flags = 0;
        collision_record.dist = HUGE;
        collision_record.optr = NULL;
        collision_record.mptr = NULL;

        xRayHitsSceneFlags(globals.sceneCur, &ray, &collision_record, k_XENT_COLLTYPE_NPC,
                           k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
        xVec3 ground = ray.origin + ray.dir * collision_record.dist;
        if (collision_record.dist < hover_effect_height) {
            xSurface* surface = zSurfaceGetSurface(&collision_record);
            if (surface->moprops && ((zSurfaceProps*)surface->moprops)->asset &&
                !((zSurfaceProps*)surface->moprops)->asset->swimmable_surface) {
                update_dust(ground, g_Y3, dt);
            }
        } else {
            was_last_over_ground = 0;
        }
    }

    void hover_effect::update_dust(const xVec3& position, const xVec3& normal, F32 dt)
    {
        xVec3 velocity = (owner->frame->oldmat.pos - owner->frame->mat.pos) / dt;
        light_dust::emit(position, normal, emit_remaining, velocity, dt, &dust_config);
    }

    void hover_effect::setup()
    {
        owner->get_parameter("HoverEffectHeight", &hover_effect_height, 5.0f);
        dust_config = light_dust::default_config;
        dust_config.fade_start = 0.4f;
        dust_config.glow = 0.05f;
        dust_config.max_size = 0.6f;
        dust_config.max_life = 0.7f;
        dust_config.min_life = 0.5f;
        dust_config.min_size = 0.6f;
        dust_config.size_delta = 5.0f;
        dust_config.slow = 130.0f;
        dust_config.velocity_min = 20.0f;
        dust_config.velocity_max = 20.0f;
        dust_config.emit_rate = 100.0f;
        emit_remaining = 0.0f;
        was_last_over_ground = 0;
    }

    void hover_effect::reset()
    {
        was_last_over_ground = 0;
        emit_remaining = 0.0f;
    }

    void marker_death::setup()
    {
        marker = NULL;
        const char* marker_name;
        owner->get_parameter("CrashMark", &marker_name, NULL);
        if (marker_name) {
            marker = (xVec3*)xSTFindAsset(xStrHash(marker_name));
        }

        const char* deathShrapnelName;
        owner->get_parameter("DeathShrapnel", &deathShrapnelName, NULL);
        if (deathShrapnelName) {
            shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(deathShrapnelName));
        }
    }

    bool marker_death::damage(zCombatDamageInfo& damageInfo)
    {
        if (damageInfo.from && damageInfo.from->baseType != eBaseTypeNPC) {
            destroy();
        }
        return true;
    }

    void marker_death::destroy()
    {
        if (shrapnel) {
            shrapnel->initCB(shrapnel, owner->model, NULL, NULL);
        }
        sphere_damage(owner, owner->frame->mat.pos, 2.0f, 10, 20.0f, 10.0f);
#if IN_JUL19
        owner->kill();
#else
        owner->kill(false);
#endif
    }

    void marker_death::update(F32 dt)
    {
        if (marker && (owner->frame->mat.pos - *marker).length2() <= 1.0f) {
            destroy();
        }
    }

    void collide_detect::setup()
    {
        const char* death_shrapnel_name;
        owner->get_parameter("DeathShrapnel", &death_shrapnel_name, "");
        U32 death_shrapnel_id = xStrHash(death_shrapnel_name);
        if (death_shrapnel_id) {
            U32 size;
            death_shrapnel = (zShrapnelAsset*)xSTFindAsset(death_shrapnel_id, &size);
        }
#if !IN_JUL19
        owner->get_parameter("PlayerCollideDamage", &player_damage, 0);
#endif
    }

    void collide_detect::update(F32 dt)
    {
        xVec3 dpos = owner->frame->mat.pos - owner->frame->oldmat.pos;
        if (dpos.length2() < 0.001f) {
            return;
        }

        xSweptSphere sws;
        memset(&sws, 0, sizeof(sws));
        xVec3 start = *xEntGetCenter(owner);
        xVec3 end = start + dpos;
        xSweptSpherePrepare(&sws, &start, &end, owner->bound.sph.r);
        if (xSweptSphereToNPC(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_NPC)) {
            xSweptSphereGetResults(&sws);
            xBase* other = owner;
            if (sws.optr) {
                other = (xBase*)sws.optr;
                if (other->baseType == eBaseTypeNPC) {
                    zCombat* combat = ((common*)other)->get_combat();
                    if (combat) {
                        zCombatDamageInfo info(owner, combat->currentHitPoints, zHS_GENERAL, zHT_GENERAL,
                                               xVec3::m_Null, xVec3::m_Null, xVec3::m_Null);
                        zCombatDamage((xEnt*)other, info);
                    }
                }
            }

            zCombat* combat = owner->get_combat();
            if (combat) {
                zCombatDamageInfo info(other, combat->currentHitPoints, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null,
                                       xVec3::m_Null, xVec3::m_Null);
                zCombatDamage(owner, info);
            }
#if !IN_JUL19
            owner->kill(false);
#endif
            if (death_shrapnel) {
                death_shrapnel->initCB(death_shrapnel, owner->model, NULL, NULL);
            }
        }

        xSphere* extra_spheres[zPlayer::MAX_EXTRA_SPHERES + 1];
        S32 num_spheres = ZPLAYER->GetCollisionSpheres((const xSphere**)extra_spheres);
#if IN_JUL19
        for (S32 i = 0; i < num_spheres; i++) {
            if (xSweptSphereToSphere(&sws, extra_spheres[i])) {
                zCombat* combat = owner->get_combat();
                if (combat) {
                    zCombatDamageInfo info(ZPLAYER, combat->currentHitPoints, zHS_GENERAL, zHT_GENERAL,
                                           xVec3::m_Null, xVec3::m_Null, xVec3::m_Null);
                    zCombatDamage(owner, info);
                }
                if (death_shrapnel) {
                    death_shrapnel->initCB(death_shrapnel, owner->model, NULL, NULL);
                }
            }
        }
#else
        bool player_collision = false;
        for (S32 i = 0; i < num_spheres; i++) {
            if (xSweptSphereToSphere(&sws, extra_spheres[i])) {
                player_collision = true;
                break;
            }
        }

        zTurret* turret = ZPLAYER->GetTurret();
        if (turret && !player_collision) {
            if (turret->gunEnt) {
                player_collision = xSweptSphereToEnt(&sws, turret->gunEnt) ? true : false;
            }
            if (!player_collision && turret->baseEnt) {
                player_collision = xSweptSphereToEnt(&sws, turret->baseEnt) ? true : false;
            }
        }

        if (player_collision) {
            zCombat* combat = owner->get_combat();
            if (combat) {
                zCombatDamageInfo info(ZPLAYER, combat->currentHitPoints, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null,
                                       xVec3::m_Null, xVec3::m_Null);
                zCombatDamage(owner, info);
            }
            if (player_damage) {
                ZPLAYER->Damage(zCombatDamageInfo(owner, player_damage, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null,
                                                  xVec3::m_Null, xVec3::m_Null));
            }
            owner->kill(false);
            if (death_shrapnel) {
                death_shrapnel->initCB(death_shrapnel, owner->model, NULL, NULL);
            }
        }
#endif
    }

    void follow_spline_path_tight::setup()
    {
        const char* spline_name;
        owner->get_parameter("SplinePath", &spline_name, "");
        owner->get_parameter("Acceleration", &acceleration, 10.0f);
        owner->get_parameter("SpeedForce", &speed_force, 0.06f);
        owner->get_parameter("BankForce", &bank_force, 0.5f);
        path = (zAsset::spline_path*)xSTFindAsset(xStrHash(spline_name));
        reset();
    }

    void follow_spline_path_tight::reset()
    {
#if !IN_JUL19
        if (path && path->spline) {
            attach_to_spline();
        }
#endif
        speed = 0.0f;
        last_spline_end = owner->asset->pos;
#if IN_JUL19
        if (path && path->spline) {
            get_spline_direction();
        }
#endif
    }

    void follow_spline_path_tight::enter_state(const behavior_implementation<common>* prev_behavior)
    {
#if IN_JUL19
        if (path && path->spline) {
            path->spline->project_point(owner->frame->mat.pos, &u, NULL, HUGE);
        }
#endif
    }

    void follow_spline_path_tight::get_spline_direction()
    {
        if (!path || !path->spline) {
            return;
        }

        xVec3 to_start = path->spline->evaluate(path->spline->start()) - last_spline_end;
        xVec3 to_end = path->spline->evaluate(path->spline->end()) - last_spline_end;
        xVec3 end_dir = -path->spline->evaluate(path->spline->end(), 1);
        end_dir.safe_normalize(g_O3);
        xVec3 start_dir = path->spline->evaluate(path->spline->start(), 1);
        start_dir.safe_normalize(g_O3);

#if IN_JUL19
        if (to_start.length2() > xsqr(5.0f) ||
            (end_dir.dot(owner->frame->mat.at) > start_dir.dot(owner->frame->mat.at) &&
             to_end.length2() <= xsqr(5.0f))) {
#else
        if (to_start.length2() > xsqr(5.0f) ||
            (end_dir.dot(last_direction) > start_dir.dot(last_direction) && to_end.length2() <= xsqr(5.0f))) {
#endif
            u = path->spline->end();
            direction = NEGATIVE;
            last_spline_end = last_spline_end + to_end;
        } else {
            u = path->spline->start();
            direction = POSITIVE;
            last_spline_end = last_spline_end + to_start;
        }
    }

#if !IN_JUL19
    void follow_spline_path_tight::attach_to_spline()
    {
        last_direction = owner->frame->mat.at;
        if (!path || !path->spline) {
            return;
        }

        path->spline->project_point(owner->frame->mat.pos, &u, NULL, HUGE);
        xVec3 tangent = path->spline->evaluate(u, 1);
        if (tangent.dot(owner->frame->mat.at) > 0.0f) {
            direction = POSITIVE;
            last_spline_end = path->spline->evaluate(path->spline->end());
        } else {
            direction = NEGATIVE;
            last_spline_end = path->spline->evaluate(path->spline->start());
        }
    }
#endif

    void follow_spline_path_tight::update(F32 dt)
    {
        if (!path || !path->spline) {
            return;
        }

        xVec3 target_position = path->spline->evaluate(u);
        U8 moved;
        if (direction == POSITIVE) {
            moved = path->spline->circle_intersect(u, target_position, u, u + 3.0f * dt * speed, target_position,
                                                   dt * speed);
        } else {
            moved = path->spline->circle_intersect(u, target_position, u, u - 3.0f * dt * speed, target_position,
                                                   dt * speed);
        }

        if (!moved) {
#if IN_JUL19
            owner->kill();
#else
            owner->kill(false);
#endif
            return;
        }

        F32 target_speed = MAX(15.0f, path->speed + ((zDash::player*)ZPLAYER)->get_speed());
        speed += CLAMP(target_speed - speed, -acceleration * dt, acceleration * dt);
#if !IN_JUL19
        last_direction = path->spline->evaluate(u, 1);
#endif

        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xVec3 dir = up + path->spline->evaluate(u, 2) * bank_force * speed;
        dir.safe_normalize(up);

        xMat3x3 mat;
#if IN_JUL19
        mat.at = path->spline->evaluate(u, 1) - up * speed * speed_force;
#else
        mat.at = last_direction - up * speed * speed_force;
#endif
        mat.at.safe_normalize(owner->frame->mat.at);
        if (direction == NEGATIVE) {
            mat.at = -mat.at;
#if !IN_JUL19
            last_direction = -last_direction;
#endif
        }
        mat.up = dir - mat.at * dir.dot(mat.at);
        mat.up.safe_normalize(owner->frame->mat.up);
        mat.right = mat.up.cross(mat.at);

        xQuat target_orient;
        xQuatFromMat(&target_orient, &mat);
        owner->frame->mode |= k_XENT_SET_DPOS | 0x40;
        xQuatToMat(&target_orient, &owner->frame->mat);
        owner->frame->setDpos() = target_position - owner->frame->mat.pos;
    }

    void exclusive_spline_path::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SP_L_Follow01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void exclusive_spline_path::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("SP_L_Follow01", 0.15f, NULL);
        follow_spline_path::enter_state(prev_behavior);
    }

    void in_range_shoot::setup()
    {
        owner->get_parameter("ShootRange", &shoot_range, 10.0f);
        owner->get_parameter("ShotDelay", &shot_delay, 0.1f);
        owner->get_parameter("GroupDelay", &group_delay, 1.0f);
        owner->get_parameter("ShotsPerGroup", &group_shots, 6);
    }

    void in_range_shoot::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "IR_L_Shoot", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "IR_L_Idle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void in_range_shoot::enter_state(const behavior* prev_behavior)
    {
        set_state("IR_L_Idle", 0.15f, NULL);
        time = shot_delay;
        shots_left = group_shots;
    }

    void in_range_shoot::update(F32 dt)
    {
        time -= dt;

        for (S32 i = 0; i < aim_bones.size(); i++) {
            aim_bones[i].aim_at(owner->get_aim_pos(), dt);
        }

        if (time < 0.0f) {
            if (!in_state("IR_L_Shoot", 0.0f, NULL)) {
                set_state("IR_L_Shoot", 0.15f, NULL);
            }

            for (S32 i = 0; i < aim_bones.size(); i++) {
                laser_bones[i].fire(0.0f);
            }

            shots_left--;
            if (shots_left < 0) {
                shots_left = group_shots;
                time = group_delay;
                set_state("IR_L_Idle", 0.15f, NULL);
            } else {
                time = shot_delay;
            }
        }
    }

    bool in_range_shoot::runnable(F32 dt)
    {
        return owner->get_target_dist() < shoot_range &&
               (!owner->get_combat() || owner->get_combat()->currentHitPoints > 0);
    }

    void follow_spline_path::setup()
    {
        const char* spline_name;
        owner->get_parameter("SplinePath", &spline_name, "");
        owner->get_parameter("PositionBlendSpeed", &position_blend_speed, 10.0f);
        owner->get_parameter("OrientationBlendSpeed", &orient_blend_speed, 20.0f);
        owner->get_parameter("SpeedForce", &speed_force, 0.06f);
        owner->get_parameter("BankForce", &bank_force, 0.5f);
        owner->get_parameter("Acceleration", &acceleration, 10.0f);
        owner->get_parameter("MaxOffset", &max_offset, 0.0f);
        owner->get_parameter("OffsetBlendK", &offset_blend_k, 10.0f);
        owner->get_parameter("AllowOffset_distance", &allow_offset_distance, 15.0f);
        if (spline_name && *spline_name) {
            start_path = (zAsset::spline_path*)xSTFindAsset(xStrHash(spline_name));
            reset();
        }
        move::setup();
    }

    xVec3 follow_spline_path::get_future_position(F32 time) const
    {
        if (path && path->spline) {
            xVec3 point =
                path->spline->evaluate(CLAMP(u + time * speed, path->spline->start(), path->spline->end()));
            point += get_target_offset(point);
            return point;
        }
        return owner->frame->mat.pos + offset;
    }

    void follow_spline_path::reset()
    {
        path = start_path;
        if (path && path->spline) {
            attach_to_spline();
            target_speed = path->speed;
        }
        position_blend_v = 0.0f;
        orient_blend_v = 0.0f;
        offset_v = 0.0f;
        hover_time = 0.0f;
        speed = 0.0f;
        freeze_ = false;
    }

    void follow_spline_path::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        stop();
        offset = g_O3;
        offset_v = 0.0f;
#if !IN_JUL19
        last_direction = owner->frame->mat.at;
#endif
        if (path && path->spline) {
            path->spline->project_point(owner->frame->mat.pos, &u, NULL, HUGE);
        }
        xQuatFromMat(&current_orient, &owner->frame->mat);
    }

    void follow_spline_path::get_spline_direction()
    {
        if (!path || !path->spline) {
            return;
        }

        xVec3 to_start = path->spline->evaluate(path->spline->start()) - last_spline_end;
        xVec3 to_end = path->spline->evaluate(path->spline->end()) - last_spline_end;
        xVec3 end_dir = -path->spline->evaluate(path->spline->end(), 1);
        end_dir.safe_normalize(g_O3);
        xVec3 start_dir = path->spline->evaluate(path->spline->start(), 1);
        start_dir.safe_normalize(g_O3);

#if IN_JUL19
        if (to_start.length2() > xsqr(5.0f) ||
            (end_dir.dot(owner->frame->mat.at) > start_dir.dot(owner->frame->mat.at) &&
             to_end.length2() <= xsqr(5.0f))) {
#else
        if (to_start.length2() > xsqr(5.0f) ||
            (end_dir.dot(last_direction) > start_dir.dot(last_direction) && to_end.length2() <= xsqr(5.0f))) {
#endif
            u = path->spline->end();
            direction = NEGATIVE;
            last_spline_end = last_spline_end + to_end;
        } else {
            u = path->spline->start();
            direction = POSITIVE;
            last_spline_end = last_spline_end + to_start;
        }
    }

    void follow_spline_path::attach_to_spline()
    {
#if !IN_JUL19
        last_direction = owner->frame->mat.at;
        last_spline_end = owner->frame->mat.pos;
#endif
        if (!path || !path->spline) {
            return;
        }

        path->spline->project_point(owner->frame->mat.pos, &u, NULL, HUGE);
        xVec3 tangent = path->spline->evaluate(u, 1);
        if (tangent.dot(owner->frame->mat.at) > 0.0f) {
            direction = POSITIVE;
            last_spline_end = path->spline->evaluate(path->spline->end());
        } else {
            direction = NEGATIVE;
            last_spline_end = path->spline->evaluate(path->spline->start());
        }
    }

    void follow_spline_path::unfreeze(F32 speed)
    {
        freeze_ = false;
        if (speed != 0.0f) {
            target_speed = speed;
        }
        if (path && path->spline) {
            attach_to_spline();
        }
    }

    void follow_spline_path::update(F32 dt)
    {
        if (!path || !path->spline) {
            return;
        }

        xVec3 target_position = path->spline->evaluate(u);
        U8 moved;
        if (direction == POSITIVE) {
            moved = path->spline->circle_intersect(u, target_position, u, u + 10.0f * dt * speed, target_position,
                                                   dt * speed);
        } else {
            moved = path->spline->circle_intersect(u, target_position, u, u - 10.0f * dt * speed, target_position,
                                                   dt * speed);
        }

        if (!moved && !freeze_ && speed > 0.0f) {
#if IN_JUL19
            if (direction == POSITIVE && path->forwards_count) {
#else
            if (direction == POSITIVE) {
#endif
                S32 i;
                for (i = 0; i < path->forwards_count; i++) {
                    if (!path->forward_paths[i]->exclusive || !path->forward_paths[i]->used) {
                        break;
                    }
                }

                if (path->forwards_count != i) {
                    S32 choose;
                    do {
                        choose = xurand() * path->forwards_count;
                    } while (path->forward_paths[choose]->exclusive && path->forward_paths[choose]->used);

                    path->used = 0;
                    path->forward_paths[choose]->used = 1;
                    path = path->forward_paths[choose];
                    if (path->has_hover) {
                        hover_time = path->hover_time;
                    }
                }
            } else if (path->backwards_count) {
                S32 i;
                for (i = 0; i < path->backwards_count; i++) {
                    if (!path->backward_paths[i]->exclusive || !path->backward_paths[i]->used) {
                        break;
                    }
                }

                if (path->backwards_count != i) {
                    S32 choose;
                    do {
                        choose = xurand() * path->backwards_count;
                    } while (path->backward_paths[choose]->exclusive && path->backward_paths[choose]->used);

                    path->used = 0;
                    // BUG: marks the forward path as used
                    path->forward_paths[choose]->used = 1;
                    path = path->backward_paths[choose];
                    if (path->has_hover) {
                        hover_time = path->hover_time;
                    }
                }
            } else {
                path = NULL;
                return;
            }

            get_spline_direction();
            target_speed = path->speed;
        }

        if (path->has_hover && hover_time > 0.0f) {
            F32 distance = (owner->frame->mat.pos - path->hover_point).length();
            F32 deceleration = MAX(1.0f, xsqr(speed) / (2.0f * distance));
            speed += MAX(-deceleration * dt, -speed);
            if (speed < 5.0f) {
                xVec3 direction = owner->get_target_pos() - *xEntGetPos(owner);
                direction.safe_normalize(owner->frame->mat.at);
                turn_to_face(&direction, dt);
                hover_time -= dt;
            }
        } else {
            speed += CLAMP(target_speed - speed, -acceleration * dt, acceleration * dt);
        }

        if (freeze_) {
            speed = 0.0f;
        }

#if !IN_JUL19
        last_direction = path->spline->evaluate(u, 1);
#endif

        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xVec3 dir = up + path->spline->evaluate(u, 2) * bank_force * speed;
        dir.safe_normalize(up);

        xMat3x3 mat;
#if IN_JUL19
        mat.at = path->spline->evaluate(u, 1) - up * speed * speed_force;
#else
        mat.at = last_direction - up * speed * speed_force;
#endif
        mat.at.safe_normalize(owner->frame->mat.at);
        if (direction == NEGATIVE) {
#if !IN_JUL19
            last_direction = -last_direction;
#endif
            mat.at = -mat.at;
        }
        mat.up = dir - mat.at * dir.dot(mat.at);
        mat.up.safe_normalize(owner->frame->mat.up);
        mat.right = mat.up.cross(mat.at);

        xQuat target_orient;
        xQuatFromMat(&target_orient, &mat);
        xCam::spring_interp(offset, offset_v, offset, get_target_offset(owner->frame->mat.pos), dt, offset_blend_k);
        target_position += offset;

        xVec3 new_position;
        owner->frame->mode |= k_XENT_SET_DPOS | 0x40;
        xCam::spring_interp(new_position, position_blend_v, owner->frame->mat.pos, target_position, dt,
                            position_blend_speed);
        xCam::spring_interp(current_orient, orient_blend_v, current_orient, target_orient, dt, orient_blend_speed);

        if (!path->has_hover || speed > 5.0f) {
            xQuatToMat(&current_orient, &owner->frame->mat);
        } else {
            owner->frame->mode &= ~0x40;
            xQuatFromMat(&current_orient, &owner->frame->mat);
        }

        owner->frame->setDpos() = new_position - owner->frame->mat.pos;
    }

    xVec3 follow_spline_path::get_target_offset(const xVec3& position) const
    {
#if !IN_JUL19
        if (xfeq0(allow_offset_distance)) {
            return xVec3::m_Null;
        }
#endif

        xVec3 to_target = owner->get_target_pos() - position;
        F32 distance = to_target.length();
        F32 target_distance = MIN(allow_offset_distance, owner->get_target_dist());
        to_target *= MIN(max_offset * (target_distance / allow_offset_distance), distance) / distance;
        to_target.y = 0.0f;
        return to_target;
    }

    dash_velocipod::dash_velocipod() : flying_npc_generic<common>(marker_death_state)
    {
        add_behavior(&idle_state, -1);
        add_behavior(&shrapnel_death_state, -1);
        add_behavior(&follow_spline_path_tight_state, -1);
        add_behavior(&marker_death_state, -1);
    }

    void dash_velocipod::setup()
    {
        flying_npc_generic<common>::setup();
        get_parameter("AttackRadius", &fire_radius, 50.0f);
#if !IN_JUL19
        get_parameter("BladeBone", &blade_bone, 4);
#endif
        blade_rotation = g_IQ;

#if !IN_JUL19
        xVec3 position;
        get_parameter("BladePosition", &position, g_O3);
        iModelTagSetup(&tag, model->Data, position.x, position.y, position.z);

        const char* model_name;
        get_parameter("BladeModel", &model_name, "");
        RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash(model_name));
        rotor = xModelInstanceAlloc(model, this, 0);

        if (globals.sceneCur->zen->easset->objectLightKit) {
            xLightKit* objLightKit = (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit);
            xModelSetLightKit(rotor, objLightKit);
        }

        rotor->Pipe.Flags = (rotor->Pipe.Flags & ~(eCULL_MASK | eSRCBLEND_MASK | eDESTBLEND_MASK | eZBUFFER_MASK)) |
                            ePIPECULL_DOUBLESIDED | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) |
                            (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE;
        rotor->Pipe.Layer = 26;
#endif
    }

    void dash_velocipod::update_npc(F32 dt)
    {
        flying_npc_generic<common>::update_npc(dt);

        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xQuat q;
        xQuatFromAxisAngle(&q, &up, -10.0f * M_PI * dt);
        xQuatMul(&blade_rotation, &blade_rotation, &q);
        xQuatFromMat(&orientation, &frame->mat);

        xVec3 position = frame->mat.pos;
        frame->mat = g_I3;
        frame->mat.pos = position;
    }

#if !IN_JUL19
    dash_velocipod::~dash_velocipod()
    {
        xModelInstanceFree(rotor);
    }
#endif

#if !IN_JUL19
    void dash_velocipod::render_npc()
    {
        common::render_npc();

        xMat4x3* rotor_mat = (xMat4x3*)rotor->Mat;
        iModelTagEval(model->Data, &tag, model->Mat, &rotor_mat->pos);
        xMat3x3 rot = *(xMat3x3*)model->Mat;
        xMat3x3Mul(rotor_mat, &rot, (xMat3x3*)&model->Mat[blade_bone + 1]);
        xModelBucket_Add(rotor);
    }
#endif

    void dash_velocipod::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count)
    {
        xQuatMul(&quat[4], &quat[4], &blade_rotation);

        xMat3x3 mat;
        xQuatToMat(&orientation, &mat);
        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xVec3 forward = { 0.0f, 0.0f, 1.0f };
        mat.up = up;
        mat.at.y = 0.0f;
        mat.at.safe_normalize(forward);
        mat.right = mat.up.cross(mat.at);

        xQuat flat_orientation;
        xQuatFromMat(&flat_orientation, &mat);
        xQuatSlerp(&flat_orientation, &flat_orientation, &orientation, 0.4f);
        *quat = flat_orientation;
        xQuatConj(quat, quat);
        xQuatConj(&orientation, &orientation);
        xQuatMul(&orientation, &flat_orientation, &orientation);
        xQuatMul(&quat[4], &orientation, &quat[4]);

        common::before_anim_matrices(play, quat, tran, bone_count);
    }

    missile::missile() : flying_npc_generic<common>(marker_death_state)
    {
        add_behavior(&follow_spline_path_tight_state, -1);
        add_behavior(&marker_death_state, -1);
    }

    void missile::static_scene_setup()
    {
        z::JetParticleSystem::setup();
        z::smoke_trail::setup();
    }

    void missile::setup()
    {
        flying_npc_generic<common>::setup();
        jet_emit_remaining = 0.0f;
        emit_remaining = 0.0f;
        last_position = frame->mat.pos;
    }

    void missile::reset()
    {
        flying_npc_generic<common>::reset();
        emit_remaining = 0.0f;
        jet_emit_remaining = 0.0f;
        last_position = frame->mat.pos;
    }

    void missile::update_npc(F32 dt)
    {
        flying_npc_generic<common>::update_npc(dt);

        xVec3 velocity = (frame->mat.pos - last_position) / dt;
        xVec3 pos = frame->mat.pos - frame->mat.at * 1.7f;
        z::JetParticleSystem::emit(pos, -frame->mat.at, jet_emit_remaining, velocity, dt, NULL,
                                   &z::JetParticleSystem::default_config);
        z::smoke_trail::emit(emit_remaining, frame->mat.pos - frame->mat.at * 1.7f, velocity, dt,
                             &z::smoke_trail::default_config);
        last_position = frame->mat.pos;
    }

    velocipod::velocipod()
        : flying_npc_generic<common>(spiral_death_state), in_range_shoot_state(aim_bones, laser_bones)
    {
        add_behavior(&idle_state, -1);
        add_behavior(&in_range_shoot_state, -1);
        add_behavior(&take_damage_state, -1);
        add_behavior(&collide_detect_state, -1);
        add_behavior(&hover_effect_state, -1);
        add_behavior(&follow_spline_path_state, -1);
        add_behavior(&spiral_death_state, -1);
        add_behavior(&aim_bones, -1);
        add_behavior(&laser_bones, -1);
        add_behavior(&NPCSmokeBehaviorState, -1);
    }

#if !IN_JUL19
    velocipod::~velocipod()
    {
        xModelInstanceFree(rotor);
    }
#endif

    void velocipod::damage(const zCombatDamageInfo& damageInfo)
    {
        common::damage(damageInfo);
        if (damageInfo.from && damageInfo.from->baseType != eBaseTypeNPC) {
            zCombat* combat = get_combat();
            if (combat) {
                combat->currentHitPoints = 0;
            }
        }
    }

    void velocipod::setup()
    {
        flying_npc_generic<common>::setup();
        get_parameter("AttackRadius", &fire_radius, 50.0f);
        get_parameter("BladeBone", &blade_bone, 4);
        blade_rotation = g_IQ;

        xVec3 position;
        get_parameter("BladePosition", &position, g_O3);
        iModelTagSetup(&tag, model->Data, position.x, position.y, position.z);

        const char* model_name;
        get_parameter("BladeModel", &model_name, "");
        RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash(model_name));
        rotor = xModelInstanceAlloc(model, this, 0);

        if (globals.sceneCur->zen->easset->objectLightKit) {
            xLightKit* objLightKit = (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit);
            xModelSetLightKit(rotor, objLightKit);
        }

        rotor->Pipe.Flags = (rotor->Pipe.Flags & ~(eCULL_MASK | eSRCBLEND_MASK | eDESTBLEND_MASK | eZBUFFER_MASK)) |
                            ePIPECULL_DOUBLESIDED | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) |
                            (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE;
        rotor->Pipe.Layer = 26;
    }

    void velocipod::update_npc(F32 dt)
    {
        flying_npc_generic<common>::update_npc(dt);

        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xQuat q;
        xQuatFromAxisAngle(&q, &up, -10.0f * M_PI * dt);
        xQuatMul(&blade_rotation, &blade_rotation, &q);
        xQuatFromMat(&orientation, &frame->mat);

        xVec3 position = frame->mat.pos;
        frame->mat = g_I3;
        frame->mat.pos = position;
    }

    void velocipod::render_npc()
    {
        common::render_npc();

        xMat4x3* rotor_mat = (xMat4x3*)rotor->Mat;
        iModelTagEval(model->Data, &tag, model->Mat, &rotor_mat->pos);
        xMat3x3 rot = *(xMat3x3*)model->Mat;
        xMat3x3Mul(rotor_mat, &rot, (xMat3x3*)&model->Mat[blade_bone + 1]);
#if IN_JUL19
        xModelRender(rotor);
#else
        xModelBucket_Add(rotor);
#endif
    }

    xVec3 velocipod::get_future_position(F32 time) const
    {
        return follow_spline_path_state.get_future_position(time);
    }

    void velocipod::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count)
    {
        xQuatMul(&quat[blade_bone], &quat[blade_bone], &blade_rotation);

        xMat3x3 mat;
        xQuatToMat(&orientation, &mat);
        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xVec3 forward = { 0.0f, 0.0f, 1.0f };
        mat.up = up;
        mat.at.y = 0.0f;
        mat.at.safe_normalize(forward);
        mat.right = mat.up.cross(mat.at);

        xQuat flat_orientation;
        xQuatFromMat(&flat_orientation, &mat);
        xQuatSlerp(&flat_orientation, &flat_orientation, &orientation, 0.4f);
        *quat = flat_orientation;
        xQuatConj(quat, quat);
        xQuatConj(&orientation, &orientation);
        xQuatMul(&orientation, &flat_orientation, &orientation);
        xQuatMul(&quat[blade_bone], &orientation, &quat[blade_bone]);

        common::before_anim_matrices(play, quat, tran, bone_count);
    }

    void blade_bone::setup()
    {
        owner->get_parameter("BladeBone", index, &bone, -1);
        owner->get_parameter("BladeOrientationBone", index, &orientation_bone, -1);
        owner->get_parameter("BladePositionBone", index, &position_bone, -1);
        if (position_bone == -1) {
            xVec3 position;
            owner->get_parameter("BladePosition", index, &position, g_O3);
            iModelTagSetup(&tag, owner->model->Data, position.x, position.y, position.z);
        } else {
            owner->get_parameter("BladeOffset", index, &offset, g_O3);
        }

        owner->get_parameter("BladeSpeed", index, &speed, 720.0f);
        speed = DEG2RAD(speed);
        owner->get_parameter("BladeAxis", index, &axis, xVec3::m_UnitAxisY);

        const char* model_name;
        owner->get_parameter("BladeModel", index, &model_name, "");
        RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash(model_name));
        rotor = xModelInstanceAlloc(model, owner, 0);

        if (globals.sceneCur->zen->easset->objectLightKit) {
            xLightKit* objLightKit = (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit);
            xModelSetLightKit(rotor, objLightKit);
        }

        rotor->Pipe.Flags = (rotor->Pipe.Flags & ~(eCULL_MASK | eSRCBLEND_MASK | eDESTBLEND_MASK | eZBUFFER_MASK)) |
                            ePIPECULL_DOUBLESIDED | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) |
                            (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE;
        rotor->Pipe.Layer = 26;
        reset();
    }

    void blade_bone::exit()
    {
        xModelInstanceFree(rotor);
    }

    void blade_bone::render()
    {
        if (!enabled) {
            return;
        }

        xMat4x3* rotor_mat = (xMat4x3*)rotor->Mat;
        if (position_bone == -1) {
            iModelTagEval(owner->model->Data, &tag, owner->model->Mat, &rotor_mat->pos);
        } else {
            rotor_mat->pos = owner->get_bone_world_position_offset(position_bone, offset);
        }

        xMat3x3 rot;
        xMat3x3Rot(&rot, &axis, rotation1);
        if (orientation_bone != -1) {
            xMat3x3Mul(rotor_mat, (xMat3x3*)&owner->model->Mat[orientation_bone + 1], (xMat3x3*)owner->model->Mat);
        }
        xMat3x3Mul(rotor_mat, &rot, rotor_mat);
        xModelRender(rotor);

        xMat3x3Rot(&rot, &axis, rotation2);
        if (orientation_bone != -1) {
            xMat3x3Mul(rotor_mat, (xMat3x3*)&owner->model->Mat[orientation_bone + 1], (xMat3x3*)owner->model->Mat);
        }
        xMat3x3Mul(rotor_mat, &rot, rotor_mat);
        xModelRender(rotor);
    }

    void blade_bone::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
    {
        if (enabled && bone < owner->model->BoneCount) {
            xMat3x3 mat;
            xMat3x3Rot(&mat, &axis, rotation1);
            xQuat rotation;
            xQuatFromMat(&rotation, &mat);
            if (!xfeq0(quat[bone].v.length2())) {
                xQuatMul(&quat[bone], &quat[bone], &rotation);
            } else {
                quat[bone] = rotation;
            }
        }
    }

    void blade_bone::reset()
    {
        rotation1 = 2.0f * (M_PI * xurand());
        rotation2 = 2.0f * (M_PI * xurand());
        enabled = true;
    }

    void blade_bone::update(F32 dt)
    {
        rotation1 += speed * dt;
        rotation2 -= speed * dt;
    }

    void spiral_death::setup()
    {
        const char* marker_name;
        owner->get_parameter("DeathMarker", &marker_name, "");
        U32 marker_id = xStrHash(marker_name);
        if (marker_id) {
            U32 size;
            marker = (xVec3*)xSTFindAsset(marker_id, &size);
        } else {
            marker = NULL;
        }

        owner->get_parameter("SpiralDeathSpeed", &spiral_death_speed, 20.0f);

        const char* final_hit_shrapnel_name;
        owner->get_parameter("FinalHitShrapnel", &final_hit_shrapnel_name, "");
        U32 final_hit_shrapnel_id = xStrHash(final_hit_shrapnel_name);
        if (final_hit_shrapnel_id) {
            U32 size;
            final_hit_shrapnel = (zShrapnelAsset*)xSTFindAsset(final_hit_shrapnel_id, &size);
        }

        owner->get_parameter("SpiralDeathRotationSpeed", &spiral_death_rotation_speed, 180.0f);
        spiral_death_rotation_speed = DEG2RAD(spiral_death_rotation_speed);
        owner->get_parameter("SpiralDeathRotationAccelSpeed", &rotation_accel_speed, 720.0f);
        rotation_accel_speed = DEG2RAD(rotation_accel_speed);

        const char* death_shrapnel_name;
        owner->get_parameter("DeathShrapnel", &death_shrapnel_name, "");
        U32 death_shrapnel_id = xStrHash(death_shrapnel_name);
        if (death_shrapnel_id) {
            U32 size;
            death_shrapnel = (zShrapnelAsset*)xSTFindAsset(death_shrapnel_id, &size);
        }

        reset();
    }

    void spiral_death::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SD_L_Idle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void spiral_death::enter_state(const behavior* prev_behavior)
    {
        set_state("SD_L_Idle", 0.15f, NULL);
        if (final_hit_shrapnel) {
            final_hit_shrapnel->initCB(final_hit_shrapnel, owner->model, NULL, NULL);
        }
    }

    void spiral_death::reset()
    {
        rotation_speed = 0.0f;
        rotation_matrix = g_I3;
    }

    void spiral_death::update(F32 dt)
    {
        if (!marker) {
#if IN_JUL19
            owner->kill();
#else
            owner->kill(false);
#endif
            if (death_shrapnel) {
                death_shrapnel->initCB(death_shrapnel, owner->model, NULL, NULL);
            }
            return;
        }

        xVec3 direction = *marker - owner->frame->mat.pos;
        F32 diff = direction.length();
        if (diff < 1.0f) {
#if IN_JUL19
            owner->kill();
#else
            owner->kill(false);
#endif
            if (death_shrapnel) {
                death_shrapnel->initCB(death_shrapnel, owner->model, NULL, NULL);
            }
        } else {
            direction /= diff;
            owner->frame->mat.pos += direction * MIN(diff, spiral_death_speed * dt);
        }

        F32 delta = spiral_death_rotation_speed - rotation_speed;
        rotation_speed += MIN(delta, rotation_accel_speed * dt);

        xMat3x3 rot;
        xMat3x3Rot(&rot, &g_Y3, rotation_speed * dt);
        xMat3x3Mul(&rotation_matrix, &rotation_matrix, &rot);
    }

    void spiral_death::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count)
    {
        xQuat rot;
        xQuatFromMat(&rot, &rotation_matrix);
        xQuatMul(quat, &rot, quat);
    }

    bool spiral_death::runnable(F32 dt)
    {
        zCombat* combat = owner->get_combat();
        return combat && combat->currentHitPoints <= 0;
    }

    void rocket_bone::setup()
    {
#if IN_JUL19
        setup_base("Fire");
#else
        setup_base("Rocket");
#endif
        owner->get_parameter("RocketSpeed", &speed, 5.0f);
        owner->get_parameter("RocketTurnSpeed", &turn_speed, 2.0f);
    }

#if IN_JUL19
    void rocket_bone::fire()
#else
    void rocket_bone::fire(xEnt* target)
#endif
    {
#if IN_JUL19
        z::rocket new_rocket(&ZPLAYER->frame->mat.pos, 1.0f, owner, get_position(), get_direction(), turn_speed, speed);
#else
        z::rocket new_rocket(&target->frame->mat.pos, 1.0f, owner, get_position(), get_direction(), turn_speed, speed);
#endif
        z::rocket::add(new_rocket);
    }

    viper::viper() : flying_npc_generic<common>(spiral_death_state)
    {
        add_behavior(&idle_state, -1);
        add_behavior(&take_damage_state, -1);
        add_behavior(&bob_state, -1);
        add_behavior(&hover_effect_state, -1);
        add_behavior(&follow_movepoints_state, -1);
        add_behavior(&blade_bones, -1);
        add_behavior(&spiral_death_state, -1);
        add_behavior(&laser_bones, -1);
        add_behavior(&rocket_bones, -1);
        add_behavior(&aim_bones, -1);
    }

    void viper::reset()
    {
        flying_npc_generic<common>::reset();
        follow_movepoints_state.set_speed(speed);
        aim_at_player = false;
        zCombat* combat = get_combat();
        target_shrapnel_hp = combat->currentHitPoints - shrapnel_hitpoint_step;
        shots_left = 0;
#if !IN_JUL19
        if (use_boss_hud && ZPLAYER->pBossMeter && has_set_stage) {
            ZPLAYER->pBossMeter->set_stage_count(0);
        }
#endif
        has_set_stage = false;
    }

    void viper::setup()
    {
#if !IN_JUL19
        commonFlags.cast_shadow = false;
#endif
        flying_npc_generic<common>::setup();

        const char* hit_shrapnel_name;
        get_parameter("HitShrapnel", &hit_shrapnel_name, "");
        get_parameter("Tilt", &tilt, -15.0f);
        tilt = DEG2RAD(tilt);
        U32 hit_shrapnel_id = xStrHash(hit_shrapnel_name);
        if (hit_shrapnel_id) {
            U32 size;
            hit_shrapnel = (zShrapnelAsset*)xSTFindAsset(hit_shrapnel_id, &size);
        } else {
            hit_shrapnel = NULL;
        }

        zCombat* combat = get_combat();
        target_shrapnel_hp = combat->currentHitPoints - shrapnel_hitpoint_step;
#if !IN_JUL19
        get_parameter("AnimBlendAngle", &anim_blend_angle, DEG2RAD(15.0f));
#endif
        get_parameter("ShrapnelHitpointStep", &shrapnel_hitpoint_step, 10);
        get_parameter("UseBossHud", &use_boss_hud, true);
        get_parameter("ViperMPSpeed", &speed, 20.0f);
        follow_movepoints_state.set_speed(speed);
        aim_at_player = false;
        shots_left = 0;
        has_set_stage = false;
    }

    bool viper::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                             U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventViperFacePlayer:
            aim_at_player = true;
            follow_movepoints_state.set_orient_to_player();
            break;
        case eEventViperFaceMovement:
            aim_at_player = false;
            follow_movepoints_state.set_orient_to_path();
            break;
        case eEventAttackOff:
            shots_left = 0;
            break;
        case eEventRocketAttack:
            shot_type = ROCKET;
            shots_left = toParam[0];
            if (shots_left == 0) {
                shots_left = 1000000;
            }
            shot_delay = toParam[1];
            target = (xEnt*)toParamWidget;
            break;
#if !IN_JUL19
        case eEventTarget:
            target = (xEnt*)toParamWidget;
            break;
#endif
        case eEventAttack:
            shot_type = LASER;
            shots_left = toParam[0];
            if (shots_left == 0) {
                shots_left = 1000000;
            }
            shot_delay = toParam[1];
            target = (xEnt*)toParamWidget;
            break;
        }
        return common::system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    void viper::update_npc(F32 dt)
    {
#if IN_JUL19
        if (shots_left > 0) {
#else
        if (!target) {
            for (S32 i = 0; i < aim_bones.size(); i++) {
                aim_bones[i].aim_at(*xEntGetCenter(ZPLAYER), dt);
            }
        } else {
#endif
            for (S32 i = 0; i < aim_bones.size(); i++) {
                aim_bones[i].aim_at(*xEntGetCenter(target), dt);
            }
#if !IN_JUL19
        }

        if (shots_left > 0) {
#endif
            shot_time -= dt;
            while (shot_time < 0.0f && shots_left > 0) {
                switch (shot_type) {
                case LASER:
                    for (S32 i = 0; i < laser_bones.size(); i++) {
                        laser_bones[i].fire(0.0f);
                    }
                    break;
                case ROCKET:
#if IN_JUL19
                    // BUG: counts the laser bones
                    for (S32 i = 0; i < laser_bones.size(); i++) {
                        rocket_bones[i].fire();
#else
                    for (S32 i = 0; i < rocket_bones.size(); i++) {
                        rocket_bones[i].fire(target);
#endif
                    }
                    break;
                }

                shots_left--;
                if (shots_left > 0) {
                    shot_time += shot_delay;
                }
            }
        }

        zCombat* combat = get_combat();
        if (combat && combat->currentHitPoints <= 0) {
            follow_movepoints_state.set_speed(0.0f);
        }

        if (use_boss_hud && ZPLAYER->pBossMeter) {
            if (!has_set_stage) {
                has_set_stage = true;
                ZPLAYER->pBossMeter->set_stage_count(1);
            }
            ZPLAYER->pBossMeter->set_health((F32)get_combat()->currentHitPoints /
                                            (F32)get_combat()->maximumHitPoints);
        }

        flying_npc_generic<common>::update_npc(dt);

#if !IN_JUL19
        F32 angle = xacos(frame->mat.right.dot(xVec3::m_UnitAxisY)) - M_PI_2;
        model->Anim->Single->BilinearLerp[0] = CLAMP(1.0f + angle / anim_blend_angle, 0.0f, 2.0f);
#endif
    }

    const xVec3& viper::get_aim_dir() const
    {
        xMat3x3 mat;
        xMat3x3Rot(&mat, &g_X3, tilt);
        xMat3x3RMulVec(&adjusted_aim_direction, &mat, &senses.aimDir);
        return adjusted_aim_direction;
    }

    void viper::damage(const zCombatDamageInfo& damageInfo)
    {
        common::damage(damageInfo);
        zCombat* combat = get_combat();
        if (combat->currentHitPoints < target_shrapnel_hp) {
            target_shrapnel_hp -= shrapnel_hitpoint_step;
            if (hit_shrapnel) {
                hit_shrapnel->initCB(hit_shrapnel, model, NULL, NULL);
            }
        }
    }

#if IN_JUL19
    void viper::kill()
#else
    void viper::kill(bool still_collide)
#endif
    {
#if IN_JUL19
        common::kill();
#else
        common::kill(still_collide);
#endif
        if (use_boss_hud && ZPLAYER->pBossMeter && has_set_stage) {
            ZPLAYER->pBossMeter->set_stage_count(0);
        }
    }

    monopod::monopod()
    {
        add_behavior(&idle_state, -1);
        add_behavior(&collide_detect_state, -1);
        add_behavior(&follow_movepoints_state, -1);
    }

    void monopod::damage(const zCombatDamageInfo& damageInfo)
    {
#if !IN_JUL19
        xVec3 velocity = frame->mat.pos - frame->oldmat.pos;
        velocity /= globals.update_dt;
        if (velocity.length2() < 1.0f) {
            return;
        }
#endif

        common::damage(damageInfo);
        if (damageInfo.from == ZPLAYER && ZPLAYER->brain_id == PLAYER_TYPE_INCREDI_BALL) {
            ((zIncrediBall::player*)ZPLAYER)->kill();
            ((zIncrediBall::player*)ZPLAYER)->set_velocity(g_O3);
        }

        zCombat* combat = get_combat();
        if (combat && combat->currentHitPoints <= 0) {
#if IN_JUL19
            kill();
#else
            kill(false);
#endif
        }
    }
} // namespace zNPC
