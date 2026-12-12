#include "xCommon.h"
#include "zNPCRobotBehavior.h"

#include "xModelBucket.h"
#include "xGlobals.h"
#include "zMain.h"
#include "xEvent.h"
#include "zThrowableSystem.h"
#include "zshell.h"
#include "zNPCBotLeap.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zShrapnelAsset.h"
#include "xMathInlines.h"
#include "xCam.h"
#include "xCollideSweptSphere.h"
#include "zBomb.h"
#include "zScene.h"
#if IN_JUL19
#include "xIm3DHelper.h"
#endif

#include "decomp.h"

namespace zNPC
{
#if IN_JUL19
    U32 RobotDestroyCB(xEnt* object, void*)
#else
    U32 RobotDestroyCB(xEnt* object, void*, bool)
#endif
    {
        zEntEvent(object, eEventExplode);
        return 0;
    }

    void static_jump::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SJ_L_JumpCycle01", AnimState_EndLoop, anim_flags, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
    }

    bool static_jump::runnable(F32 dt)
    {
        return get_jump() != NULL;
    }

    void static_jump::update(F32 dt)
    {
        jump_update(dt, true);
    }

    void static_jump::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("SJ_L_JumpCycle01", 0.15f, NULL);
    }

#if !IN_JUL19
    bool timebomb_death::runnable(F32 dt)
    {
        return owner->get_combat()->currentHitPoints <= 0 &&
               (explode_timer > 0.0f || zThrowableSystemFindRunningThrow(owner) != -1);
    }
#endif

    void timebomb_death::update(F32 dt)
    {
        explode_timer -= dt;
        flash_timer += dt;

        F32 period = MAX(0.05f, 0.5f * (explode_timer / max_timer));
        if (flash_timer > period) {
            flash_timer = -period;
            if (beep_group != -1) {
                xSndMgrPlay(beep_group, xSnd_FOLLOW, NULL, NULL, owner);
            }
        }
    }

    void timebomb_death::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "TD_L_Death01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void timebomb_death::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("TD_L_Death01", 0.15f, NULL);
    }

