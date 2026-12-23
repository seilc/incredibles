#include "xCommon.h"
#include "zIncrediBallPlayer.h"

#include "xCollideSweptSphere.h"
#include "xDecal.h"
#include "xEvent.h"
#include "xJSP.h"
#include "xMath.h"
#include "xOneLinerManager.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xSurface.h"
#include "xTRC.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zCam.h"
#include "zCombat.h"
#include "zCombatSystem.h"
#include "zDashPlayer.h"
#include "zHashes.h"
#include "zHudIncredimeter.h"
#include "zIncrediBallEffect.h"
#include "zMain.h"
#include "zNPCCommon.h"
#include "zNPCMeleeShielded.h"
#include "zNPCNavigation.h"
#include "zParticleFXCommon.h"
#include "zPickup.h"
#include "zRenderState.h"
#include "zSplash.h"
#include "zSurface.h"
#include "zUIIncredibles.h"

#include <stdio.h>

namespace zIncrediBall
{
    struct player::StepFX::zDecalEmitterWithID
    {
        U32 textureID;
        xDecal::emit_context ec;

        void Set(const zFootstepsData& foot);
    };

    class player::StepFX::zDecalEmitterList
    {
        static const U32 NUM_FOOTSTEP_EMITTERS = 3;

        zDecalEmitterWithID decal_emitters[NUM_FOOTSTEP_EMITTERS];
        U32 currentIndex;
        xResponseCurve curve;

    public:
        zDecalEmitterWithID* Get(const zFootstepsData& foot);
        void Init();
    };

    void incrediball_behavior::choose_strength(xAnimPlay*, xAnimState* state)
    {
        if (state->MultiFile) {
            U32 STRONG_ID = xStrHash("strong");
            U32 NORMAL_ID = xStrHash("normal");
            U32 WEAK_ID = xStrHash("weak");

            for (U32 i = 0; i < state->MultiFile->Count; i++) {
                switch (owner->get_strength_level()) {
                case STRONG:
                    if (state->MultiFile->Files[i].ID == STRONG_ID) {
                        state->Data = state->MultiFile->Files[i].File;
                    }
                    break;
                case NORMAL:
                    if (state->MultiFile->Files[i].ID == NORMAL_ID) {
                        state->Data = state->MultiFile->Files[i].File;
                    }
                    break;
                case WEAK:
                    if (state->MultiFile->Files[i].ID == WEAK_ID) {
                        state->Data = state->MultiFile->Files[i].File;
                    }
                    break;
                }
            }
        }
    }

    void incrediball_behavior::set_state(const char* new_state, F32 blend, xModelInstance* model)
    {
        behavior::set_state(new_state, blend, model);
        behavior::set_state(new_state, blend, owner->da_ball_model);
    }

