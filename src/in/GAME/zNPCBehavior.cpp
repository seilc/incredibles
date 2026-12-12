#include "xCommon.h"
#include "zNPCBehavior.h"

#include "xCam.h"
#include "xEvent.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xMovePoint.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCombat.h"
#include "zCombatSystem.h"
#include "zMain.h"
#include "zNPCCommon.h"
#include "zPlayer.h"

namespace zNPC {

class teeth
{
public:
    struct particle
    {
        xVec3 pos;
        F32 size;
        F32 life;
        F32 alpha;
        F32 rot;
        F32 rot_delta;
        xVec3 velocity;
        F32 pad0;
    };

    static void setup()
    {
#if !IN_JUL19
        need_setup = true;
    }

    static void static_setup()
    {
#endif
        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("fx_teeth"));
#if IN_JUL19
        if (!texture) {
            return;
        }
#endif

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.flags = 0;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(particle);

        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
#if !IN_JUL19
        need_setup = false;
#endif
    }

    static void emit(const xVec3& position, const xVec3& velocity)
    {
        S32 emit = number;

#if !IN_JUL19
        if (need_setup) {
            static_setup();
        }
#endif

        while (emit > 0) {
            particle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);
            if (count == 0) {
                break;
            }

            particle* end = p + count;
            emit -= count;

            while (p != end) {
                if (p == end) {
                    break;
                }

                xurand();
                p->velocity = velocity * speed;
                p->velocity.x *= xurand();
                p->velocity.y *= xurand();
                p->velocity.z *= xurand();
                p->rot = 2.0f * (M_PI * (xurand() - 0.5f));
                p->rot_delta = rot_delta * (xurand() - 0.5f);
                p->life = life;
                p->size = size;
                p->pos = position;
                p->alpha = 1.0f;
                p++;
            }
        }
    }

    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;

        particle* p = (particle*)mem;
        particle* end = p + count;

        while (p != end) {
            p->life -= dt;

            if (p->life < 0.0f) {
                // BUG: copies the second-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            if (p->life < fade_start) {
                p->alpha = p->life / fade_start;
            }

            p->rot += p->rot_delta * dt;
            p->rot = xDangleClamp(p->rot);

            p->pos += p->velocity * dt;
            p->velocity.y -= gravity * dt;

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = p->pos;
                pool.SetRot(p->rot);
                pool.color->b = color.b;
                pool.color->g = color.g;
                pool.color->r = color.r;
                pool.color->a = 255.0f * p->alpha;
                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (particle*)mem;
    }

    static S32 system_id;
    static F32 rot_delta;
    static F32 life;
    static F32 fade_start;
    static F32 size;
    static F32 speed;
    static S32 number;
    static F32 gravity;
#if !IN_JUL19
    static bool need_setup;
#endif
    static xColor color;
};

S32 teeth::system_id = -1;
F32 teeth::rot_delta = 1.0f;
F32 teeth::life = 2.0f;
F32 teeth::fade_start = 2.0f;
#if IN_JUL19
F32 teeth::size = 0.1f;
#else
F32 teeth::size = 0.03f;
#endif
F32 teeth::speed = 10.0f;
#if IN_JUL19
S32 teeth::number = 4;
#else
S32 teeth::number = 6;
#endif
F32 teeth::gravity = 15.0f;
#if !IN_JUL19
bool teeth::need_setup = true;
#endif
xColor teeth::color = { 255, 255, 255, 255 };

bool move::is_facing_player(F32 min_facing_cos)
{
    xVec2 at = { owner->frame->mat.at.x, owner->frame->mat.at.z };
    at.normalize();
    return at.dot(owner->get_target_dir_2d()) >= min_facing_cos;
}

F32 move::face_player(F32 dt, F32 turning_speed)
{
    xVec3 direction_to_player = owner->get_target_dir();
    return turn_to_face(&direction_to_player, dt, turning_speed);
}

F32 move::get_angle_difference(const xVec3* direction) const
{
    F32 angle_caller = xatan2(direction->x, direction->z);

    F32 angle_true = xatan2(xEntGetFacingDirection(owner)->x, xEntGetFacingDirection(owner)->z);

    return xDangleClamp(angle_caller - angle_true);
}

void move::turn(F32 angle_difference)
{
    xMat3x3 drot;
    xMat3x3Rot(&drot, &xVec3::m_UnitAxisY, angle_difference);
    xMat3x3Mul(&owner->frame->mat, &owner->frame->oldmat, &drot);
}

