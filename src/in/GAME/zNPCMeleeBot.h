#ifndef ZNPCMELEEBOT_H
#define ZNPCMELEEBOT_H

#include "zNPCMelee.h"
#include "zNPCRobotBehavior.h"
#include "zNPCSmoke.h"

namespace zNPC
{
    struct melee_charge : charge_attack
    {
        F32 attack_timer;
        iSndHandle scan_noise;

        static xSndGroupHandle scan_noise_group;

        virtual const char* getName() { return "melee_charge"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();

        virtual bool runnable(F32 dt)
        {
            attack_timer -= dt;
            return charge_attack::runnable(dt);
        }

        virtual void reset()
        {
            attack_timer = HUGE;
            charge_attack::reset();
        }

        U32 start_scan_cb(xAnimTransition* tran, xAnimSingle* anim);
        U32 end_scan_cb(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(melee_charge, common, attack_start)
        BEHAVIOR_ANIM_CALLBACK(melee_charge, common, attack_finished)
        BEHAVIOR_ANIM_CALLBACK(melee_charge, common, start_scan_cb)
        BEHAVIOR_ANIM_CALLBACK(melee_charge, common, facing_player)
        BEHAVIOR_ANIM_CALLBACK(melee_charge, common, end_scan_cb)
    };

    struct pickup_react : npc_move
    {
        F32 spin_timer;
        F32 max_timer;
        F32 knockback;
        F32 old_speed;
        F32 backup_distance;
        xVec3 target_pos;

        virtual const char* getName() { return "pickup_react"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual bool runnable(F32 dt);
        virtual void update(F32 dt);
        virtual void reset();
        virtual void setup();

        void pickup_attempt();
    };

    struct melee_bot : common
    {
        struct fx_context;

        home home_state;
        melee_charge charge_attack_state;
        player_hit_react player_hit_state;
        patrol_return patrol_return_state;
        bot_sleep bot_sleep_state;
        static_jump bot_jump_state;
        stuck stuck_state;
        on_edge on_edge_state;
        auto_orient_physics ball_physics_state;
        launch_death launch_death_state;
        timebomb_death timebomb_death_state;
        explode explode_state;
        pickup_react pickup_state;
        NPCSmokeBehavior NPCSmokeBehaviorState;
        F32 away_speed;
        S32 carry_damage;
        F32 damage_timer;
        fx_context* fx;

        static const xBallPhysicsProperties physics_properties;
        static fx_context* fx_buffer;
        static fx_context* fx_stack;

        static void type_scene_enter();
        static void type_setup();
        static void type_reset();

        melee_bot();

        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual void scene_setup();
        virtual void render_extra();
        virtual void destroy();
        virtual void activate();
        virtual void deactivate();
        virtual const char* get_type_name() const { return "bot|melee"; }
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count);
        virtual void reset();
        virtual void render_npc();
        virtual bool static_object_carry() { return true; }
        virtual bool grabbable(GrabType grabType);
        virtual void culling_changed();

        void render_with_simple_shadow();
        static void create_fx(xModelInstance* model);
        static void destroy_fx();
        static void reset_fx();
        static void create_flat_laser_atomic(xModelInstance* model);
        void refresh_fx();
        void activate_fx();
        void deactivate_fx();
        void refresh_models();
        void setup_dust();
        void setup_blur();
        void update_blur(F32 dt);
        void emit_dust(F32 force);
        void anim_blades(const xQuat& quat);
        void refresh_blur();
        void activate_scan();
        void deactivate_scan();
        void start_scan();
        void stop_scan();
        void update_scan(F32 dt);
        void prepare_render_scan();
        void render_scan();
        void render_blur();
    };
} // namespace zNPC

#endif