    void incrediball_behavior::set_state(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
    {
        behavior::set_state(new_state, blend, dest_time, model);
        behavior::set_state(new_state, blend, dest_time, owner->da_ball_model);
    }

    void idle::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "ID_L_Stand", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
#else
        xAnimTableNewState(table, "ID_L_Stand0", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "ID_L_Stand1", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
#endif
        xAnimTableNewStateMany(table, "ID_T_Extra01", 4, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                               NULL, anchoose_strength);
    }

    void idle::add_transitions(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewTransition(table, "ID_T_Extra#", "ID_L_Stand", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.2f);
#else
        xAnimTableNewTransition(table, "ID_T_Extra#", "ID_L_Stand0", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.2f);
        xAnimTableNewTransition(table, "ID_L_Stand0", "ID_L_Stand1", anstrength_change, NULL, 0, 0, 0.0f, 0.0f, 0, 0,
                                0.2f);
        xAnimTableNewTransition(table, "ID_L_Stand1", "ID_L_Stand0", anstrength_change, NULL, 0, 0, 0.0f, 0.0f, 0, 0,
                                0.2f);
#endif
    }

    bool idle::runnable(F32)
    {
        return true;
    }

#if !IN_JUL19
    U32 idle::strength_change(xAnimTransition*, xAnimSingle*)
    {
        return owner->get_last_strength_level() != owner->get_strength_level();
    }
#endif

    void idle::update(F32 dt)
    {
        time -= dt;

        if (time < 0.0f) {
            char temp[1000];
            S32 index = (S32)(4.0f * xurand()) + 1;
            sprintf(temp, "ID_T_Extra0%d", index);
            set_state(temp, 0.15f, NULL);
            time = 15.0f * xurand() + 10.0f;
        }
    }

    void idle::enter_state(const behavior_implementation<player>*)
    {
#if IN_JUL19
        set_state("ID_L_Stand", 0.2f, NULL);
#else
        set_state("ID_L_Stand0", 0.2f, NULL);
#endif
        time = 15.0f * xurand() + 10.0f;
    }

    U32 movement::running(xAnimTransition*, xAnimSingle*)
    {
        return owner->get_speed() >= 10.0f;
    }

    U32 movement::walking(xAnimTransition*, xAnimSingle*)
    {
        return owner->get_speed() < 10.0f;
    }

    void movement::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "MV_L_Run", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "MV_L_Walk", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
#else
        xAnimTableNewState(table, "MV_L_Run0", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "MV_L_Run1", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "MV_L_Walk0", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "MV_L_Walk1", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
#endif
    }

    void movement::add_transitions(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewTransition(table, "MV_L_Run", "MV_L_Walk", anwalking, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "MV_L_Walk", "MV_L_Run", anrunning, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.2f);
#else
        xAnimTableNewTransition(table, "MV_L_Run*", "MV_L_Walk0", anwalking, anchange_anim, 0, 0, 0.0f, 0.0f, 0, 0,
                                0.1f);
        xAnimTableNewTransition(table, "MV_L_Run0", "MV_L_Run1", anstrength_change, anchange_anim, 0, 0, 0.0f, 0.0f,
                                0, 0, 0.1f);
        xAnimTableNewTransition(table, "MV_L_Run1", "MV_L_Run0", anstrength_change, anchange_anim, 0, 0, 0.0f, 0.0f,
                                0, 0, 0.1f);
        xAnimTableNewTransition(table, "MV_L_Walk*", "MV_L_Run0", anrunning, anchange_anim, 0, 0, 0.0f, 0.0f, 0, 0,
                                0.2f);
        xAnimTableNewTransition(table, "MV_L_Walk0", "MV_L_Walk1", anstrength_change, anchange_anim, 0, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "MV_L_Walk1", "MV_L_Walk0", anstrength_change, anchange_anim, 0, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
#endif
    }

    U32 movement::change_anim(xAnimTransition*, xAnimSingle*)
    {
        owner->da_ball_model->Anim->Single->BilinearLerp[0] = dash_lean;
        owner->model->Anim->Single->BilinearLerp[0] = violet_lean;
        return 0;
    }

#if !IN_JUL19
    U32 movement::strength_change(xAnimTransition*, xAnimSingle*)
    {
        return owner->get_last_strength_level() != owner->get_strength_level();
    }
#endif

    bool movement::runnable(F32)
    {
#if IN_JUL19
        return owner->get_speed() > 0.25f;
#else
        return owner->get_speed() > 0.35f;
#endif
    }

    void movement::enter_state(const behavior_implementation<player>*)
    {
        if (owner->get_speed() > 10.0f) {
#if IN_JUL19
            set_state("MV_L_Run", 0.2f, NULL);
#else
            set_state("MV_L_Run0", 0.2f, NULL);
#endif
        } else {
#if IN_JUL19
            set_state("MV_L_Walk", 0.2f, NULL);
#else
            set_state("MV_L_Walk0", 0.2f, NULL);
#endif
        }

        frozen_lean_time = 0.0f;
        dash_lean = 1.0f;
        violet_lean = 1.0f;
        owner->da_ball_model->Anim->Single->BilinearLerp[0] = dash_lean;
        owner->model->Anim->Single->BilinearLerp[0] = violet_lean;
    }

    F32 movement::get_desired_lean()
    {
        F32 angle = owner->get_difference_angle();
        F32 abs_angle = xabs(angle);
        F32 lean;

        if (abs_angle < 0.05f) {
            lean = 0.0f;
        } else if (abs_angle > 0.4f) {
            lean = 1.0f;
        } else {
            lean = 2.857143f * (abs_angle - 0.05f);
        }

        if (angle > 0.0f) {
            lean = -lean;
        }

        lean += 1.0f;
        return lean;
    }

    void movement::update(F32 dt)
    {
        if (violet_lean > 1.0f && owner->get_strength_level() != STRONG) {
            violet_lean = 1.0f + (violet_lean - 1.0f) / 2.0f;
        }

        F32 desired_lean = get_desired_lean();
        F32 dash_diffLerp = desired_lean - dash_lean;
        F32 violet_diffLerp = desired_lean - violet_lean;
        dash_lean += dt * (25.0f * dash_diffLerp);
        violet_lean += dt * (7.0f * violet_diffLerp);

        if (violet_lean > 1.0f && owner->get_strength_level() != STRONG) {
            violet_lean = 1.0f + (violet_lean - 1.0f) * 2.0f;
        }

        owner->da_ball_model->Anim->Single->BilinearLerp[0] = dash_lean;
        owner->model->Anim->Single->BilinearLerp[0] = violet_lean;
    }

    void catch_air::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CA_L_Fall", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "CA_L_Run", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "CA_L_Lift", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
    }

    void catch_air::enter_state(const behavior_implementation<player>*)
    {
        if (y_speed > 20.0f) {
            set_state("CA_L_Lift", 0.15f, NULL);
        } else if (xabs(y_speed) > 14.5f) {
            set_state("CA_L_Fall", 0.15f, NULL);
        } else {
            set_state("CA_L_Run", 0.15f, NULL);
        }

        velocity = owner->velocity.y;
        velocity_blend_v = 0.0f;
        blend = 0.0f;
        bounce_blend_v = 0.0f;
        time = 0.1f;
    }

    U32 catch_air::fall(xAnimTransition*, xAnimSingle*)
    {
        return xabs(y_speed) > 14.5f;
    }

    void catch_air::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "CA*", "CA_L_Fall", anfall, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.2f);
    }

    bool catch_air::runnable(F32 dt)
    {
        y_speed = owner->get_velocity().dot(owner->GetFloorNormal());

        if (time < 0.0f) {
            return !owner->Get_floor_collision() && xabs(y_speed) > 5.0f;
        }

        if (owner->Get_floor_collision()) {
            if (in_state("CA_L_Fall", 0.0f, NULL) && y_speed <= 14.5f) {
                set_state("CA_L_Run", 0.15f, NULL);
            }

            if ((in_state("CA_L_Fall", 0.0f, NULL) || in_state("CA_L_Run", 0.0f, NULL)) && y_speed <= 5.0f) {
                time = -1.0f;
                return false;
            }

            time -= dt;
        } else {
            time = 0.1f;
        }

        return true;
    }

    void catch_air::setup()
    {
        time = -1.0f;
    }

    void catch_air::update(F32 dt)
    {
        xCam::spring_interp(velocity, velocity_blend_v, velocity, owner->velocity.y, dt, 30.0f);

        F32 target_blend = CLAMP(0.05f * (owner->velocity.y - velocity), 0.0f, 1.0f);

        if (target_blend > blend) {
            xCam::spring_interp(blend, bounce_blend_v, blend, target_blend, dt, 50.0f);
        } else {
            xCam::spring_interp(blend, bounce_blend_v, blend, target_blend, dt, 10.0f);
        }

        owner->da_ball_model->Anim->Single->BilinearLerp[0] = blend;
        owner->model->Anim->Single->BilinearLerp[0] = blend;
    }

    void input::update(F32 dt)
    {
        xVec3 velocity = owner->get_velocity();
        F32 mag;

#if IN_JUL19
        if (!globals.player.ControlOff) {
#else
        if (!globals.player.ControlOff && !owner->IsDead()) {
#endif
            owner->set_desired_direction(get_control(mag, dt));
        } else {
            owner->set_desired_direction(owner->frame->mat.at);
            mag = 0.0f;
        }

        calculate_velocity(owner->get_desired_direction(), velocity, mag, dt);
        set_rotation_delta(velocity, dt);
        owner->set_velocity(velocity);
        set_new_orientation(dt);
    }

    void input::set_new_orientation(F32 dt)
    {
        F32 angle = xacos(owner->GetFloorNormal().dot(owner->frame->mat.up));

        xQuat old_rot;
        xQuatFromMat(&old_rot, &owner->frame->mat);

        owner->frame->mat.up = owner->GetFloorNormal();
        owner->frame->mat.at -= owner->frame->mat.up * owner->frame->mat.up.dot(owner->frame->mat.at);
        owner->frame->mat.at.normalize();
        owner->frame->mat.right = owner->frame->mat.up.cross(owner->frame->mat.at);

        xQuat new_rot;
        xQuatFromMat(&new_rot, &owner->frame->mat);

        F32 t;
        if (angle == 0.0f) {
            t = 0.0f;
        } else {
            t = CLAMP(10.0f * dt / angle, 0.0f, 1.0f);
        }

        xQuatSlerp(&old_rot, &old_rot, &new_rot, t);
        xQuatToMat(&old_rot, &owner->frame->mat);
    }

    void input::set_rotation_delta(xVec3 velocity, F32 dt)
    {
        if (!(owner->get_speed() < 0.25f)) {
            velocity -= owner->frame->mat.up * owner->frame->mat.up.dot(velocity);
            velocity.safe_normalize(owner->frame->mat.at);

            F32 angle = xacos(velocity.dot(owner->frame->mat.at));

            if (velocity.dot(owner->frame->mat.right) < 0.0f) {
                angle = -angle;
            }

            owner->set_difference_angle(angle);
            owner->frame->mode |= 0x40;

            xQuat rot;
            xQuatFromMat(&rot, (xMat3x3*)owner->model->Mat);

            xQuat delta;
            xQuatFromAxisAngle(&delta, (xVec3*)&owner->model->Mat->up, dt * (5.0f * -angle));
            xQuatMul(&rot, &rot, &delta);
            xQuatToMat(&rot, &owner->frame->mat);
        }
    }

    void input::calculate_velocity(const xVec3& desired_direction, xVec3& velocity, F32 mag, F32 dt)
    {
        mag *= MAX(0.0f, owner->frame->mat.up.y);

        xVec3 up = { 0.0f, 1.0f, 0.0f };
        F32 adjust; // FAKEMATCH: declaration order

        if ((!owner->IsFloorColliding() || owner->GetFloorCollideDistance() > 0.01f) && !globals.player.bCheatMode) {
            velocity -= up * dt * 24.0f;
        } else {
            F32 len = velocity.length();
            velocity -= owner->GetFloorNormal() * MIN(0.0f, owner->GetFloorNormal().dot(velocity));
            velocity.safe_normalize(g_O3);
            velocity *= len;
        }

        if (owner->IsFloorColliding()) {
            F32 speed = velocity.length();
#if IN_JUL19
            if (speed > 0.001f) {
                velocity -= velocity * (4.0f * dt) / speed;

                xVec3 gravity_force = { 0.0f, -4.0f, 0.0f };
#else
            F32 reduce = 4.0f * dt;

            if (speed < reduce || xfeq0(speed)) {
                speed = 0.0f;
                velocity = g_O3;
            } else {
                velocity -= velocity * reduce / speed;
                speed -= reduce;
            }

            if (speed > 0.1f || owner->GetFloorNormal().y < 0.9f) {
                xVec3 gravity_force = { 0.0f, -4.5f, 0.0f };
#endif
                F32 d = owner->GetFloorNormal().dot(gravity_force);
                xVec3 c = gravity_force - owner->GetFloorNormal() * d;
#if IN_JUL19
                velocity += c * 4.0f * dt;
#else
                velocity += c * 4.5f * dt;
#endif
            }
        }

        if (velocity.length() > 20.0f) {
            owner->set_velocity(velocity);
            return;
        }

        xVec3 old_velocity = velocity;
        adjust = 1.0f;

        if (owner->get_speed() > 5.0f && owner->frame->mat.at.dot(desired_direction) > 0.0f) {
            adjust = 0.8f * xpow(1.0f - (owner->get_speed() - 5.0f) / 15.0f, 4.0f) + 0.2f;
        }

        F32 adjusted_impulse = adjust * (dt * (40.0f * mag));
        adjust += 0.03f * owner->get_speed();
        F32 adjusted_turn = adjust * (mag * (40.0f * dt));

        F32 at_dot = desired_direction.dot(owner->frame->mat.at);
        F32 right_dot = desired_direction.dot(owner->frame->mat.right);

#if !IN_JUL19
        if (owner->get_speed() < 4.0f) {
            if (owner->frame->mat.right.y > 0.7f) {
                if (right_dot * adjusted_turn > 0.0f) {
                    adjusted_turn = MIN(adjusted_turn, 0.0f);
                }
            } else if (owner->frame->mat.right.y < -0.7f) {
                if (right_dot * adjusted_turn < 0.0f) {
                    adjusted_turn = MIN(adjusted_turn, 0.0f);
                }
            }

            if (owner->frame->mat.at.y > 0.7f) {
                if (at_dot * adjusted_impulse > 0.0f) {
                    adjusted_impulse = MIN(adjusted_impulse, 0.0f);
                }
            } else if (owner->frame->mat.at.y < -0.7f) {
                if (at_dot * adjusted_impulse < 0.0f) {
                    adjusted_impulse = MIN(adjusted_impulse, 0.0f);
                }
            }
        }
#endif

        velocity +=
            owner->frame->mat.right * right_dot * adjusted_turn + owner->frame->mat.at * at_dot * adjusted_impulse;

        if (velocity.length() > 20.0f) {
            velocity.normalize();
            velocity *= 20.0f;
        }

        if (!owner->IsFloorColliding()) {
            xVec3 vel_diff = velocity - old_velocity;
            velocity = old_velocity + vel_diff * 0.3f;
        }
    }

    xVec3 input::get_control(F32& mag, F32)
    {
        F32 x = -globals.pad0->analog1.x, y = -globals.pad0->analog1.y;

#if IN_JUL19
        if (gTrcPad[0].state != TRC_PadInserted || globals.player.ControlOff || (globals.pad0->on & k_XPAD_R2)) {
#else
        if (gTrcPad[0].state != TRC_PadInserted || globals.player.ControlOff) {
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

        mag = xsqrt(x * x + y * y);
        mag /= globals.player.g.AnalogMax;

        if (mag < 0.0f) {
            mag = 0.0f;
        }

        if (mag > 1.0f) {
            mag = 1.0f;
        }

        xQuat rot;
        xQuatFromAxisAngle(&rot, &globals.cam->mat.up, -angle);

        xMat3x3 rot_mat;
        xQuatToMat(&rot, &rot_mat);

        xVec3 desired_direction = globals.cam->mat.at;
        xMat3x3RMulVec(&desired_direction, &rot_mat, &desired_direction);

        xMat3x3 mat;
        mat.up = owner->GetFloorNormal();
        mat.right.assign(1.0f, 0.0f, 0.0f);

        F32 COS_ANGLE_45 = icos(M_PI_4);

        if (xabs(mat.up.dot(globals.cam->mat.right)) > COS_ANGLE_45) {
            if (mat.up.dot(globals.cam->mat.right) > 0.0f) {
                mat.right.assign(0.0f, -1.0f, 0.0f);
            } else {
                mat.right.assign(0.0f, 1.0f, 0.0f);
            }
        }

        mat.right -= mat.up * mat.up.dot(mat.right);

        if (xVec3NormalizeSafe(mat.right) == 0.0f) {
            if (mat.up.x > 0.8f || mat.up.x < -0.8f) {
                mat.right.cross_ypos(mat.up);
            } else {
                mat.right.cross_xpos(mat.up);
            }

            xVec3NormalizeSafe(mat.right);
            mat.at.cross(mat.up, mat.right);
        }

        mat.at = mat.right.cross(mat.up);
        xMat3x3RMulVec(&desired_direction, &mat, &desired_direction);
        return desired_direction;
    }

    U32 hit::time_done(xAnimTransition*, xAnimSingle*)
    {
        return time < 0.0f;
    }

    void hit::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "HT_L_Light", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "HT_L_LightLeft", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "HT_L_LightRight", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "HT_T_Medium", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "HT_T_MediumRight", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "HT_T_MediumLeft", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
        xAnimTableNewState(table, "HT_T_MediumCycle01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, anchoose_strength);
        xAnimTableNewState(table, "HT_T_MediumCycle02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, anchoose_strength);
        xAnimTableNewState(table, "HT_T_MediumRecover", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, anchoose_strength);
    }

    void hit::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "HT_T_Medium*", "HT_T_MediumCycle01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 0, 0, 0.0f);
        xAnimTableNewTransition(table, "HT_T_MediumCycle#", "HT_T_MediumRecover", antime_done, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "HT_T_MediumCycle01", "HT_T_MediumCycle02", NULL, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.0f);
        xAnimTableNewTransition(table, "HT_T_MediumCycle02", "HT_T_MediumCycle01", NULL, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.0f);
    }

    void hit::enter_state(const behavior_implementation<player>*)
    {
        if (xabs(hit_direction.dot(owner->frame->mat.at)) > icos(M_PI_4)) {
            if (hit_type == LIGHT) {
                set_state("HT_L_Light", 0.15f, NULL);
            } else {
                set_state("HT_T_Medium", 0.15f, NULL);
            }
        } else if (hit_direction.dot(owner->frame->mat.right) > 0.0f) {
            if (hit_type == LIGHT) {
                set_state("HT_L_LightRight", 0.15f, NULL);
            } else {
                set_state("HT_T_MediumRight", 0.15f, NULL);
            }
        } else {
            if (hit_type == LIGHT) {
                set_state("HT_L_LightLeft", 0.15f, NULL);
            } else {
                set_state("HT_T_MediumLeft", 0.15f, NULL);
            }
        }
    }

    bool hit::runnable(F32 dt)
    {
        if (last_runnable && owner->get_current_behavior() != this) {
            time = -1.0f;
        }

        last_runnable = time > 0.0f || in_state("HT_T_MediumRecover", dt, NULL) ||
                        in_state("HT_T_MediumCycle01", 0.0f, NULL) || in_state("HT_T_MediumCycle02", 0.0f, NULL) ||
                        in_state("HT_T_Medium", 0.0f, NULL) || in_state("HT_T_MediumLeft", 0.0f, NULL) ||
                        in_state("HT_T_MediumRight", 0.0f, NULL);
        return last_runnable;
    }

    void hit::update(F32 dt)
    {
        time -= dt;
    }

    void hit::reset()
    {
        time = 0.0f;
    }

    void hit::setup()
    {
        time = 0.0f;
    }

    bool hit::system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                           U32 to_param_widget_id)
    {
        switch (to_event) {
        case eEventBounce:
            xVec3 direction = { to_param[0], to_param[1], to_param[2] };

            if (direction.length() > 20.0f) {
                time = 1.0f;
                hit_direction = direction;
                hit_type = MEDIUM;
            } else if (direction.length() > 5.0f) {
                time = 0.5f;
                hit_direction = direction;
                hit_type = LIGHT;
            }
            break;
        }

        return behavior::system_event(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    }

    bool hit::damage(zCombatDamageInfo& damageInfo)
    {
        xVec3 velocity = owner->get_velocity();
        F32 knockback_mag = damageInfo.knockback.length();

        hit_direction = damageInfo.knockback / knockback_mag;

        F32 velocity_knockback_dir = velocity.dot(damageInfo.knockback) / knockback_mag;
        velocity -= hit_direction * velocity_knockback_dir;
#if IN_JUL19
        velocity += damageInfo.knockback * (MAX(knockback_mag, velocity_knockback_dir) / knockback_mag);
#else
        velocity += damageInfo.knockback * (MAX(0.5f * knockback_mag, velocity_knockback_dir) / knockback_mag);
#endif
        owner->set_velocity(velocity);

        time = 0.5f;

#if !IN_JUL19
        xVec3 impact = owner->frame->mat.pos;
        impact -= hit_direction;
        zIncrediBallImpact(impact, 0.15f, -0.8f, false);
#endif
        return false;
    }

    void brake::setup()
    {
        last_speed = owner->get_velocity().length();
        last_velocity = owner->get_velocity();
    }

    void brake::reset()
    {
        last_speed = owner->get_velocity().length();
        last_velocity = owner->get_velocity();
    }

    bool brake::runnable(F32 dt)
    {
        F32 diff = last_speed - owner->get_speed();
        last_speed = owner->get_speed();

        if (!(diff > 0.7f)) {
            brake_time = 0.0f;
        } else {
            brake_time += dt;
        }

        return brake_time > 0.1f;
    }

    void brake::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "BK_L_Slow", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
    }

    void brake::enter_state(const behavior_implementation<player>*)
    {
        set_state("BK_L_Slow", 0.15f, NULL);
    }

    void ball::init()
    {
        U32 ball_model_id = xStrHash("incrediball_ball");
        U32 size;
        xModelInstance* old_model = owner->model;

        xEntLoadModel(owner, (RpAtomic*)xSTFindAsset(ball_model_id, &size));
        model = owner->model;
        owner->model = old_model;
        xModelEval(model);

        xEnvAsset* easset = globals.sceneCur->zen->easset;

        if (easset->bspLightKit) {
            globals.sceneCur->env->lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit);
        }

        if (easset->objectLightKit) {
            xLightKit* objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
            xModelSetLightKit(model, objLightKit);
        }

#if !IN_JUL19
        owner->entShadow->shadowModel = model->Data;
        owner->entShadow->radius[0] = 5.0f * owner->bound.sph.r;
        owner->entShadow->radius[1] = 5.0f * owner->bound.sph.r;
#endif
    }

    void ball::setup()
    {
        blinking = false;
        blink_time = 0.0f;
#if !IN_JUL19
        roll_soundgroup_id = 0;
        roll_sound = XSNDMGR_INVALID_SND_HANDLE;
#endif
    }

    void ball::reset()
    {
        effect_mat = g_I3;
        setup();
    }

    void ball::update_blink(F32 dt)
    {
        if (owner->get_strength_level() != WEAK) {
            blink_time = 0.0f;
            blinking = false;
        } else {
            blink_time -= dt;

            if (blink_time < 0.0f) {
                blinking = !blinking;

                if (blinking) {
                    blink_time = 0.01f * xurand();
                } else {
                    blink_time = 0.5f * xurand();
                }
            }
        }
    }

    void ball::render()
    {
        if (!blinking && !(owner->get_health() < 1.0f)) {
            zCombat* combat = owner->GetCombat();

            if (combat) {
                model->Alpha = 0.7f * ((F32)combat->currentHitPoints / combat->maximumHitPoints) + 0.3f;
            }

            *(xVec3*)&model->Mat->pos = *(xVec3*)&owner->model->Mat->pos;
#if IN_JUL19
            model->Pipe.AlphaDiscard = 0;
            xModelRender(model);
#endif
        }
    }

    void ball::update(F32 dt)
    {
        update_blink(dt);
        xModelEval(model);

#if !IN_JUL19
        if (owner->get_speed() < 1.0f) {
            xSndMgrStop(roll_sound);
            roll_sound = XSNDMGR_INVALID_SND_HANDLE;
            roll_soundgroup_id = 0;
        } else {
            zSurfaceProps* prop = (zSurfaceProps*)owner->GetFloorSurface()->moprops;

            if (prop && prop->asset) {
                U32 desired_roll_soundgroup_id = prop->asset->on_surface.sound;

                if (roll_soundgroup_id != desired_roll_soundgroup_id) {
                    roll_soundgroup_id = desired_roll_soundgroup_id;
                    xSndMgrStop(roll_sound);

                    xSndGroupHandle roll_soundgroup = xSndMgrGetSoundGroup(xStrHashCat(roll_soundgroup_id, "LOOP"));
                    roll_sound = xSndMgrPlay(roll_soundgroup, 0, NULL);
                }
            }
        }
#endif

        xVec3 dpos = owner->get_velocity() * dt;
        F32 angle_change = dpos.length() / 1.015f;

        dpos.safe_normalize(owner->GetFloorNormal());

        if (std::fabsf(owner->GetFloorNormal().dot(dpos)) > 0.9995f) {
            return;
        }

        xVec3 right = owner->GetFloorNormal().cross(dpos);
        right.right_normalize();

        xMat3x3 temp;
        xMat3x3Rot(&temp, &right, 0.2f * angle_change);
        xMat3x3Mul(&effect_mat, &effect_mat, &temp);
        xMat3x3Normalize(&effect_mat, &effect_mat);
        stats::add("Rotations", 0.2f * angle_change / (2.0f * M_PI));

        xQuat q;
        xQuatFromAxisAngle(&q, &right, -angle_change);

        xQuat original_rotation;
        xQuatFromMat(&original_rotation, (xMat3x3*)model->Mat);
        xQuatMul(&q, &original_rotation, &q);
        xQuatToMat(&q, (xMat3x3*)model->Mat);
    }

#if !IN_JUL19
    void ball::exit()
    {
        xModelInstanceFree(model);
    }
#endif

    void physics::update(F32)
    {
        on_floor = owner->IsFloorColliding();
        old_velocity = owner->get_velocity();
    }

    void physics::setup()
    {
        owner->GetParameter("BallMass", &BALL_MASS, 10.0f);
        owner->GetParameter("DamageForceForward", &DAMAGE_FORCE_FORWARD, 30.0f);
        owner->GetParameter("DamageForceUp", &DAMAGE_FORCE_UP, 30.0f);
    }

    void physics::register_collision(const SphereCollisionResults& scene_collide)
    {
        xSurface* surface =
            !scene_collide.mptr ? zSurfaceGetSurface(scene_collide.oid) : scene_collide.mptr->Surf;

        if (surface && surface->moprops) {
            zSurfaceProps* prop = (zSurfaceProps*)surface->moprops;

            if (prop && prop->asset && prop->asset->damage_amount > 0) {
#if IN_JUL19
                zCombatDamageInfo info((xBase*)scene_collide.optr, prop->asset->damage_amount, zHS_GENERAL,
                                       zHT_GENERAL, scene_collide.normal * 10.0f, xVec3::m_Null, xVec3::m_Null);
#else
                zCombatDamageInfo info((xBase*)scene_collide.optr, prop->asset->damage_amount, zHS_MELEE_MID,
                                       zHT_GENERAL, scene_collide.normal * 10.0f, xVec3::m_Null, xVec3::m_Null);
#endif
                zCombatDamage(owner, info);
            }
        }

        xBase* target = (xBase*)scene_collide.optr;

        if (target && (target->baseFlags & k_XBASE_IS_ENTITY)) {
            xVec3 npc_velocity = xVec3::m_Null;

            if (target->baseType != eBaseTypeNPC || npc_launch(npc_velocity)) {
                zCombatDamageInfo info;
                info.from = owner;
                info.damage = 15;
                info.source = zHS_THROW;
                info.target = zHT_GENERAL;
                info.knockback = npc_velocity;
                zCombatDamage((xEnt*)scene_collide.optr, info);

                if (stats::get("Max Damage") < 15.0f) {
                    stats::set("Max Damage", 15.0f);
                }
            }
        }
    }

    bool physics::npc_launch(xVec3& velocity) const
    {
        F32 speed = old_velocity.length();

        if (speed < 10.0f) {
            return false;
        }

        xVec3 direction = old_velocity;

        if (!xfeq0(speed)) {
            direction.normalize();
        }

        F32 t = speed / 22.0f;
        velocity = direction * DAMAGE_FORCE_FORWARD * MIN(1.0f, 0.5f * t + 0.5f);
        velocity.y += DAMAGE_FORCE_UP * MIN(1.0f, 0.5f * (speed / 22.0f) + 0.5f);
        return true;
    }

    bool physics::collision_response(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                     xVec3& response_dpos, bool collide_on)
    {
        if (!collide_on) {
            return false;
        }

        xVec3 velocity = owner->get_velocity();
        bool bounce = false;

        if (!on_floor || xacos(current_dir.dot(scene_collide.normal)) > 3.0f * M_PI / 4.0f) {
            if (scene_collide.optr && ((xBase*)scene_collide.optr)->baseType == eBaseTypeNPC) {
                xVec3 npc_velocity;

                if (npc_launch(npc_velocity)) {
                    F32 result_velocity =
                        MAX(0.0f, (BALL_MASS * velocity.length() - 5.0f * npc_velocity.length()) / BALL_MASS);
                    velocity.safe_normalize(g_O3);
                    owner->set_velocity(velocity * result_velocity);
                    response_dpos = g_O3;
                    return true;
                }
            }

            F32 normal_speed = velocity.dot(scene_collide.normal);
            velocity -= scene_collide.normal * normal_speed * 2.0f;
            response_dpos -= scene_collide.normal * response_dpos.dot(scene_collide.normal) * 2.0f;

            if (on_floor) {
                bounce = true;
            }

            if (bounce == true || normal_speed < 0.0f) {
                F32 num_sparks = 2.0f * xabs(normal_speed);

                if (num_sparks > 75.0f) {
                    num_sparks = 75.0f;
                }

#if !IN_JUL19
                zParticleFXCommon_EmitEnergyPulse(num_sparks, scene_collide.contact, scene_collide.normal, 2.0f, 0.4f,
                                                  0.3f, 0.4f);

                xSurface* surface =
                    !scene_collide.mptr ? zSurfaceGetSurface(scene_collide.oid) : scene_collide.mptr->Surf;

                if (surface && surface->moprops) {
                    zSurfaceProps* prop = (zSurfaceProps*)surface->moprops;

                    if (prop && prop->asset) {
                        xSndMgrPlay(xSndMgrGetSoundGroup(xStrHashCat(prop->asset->on_surface.sound, "BOUNCE")), 0,
                                    NULL);
                    }
                }
#endif

                stats::add("Bounces", 1.0f);

                F32 t = velocity.y / 30.0f;
                F32 height = 15.0f * t * t;

                if (stats::get("Max Bounce Height") < height) {
                    stats::set("Max Bounce Height", height);
                }

#if IN_JUL19
                zParticleFXCommon_EmitEnergyPulse(num_sparks, scene_collide.contact, scene_collide.normal, 2.0f, 0.4f,
                                                  0.3f);
#else
                F32 impact_force = 0.05f * xabs(normal_speed);

                if (impact_force > 0.001f) {
                    if (impact_force > 0.5f) {
                        impact_force = 0.5f;
                    }

                    zIncrediBallImpact(scene_collide.contact, 0.3f, -impact_force, false);
                }
#endif
            }
        } else {
            F32 speed = velocity.length();
            F32 dpos_length = response_dpos.length();

            velocity -= scene_collide.normal * velocity.dot(scene_collide.normal);
            velocity.safe_normalize(g_O3);
            velocity *= speed;

            response_dpos -= scene_collide.normal * response_dpos.dot(scene_collide.normal);
            response_dpos.safe_normalize(g_O3);
            response_dpos *= dpos_length;
            return true;
        }

        F32 normal_speed = scene_collide.normal.dot(velocity);
        F32 result_velocity = 0.8f * normal_speed;
        result_velocity -= MIN(result_velocity, 3.0f);
        velocity += scene_collide.normal * (result_velocity - normal_speed);
        normal_speed = scene_collide.normal.dot(response_dpos);
        F32 result_dpos = 0.8f * normal_speed;
        response_dpos += scene_collide.normal * (result_dpos - normal_speed);
        owner->set_velocity(velocity);

        if (bounce) {
            xVec3 direction = scene_collide.normal * result_velocity;
            F32 param[3] = { direction.x, direction.y, direction.z };
            zEntEvent(owner, eEventBounce, param);
        }

        return true;
    }

    void damage_death::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "DD_T_DamageDeath", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
    }

    void damage_death::enter_state(const behavior*)
    {
        set_state("DD_T_DamageDeath", 0.15f, NULL);
    }

    bool damage_death::runnable(F32)
    {
#if IN_JUL19
        return owner->get_health() < 1.0f;
#else
        return owner->CanTakeDamage() && owner->get_health() < 1.0f;
#endif
    }

    void sink_death::setup()
    {
        sinking = false;
#if !IN_JUL19
        death_splash = zSplashFindType("Player Fall Splash");
#endif
    }

    void sink_death::reset()
    {
        sinking = false;
    }

    void sink_death::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SD_T_Sink", AnimState_EndStop, 0x200, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anchoose_strength);
    }

    void sink_death::enter_state(const behavior*)
    {
        set_state("SD_T_Sink", 0.15f, NULL);
#if !IN_JUL19
        owner->get_camera().freeze();
#endif
    }

    bool sink_death::collision_response(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                        xVec3& response_dpos, bool collide_on)
    {
        xSurface* surface =
            !scene_collide.mptr ? zSurfaceGetSurface(scene_collide.oid) : scene_collide.mptr->Surf;

        if (surface && surface->moprops) {
            zSurfaceProps* prop = (zSurfaceProps*)surface->moprops;

            if (prop && prop->asset && prop->asset->swimmable_surface) {
                sinking = true;

#if !IN_JUL19
                if (owner->CanTakeDamage()) {
                    zSplashEmit(death_splash, scene_collide.contact);
                    xSndMgrPlay(xSndMgrGetSoundGroup("INCREDIBALL_SPLASH_SGRP"), 0, NULL);
#endif
                    owner->kill();
                    return false;
#if !IN_JUL19
                }
#endif
            }
        }

        return true;
    }

    bool sink_death::runnable(F32)
    {
        return sinking;
    }

    bool incredimeter_hud::should_flash_static(void* context, zHud::TextureFlasher* pFlasher)
    {
#if IN_JUL19
        return ((incredimeter_hud*)context)->should_flash();
#else
        return ((incredimeter_hud*)context)->should_flash(pFlasher);
#endif
    }