F32 move::turn_to_face(const xVec3* direction, F32 dt, F32 turning_speed)
{
    if (turning_speed == -1.0f) {
        turning_speed = turn_speed;
    }

    return apply_angle_diff(get_angle_difference(direction), dt, turning_speed);
}

F32 move::apply_angle_diff(F32 angle_difference, F32 dt, F32 turning_speed)
{
    F32 delta_angle = CLAMP(angle_difference, -turning_speed * dt, turning_speed * dt);

    xMat3x3 drot;
    xMat3x3Rot(&drot, &xVec3::m_UnitAxisY, delta_angle);
    xMat3x3Mul(&owner->frame->mat, &owner->frame->oldmat, &drot);
    return angle_difference;
}

void move::accelerate(F32 dt, const xVec3& direction, bool change_anim_speed, F32 move_speed)
{
    move_speed *= owner->move_speed_multiply;
    if (change_anim_speed) {
        owner->model->Anim->Single->State->Speed = owner->move_speed_multiply;
        owner->model->Anim->Single->CurrentSpeed = owner->move_speed_multiply;
    }

    if (owner->model->Anim->Single->SingleFlags & AnimSingle_PhysDisp) {
        speed = owner->frame->dpos.length() / dt;
        return;
    }

    if (move_speed < 0.0f) {
        move_speed = this->move_speed * owner->move_speed_multiply;
    }

    if (speed + dt * acceleration > move_speed) {
        speed = move_speed;
    }
    else if (speed + dt * acceleration < min_speed) {
        speed = min_speed;
    } else {
        speed += dt * acceleration;
    }

    owner->frame->mode |= k_XENT_SET_DPOS;
    owner->frame->setDpos() += direction * speed * dt;

    if (xEntGetAnimFlags(owner) & 0x1) {
        owner->model->Anim->Single->CurrentSpeed = speed / move_speed;
        owner->model->Anim->Single->State->Speed = owner->model->Anim->Single->CurrentSpeed;
    }
}

void move::stop()
{
    xVec3Init(owner->frame->setDpos(), 0.0f, 0.0f, 0.0f);
    speed = 0.0f;
}

void move::setup()
{
    F32 turn_speed_degrees;
    owner->get_parameter("TurnSpeed", &turn_speed_degrees, 180.0f);
    turn_speed = DEG2RAD(turn_speed_degrees);
    owner->get_parameter("MoveSpeed", &move_speed, 4.0f);
    owner->get_parameter("MinSpeed", &min_speed, 4.0f);
    acceleration = 1000.0f;
}

void move::reset()
{
    speed = 0.0f;
}

void setup_teeth()
{
    teeth::setup();
}

