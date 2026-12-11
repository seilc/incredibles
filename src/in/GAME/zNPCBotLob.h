#ifndef ZNPCBOTLOB_H
#define ZNPCBOTLOB_H

#include "zCombat.h"
#include "zNPCLobber.h"
#include "zNPCRobotBehavior.h"

namespace z
{
    struct shell_type;
}

struct zShrapnelAsset;

namespace zNPC
{
    struct bot_lob : lob_generic<move>
    {
        S32 max_lob_count;
        S32 lob_count;
        F32 lob_speed;
        F32 aim_radius;
        bot_sleep* sleep_state;
        bool running;

        static z::shell_type* proj_type;

        bot_lob(bot_sleep* sleep, array<flash_bone>* bones) : lob_generic<move>(bones)
        {
            sleep_state = sleep;
        }

        void update_lob_count();
        U32 lob_bomb(xAnimTransition*, xAnimSingle*);
        void lob_effect(S32 index);

        BEHAVIOR_ANIM_CALLBACK(bot_lob, common, lob_bomb)
        BEHAVIOR_ANIM_CALLBACK(bot_lob, common, start_attack)
        BEHAVIOR_ANIM_CALLBACK(bot_lob, common, can_shoot_player)

        virtual const char* getName() { return "bot_lob"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void setup();
        virtual void exit();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType) { return false; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void launch(const xVec3& bomb_pos);
        virtual void launch();
    };

    struct water_lob : bot_lob
    {
        water_lob(array<flash_bone>* bones) : bot_lob(NULL, bones)
        {
        }

        U32 fire(xAnimTransition*, xAnimSingle*);

        BEHAVIOR_ANIM_CALLBACK(water_lob, common, fire)

        virtual const char* getName() { return "water_lob"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct water_idle : behavior_implementation<common>
    {
        virtual bool runnable(F32) { return true; }
        virtual const char* getName() { return "turret_idle"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct water_death : behavior_implementation<common>
    {
        zShrapnelAsset* shrapnel;
        F32 timer;
        F32 explode_delay;
        F32 gravity;
        F32 velocity;
        F32 y_surface;
        S32 explode_splash;

        virtual bool runnable(F32) { return owner->get_combat()->currentHitPoints <= 0; }
        virtual const char* getName() { return "water_idle"; }
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct bot_lob_water : common
    {
        water_lob lob_state;
        water_idle idle_state;
        water_death death_state;
        array<flash_bone> flash_bones;

        bot_lob_water();
        virtual void setup();
        virtual const char* get_type_name() const { return "bot|lob_water"; }
    };
} // namespace zNPC

#endif