#if IN_JUL19
    bool incredimeter_hud::should_flash()
    {
        return owner->get_speed() > 30.0f;
    }
#else
    bool incredimeter_hud::should_flash(zHud::TextureFlasher* pFlasher)
    {
        F32 health = owner->get_health_percent();

        if (health <= 0.3f) {
            pFlasher->setFlashingParams(0.9f - 0.89f * ((0.3f - health) / 0.3f), 0.1f);
            return true;
        }

        return false;
    }
#endif

    void incredimeter_hud::setup()
    {
        owner->pIncredimeter->m_DotFlasher.setCallback(should_flash_static, this);
        owner->pIncredimeter->m_HealthFlasher.setCallback(should_flash_static, this);
    }

    void incredimeter_hud::update(F32)
    {
        owner->pIncredimeter->set(owner->get_health_percent(), 0.0f, MIN(1.0f, owner->get_speed() / 30.0f), true);
    }

#if !IN_JUL19
    bool player::CanTakeDamage() const
    {
#if IN_SEP12 || IN_SEP13
        return !globals.player.bCheatMode && globals.player.g.TakeDamage && globals.player.ControlOffTimer <= 0.0f &&
               !globals.cmgr;
#else
        return !globals.player.bCheatMode && globals.player.g.TakeDamage && globals.player.ControlOffTimer <= 0.0f &&
               !globals.player.ControlOff && !globals.cmgr;
#endif
    }

    void player::GiveHealth(S32 hitpoints, bool)
    {
        if (IsDead()) {
            return;
        }

        float_health += hitpoints;

        zCombat* combat = GetCombat();
        if (combat) {
            float_health = MIN(float_health, combat->maximumHitPoints);
            combat->currentHitPoints = float_health;
        }
    }