void take_damage::add_states(xAnimTable* table)
{
    xAnimTableNewState(table, "TD_T_Hit01", AnimState_CopyOnWrite | AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
#if !IN_JUL19
    xAnimTableNewState(table, "TD_T_HitMelee01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
}

void take_damage::enter_state(const behavior_implementation<common>*)
{
    set_state("TD_T_Hit01", 0.15f, NULL);

    xVec3 direction = owner->frame->mat.pos - ZPLAYER->frame->mat.pos;
    direction.y = 0.0f;
    teeth::emit(contact, direction);
}

void take_damage::setup()
{
    reset();
}

void take_damage::reset()
{
    hasBeenDamaged = false;
}

bool take_damage::runnable(F32 dt)
{
    bool result = hasBeenDamaged || in_state("TD_T_Hit01", dt, NULL);
    hasBeenDamaged = false;
    return result;
}

bool take_damage::damage(zCombatDamageInfo& damageInfo)
{
    hasBeenDamaged = true;
    contact = damageInfo.hitLocation;
    direction = damageInfo.direction;

    if (owner->get_current_behavior() == this && damageInfo.source != zHS_THROW) {
        zCombatDamage(owner, zCombatDamageInfo(damageInfo.from, 0, zHS_THROW, zHT_GENERAL, damageInfo.knockback, xVec3::m_Null, xVec3::m_Null));
    }

    return false;
}

bool take_damage::grabbable(GrabType grabType)
{
    return grabType != eGrabTypeMrIGroundToss;
}

void follow_movepoints::get_next_movepoint()
{
    if (movepoint) {
        time = movepoint->delay;
    }

    zEntEvent(owner, movepoint, eEventArrive);
    movepoint = next_movepoint;

    if (!next_movepoint || next_movepoint->asset->numPoints == 0) {
        next_movepoint = NULL;
        stop = true;
    } else {
        stop = false;
        S32 index = next_movepoint->asset->numPoints * xurand();
        next_movepoint = next_movepoint->nodes[index];
    }
}

void follow_movepoints::setup()
{
    owner->get_parameter("MPMassAccelAdjust", &mass_accel_adjust, 1.0f);
    owner->get_parameter("MPBankBlendK", &bank_blend_k, 5.0f);
    owner->get_parameter("MPOrientationBlendSpeed", &orientation_blend_k, 5.0f);
    owner->get_parameter("MPVelocityBlendSpeed", &velocity_blend_k, 1000.0f);
    owner->get_parameter("MPSpeedForce", &speed_force, 0.0f);
    owner->get_parameter("MPBankForce", &bank_force, 0.0f);
    owner->get_parameter("MPArriveThreshold", &arrive_threshold, 0.5f);
    owner->get_parameter("MPAngleBeforeMove", &angle_change, 0.0f);
    owner->get_parameter("MPBeginTurnDistance", &begin_turn_distance, 5.0f);
    owner->get_parameter("MPStopDistance", &stop_distance_start, 10.0f);
    owner->get_parameter("MPOrientToPath", &orient3d, true);
    owner->get_parameter("MPPivotDistance", &pivot_distance, 2.0f);
    angle_change = DEG2RAD(angle_change);
    orient = true;
    reset();
}

xQuat follow_movepoints::calc_orientation(const xVec3& current, const xVec3& next, F32 force)
{
    xVec3 direction = next - current;
    direction.safe_normalize(g_O3);
    return calc_orientation(direction, force);
}

xQuat follow_movepoints::calc_orientation(const xVec3& direction, F32 force)
{
    xMat3x3 mat;

    if (orient) {
        mat.at = direction;
    } else {
        mat.at = owner->get_aim_dir();
    }

    if (!orient3d) {
        mat.at.y = 0.0f;
        mat.at.safe_normalize(owner->frame->mat.at);
    }

    if (speed < 0.1f) {
        mat.at = owner->frame->mat.at;
        mat.at.y = 0.0f;
        mat.at.safe_normalize(owner->frame->mat.at);
    }

    mat.up.assign(0.0f, 1.0f, 0.0f);
    mat.up -= mat.at * mat.at.dot(mat.up);
    mat.up.safe_normalize(g_Z3);

    if (time <= 0.0f && force > 0.0f) {
        F32 len = velocity.length();
        if (speed > len - mass_accel_adjust) {
            if (speed > len) {
                mat.up += direction * speed * force;
            } else {
                mat.up += direction * len * force;
            }
        } else {
            mat.up -= direction * (speed - mass_accel_adjust) * force;
        }

        mat.up.safe_normalize(g_Z3);
        mat.at -= mat.up * mat.up.dot(mat.at);
        mat.at.safe_normalize(g_Y3);
    }

    mat.right = mat.up.cross(mat.at);

    xQuat q;
    xQuatFromMat(&q, &mat);
    return q;
}

void follow_movepoints::get_orientation(xMat3x3* mat, F32 distance)
{
    xQuat orient;

    if (begin_turn_distance > 0.0f && distance < begin_turn_distance && next_movepoint) {
        xQuat orient1 = calc_orientation(owner->frame->mat.pos, *movepoint->pos, speed_force);
        xQuat orient2;

        if (movepoint->delay <= 0.0f && movepoint->asset->numPoints != 0) {
            orient2 = calc_orientation(*movepoint->pos, *next_movepoint->pos, speed_force);
        } else {
            orient2 = calc_orientation(*movepoint->pos, *next_movepoint->pos, 0.0f);
        }

        xQuatSlerp(&orient, &orient2, &orient1, distance / begin_turn_distance);
    } else {
        orient = calc_orientation(owner->frame->mat.pos, *movepoint->pos, speed_force);
    }

    xQuatToMat(&orient, mat);
}

void follow_movepoints::set_speed(F32 new_speed)
{
    if (speed == 0.0f) {
        velocity = g_O3;
    }

    speed = new_speed;
}

void follow_movepoints::set_start_movepoint()
{
    movepoint = owner->movepoint;
}

void follow_movepoints::reset()
{
    orient = true;
    bank_quat = g_IQ;
    set_start_movepoint();

    if (!movepoint) {
        owner->remove_behavior(this);
        return;
    }

    velocity_v = 0.0f;
    orientation_v = 0.0f;
    time = 0.0f;
    bank = 0.0f;
    bank_v = 0.0f;

    owner->frame->mat.pos = *owner->movepoint->pos;
    position = owner->frame->mat.pos;
    (xVec3&)owner->model->Mat->pos = *owner->movepoint->pos;

    if (movepoint && movepoint->asset->numPoints != 0) {
        S32 index = movepoint->asset->numPoints * xurand();
        next_movepoint = movepoint->nodes[index];
    } else {
        next_movepoint = NULL;
    }

    velocity = g_O3;
    owner->get_parameter("MPSpeed", &speed, 0.0f);
}

void follow_movepoints::update(F32 dt)
{
    time -= dt;

    if (!movepoint) {
        return;
    }

    xVec3 direction = *movepoint->pos - owner->frame->mat.pos;
    F32 distance = direction.length();

    if (distance < arrive_threshold) {
        get_next_movepoint();
        if (movepoint) {
            update(dt);
        }
        return;
    }

    xMat3x3 target_orientation_mat;
    get_orientation(&target_orientation_mat, distance);

    xQuat target_orientation;
    xQuatFromMat(&target_orientation, &target_orientation_mat);

    xQuat orientation;
    xQuatFromMat(&orientation, &owner->frame->mat);
    xQuatConj(&bank_quat, &bank_quat);
    xQuatMul(&orientation, &orientation, &bank_quat);
    xCam::spring_interp(orientation, orientation_v, orientation, target_orientation, dt, orientation_blend_k);
    xQuatToMat(&orientation, &owner->frame->mat);

    xVec3 diff = target_orientation_mat.at - owner->frame->mat.at;
    diff.y = 0.0f;

    F32 target_bank = bank_force * diff.length() * velocity.length();
    if (diff.dot(owner->frame->mat.right) > 0.0f) {
        target_bank = -target_bank;
    }

    xCam::spring_interp(bank, bank_v, bank, target_bank, dt, bank_blend_k);

    xMat3x3 bank_mat;
    xMat3x3Rot(&bank_mat, &owner->frame->mat.at, bank);
    offset = (g_Y3 - bank_mat.up) * pivot_distance;
    xMat3x3Mul(&owner->frame->mat, &owner->frame->mat, &bank_mat);
    xQuatFromMat(&bank_quat, &bank_mat);

    F32 use_speed;
    if (time > 0.0f) {
        use_speed = 0.0f;
    } else if (angle_change == 0.0f) {
        use_speed = speed;
    } else {
        F32 dot = xQuatDot(&orientation, &target_orientation);
        F32 angle = MAX(0.0f, xacos(dot) - 0.04f);
        use_speed = speed * CLAMP((angle_change - angle) / angle_change, 0.0f, 1.0f);
    }

    if (distance < stop_distance_start && (movepoint->delay > 0.0f || stop)) {
        use_speed *= distance / stop_distance_start;
    }

    direction /= distance;
    xVec3 target_velocity = direction * use_speed;
    xCam::spring_interp(velocity, velocity_v, velocity, target_velocity, dt, velocity_blend_k);
    position += velocity * dt;
    owner->frame->mat.pos = position + offset;
}

bool follow_movepoints::runnable(F32 dt)
{
    return movepoint && (!owner->get_combat() || owner->get_combat()->currentHitPoints > 0);
}

bool follow_movepoints::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                     U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventSetSpeed:
        set_speed(toParam[0]);
        break;
    }

    return false;
}

class approach : public behavior_implementation<common>
{
public:
    // UNUSED: needed to match (speculative code)
    virtual const char* getName() { return "approach"; }
    virtual void setup(); // UNUSED

    xVec3* target;
    xVec3 heading;
    xMovePoint* movepoint;
    xMovePoint* next_movepoint;
    xSpline3* spline;
    enum
    {
        FORWARD,
        BACKWARD
    } direction;
    F32 u;
    F32 speed;
};

// UNUSED: needed to match (speculative code)
void approach::setup()
{
    owner->get_parameter("ApproachParamaterSpeed", &speed, 1.0f);
}

}
