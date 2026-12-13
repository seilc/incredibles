#ifndef ZNPCMINE_H
#define ZNPCMINE_H

#include "zNPCCommon.h"
#include "zNPCFriendly.h"
#include "zNPCRobotBehavior.h"

namespace zNPC
{
#if IN_JUL19
    struct mine_idle : behavior_implementation<common>
    {
        virtual const char* getName() { return "mine_idle"; }
        virtual bool runnable(F32 dt);
    };

    struct mine_alert : npc_move
    {
        static bool static_setup(common* owner);

        virtual const char* getName() { return "mine_alert"; }
        virtual void setup();
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual bool runnable(F32 dt);
        virtual void update(F32 dt);
    };

    struct mine_explode : behavior_implementation<common>
    {
        bool m_bReady; // GUESSED NAME

        virtual const char* getName() { return "mine_explode"; }
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void update(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct mine : common
    {
        // GUESSED NAMES
        S16 m_nAttackDamagePoints;
        F32 m_fAlertRadius;
        F32 m_fAttackRadius;
        mine_idle mine_idle_state;
        mine_alert mine_alert_state;

        mine_explode mine_explode_state;
        shrapnel_death shrapnel_death_state; // GUESSED NAME

        static const char* m_apszAnimName[];
        static bool m_bDebugDrawActivateSphere;

        mine();
        static bool static_setup();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "bot|mine"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void debug_render();
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                  U32 toParamWidgetID);

        F32 getAlertRadius() { return m_fAlertRadius; }
        F32 getAttackRadius() { return m_fAttackRadius; }
    };
#else
    struct initial_anim : behavior_implementation<common>
    {
        F32 timer;

        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct mine_charge : npc_move
    {
        F32 radius;
        F32 timer;
        F32 wait_time;

        virtual const char* getName() { return "mine_charge"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct mine_home : npc_move
    {
        F32 radius2;

        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct mine_explode : explode
    {
        F32 radius;

        virtual const char* getName() { return "mine_explode"; }
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct mine : common
    {
        idle idle_state;
        mine_home mine_home_state;
        mine_charge mine_charge_state;
        initial_anim rising_state;
        mine_explode mine_explode_state;
        F32 rings_emitted;

        mine();
        static void type_setup();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "bot|mine"; }
        virtual void reset();
    };
#endif
} // namespace zNPC

#endif