#endif

    void player::add_states(xAnimTable* table)
    {
        manager.add_states(table);
    }

    void player::add_transitions(xAnimTable* table)
    {
        manager.add_transitions(table);
    }

    strength player::get_strength_level()
    {
        S16 hitpoints = GetCombat()->currentHitPoints;

        if (hitpoints > 66) {
            return STRONG;
        }

        if (hitpoints > 33) {
            return NORMAL;
        }

        return WEAK;
    }

    void player::BoundUpdate(xVec3*)
    {
        bound.sph.r = 1.015f;
        bound.sph.center = frame->mat.pos;
        numExtraSpheres = 0;
    }

    void ball_shift(xAnimPlay*, xQuat*, xVec3* tran, S32)
    {
        tran[1].y += -1.015f;
    }

    void player::Init(xEntAsset* asset)
    {
#if IN_JUL19
        manager.init();
#endif
        blur_config = xModelBlur::get_default_config();
        blur_config.card_dist = 0.05f;
        blur_config.color_alpha = 0.8f;
        blur_config.zbias = -0.2f;
        blur_config.flags |= 0x4;
        blur_lifetime = 0.04f;
        blur_alpha = 0.2f;
        blur.create();

#if !IN_JUL19
        damage_timer = 0.0f;
#endif

        zEntParseModelInfo(this, HASH_da_ball_bind_MINF);
        da_ball_model = model;

        zPlayer::Init(asset);

        xEnvAsset* easset = globals.sceneCur->zen->easset;

        if (easset->bspLightKit) {
            globals.sceneCur->env->lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit);
        }

        if (easset->objectLightKit) {
            xLightKit* objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
            xModelSetLightKit(da_ball_model, objLightKit);
        }

        init_combat();
