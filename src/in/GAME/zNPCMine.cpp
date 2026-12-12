#include "xCommon.h"
#include "zNPCMine.h"

#include "xutil.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#if !IN_JUL19
#include "zSplash.h"
#endif
#include "zNPCBossOmnidroid.h"
#if IN_JUL19
#include "xDraw.h"
#include "xEvent.h"
#endif

#if IN_JUL19
namespace zNPC
{
    const char* mine::m_apszAnimName[] = { "Attack01", "Attack02", "Destroy01" };
    bool mine::m_bDebugDrawActivateSphere;

    bool mine_idle::runnable(F32)
    {
        return true;
    }

    bool mine_alert::static_setup(common*)
    {
        return true;
    }

    void mine_alert::setup()
    {
        npc_move::setup();
        static bool __bSetStatics = static_setup(owner);
    }

    void mine_alert::enter_state(const behavior_implementation<common>*)
    {
        set_state(mine::m_apszAnimName[0], 0.15f, NULL);
    }

    void mine_alert::exit_state()
    {
    }

    bool mine_alert::runnable(F32)
    {
        mine* m = (mine*)owner; // GUESSED NAME
        if (m->get_target_dist() < m->getAlertRadius() && ZPLAYER->IsSwimming()) {
            return true;
        }
        return false;
    }

    void mine_alert::update(F32 dt)
    {
        move_to(*xEntGetCenter(ZPLAYER), dt, false, true, true);
    }

    void mine_explode::setup()
    {
        m_bReady = false;
    }

    void mine_explode::reset()
    {
        m_bReady = false;
    }

    bool mine_explode::runnable(F32)
    {
        if (in_state(mine::m_apszAnimName[2], 0.0f, NULL)) {
            owner->kill();
            return false;
        }
        mine* m = (mine*)owner; // GUESSED NAME
        if (m->get_target_dist() < m->getAttackRadius() && m_bReady) {
            return true;
        }
        return false;
    }

    void mine_explode::update(F32)
    {
    }

    void mine_explode::enter_state(const behavior_implementation<common>*)
    {
        mine* m = (mine*)owner; // GUESSED NAME
        ZPLAYER->Damage(zCombatDamageInfo(m, m->m_nAttackDamagePoints, zHS_GENERAL, zHT_GENERAL,
                                          m->get_target_dir() * 10.0f, xVec3::m_Null, xVec3::m_Null));
        set_state(mine::m_apszAnimName[2], 0.15f, NULL);
    }

    mine::mine()
    {
        add_behavior(&mine_idle_state, -1);
        add_behavior(&mine_alert_state, -1);
        add_behavior(&mine_explode_state, -1);
        add_behavior(&shrapnel_death_state, -1);
    }

    bool mine::static_setup()
    {
        xTWEAK_BOOL("NPC|Mine|Activate Spheres", &m_bDebugDrawActivateSphere, NULL, NULL, 0);
        return true;
    }

    void mine::setup()
    {
        static bool __bSetStatics = static_setup();
        get_parameter("AlertRadius", &m_fAlertRadius, 10.0f);
        get_parameter("AttackRadius", &m_fAttackRadius, 4.0f);
        get_parameter("AttackDamagePoints", &m_nAttackDamagePoints, 1);
        common::setup();
    }

    void mine::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, m_apszAnimName[0], AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, m_apszAnimName[1], AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, m_apszAnimName[2], AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void mine::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "Attack01", "Attack02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0,
                                0, 0.1f);
    }

    void mine::update_npc(F32 dt)
    {
        mine_explode_state.m_bReady = true;
        common::update_npc(dt);
    }

    void mine::debug_render()
    {
        common::debug_render();
        if (m_bDebugDrawActivateSphere) {
            xDrawSetColor(g_RED);
            xSphere sphere = bound.sph; // GUESSED NAME
            sphere.r = m_fAlertRadius;
            xDrawSphere(&sphere);
        }
    }

    bool mine::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                            U32 toParamWidgetID)
    {
        common::system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
        switch (toEvent) {
        case eEventHit_Throw:
            get_combat()->currentHitPoints = 0;
            break;
        }
        return false;
    }
} // namespace zNPC
#else
namespace
{
    S32 splash_type = -1;
}

