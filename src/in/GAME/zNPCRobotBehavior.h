#ifndef ZNPCROBOTBEHAVIOR_H
#define ZNPCROBOTBEHAVIOR_H

#include "zNPCCommon.h"
#include "zNPCBehaviorFX.h"
#include "xSnd.h"
#include "xBallPhysics.h"
#include "xDecal.h"

struct zShrapnelAsset;

namespace zNPC
{
#if IN_JUL19
    U32 RobotDestroyCB(xEnt* object, void*);
#else
    U32 RobotDestroyCB(xEnt* object, void*, bool);
#endif

    struct static_jump : npc_move
    {
        U32 anim_flags;

        static_jump(U32 flags)
        {
            anim_flags = flags;
        }

        virtual const char* getName() { return "static_jump"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
    };

    struct explode;
    struct fire;

    struct timebomb_death : behavior_implementation<common>
    {
        S8 which_bone;
        F32 explode_timer;
        F32 max_timer;
#if IN_JUL19
        F32 light_height; // GUESSED NAME
        F32 light_width; // GUESSED NAME
#endif
        F32 flash_timer;
        explode* explode_state;
#if IN_JUL19
        xVec3 bone_offset;
        RwRaster* light_raster; // GUESSED NAME
        xSndGroupHandle beep_group;
#else
        xSndGroupHandle beep_group;
        xModelInstance* eye_model;
        xVec3 bone_offset;
#endif

        timebomb_death(explode* e)
        {
            explode_state = e;
        }

        virtual const char* getName() { return "timebomb_death"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
#if !IN_JUL19
        virtual void exit();
#endif
        virtual void reset();
#if IN_JUL19
        virtual void render_extra();

        virtual bool runnable(F32)
        {
            return owner->get_combat()->currentHitPoints <= 0 && explode_timer > 0.0f;
        }
#else
        virtual void render();
        virtual bool runnable(F32 dt);
#endif
        virtual bool grabbable(GrabType) { return true; }
    };

    struct gunfire_death : timebomb_death
    {
        fire* fire_state;

        virtual const char* getName() { return "gunfire_death"; }
        virtual void setup(); // UNUSED
    };

    struct animbomb_death : timebomb_death
    {
        virtual const char* getName() { return "animbomb_death"; }
        virtual void add_states(xAnimTable* table); // UNUSED
    };

    struct ball_physics;

    struct physics_death : behavior_implementation<common>
    {
        bool landed;
        bool run;
        bool bounce;
        F32 dust_emit_time;
        F32 dust_emit_remaining;
        xVec3 hit_velocity;
        ball_physics* physics;

        static xDecal::emit_context context;

        physics_death(ball_physics* p)
        {
            physics = p;
        }

        virtual const char* getName() { return "physics_death"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType) { return false; }

        static void static_setup();
        bool have_landed();
    };

    struct launch_death : physics_death
    {
        launch_death(ball_physics* p) : physics_death(p) {}

        virtual const char* getName() { return "physics_death"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
    };

    struct fall_death : physics_death
    {
        xVec3 par_offset;
        S32 num_pieces;
        zShrapnelAsset* hit_shrapnel;
        zShrapnelAsset* land_shrapnel;

        // GUESSED NAMES: args
        fall_death(ball_physics* p, S32 pieces) : physics_death(p)
        {
            num_pieces = pieces;
        }