#if !IN_JUL19
        last_strength_level = get_strength_level();
#endif

        zCombat* combat = GetCombat();
        if (combat) {
            float_health = combat->currentHitPoints;
        }

        cam.create();
        cam.attach(this);
        velocity = g_O3;

        model->Anim->BeforeAnimMatrices = ball_shift;
        da_ball_model->Anim->BeforeAnimMatrices = ball_shift;

        stepfx.Init_StepFX();
#if !IN_JUL19
        manager.init();
#endif
    }

    void player::SceneSetup()
    {
        zPlayer::SceneSetup();
        manager.scene_setup();
        manager.setup();
#if !IN_JUL19
        zIncrediBallSetup();
#endif
    }

    void player::init_combat()
    {
        static xHierarchyBoundInitData bounds[] = {
            { -1, 0.9333f, 0 },
            { -2, 0.0f, 0 },
        };

        user_data = xMEMALLOC(sizeof(zCombat), 0);
        GetCombat()->Init(bounds, 1.5f, NULL, 0, 100, "Player", NULL, -1, 1.0f);
    }

    bool player::Damage(const zCombatDamageInfo& damageInfo)
    {
#if !IN_JUL19
        if (!CanTakeDamage() || damage_timer > 0.0f) {
            return false;
        }
#endif

        zCombatDamageInfo newInfo(damageInfo);
        manager.damage(newInfo);

        zCombat* combat = GetCombat();
        combat->lastHitDamage = newInfo.damage;
        combat->lastHitSource = newInfo.source;
        combat->lastHitTarget = newInfo.target;
#if !IN_JUL19
        damage_timer = 0.25f;
#endif

        combat->currentHitPoints -= (S16)newInfo.damage;
        if (combat->currentHitPoints < 0) {
            combat->currentHitPoints = 0;
        }

#if IN_JUL19
        float_health -= combat->currentHitPoints - (S16)newInfo.damage;
#else
        float_health -= newInfo.damage;
#endif

        return zPlayer::Damage(newInfo);
    }

    F32 player::get_health_percent() const
    {
        const zCombat* combat = GetCombat();
        return !combat ? 0.0f : float_health / combat->maximumHitPoints;
    }

    void player::RegisterCollision(const SphereCollisionResults& scene_collide)
    {
        manager.register_collision(scene_collide);
    }

    void player::Reset()
    {
        zPlayer::Reset();

#if !IN_JUL19
        damage_timer = 0.0f;
#endif
        blur.activate(blur_lifetime, blur_alpha, blur_config, da_ball_model);
        velocity = g_O3;
        zCamAdd(cam, true);

        model->Anim->Single->BilinearLerp[0] = 1.0f;
        da_ball_model->Anim->Single->BilinearLerp[0] = 1.0f;

        manager.reset();
#if !IN_JUL19
        last_strength_level = get_strength_level();
#endif

        zCombat* combat = GetCombat();
        if (combat) {
            float_health = combat->maximumHitPoints;
#if !IN_JUL19
            combat->currentHitPoints = combat->maximumHitPoints;
#endif
        }
    }