namespace zNPC
{
    void initial_anim::setup()
    {
        timer = 0.0f;
    }

    void initial_anim::reset()
    {
        timer = 0.0f;
    }

    void initial_anim::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "IA_T_First01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void initial_anim::update(F32 dt)
    {
        if (timer < 0.4f && timer + dt >= 0.4f) {
            zSplashEmit(zSplashFindType("Melee Bot Splash"), owner->frame->mat.pos);
        }
        timer += dt;
    }

    void initial_anim::enter_state(const behavior_implementation<common>*)
    {
        set_state("IA_T_First01", 0.15f, NULL);
    }

    bool initial_anim::runnable(F32 dt)
    {
        return timer <= 0.0f || in_state("IA_T_First01", dt, NULL);
    }

    void mine_charge::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "MC_T_AttackStart01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "MC_L_AttackLoop01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void mine_charge::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "MC_T_AttackStart01", "MC_L_AttackLoop01", NULL, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.1f);
    }

    void mine_charge::setup()
    {
        owner->get_parameter("AlertRadius", &radius, 40.0f);
        owner->get_parameter("WaitTime", &wait_time, 2.0f);
        npc_move::setup();
    }

    bool mine_charge::runnable(F32 dt)
    {
        if (owner->get_target_dist() < radius && ZPLAYER->IsSwimming()) {
            return true;
        }
        timer -= dt;
        return timer > 0.0f;
    }

    void mine_charge::enter_state(const behavior_implementation<common>*)
    {
        set_state("MC_T_AttackStart01", 0.15f, NULL);
        timer = wait_time;
    }

    void mine_charge::update(F32 dt)
    {
        move_to(owner->get_target_pos(), dt, false, true, true);
    }

    void mine_home::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "MH_L_Return01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void mine_home::update(F32 dt)
    {
        move_to(owner->asset->pos, dt, false, true, true);
    }

    void mine_home::enter_state(const behavior_implementation<common>*)
    {
        set_state("MH_L_Return01", 0.15f, NULL);
    }

    void mine_home::setup()
    {
        npc_move::setup();
        owner->get_parameter("HomeRadius", &radius2, 2.0f);
        radius2 = xsqr(radius2);
    }

    bool mine_home::runnable(F32)
    {
        return xVec3Dist2(&owner->frame->mat.pos, &owner->asset->pos) > radius2;
    }

    void mine_explode::setup()
    {
        owner->get_parameter("AttackRadius", &radius, 4.0f);
        explode::setup();
    }

    void mine_explode::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        if (splash_type != -1) {
            zSplashEmit(splash_type, xEntGetFrame(owner)->pos);
        }
        if (globals.sceneCur->sceneID == IDTAG('N','I','0','3')) {
            hack_ni03_mine_damage_player(xEntGetFrame(owner)->pos);
            hurt_things = false;
        }
        explode::enter_state(prev_behavior);
    }

    bool mine_explode::runnable(F32)
    {
        return owner->get_target_dist() < radius;
    }

    void mine::type_setup()
    {
        splash_type = zSplashFindType("Mine Explode Splash");
    }

    mine::mine()
    {
        add_behavior(&idle_state, -1);
        add_behavior(&mine_home_state, -1);
        add_behavior(&mine_charge_state, -1);
        add_behavior(&rising_state, -1);
        add_behavior(&mine_explode_state, -1);
    }

    void mine::setup()
    {
        common::setup();
        commonFlags.cast_shadow = false;
        commonFlags.not_throw_target = true;
        rings_emitted = 0.0f;
    }

    void mine::update_npc(F32 dt)
    {
        common::update_npc(dt);
        xVec3 velocity = frame->mat.pos - frame->oldmat.pos;
        F32 speed = xsqrt(xsqr(velocity.x) + xsqr(velocity.y) + xsqr(velocity.z));
        if (!xfeq0(speed)) {
            xVec3 pos;
            xVec3Copy(&pos, &frame->mat.pos);
            pos.y += 0.18f;
            zEmitSwimRings(rings_emitted, pos, velocity, speed, dt);
        }
    }

    void mine::reset()
    {
        common::reset();
        commonFlags.cast_shadow = false;
        commonFlags.not_throw_target = true;
        rings_emitted = 0.0f;
    }
} // namespace zNPC
#endif