#if IN_JUL19
    // GUESSED NAMES: locals
    void timebomb_death::render_extra()
    {
        xFXHighDynamicRangeBrighten(true);
        xColor color = { 255, 255, 255, 128 };
        if (flash_timer > 0.0f) {
            xVec3 pos = bone_offset;
            xMat3x3RMulVec(&pos, (xMat3x3*)&owner->model->Mat[which_bone + 1], &pos);
            xVec3Add(&pos, &pos, (xVec3*)&owner->model->Mat[which_bone + 1].pos);
            xMat3x3RMulVec(&pos, (xMat3x3*)owner->model->Mat, &pos);
            xVec3Add(&pos, &pos, (xVec3*)&owner->model->Mat->pos);

            xVec3 right = xVec3::m_UnitAxisX * light_width * 0.5f;
            xVec3 up = xVec3::m_UnitAxisY * light_height * 0.5f;
            xMat3x3RMulVec(&right, (xMat3x3*)&owner->model->Mat[which_bone + 1], &right);
            xMat3x3RMulVec(&right, (xMat3x3*)owner->model->Mat, &right);
            xMat3x3RMulVec(&up, (xMat3x3*)&owner->model->Mat[which_bone + 1], &up);
            xMat3x3RMulVec(&up, (xMat3x3*)owner->model->Mat, &up);

            U32 old_cull = xIm3DHelperSetRenderState(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
            U32 old_src = xIm3DHelperSetRenderState(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
            U32 old_dst = xIm3DHelperSetRenderState(rwRENDERSTATEDESTBLEND, rwBLENDONE);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, light_raster);

            RwIm3DVertex vert[4];
            xIm3DHelperMakeQuadStrip(vert, pos, right, up, color);
            RwIm3DTransform(vert, 4, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
            RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
            RwIm3DEnd();

            xIm3DHelperRestoreRenderState(old_cull, rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
            xIm3DHelperRestoreRenderState(old_src, rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
            xIm3DHelperRestoreRenderState(old_dst, rwRENDERSTATEDESTBLEND, rwBLENDONE);
        }
        xFXHighDynamicRangeBrighten(false);
    }
#else
    void timebomb_death::render()
    {
        if (flash_timer > 0.0f) {
            xMat3x3Mul((xMat3x3*)eye_model->Mat, (xMat3x3*)(owner->model->Mat + which_bone + 1),
                       (xMat3x3*)owner->model->Mat);
            ((xMat4x3*)eye_model->Mat)->pos = owner->get_bone_world_position_offset(which_bone, bone_offset);
            xModelBucket_Add(eye_model);
        }
    }

    void timebomb_death::exit()
    {
        z::free_model(eye_model);
    }
#endif

    bool timebomb_death::damage(zCombatDamageInfo& damageInfo)
    {
        if (owner->get_current_behavior() == this) {
            explode_timer = 0.0f;
            if (damageInfo.from == ZPLAYER) {
                explode_state->player_hit();
            }
            return true;
        }
        return false;
    }

    bool timebomb_death::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                      xBase* toParamWidget, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventExplode:
            explode_timer = 0.0f;
            break;
        case eEventPickup:
            explode_timer += 3.0f;
            break;
        }
        return false;
    }

    void timebomb_death::setup()
    {
        owner->get_parameter("ExplodeTimer", &max_timer, 5.0f);
        explode_timer = max_timer;

#if IN_JUL19
        owner->get_parameter("LightBoneOffset", &bone_offset, xVec3::m_Null);
#endif

        S32 bone;
#if IN_JUL19
        owner->get_parameter("LightBone", &bone, 1);
#else
        owner->get_parameter("EyeBone", &bone, 1);
#endif
        which_bone = bone;

#if IN_JUL19
        owner->get_parameter("LightWidth", &light_width, 1.0f);
        owner->get_parameter("LightHeight", &light_height, 1.0f);
#endif

        const char* name;
#if IN_JUL19
        owner->get_parameter("LightTexture", &name, "bot_light");
        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash(name)); // GUESSED NAME
        if (texture) {
            light_raster = texture->raster;
        } else {
            light_raster = NULL;
        }

        owner->get_parameter("BeepSoundGroup", &name, "bot_beep");
        beep_group = xSndMgrGetSoundGroup(xStrHash(name));
        flash_timer = 0.0f;
#else
        owner->get_parameter("EyeModel", &name, NULL);
        if (name) {
            eye_model = z::get_model(name);
            owner->get_parameter("EyeBoneOffset", &bone_offset, xVec3::m_Null);
            owner->get_parameter("BeepSoundGroup", &name, "bot_beep");
            beep_group = xSndMgrGetSoundGroup(xStrHash(name));
            flash_timer = 0.0f;
        }
#endif
    }

    void timebomb_death::reset()
    {
        explode_timer = max_timer;
        flash_timer = 0.0f;
    }

    // UNUSED: needed to match (speculative code)
    void gunfire_death::setup()
    {
    }

    DECOMP_FORCEACTIVE("AD_T_Death01", "AD_L_DeathPose01")

    // UNUSED: needed to match (speculative code)
    void animbomb_death::add_states(xAnimTable* table)
    {
    }

    xDecal::emit_context physics_death::context;
#if IN_JUL19
    static light_dust::config dust_config;
#else
    static light_dust::config npc_robot_dust_config;
#endif

    void physics_death::static_setup()
    {
        static const xDecal::curve_node burn_curve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 0.7f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
        };
        static xResponseCurve curve;
        curve.reset(6, burn_curve, ARRAY_LENGTH(burn_curve));

        context.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        context.curve = &curve;
        context.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
        context.life = 2.0f;
        context.max_dist = 1.0f;
        context.size.assign(2.0f, 2.0f);
        context.texture = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));
        context.uv[0].x = 0.0f;
        context.uv[0].y = 0.0f;
        context.uv[1].x = 1.0f;
        context.uv[1].y = 1.0f;
    }

    void physics_death::setup()
    {
        run = false;
        landed = false;
        light_dust::setup();
#if IN_JUL19
        dust_config = light_dust::default_config;
        dust_config.glow = 0.08f;
        dust_config.size_delta = 0.5f;
        dust_config.slow = 14.0f;
        dust_config.velocity_max = 4.0f;
        dust_config.velocity_min = 3.0f;
#else
        npc_robot_dust_config = light_dust::default_config;
        npc_robot_dust_config.glow = 0.08f;
        npc_robot_dust_config.size_delta = 0.5f;
        npc_robot_dust_config.slow = 14.0f;
        npc_robot_dust_config.velocity_max = 4.0f;
        npc_robot_dust_config.velocity_min = 3.0f;
#endif
    }

    bool physics_death::have_landed()
    {
        return physics->stationary() || owner->frame->mat.pos.y < -100.0f;
    }

    void physics_death::reset()
    {
        run = false;
        landed = false;
    }

    bool physics_death::runnable(F32 dt)
    {
        return owner->get_combat()->currentHitPoints <= 0 && run;
    }

    void physics_death::update(F32 dt)
    {
        if (physics->had_collision()) {
            dust_emit_remaining = 0.0f;
            dust_emit_time = 0.2f;
        }

        dust_emit_time -= dt;
        if (dust_emit_time > 0.0f) {
            xVec3 normal = physics->get_normal();
            xVec3 position = *xEntGetCenter(owner);
            position.y -= owner->bound.sph.r;
#if IN_JUL19
            light_dust::emit(position, normal, dust_emit_remaining, g_O3, dt, &dust_config);
#else
            light_dust::emit(position, normal, dust_emit_remaining, g_O3, dt, &npc_robot_dust_config);
#endif

            xMat4x3 mat;
            xMat3x3LookAt(&mat, &normal, &g_O3);
            mat.pos = owner->frame->mat.pos - normal * 0.55f;
            xDecal::emit(context, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        }

        if (!landed) {
            landed = have_landed();
            if (landed) {
                physics->use(false);
            }
        }
    }

    bool physics_death::damage(zCombatDamageInfo& damageInfo)
    {
        if (owner->get_current_behavior() != this) {
            run = true;
            hit_velocity = damageInfo.knockback / owner->get_mass();
        }
        return false;
    }

    bool physics_death::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                     xBase* toParamWidget, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventExplode:
            run = false;
            break;
        }
        return false;
    }

    void physics_death::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        physics->use(true);
        physics->give_velocity(hit_velocity);
    }

    void launch_death::update(F32 dt)
    {
        physics_death::update(dt);
        if (landed) {
            run = false;
        }
    }

    void launch_death::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "LD_T_Start01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "LD_L_Launch01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void launch_death::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "LD_T_Start01", "LD_L_Launch01", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
    }

    void launch_death::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("LD_T_Start01", 0.15f, NULL);
        physics_death::enter_state(prev_behavior);
    }

    void fall_death::setup()
    {
        hit_shrapnel = land_shrapnel = NULL;
        physics_death::setup();
    }

    void fall_death::reset()
    {
        physics_death::reset();
        reset_effects();
    }

    void fall_death::reset_effects()
    {
        for (xModelInstance* model = owner->model; model; model = model->Next) {
            model->Flags |= ModelInstance_Render | ModelInstance_Eval;
        }
    }

    void fall_death::add_states(xAnimTable* table)
    {
        xAnimTableNewStateMany(table, "FD_T_Hit01", num_pieces, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f,
                               NULL, NULL, NULL);
        xAnimTableNewStateMany(table, "FD_L_Fall01", num_pieces, AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                               NULL, NULL);
        xAnimTableNewStateMany(table, "FD_T_Land01", num_pieces, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f,
                               NULL, NULL, NULL);
        xAnimTableNewStateMany(table, "FD_L_Ground01", num_pieces, AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f,
                               NULL, NULL, NULL);
    }

    void fall_death::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "FD_T_Hit{#}", "FD_L_Fall@", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f,
                                1, 0, 0.1f);
        xAnimTableNewTransition(table, "FD_T_Hit{#}", "FD_T_Land@", anlanded_check, NULL, 0, 0, 0.0f, 0.0f, 1, 0,
                                0.1f);
        xAnimTableNewTransition(table, "FD_L_Fall{#}", "FD_T_Land@", anlanded_check, NULL, 0, 0, 0.0f, 0.0f, 1, 0,
                                0.1f);
        xAnimTableNewTransition(table, "FD_T_Land{#}", "FD_L_Ground@", NULL, anlandedCB, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    U32 fall_death::landed_check(xAnimTransition* tran, xAnimSingle* anim)
    {
        return landed;
    }

    U32 fall_death::landedCB(xAnimTransition* tran, xAnimSingle* anim)
    {
        run = false;
        return 0;
    }

    void fall_death::update(F32 dt)
    {
        bool was_landed = landed;
        physics_death::update(dt);
        if (landed && !was_landed && land_shrapnel) {
            // BUG: hit_shrapnel, not land_shrapnel
            land_shrapnel->initCB(hit_shrapnel, owner->model, NULL, NULL);
        }
    }

    void fall_death::enter_effects()
    {
        char buffer[32];
        S32 which_piece = num_pieces * xurand();
        if (which_piece == num_pieces) {
            which_piece--;
        }
        S32 file_number = which_piece + 1;

        sprintf(buffer, "SmokeOffset%02i", file_number);
        owner->get_parameter(buffer, &par_offset, xVec3::m_Null);

        xModelInstance* model = owner->model->Next;
        for (S32 i = 0; model && i < which_piece; i++) {
            model = model->Next;
        }
        model->Flags &= ~(ModelInstance_Render | ModelInstance_Eval);

        sprintf(buffer, "FD_T_Hit%02i", file_number);
        set_state(buffer, 0.05f, NULL);

        hit_shrapnel = land_shrapnel = NULL;

        const char* shrapnelName;
        sprintf(buffer, "HitShrapnel%02i", file_number);
        owner->get_parameter(buffer, &shrapnelName, NULL);
        if (shrapnelName) {
            hit_shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
        }

        sprintf(buffer, "LandShrapnel%02i", file_number);
        owner->get_parameter(buffer, &shrapnelName, NULL);
        if (shrapnelName) {
            land_shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
        }
    }

    void fall_death::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        physics_death::enter_state(prev_behavior);
        enter_effects();
        if (hit_shrapnel) {
            hit_shrapnel->initCB(hit_shrapnel, owner->model, NULL, NULL);
        }
    }

    void fall_swap_death::enter_effects()
    {
        owner->get_parameter("SmokeOffset", &par_offset, xVec3::m_Null);

        xModelInstance* model = owner->model->Next;
        owner->model->Flags &= (U16)~ModelInstance_Render;
        model->Flags |= (U16)(ModelInstance_Render | ModelInstance_Eval);
        set_state("FD_T_Hit01", 0.05f, NULL);

        hit_shrapnel = land_shrapnel = NULL;

        const char* shrapnelName;
        owner->get_parameter("HitShrapnel", &shrapnelName, NULL);
        if (shrapnelName) {
            hit_shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
        }

        owner->get_parameter("LandShrapnel", &shrapnelName, NULL);
        if (shrapnelName) {
            land_shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
        }
    }

    void fall_swap_death::reset_effects()
    {
        xModelInstance* model = owner->model->Next;
        if (model) {
            owner->model->Flags |= ModelInstance_Render;
            model->Flags &= ~(ModelInstance_Render | ModelInstance_Eval);
        }
    }

    void ball_physics::give_velocity(const xVec3& velocity)
    {
        this->velocity = velocity;
    }

    void ball_physics::use(bool on)
    {
        run = on;
        if (on) {
            if (owner->navigation_behavior) {
                owner->navigation_behavior->remove();
            }
            live = true;
            owner->bound.sph.r = radius;
        }
    }

    bool ball_physics::collided(const xSweptSphere& sws)
    {
        xEnt* ent = (xEnt*)sws.optr;
        if (ent) {
            if (!bounce && ent != ZPLAYER && ent->baseType != eBaseTypeNPC) {
                live = false;
                rotation_velocity.assign(0.0f);
                F32 params[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
                zEntEvent(owner, owner, eEventExplode, params, NULL, 0);
                return false;
            }
            return true;
        }

        if (!bounce) {
            if (sws.worldNormal.dot(xVec3::m_UnitAxisY) < 0.7f) {
                F32 params[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
                zEntEvent(owner, owner, eEventExplode, params, NULL, 0);
            }
            live = false;
            velocity.assign(0.0f);
            rotation_velocity.assign(0.0f);
            return false;
        }
        return true;
    }

    void ball_physics::setup()
    {
        run = false;
        live = true;

        xSphere s;
        xBoundGetSphere(s, owner->bound);
        owner->get_parameter("BallPhysicsRadius", &radius, s.r);
        owner->get_parameter("DeathBounce", &bounce, false);
        owner->get_parameter("BallPhysicsBounce", &bounce, bounce);
    }

    void ball_physics::update(F32 dt)
    {
        update_ent(owner, dt);
    }

    void ball_physics::reset()
    {
        run = false;
        reset_physics();
    }

    void auto_orient_physics::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        spring_vel = 0.0f;
        timer = 3.0f;
        settle_bounce_count = 0;
    }

    bool auto_orient_physics::collided(const xSweptSphere& sws)
    {
        bool result = ball_physics::collided(sws);
        if (result && sws.worldNormal.dot(xVec3::m_UnitAxisY) < 0.6f) {
            settle_bounce_count++;
            if (settle_bounce_count > 5) {
                F32 params[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
                zEntEvent(owner, owner, eEventExplode, params, NULL, 0);
            }
        }
        return result;
    }

    void auto_orient_physics::update(F32 dt)
    {
        xMat4x3& mat = owner->frame->mat;

        if (live) {
            F32 speed = velocity.length();
            if (!xfeq0(speed) && speed <= final_spin_speed) {
                timer -= dt;
                if (timer <= 0.0f) {
                    F32 params[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
                    zEntEvent(owner, owner, eEventExplode, params, NULL, 0);
                    return;
                }

                F32 spin = rotation_velocity.length();
                if (!xfeq0(spin)) {
                    rotation_velocity /= spin;
                    F32 max_spin = xacos(mat.up.dot(xVec3::m_UnitAxisY));
                    max_spin = max_spin * radius / dt;
                    rotation_velocity *= MIN(final_spin_speed, max_spin);
                    velocity.x = rotation_velocity.x;
                    velocity.z = rotation_velocity.z;
                }
            }
        }

        ball_physics::update(dt);

        if (live) {
            xQuat current, next;
            F32 speed = velocity.length();
            if (!xfeq0(speed)) {
                xVec3 rotation_direction = velocity / speed;
                xVec3 normal = rotation_direction.cross(xVec3::m_UnitAxisY);
                if (!xfeq0(mat.up.dot(normal))) {
                    xVec3 proj = mat.up - normal * normal.dot(mat.up);
                    proj.normalize();

                    F32 angle = xacos(proj.dot(xVec3::m_UnitAxisY));
                    if (proj.cross(xVec3::m_UnitAxisY).dot(normal) < 0.0f) {
                        angle = -angle;
                    }

                    xQuat target;
                    xQuatFromAxisAngle(&target, &normal, angle);
                    xQuatFromMat(&current, &mat);
                    xCam::spring_interp(next, spring_vel, current, target, dt, spring_speed);
                    xQuatToMat(&next, &owner->frame->mat);
                }

                if (speed <= final_spin_speed && mat.up.dot(xVec3::m_UnitAxisY) > 0.99f) {
                    rotation_velocity.assign(0.0f);
                    velocity.x = 0.0f;
                    velocity.z = 0.0f;
                }
            }
        }
    }

    void auto_orient_physics::setup()
    {
        ball_physics::setup();
        owner->get_parameter("AutoOrientSpeed", &spring_speed, 20.0f);
        owner->get_parameter("FinalSpinSpeed", &final_spin_speed, 2.0f);
    }

    bool explode::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                               U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventExplode:
#if !IN_JUL19
            owner->damage(zCombatDamageInfo(from, owner->get_combat()->currentHitPoints, zHS_GENERAL, zHT_GENERAL,
                                            xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
#endif
            owner->get_combat()->currentHitPoints = 0;
            if (toParam && !xfeq0(toParam[0])) {
                hurt_things = false;
            }
            break;
        }
        return false;
    }

    void explode::setup()
    {
        owner->get_parameter("HitVelocityAway", &velocity_away, 8.0f);
        owner->get_parameter("HitVelocityUp", &velocity_up, 8.0f);
        owner->get_parameter("DamageRadius", &damage_radius, 5.0f);
        damage_radius_2 = xsqr(damage_radius);
        owner->get_parameter("Damage", &damage, 10);
#if !IN_JUL19
        owner->get_parameter("NeverHurtThings", &never_hurt_things, false);
        hurt_things = !never_hurt_things;
#endif
        shrapnel_death::setup();
    }

    void explode::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state(owner->model->Anim->Table->StateList->Name, 0.15f, NULL);
        if (hurt_things) {
            sphere_damage(owner, owner->frame->mat.pos, damage_radius, damage, velocity_away, velocity_up);
#if IN_JUL19
        } else {
#else
        } else if (!never_hurt_things) {
#endif
            hurt_things = true;
        }
        shrapnel_death::enter_state(prev_behavior);
    }

    void engine_exhaust::setup()
    {
        RpAtomic* imodel = NULL;
        const char* name = NULL;
        xSurface* surface;

        engine_on = false;

        owner->get_parameter("ExhaustModel", &name, NULL);
        if (name) {
            imodel = (RpAtomic*)xSTFindAsset(xStrHash(name));
        }

        owner->get_parameter("ExhaustSurface", &name, NULL);
        if (name) {
            surface = (xSurface*)zSceneFindObject(xStrHash(name));
        }

        owner->get_parameter("ExhaustEffectOffset", &effect_offset, xVec3::m_Null);
        owner->get_parameter("ExhaustEffectRadius", &radius, 0.5f);

        memset(model, 0, sizeof(model));
        if (imodel) {
            for (S32 i = 0; i < MAX_EXHAUSTS; i++) {
                char buffer[16];
                sprintf(buffer, "ExhaustBone%i", i + 1);
                S32 bone_id;
                owner->get_parameter(buffer, &bone_id, 0);
                if (bone_id == 0) {
                    break;
                }
                bones[i] = bone_id;
                model[i] = xModelInstanceAlloc(imodel, NULL, 0);
                model[i]->Surf = surface;
                xEntSetupPipeline(model[i]);
            }
        }
    }

    engine_exhaust::~engine_exhaust()
    {
        for (S32 i = 0; i < MAX_EXHAUSTS; i++) {
            if (model[i]) {
                xModelInstanceFree(model[i]);
            }
        }
    }

    void engine_exhaust::update(F32 dt)
    {
        for (S32 i = 0; i < MAX_EXHAUSTS && bones[i] && model[i]; i++) {
            xMat4x3Mul((xMat4x3*)model[i]->Mat, (xMat4x3*)&owner->model->Mat[bones[i] + 1],
                       (xMat4x3*)owner->model->Mat);
            xMat4x3Toworld(&effect_pos[i], (xMat4x3*)model[i]->Mat, &effect_offset);
        }
    }

    void engine_exhaust::render()
    {
        for (S32 i = 0; i < MAX_EXHAUSTS && model[i]; i++) {
            xModelRender(model[i]);
        }
    }

    void bot_sleep::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "BS_L_Sleep01", AnimState_EndLoop, anim_flag, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void bot_sleep::update(F32 dt)
    {
        if (run_timer >= 0.0f) {
            run_timer -= dt;
        }
    }

    bool bot_sleep::runnable(F32 dt)
    {
        if (owner->get_target_dist() > notice_radius) {
            outside_timer += dt;
        } else {
            outside_timer = 0.0f;
        }
        return run_timer > 0.0f || outside_timer >= max_outside_timer;
    }

    void bot_sleep::reset()
    {
        outside_timer = max_outside_timer;
        run_timer = 0.0f;
    }

    void bot_sleep::setup()
    {
        owner->get_parameter("MaxOutsideDetectTimer", &max_outside_timer, 5.0f);
        owner->get_parameter("NoticeRadius", &notice_radius, 15.0f);

        const char* name;
        owner->get_parameter("SleepNoiseGroup", &name, "SleepNoise");
        sleep_noise_group = xSndMgrGetSoundGroup(xStrHash(name));
        reset();
    }

    void bot_sleep::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("BS_L_Sleep01", 0.15f, NULL);
        xSndMgrPlay(sleep_noise_group, xSnd_FOLLOW | xSnd_DOPPLER, NULL, NULL, owner);
    }

    void bot_sleep::exit_state()
    {
        xSndMgrStopSounds(sleep_noise_group);
    }

    void random_patrol::setup()
    {
        owner->get_parameter("PatrolRadius", &patrol_radius, 3.0f);
        npc_move::setup();
    }

    void random_patrol::pick_new_spot()
    {
        if (owner->movepoint) {
            current_point = pick_random_pos(*owner->movepoint->pos, patrol_radius);
        }
    }

    void random_patrol::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        current_point = owner->frame->mat.pos;
        npc_move::enter_state(prev_behavior);
    }

    void patrol_return::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "PR_T_FromSleep01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "PR_L_Move01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void patrol_return::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "PR_T_FromSleep01", "PR_L_Move01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    void patrol_return::update(F32 dt)
    {
        if (defend_timer < 0.0f) {
            move_to(*owner->movepoint->pos, dt, false, true, true);
            if (have_arrived()) {
                sleep_state->sleep(sleep_after_defend_time);
            }
        } else {
            defend_timer -= dt;
            move_to(current_point, dt, false, true, true);
            if (have_arrived()) {
                pick_new_spot();
            }
        }
    }

    void patrol_return::setup()
    {
        owner->get_parameter("SleepAfterDefendTime", &sleep_after_defend_time, 5.0f);
        owner->get_parameter("MaxDefendTime", &max_defend, 10.0f);
        random_patrol::setup();
    }

    void patrol_return::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        defend_timer = max_defend;
        if (prev_behavior == sleep_state) {
            set_state("PR_T_FromSleep01", 0.15f, NULL);
        } else {
            set_state("PR_L_Move01", 0.15f, NULL);
        }
        random_patrol::enter_state(prev_behavior);
    }

    DECOMP_FORCEACTIVE("PL_T_Look01", "PL_L_Move01")

    // UNUSED: needed to match (speculative code)
    void patrol_look::add_states(xAnimTable* table)
    {
    }

    DECOMP_FORCEACTIVE("RL_T_Look01")

    // UNUSED: needed to match (speculative code)
    void random_leap::add_states(xAnimTable* table)
    {
    }

    void react::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, anim_name, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void react::move_away(const xVec3& away_dir)
    {
        entered = true;
        set_state(anim_name, 0.15f, NULL);

        F32 time = owner->model->Anim->Single->State->Data->Duration / owner->model->Anim->Single->CurrentSpeed;
        target_pos = away_dir * dist + owner->frame->mat.pos;

        navigation_mesh* mesh = owner->navigation_behavior->get_mesh();
        if (mesh) {
            S32 sub_mesh_index;
            S32 tri_index = owner->navigation_behavior->get_triangle();
            mesh->get_triangle(target_pos, sub_mesh_index, tri_index);
            if (tri_index == NO_TRIANGLE) {
                xVec2 pos = mesh->get_closest_point(target_pos, sub_mesh_index, tri_index);
                target_pos.x = pos.x;
                target_pos.y = mesh->get_height(sub_mesh_index, tri_index, pos);
                target_pos.z = pos.y;
                dist = (target_pos - owner->frame->mat.pos).length();
            }
            old_speed = move_speed;
            speed = move_speed = dist / time;
        } else {
            old_speed = move_speed;
            speed = 0.0f;
        }
    }

    void react::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        move_away(-owner->get_target_dir());
    }

    void react::exit_state()
    {
        run = false;
        entered = false;
        move_speed = old_speed;
    }

    void react::setup()
    {
        run = false;
        entered = false;
        F32 the_dist;
        owner->get_parameter(dist_param_name, &the_dist, 5.0f);
        dist = the_dist;
        npc_move::setup();
    }

    bool react::runnable(F32 dt)
    {
        if (entered && !in_state(anim_name, dt, NULL)) {
            run = false;
        }
        return run;
    }

    void react::reset()
    {
        run = false;
        entered = false;
        npc_move::reset();
    }

    void react::update(F32 dt)
    {
        move_to(target_pos, dt, false, false, true);
    }

    DECOMP_FORCEACTIVE("DamageSleepTime")

    // UNUSED: needed to match (speculative code)
    void hit_react_sleep::setup()
    {
    }

    DECOMP_FORCEACTIVE("HD_L_DeathPose01")

    // UNUSED: needed to match (speculative code)
    void hit_react_die::add_states(xAnimTable* table)
    {
    }

    void player_hit_react::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, anim_name, AnimState_EndTransition, anim_flag, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    bool player_hit_react::runnable(F32 dt)
    {
        if (!run && owner->get_current_behavior() == &attack) {
            zCombat* combat = owner->get_combat();
            S32 hit_count = combat->hitObjectCount;
            for (S32 i = 0; i < hit_count; i++) {
                if (combat->hitObjects[i] == ZPLAYER) {
                    run = true;
                    break;
                }
            }
        }
        return react::runnable(dt);
    }

    void bone_spin::update(F32 dt)
    {
        xQuat q;
        xQuatFromAxisAngle(&q, &rot.axis, rot.angle * dt);
        xQuatMul(&quat, &quat, &q);
    }

    void bone_spin::setup()
    {
        owner->get_parameter("BoneSpinAxis", &rot.axis, xVec3::m_UnitAxisY);
        owner->get_parameter("BoneSpinDegreesPerSec", &rot.angle, 360.0f);
        rot.angle = DEG2RAD(rot.angle);
        quat.s = 1.0f;
        quat.v.x = quat.v.y = quat.v.z = 0.0f;
        S32 bone_num;
        owner->get_parameter("BoneSpinIndex", &bone_num, 2);
        bone = bone_num;
    }

    void bone_spin::before_anim_matrices(xAnimPlay*, xQuat* pQuat, xVec3*, S32)
    {
        xQuatMul(&pQuat[bone], &quat, &pQuat[bone]);
    }

    DECOMP_FORCEACTIVE("AD_T_Stunned", "AD_T_Hit")

    // UNUSED: needed to match (speculative code)
    void hit_react_armor::add_states(xAnimTable* table)
    {
    }

    void charge_attack::setup()
    {
        npc_move::setup();
        owner->get_parameter("AttackRadius", &attack_radius, 10.0f);
        owner->get_parameter("ChargePastDistance", &charge_past, 5.0f);
        owner->get_parameter("ChargeTurnSpeed", &charge_turn_speed, 10.0f);
        charge_turn_speed = DEG2RAD(charge_turn_speed);

        const char* noise_name;
        owner->get_parameter("ChargeNoiseGroup", &noise_name, "ChargeNoise");
        charge_noise_group = xSndMgrGetSoundGroup(xStrHash(noise_name));
    }

    bool charge_attack::prev_step_success()
    {
        xVec3 prev_dpos = owner->frame->mat.pos - old_pos;
        F32 desired_dist = desired_dpos.length();
        F32 prev_dist = prev_dpos.length();
        charge_distance -= prev_dist;

        if (desired_dist > 0.01f && prev_dist < 0.5f * desired_dist) {
            speed = 0.0f;
            return false;
        }

        if (prev_dist > 0.01f) {
            xVec2 diff_2d = { prev_dpos.x, prev_dpos.z };
            F32 len2 = diff_2d.length2();
            if (!xfeq0(len2)) {
                diff_2d /= xsqrt(len2);
                xVec2 at_2d = { owner->frame->mat.at.x, owner->frame->mat.at.z };
                at_2d.normalize();
                if (diff_2d.dot(at_2d) < 0.95f) {
                    speed = 0.0f;
                    return false;
                }
            }
        }
        return true;
    }

    void charge_attack::update(F32 dt)
    {
        if (attacking) {
            if (prev_step_success()) {
                if (xfeq0(charge_past)) {
                    charge_distance = MIN(charge_distance, charge_past + owner->get_target_dist());
                }
                face_player(dt, charge_turn_speed);
                step_move(owner->frame->mat.at, charge_distance, dt);
                xVec3Copy(&desired_dpos, &owner->frame->dpos);
                xVec3Copy(&old_pos, &owner->frame->mat.pos);
            } else {
                charge_distance = 0.0f;
            }
            if (charge_distance <= 0.0f) {
                xSndMgrStopSounds(charge_noise_group);
                attacking = false;
            }
        } else if (xEntGetAnimFlags(owner) & 0x2) {
            speed = 0.0f;
            face_player(dt, -1.0f);
        }
    }

    bool charge_attack::runnable(F32 dt)
    {
        return (owner->get_target_dist() < attack_radius && (owner->can_attack() || entered)) || attacking;
    }

    U32 charge_attack::attack_finished(xAnimTransition* tran, xAnimSingle* anim)
    {
        return !attacking;
    }

    U32 charge_attack::attack_start(xAnimTransition* tran, xAnimSingle* anim)
    {
        attacking = true;
        desired_dpos.assign(0.0f);
        xVec3Copy(&old_pos, &owner->frame->mat.pos);
        charge_distance = charge_past + owner->get_target_dist();
        xSndMgrPlay(charge_noise_group, xSnd_FOLLOW | xSnd_DOPPLER, NULL, NULL, owner);
        return 0;
    }

    U32 charge_attack::facing_player(xAnimTransition* tran, xAnimSingle* anim)
    {
        xVec2 at_2d = { owner->frame->mat.at.x, owner->frame->mat.at.z };
        return at_2d.dot(owner->get_target_dir_2d()) >= 0.999f;
    }

    void charge_attack::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        owner->attack();
        entered = true;
        attacking = false;
        speed = 0.0f;
    }

    void charge_attack::exit_state()
    {
        xSndMgrStopSounds(charge_noise_group);
        owner->finished_attack();
        entered = false;
    }
} // namespace zNPC