#if !IN_JUL19
    bool player::IsDead() const
    {
        if (!CanTakeDamage()) {
            return false;
        }

        return zPlayer::IsDead();
    }
#endif

    void player::Render()
    {
#if !IN_JUL19
        if (!xEntIsVisible(this)) {
            return;
        }
#endif

        manager.render();

        xMat4x3Copy((xMat4x3*)da_ball_model->Mat, (xMat4x3*)model->Mat);
        xMat4x3Copy((xMat4x3*)da_ball_model->Next->Mat, (xMat4x3*)model->Mat);

#if !IN_JUL19
        if (float_health <= 1.0f && IsDead()) {
#endif
            xModelRender(da_ball_model);
            zPlayer::Render();
#if !IN_JUL19
        }
#endif

        manager.render_extra();
    }

    void player::update_cheat_mode(F32)
    {
        if (((globals.pad0->on & k_XPAD_L2) && (globals.pad0->pressed & k_XPAD_R2)) ||
            ((globals.pad0->on & k_XPAD_R2) && (globals.pad0->pressed & k_XPAD_L2))) {
            if (globals.bAllowMasterCheats) {
                xAnimTransition* transition = xAnimTempTransitionAlloc();
                transition->BlendRecip = 0.0f;

                if (globals.player.bCheatMode) {
                    collis->chk =
                        k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;
                    globals.player.bCheatMode = 0;
                } else {
                    collis->chk = k_XENT_COLLTYPE_NONE;
                    globals.player.bCheatMode = 1;
                }
            }
        }
    }

