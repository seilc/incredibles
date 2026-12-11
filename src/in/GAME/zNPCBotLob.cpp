#include "xCommon.h"
#include "zNPCBotLob.h"

#include "xMath.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBomb.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zshell.h"
#include "zSplash.h"

namespace zNPC
{
    z::shell_type* bot_lob::proj_type;

    bool bot_lob::runnable(F32 dt)
    {
        last_dt = dt;
        return (owner->get_target_dist() > inner_radius && owner->get_target_dist() < outer_radius) || running;
    }

    void bot_lob::setup()
    {
        if (proj_type == NULL) {
            proj_type = z::shell_type::create("proj_bot_lobber");
        }

        lob_generic<move>::setup();
        owner->get_parameter("BombCount", &max_lob_count, 3);
        owner->get_parameter("LobAimRadius", &aim_radius, 4.0f);
        F32 default_outer_radius;
        owner->get_parameter("ChaseRadius", &default_outer_radius, 17.0f);
        owner->get_parameter("LobSpeed", &lob_speed, z::bomb::speed);
        owner->get_parameter("LobInnerRadius", &inner_radius, 6.0f);
        owner->get_parameter("LobRadius", &outer_radius, default_outer_radius);
        running = false;
    }

    void bot_lob::exit()
    {
        proj_type = NULL;
    }

    void bot_lob::reset()
    {
        running = false;
        lob_generic<move>::reset();
    }

    void bot_lob::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        behavior_implementation<common>::enter_state(prev_behavior);
        if (can_shoot_player(NULL, NULL)) {
            start_attack(NULL, NULL);
            set_state("BL_T_Lob01", 0.15f, NULL);
        } else {
            set_state("BL_L_Pivot01", 0.15f, NULL);
        }
        lob_count = 0;
        running = true;
    }

    void bot_lob::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "BL_L_Pivot01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewStateMany(
            table, "BL_T_Lob01", 2, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void bot_lob::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(
            table, "BL_L_Pivot01", "BL_T_Lob01", ancan_shoot_player, anstart_attack, 0, 0, 0.0f, 0.0f, 3, 0, 0.1f);
        xAnimTableNewTransition(
            table, "BL_T_Lob01", "BL_T_Lob02", NULL, anlob_bomb, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.1f);
        xAnimTableNewTransition(
            table, "BL_T_Lob02", "BL_T_Lob01", NULL, anlob_bomb, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.1f);
    }

    void bot_lob::update_lob_count()
    {
        lob_count++;
        if (lob_count >= max_lob_count) {
            running = false;
            if (sleep_state != NULL) {
                sleep_state->sleep(delay);
            }
        }
    }

    U32 bot_lob::lob_bomb(xAnimTransition*, xAnimSingle*)
    {
        lob_effect(0);
        launch();
        update_lob_count();
        return 0;
    }

    void bot_lob::launch()
    {
        launch(get_gun_pos());
    }

    void bot_lob::launch(const xVec3& bomb_pos)
    {
        F32 rand_radius = aim_radius * xurand();
        F32 angle = 2.0f * M_PI * xurand();
        // BUG: sine of the radius, not the angle
        xVec3 random_offset = { rand_radius * icos(angle), 0.0f, rand_radius * isin(rand_radius) };
        xVec3 target_pos = owner->get_aim_pos() + random_offset;
        xVec3 target_vel = (ZPLAYER->frame->mat.pos - ZPLAYER->frame->oldmat.pos) / last_dt;
        xVec3 bomb_vel = get_lob_velocity(bomb_pos, target_pos, target_vel, lob_speed, 32.0f);
        z::shell newShell(bomb_pos, bomb_vel, owner, 32.0f, proj_type);
        z::shell::add(newShell);
    }

    void bot_lob::lob_effect(S32 index)
    {
        if (flash_bones != NULL) {
            (*flash_bones)[index].flash();
        }
    }

    void water_idle::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "WI_T_End01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "WI_L_Rest01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void water_idle::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(
            table, "WI_T_End01", "WI_L_Rest01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.0f);
    }

    void water_idle::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        if (xEntGetAnimFlags(owner) & 0x1) {
            set_state("WI_T_End01", 0.15f, NULL);
        } else {
            set_state("WI_L_Rest01", 0.15f, NULL);
        }
    }

    void water_lob::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "WL_T_Start01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewStateMany(
            table, "WL_T_Fire01", 2, AnimState_EndTransition, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void water_lob::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(
            table, "WL_T_Start01", "WL_T_Fire01", NULL, anfire, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.0f);
        xAnimTableNewTransition(
            table, "WL_T_Fire01", "WL_T_Fire02", NULL, anfire, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.0f);
        xAnimTableNewTransition(
            table, "WL_T_Fire02", "WL_T_Fire01", NULL, anfire, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.0f);
    }

    void water_lob::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("WL_T_Start01", 0.15f, NULL);
    }

    void water_lob::setup()
    {
        bot_lob::setup();
    }

    void water_lob::update(F32 dt)
    {
        if (xEntGetAnimFlags(owner) & 0x1) {
            face_player(dt, -1.0f);
        }

        firing_attack_generic<move>::update(dt);
    }

    bool water_lob::runnable(F32 dt)
    {
        return ZPLAYER->IsSwimming() && bot_lob::runnable(dt);
    }

    U32 water_lob::fire(xAnimTransition*, xAnimSingle*)
    {
        launch();
        lob_effect(0);
        return 0;
    }

    void water_death::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "WD_S_Down01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "WD_S_Up01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void water_death::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        timer = 0.0f;
        if (xEntGetAnimFlags(owner) & 0x1) {
            set_state("WD_S_Up01", 0.15f, NULL);
        } else {
            set_state("WD_S_Down01", 0.15f, NULL);
        }

        if (shrapnel != NULL) {
            shrapnel->initCB(shrapnel, owner->model, NULL, NULL);
        }

        velocity = 0.0f;
        y_surface = owner->frame->mat.pos.y;
    }

    void water_death::setup()
    {
        const char* shrapnel_name;
        owner->get_parameter("DeathShrapnel", &shrapnel_name, NULL);
        if (shrapnel_name != NULL) {
            shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnel_name));
        }

        const char* splash;
        owner->get_parameter("ExplodeSplash", &splash, "");
        explode_splash = zSplashFindType(splash);
        owner->get_parameter("ExplodeDelay", &explode_delay, 5.0f);
    }

    void water_death::update(F32 dt)
    {
        velocity += gravity * dt;
        owner->frame->setDpos().y = -velocity * dt;
        owner->frame->mode |= k_XENT_SET_DPOS;

        timer += dt;
        if (timer >= explode_delay) {
            xVec3 pos = owner->frame->mat.pos;
            pos.y = y_surface;
            zSplashEmit(explode_splash, pos);
#if IN_JUL19
            owner->kill();
#else
            owner->kill(false);
#endif
        }
    }

    bot_lob_water::bot_lob_water() : lob_state(&flash_bones)
    {
        add_behavior(&idle_state, -1);
        add_behavior(&lob_state, -1);
        add_behavior(&death_state, -1);
    }

    void bot_lob_water::setup()
    {
        flash_bone::add_flash_bones(this, flash_bones);
        common::setup();
    }
} // namespace zNPC