        virtual const char* getName() { return "fall_death"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual void reset_effects();
        virtual void enter_effects();

        U32 landed_check(xAnimTransition* tran, xAnimSingle* anim);
        U32 landedCB(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(fall_death, common, landedCB)
        BEHAVIOR_ANIM_CALLBACK(fall_death, common, landed_check)
    };

    struct fall_swap_death : fall_death
    {
        fall_swap_death(ball_physics* p) : fall_death(p, 1) {} // GUESSED NAME

        virtual void reset_effects();
        virtual void enter_effects();
    };

    struct ball_physics : behavior_implementation<common>, xBallPhysics
    {
        bool run;
        bool bounce;

        ball_physics(const xBallPhysicsProperties& properties) : xBallPhysics(properties) {}

        virtual const char* getName() { return "ball_physics"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return run; }
        virtual bool collided(const xSweptSphere& sws);

        void give_velocity(const xVec3& velocity);
        void use(bool on);

        bool stationary()
        {
            return !live;
        }

        xVec3 get_normal()
        {
            return xBallPhysics::get_normal();
        }
    };

    struct auto_orient_physics : ball_physics
    {
        F32 spring_speed;
        F32 spring_vel;
        F32 final_spin_speed;
        F32 timer;
        S32 settle_bounce_count;

        auto_orient_physics(const xBallPhysicsProperties& properties) : ball_physics(properties) {}

        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool collided(const xSweptSphere& sws);
    };

    struct explode : shrapnel_death
    {
        F32 damage_radius;
        F32 damage_radius_2;
        F32 velocity_up;
        F32 velocity_away;
        S16 damage;
        bool hurt_things;
#if !IN_JUL19
        bool never_hurt_things;
#endif

        virtual const char* getName() { return "explode"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void setup();

#if !IN_JUL19
        virtual void reset()
        {
            shrapnel_death::reset();
            hurt_things = true;
        }
#endif

        void player_hit()
        {
            hurt_things = false;
        }
    };

#define MAX_EXHAUSTS 2

    struct engine_exhaust : behavior_implementation<common>
    {
        xModelInstance* model[MAX_EXHAUSTS];
        bool engine_on;
        S8 bones[MAX_EXHAUSTS];
        xVec3 effect_offset;
        xVec3 effect_pos[MAX_EXHAUSTS];
        F32 radius;

        ~engine_exhaust();

        virtual const char* getName() { return "engine_exhaust"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void render();
        virtual bool runnable(F32) { return engine_on; }
        virtual bool exclusive() { return false; }
        virtual void reset() { engine_on = false; }
        virtual void on(bool is_on) { engine_on = is_on; }
    };

    struct bot_sleep : behavior_implementation<common>
    {
        U32 anim_flag;
        F32 notice_radius;
        F32 run_timer;
        F32 outside_timer;
        F32 max_outside_timer;
        xSndGroupHandle sleep_noise_group;

        bot_sleep(U32 flag)
        {
            anim_flag = flag;
        }

        virtual const char* getName() { return "bot_sleep"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);

        void sleep(F32 time)
        {
            if (run_timer <= 0.0f) {
                run_timer = time;
            }
        }
    };

    struct random_patrol : npc_move
    {
        F32 patrol_radius;
        xVec3 current_point;

        virtual const char* getName() { return "random_patrol"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void setup();
        virtual bool runnable(F32) { return true; }

        void pick_new_spot();
    };

    struct patrol_return : random_patrol
    {
        bot_sleep* sleep_state;
        F32 defend_timer;
        F32 max_defend;
        F32 sleep_after_defend_time;

        patrol_return(bot_sleep* sleep)
        {
            sleep_state = sleep;
        }

        virtual const char* getName() { return "patrol_return"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
    };

    struct patrol_look : random_patrol
    {
        virtual const char* getName() { return "patrol_look"; }
        virtual void add_states(xAnimTable* table); // UNUSED

        static U32 anlook_doneCB(xAnimTransition* tran, xAnimSingle* anim, void* object); // UNUSED
        static U32 anlook_check(xAnimTransition* tran, xAnimSingle* anim, void* object); // UNUSED
    };

    struct random_leap : random_patrol
    {
        bool there_yet;

        virtual const char* getName() { return "random_leap"; }
        virtual void add_states(xAnimTable* table); // UNUSED
    };

    struct react : npc_move
    {
        bool run;
        bool entered;
        xVec3 target_pos;
        const char* anim_name;
        union
        {
            const char* dist_param_name;
            F32 dist;
        };
        F32 old_speed;

        virtual const char* getName() { return "react"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);

        void move_away(const xVec3& away_dir);
    };

    struct hit_react_sleep : react
    {
        F32 sleep_time;
        U32 anim_flag;
        bot_sleep* sleep_state;

        virtual const char* getName() { return "hit_react_sleep"; }
        virtual void setup(); // UNUSED
    };

    struct hit_react_die : react
    {
        virtual const char* getName() { return "hit_react_die"; }
        virtual void add_states(xAnimTable* table); // UNUSED
    };

    struct player_hit_react : react
    {
        U32 anim_flag;
        const behavior_implementation<common>& attack;

        player_hit_react(const char* anim, const char* dist_param, U32 flag,
                         const behavior_implementation<common>& attack_behavior)
            : attack(attack_behavior)
        {
            anim_name = anim;
            dist_param_name = dist_param;
            anim_flag = flag;
        }

        virtual const char* getName() { return "player_hit_react"; }
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt);
    };

    struct bone_spin : behavior_implementation<common>
    {
        xQuat quat;
        xRot rot;
        S8 bone;

        virtual const char* getName() { return "bone_spin"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32) { return true; }
        virtual bool exclusive() { return false; }
        virtual void before_anim_matrices(xAnimPlay*, xQuat* pQuat, xVec3*, S32);
    };

    struct hit_react_armor : react
    {
        F32 timer;
        U32 anim_flag;
        bool hasRun;

        virtual const char* getName() { return "hit_react_armor"; }
        virtual void add_states(xAnimTable* table); // UNUSED
    };

    struct charge_attack : npc_move
    {
        F32 attack_radius;
        xVec3 desired_dpos;
        xVec3 old_pos;
        bool attacking;
        bool entered;
        F32 charge_distance;
        F32 charge_past;
        F32 charge_turn_speed;
        xSndGroupHandle charge_noise_group;

        virtual const char* getName() { return "charge_attack"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);

        bool prev_step_success();
        U32 attack_start(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack_finished(xAnimTransition* tran, xAnimSingle* anim);
        U32 facing_player(xAnimTransition* tran, xAnimSingle* anim);
    };
} // namespace zNPC

#endif