#if !IN_JUL19
    void player::Exit()
    {
        zPlayer::Exit();
        manager.exit();
        xModelInstanceFree(da_ball_model);
    }
#endif

    void player::Update(F32 dt)
    {
#if !IN_JUL19
        damage_timer -= dt;
        stepfx.Update_StepFX(dt, this);
#endif

        if (blur.active()) {
            blur.move(frame->mat.pos);
        }

        if (stats::get("Max Speed") < get_speed()) {
            stats::set("Max Speed", get_speed());
        }

        if (get_speed() < 1.0f) {
            stats::add("Idle Time", dt);
        }

        if (!IsDead()) {
#if IN_JUL19
            float_health += 5.0f * dt;
#else
            float_health += 0.5f * dt;
#endif
        }

        zCombat* combat = GetCombat();
        if (combat) {
            float_health = MIN(float_health, combat->maximumHitPoints);
            combat->currentHitPoints = float_health;
        }

        xModelUpdate(da_ball_model, dt);
        xModelEval(da_ball_model);

        frame->mode = 0;
        frame->mode &= ~k_XENT_DROT_EULER;
        frame->mode &= ~k_XENT_LOCAL_DPOS;
        xVec3Init(frame->setDpos(), 0.0f, 0.0f, 0.0f);

        speed = velocity.length();
        manager.update(dt);

#if !IN_JUL19
        if (globals.player.ControlOff || IsDead()) {
            set_velocity(g_O3);
        }
#endif

        frame->mode |= k_XENT_SET_DPOS;
        frame->setDpos() = velocity * dt;

        zPlayer::Update(dt);
#if !IN_JUL19
        zPickup::TryBeGrabbedAll();
#endif

        if (GetCombat()) {
            zCombatSystemUpdateEntity(this, dt);
        }

#if !IN_JUL19
        update_cheat_mode(dt);

        if (globals.player.bCheatMode) {
            F32 x = -globals.pad0->analog1.x, y = -globals.pad0->analog1.y;

            if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
                x = 0.0f;
            }

            if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
                y = 0.0f;
            }

            F32 mag = xsqrt(x * x + y * y);
            if (mag < 0.0f) {
                mag /= globals.player.g.AnalogMin;
            } else {
                mag /= globals.player.g.AnalogMax;
            }

            mag = CLAMP(mag, 0.0f, 1.0f);

            F32 fly_speed = 30.0f;
            if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1)) {
                fly_speed = 60.0f;
            }

            frame->mode |= k_XENT_SET_DPOS;

            xVec3 direction;
            xVec3Copy(&direction, &desired_direction);
            direction.y = 0.0f;
            direction.safe_normalize(g_Z3);

            fly_speed = dt * fly_speed;
            xVec3ScaleC(frame->setDpos(), direction, MAX(0.0f, mag * fly_speed));

            if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_C)) {
                frame->setDpos().y += fly_speed;
            }

            if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_D)) {
                frame->setDpos().y -= fly_speed;
            }

            velocity = g_O3;
        }
#endif

        Collide(globals.sceneCur, dt, 30.0f, 0.2f * dt, 0.7f);

        if (floor_bspTriangle) {
            xColor color[3];
            xVec3 normal[3] = { GetFloorNormal(), GetFloorNormal(), GetFloorNormal() };
            F32 uv[6];
            xVec3* vertex = xJSP_GetTriangleVertData(floor_jsp, floor_bspTriangle, color, normal, uv);
            floor_normal = calculate_normal(vertex, normal, *GetFloorPosition());

            if (frame->mat.up.dot(floor_normal) < 0.7f) {
                Clear_floor_collision();
                floor_normal.assign(0.0f, 1.0f, 0.0f);
            }
        }

        xEntApplyPhysics(this, sc, dt);
        xEntMove(this, sc, dt);
        xVec3Sub(&update_motion, &frame->mat.pos, &frame->oldmat.pos);
        xEntDriveUpdate(GetDrive(), sc, dt);
        UpdatePlayerDrive(dt);
        CollideTrigger(sc);

        if (globals.player.ControlOnEvent) {
            zPlayerControlOn(CONTROL_OWNER_EVENT);
            globals.player.ControlOnEvent = 0;
        }

#if !IN_JUL19
        last_strength_level = get_strength_level();
