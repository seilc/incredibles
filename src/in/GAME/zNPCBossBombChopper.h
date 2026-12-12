#ifndef ZNPCBOSSBOMBCHOPPER_H
#define ZNPCBOSSBOMBCHOPPER_H

#include "zNPCCommon.h"
#include "zNPCBehavior.h"
#include "zNPCBehaviorFX.h"
#include "zNPCVelocipod.h"
#if IN_JUL19 || IN_SEP12 || IN_SEP13
#include "zNPCRobotBehavior.h"
#endif

namespace zNPC
{
    struct boss_bomb_chopper;

    void set_states(behavior_implementation<common>* state, boss_bomb_chopper* chopper, const char* new_state,
                    F32 blend, xModelInstance* model);
    void set_states(behavior_implementation<common>* state, boss_bomb_chopper* chopper, const char* new_state,
                    F32 blend, F32 dest_time, xModelInstance* model);

    struct chopper_follow_movepoints : follow_movepoints
    {
        bool move;
        bool run;
        bool sideways_orient;

        virtual const char* getName() { return "chopper_follow_movepoints"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual bool exclusive() { return true; }
        virtual void setup()
        {
            run = false;
            follow_movepoints::setup();
        }
        virtual void reset()
        {
            run = false;
            follow_movepoints::reset();
        }
        virtual bool runnable(F32 dt) { return run; }
        virtual void set_state(const char* new_state, F32 blend, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, model);
        }
        virtual void set_state(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, dest_time, model);
        }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void get_next_movepoint();
        virtual void get_orientation(xMat3x3* mat, F32 distance);
        virtual void delayed_run() { run = true; }