#endif
    }

    void player::kill()
    {
        stats::add("Deaths", 1.0f);
#if !IN_JUL19
        zEntEvent(this, eEventPlayerDeath);
#endif
        float_health = 0.0f;

        zCombat* combat = GetCombat();
        if (combat) {
            combat->currentHitPoints = 0;
        }
    }

    void player::HandleEvent(xBase* from, U32 thisEvent, const F32* toParam, xBase* toParamWidget,
                             U32 toParamWidgetID)
    {
        if (!manager.system_event(this, from, thisEvent, toParam, toParamWidget, toParamWidgetID)) {
            zPlayer::HandleEvent(from, thisEvent, toParam, toParamWidget, toParamWidgetID);
        }

#if !IN_JUL19
        switch (thisEvent) {
        case eEventDrop:
        {
            xVec3 drop_velocity = { toParam[0], toParam[1], toParam[2] };
            set_velocity(drop_velocity);
        }
        case eEventInvisible:
            xEntHide(this);
            break;
        case eEventVisible:
            xEntShow(this);
            break;
        }
#endif
    }

    bool player::CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                   xVec3& response_dpos)
    {
        if (scene_collide.optr) {
            xBase* base = (xBase*)scene_collide.optr;
            zNPC::common* npc = (zNPC::common*)scene_collide.optr;

            if (base->baseType == eBaseTypeNPC && npc->navigation_behavior && npc->navigation_behavior->on_mesh()) {
                xVec3 normal_part_response_dpos = scene_collide.normal * response_dpos.dot(scene_collide.normal);
                xVec3 npc_dpos = normal_part_response_dpos * 0.5f;
                npc->frame->dpos = npc_dpos;
                npc->navigation_behavior->collide(SECS_PER_VBLANK);
                npc_dpos = npc->frame->dpos;
                npc->navigation_behavior->apply_dpos(0.0f);
                npc->model->Mat->pos = npc->frame->mat.pos.m_RwV3d;
                npc->bupdate(npc, &npc->frame->mat.pos);
                response_dpos = response_dpos - normal_part_response_dpos + npc_dpos;
                return true;
            }

            if (base->baseType == eBaseTypeNPCShield) {
                ((zNPC::shield*)base)->player_collide();
            }
        }

        return manager.collision_response(current_dir, scene_collide, response_dpos);
    }

    incrediball::incrediball()
    {
        add_behavior(&idle_state);
        add_behavior(&movement_state);
        add_behavior(&brake_state);
        add_behavior(&catch_air_state);
        add_behavior(&hit_state);
        add_behavior(&ball_state);
        add_behavior(&input_state);
        add_behavior(&physics_state);
        add_behavior(&incredimeter_state);
        add_behavior(&damage_death_state);
        add_behavior(&sink_death_state);
    }

    void incrediball::render_inards_callback(void* context)
    {
        ((incrediball*)context)->render_inards();
    }

    void incrediball::render_inards()
    {
        zRenderState(SDRS_AlphaModels);

        S32 old_enabled = xModelBucketEnabled;
        xModelBucketEnabled = 0;

        xModelRender(da_ball_model);
        zPlayer::Render();

        if (blur.active()) {
            blur.render();
        }

        xModelBucketEnabled = old_enabled;
    }

    void incrediball::RenderEffects()
    {
#if !IN_JUL19
        if (xEntIsVisible(this) && (float_health > 1.0f || !IsDead())) {
            zIncrediBallRender(render_inards_callback, this);
        }
#endif
    }

    void incrediball::Update(F32 dt)
    {
        player::Update(dt);

#if !IN_JUL19
        xMat4x3 ball_mat;
        (xMat3x3&)ball_mat = ball_state.effect_mat;
        ball_mat.pos = frame->mat.pos;
        zIncrediBallMove(ball_mat);

        const xVec3& up = xEntGetFrame(this)->up;
        xVec3 bottom = { ball_mat.pos.x - up.x, ball_mat.pos.y - up.y, ball_mat.pos.z - up.z };
        zIncrediBallImpact(bottom, 0.1f, -0.2f, true);
        zIncrediBallUpdate(dt);

        pOneLinerSys->Inform(eOL_BALL_METER, (S32)(100.0f * get_health_percent()), -1.0f);
        pOneLinerSys->Inform(eOL_BALL_SPEED, (S32)get_speed(), -1.0f);
#endif
    }

    void player::StepFX::Update_StepFX(F32 dt, player* incrediball)
    {
        Update_StepFXSurfaces(dt, incrediball);

        xVec3 ball_bottom = incrediball->frame->mat.pos;
        bool emit = Update_StepFXDetect(dt, footsteps[0], ball_bottom, incrediball);

        if (!incrediball->Get_floor_collision()) {
            return;
        }

        if (!emit) {
            return;
        }

        if (incrediball->model->Anim->Single->State->UserFlags & 0x40000) {
            return;
        }

        xSndGroupHandle walk_sound_id;
        zDecalEmitterWithID* decal_emitter;

        if (lastSurface) {
            walk_sound_id = xSndMgrGetSoundGroup(lastSurface->off_surface.sound);
            decal_emitter = decals->Get(lastSurface->off_surface);
        } else if (currentSurface) {
            walk_sound_id = xSndMgrGetSoundGroup(currentSurface->on_surface.sound);
            decal_emitter = decals->Get(currentSurface->on_surface);
        } else {
            return;
        }

        if (walk_sound_id == -1 && !decal_emitter) {
            return;
        }

        xPlane floor_plane;
        floor_plane.Init(incrediball->GetFloorNormal(), *incrediball->GetFloorPosition());

        Update_StepFXEmit(dt, ball_bottom, floor_plane, walk_sound_id, NULL, decal_emitter, incrediball);
    }

    bool player::StepFX::Update_StepFXDetect(F32, zFootstepDetect& footstep, const xVec3& pos, player* incrediball)
    {
        if (!incrediball->IsFloorColliding()) {
            return false;
        }

        xVec3 toOldPos;
        xVec3Sub(toOldPos, pos, footstep.last_emit_position);

        if (toOldPos.length2() < 0.5f) {
            return false;
        }

        footstep.last_emit_position = pos;

        return true;
    }

    void player::StepFX::Update_StepFXEmit(F32, const xVec3& unprojPos, const xPlane& floor_plane,
                                           xSndGroupHandle walk_sound_id, zParEmitter*, zDecalEmitterWithID* decal,
                                           player* incrediball)
    {
        xVec3 pos;
        floor_plane.Project(pos, unprojPos);

        xSndMgrPlay(walk_sound_id, 0, NULL);

        if (decal) {
            xMat4x3 mat;
            mat.at = incrediball->GetFloorNormal();
            mat.at.negate();
            xMat3x3LookVec(mat.at, mat.right, mat.up);
            mat.pos = pos;
            mat.pos -= mat.at * 0.1f;
            xDecal::emit(decal->ec, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        }
    }

    void player::StepFX::Update_StepFXLeaveCurrentSurface()
    {
        if (!currentSurface) {
            return;
        }

        if (lastSurface) {
            return;
        }

        if (currentSurface->off_surface_time > 0.0f) {
            lastSurface = currentSurface;
            lastSurfaceTime = currentSurface->off_surface_time;
            currentSurface = NULL;
            return;
        }

        lastSurface = NULL;
        currentSurface = NULL;
    }

    zSurfAssetIN* player::StepFX::Update_StepFXGetNewSurface(player* incrediball)
    {
        if (!incrediball->Get_floor_collision()) {
            return NULL;
        }

        xSurface* floor = incrediball->GetFloorSurface();
        if (!floor) {
            return NULL;
        }

        if (floor->state) {
            return NULL;
        }

        zSurfaceProps* prop = (zSurfaceProps*)floor->moprops;
        if (!prop || !prop->asset) {
            return NULL;
        }

        return prop->asset;
    }

    void player::StepFX::Update_StepFXUpdateLastSurface(F32 dt)
    {
        if (!lastSurface) {
            return;
        }

        lastSurfaceTime -= dt;

        if (lastSurfaceTime < 0.0f) {
            lastSurface = NULL;
        }
    }

    void player::StepFX::Update_StepFXSurfaces(F32 dt, player* incrediball)
    {
        zSurfAssetIN* newSurface = Update_StepFXGetNewSurface(incrediball);

        if (!newSurface) {
            Update_StepFXLeaveCurrentSurface();
            Update_StepFXUpdateLastSurface(dt);
            return;
        }

        if (newSurface == currentSurface) {
            Update_StepFXUpdateLastSurface(dt);
            return;
        }

        if (newSurface == lastSurface) {
            currentSurface = newSurface;
            lastSurface = NULL;
            return;
        }

        Update_StepFXLeaveCurrentSurface();
        currentSurface = newSurface;
    }

    player::StepFX::zDecalEmitterWithID* player::StepFX::zDecalEmitterList::Get(const zFootstepsData& foot)
    {
        if (xfeq0(foot.duration) || foot.texture == 0) {
            return NULL;
        }

        for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
            if (foot.texture == decal_emitters[i].textureID && foot.duration == decal_emitters[i].ec.life) {
                return &decal_emitters[i];
            }
        }

        decal_emitters[currentIndex].Set(foot);

        zDecalEmitterWithID* emitter = &decal_emitters[currentIndex];
        currentIndex = (currentIndex + 1) % NUM_FOOTSTEP_EMITTERS;
        return emitter;
    }

    void player::StepFX::Init_StepFX()
    {
        decals = new (eMemStaticType_0, 0) zDecalEmitterList;
        decals->Init();

        memset(&particleProperties, 0, sizeof(particleProperties));

        currentSurface = NULL;
        lastSurface = NULL;
    }

    void player::StepFX::zDecalEmitterWithID::Set(const zFootstepsData& foot)
    {
        textureID = foot.texture;
        ec.texture = (RwTexture*)xSTFindAsset(foot.texture);
        ec.life = foot.duration;
    }

    void player::StepFX::zDecalEmitterList::Init()
    {
        currentIndex = 0;

        static const xDecal::curve_node footstep_curve[3] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
        };

        curve.reset(6, footstep_curve, ARRAY_LENGTH(footstep_curve));

        for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
            xDecal::emit_context& ec = decal_emitters[i].ec;
            memset(&ec, 0, sizeof(ec));
            ec.owner = IDTAG('F','O','O','T');
            ec.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
            ec.priority = 0;
            ec.life = 10.0f;
            ec.max_dist = 0.2f;
            ec.size.assign(0.3f, 0.3f);
            ec.blend_mode = xDecal::BLEND_MODE_AVERAGE;
            ec.texture = NULL;
            ec.uv[0].assign(0.0f, 0.0f);
            ec.uv[1].assign(1.0f, 1.0f);
            ec.curve = &curve;
        }
    }
} // namespace zIncrediBall