        void start(bool sideways);
    };

    struct chopper_lob : move
    {
        F32 in_front_distance;
        F32 wait_time;
        F32 fuse_time;
        F32 timer;
        F32 flash_emit_remaining;
        F32 total_flash_time;
        F32 flash_time;
        S32 lob_count;
        xModelTag tag;
        xModelInstance*& bomb_voyage_model;
        xVec3 bomb_pos_start;
        xVec3 bomb_pos_end;
        bool firing;
        xVec3 target_dir;
        U32 bomb_ids[3];

        chopper_lob(xModelInstance*& model) : bomb_voyage_model(model)
        {
        }

        virtual const char* getName() { return "chopper_lob"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void set_state(const char* new_state, F32 blend, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, model);
        }
        virtual void set_state(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, dest_time, model);
        }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        U32 oriented(xAnimTransition* tran, xAnimSingle* anim);
        U32 fire(xAnimTransition* tran, xAnimSingle* anim);
        U32 fire_cb(xAnimTransition* tran, xAnimSingle* anim);
        U32 done(xAnimTransition* tran, xAnimSingle* anim);
        U32 done_cb(xAnimTransition* tran, xAnimSingle* anim);
        void detonate();
        void start(F32 fuse, F32 wait);

        BEHAVIOR_ANIM_CALLBACK(chopper_lob, common, oriented)
        BEHAVIOR_ANIM_CALLBACK(chopper_lob, common, fire)
        BEHAVIOR_ANIM_CALLBACK(chopper_lob, common, fire_cb)
        BEHAVIOR_ANIM_CALLBACK(chopper_lob, common, done)
        BEHAVIOR_ANIM_CALLBACK(chopper_lob, common, done_cb)
    };

    struct chopper_rocket : move
    {
        F32 wait_time;
#if !IN_JUL19
        F32 rocket_speed;
#endif
        F32 rocket_turn_speed;
        F32 timer;
        S32 rocket_count;
        S32 max_rocket_count;
        xModelTag tag[2];
        bool second_rocket_enabled;

        virtual const char* getName() { return "chopper_rocket"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void set_state(const char* new_state, F32 blend, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, model);
        }
        virtual void set_state(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, dest_time, model);
        }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        U32 oriented(xAnimTransition* tran, xAnimSingle* anim);
        U32 fire(xAnimTransition* tran, xAnimSingle* anim);
        U32 fire_cb(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19
        void start(F32 turn_speed, F32 wait);
#else
        void start(F32 speed, F32 turn_speed, F32 wait);
#endif

        void disable_second_rocket()
        {
            second_rocket_enabled = false;
        }

        BEHAVIOR_ANIM_CALLBACK(chopper_rocket, common, oriented)
        BEHAVIOR_ANIM_CALLBACK(chopper_rocket, common, fire)
        BEHAVIOR_ANIM_CALLBACK(chopper_rocket, common, fire_cb)
    };

    struct chopper_laser : move
    {
        enum laser_state
        {
            CLOSE_DOOR,
            SPIN_UP,
            FIRE,
            SPIN_DOWN,
            DONE
        } state;
        bone_container<auto_laser_bone> laser_bones;
        bone_container<aim_bone> aim_bones;
        F32 angle;
        F32 timer;
        F32 spin_time;
        F32 fire_time;
        F32 max_rot_speed;
        F32 rot_speed;
        F32 attack_time;
        F32 period;
        F32 floor_offset;
        xRot rot;
        xVec3 target_dir;

        virtual const char* getName() { return "chopper_laser"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void init();
        virtual bool runnable(F32 dt);
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
        virtual void set_state(const char* new_state, F32 blend, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, model);
        }
        virtual void set_state(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, dest_time, model);
        }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        U32 closed_cb(xAnimTransition* tran, xAnimSingle* anim);
        void aim(F32 target_angle, F32 dt);
        bool is_aimed();
        void start(F32 new_period, F32 new_attack_time);

        BEHAVIOR_ANIM_CALLBACK(chopper_laser, common, closed_cb)
    };

    struct chopper_damage : behavior_implementation<common>
    {
        bool run;
        xModelInstance*& bomb_voyage_model;

        chopper_damage(xModelInstance*& model) : bomb_voyage_model(model)
        {
        }

        virtual const char* getName() { return "chopper_damage"; }
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void set_state(const char* new_state, F32 blend, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, model);
        }
        virtual void set_state(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
        {
            set_states(this, (boss_bomb_chopper*)owner, new_state, blend, dest_time, model);
        }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    struct manual_explode : explode
    {
        virtual const char* getName() { return "manual_explode"; }
        virtual bool damage(zCombatDamageInfo& damageInfo);
    };
#else
    struct dummy_death : behavior_implementation<common>
    {
        virtual bool runnable(F32 dt) { return false; }
    };
#endif

    struct chopper_attack
    {
        bool move;

        chopper_attack(common* npc, const char* name, S32 stage);

        virtual bool move_before() { return move; }
        virtual void start() = 0;
        virtual bool face_sideways() { return false; }
    };

    struct chopper_stage
    {
        S32 attack_count;
        chopper_attack* attacks[3];
    };

    struct boss_bomb_chopper : flying_npc_generic<common>
    {
        bool is_invincible;
        chopper_stage stages[6];
        S32 current_stage;
        S32 current_attack;
        xModelInstance* bomb_voyage_model;
        xModelTag weakpoints[6];
        F32 smoke_emit_remaining[5];
        xVec3 prev_weakpoint_pos[5];
        xVec3 target_pos;
        chopper_follow_movepoints follow_movepoints_state;
        chopper_lob lob_state;
        chopper_rocket rocket_state;
        chopper_damage damage_state;
        chopper_laser laser_state;
#if IN_JUL19 || IN_SEP12 || IN_SEP13
        manual_explode explode_state;
#else
        dummy_death explode_state;
#endif
        bone_container<blade_bone> blade_bones;
        bone_container<flashing_light_bone> light_bones;
        hover_bob bob_state;

        static boss_bomb_chopper* chopper;

        boss_bomb_chopper();
        virtual void update_npc(F32 dt);
        virtual void init_npc(xEntAsset* asset);
        virtual void setup();
        virtual void activate();
        virtual void deactivate();
        virtual const char* get_type_name() const { return "boss|bomb_voyage_chopper"; }
        virtual void BehaviorUpdate(F32 dt);
        virtual void reset();
        virtual void render_npc();
        virtual void damage(const zCombatDamageInfo& damageInfo);
#if !IN_JUL19
        virtual void kill(bool still_collide = false);
#endif

        void set_init_state();

        static void static_scene_init();
        static xFactoryInst* create(S32 who, RyzMemGrow* grow, void*);
    };

    inline void set_states(behavior_implementation<common>* state, boss_bomb_chopper* chopper, const char* new_state,
                           F32 blend, xModelInstance* model)
    {
        state->behavior::set_state(new_state, blend, chopper->model);
        state->behavior::set_state(new_state, blend, chopper->bomb_voyage_model);
    }

    inline void set_states(behavior_implementation<common>* state, boss_bomb_chopper* chopper, const char* new_state,
                           F32 blend, F32 dest_time, xModelInstance* model)
    {
        state->behavior::set_state(new_state, blend, dest_time, chopper->model);
        state->behavior::set_state(new_state, blend, dest_time, chopper->bomb_voyage_model);
    }
} // namespace zNPC

#endif
