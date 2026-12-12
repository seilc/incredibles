#ifndef ZNPCMELEE_H
#define ZNPCMELEE_H

#include "zNPCCommon.h"
#include "zNPCBehavior.h"

struct zShrapnelAsset;
struct xFXRibbon;
struct xMarkerAsset;
struct pointer_asset;

extern F32 sProjBoundShift;

enum DeathType
{
    eDeathType_Fade,
    eDeathType_Explode
};

namespace zNPC
{
    struct Weapon;

    struct bot_jump : npc_move
    {
        zShrapnelAsset* land_shrapnel;

        U32 land_cb(xAnimTransition* tran, xAnimSingle* anim);
        U32 not_in_jump(xAnimTransition* tran, xAnimSingle* anim);
        U32 past_jump_apex(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(bot_jump, common, land_cb)
        BEHAVIOR_ANIM_CALLBACK(bot_jump, common, not_in_jump)
        BEHAVIOR_ANIM_CALLBACK(bot_jump, common, past_jump_apex)

        virtual const char* getName() { return "bot_jump"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual bool punchable() { return false; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct human_throwable : common
    {
        human_throwable() {}
        virtual ~human_throwable() {}
        virtual void scene_setup();
        virtual U32 get_throw_anim_code();
#if !IN_JUL19
        virtual void culling_changed();
#endif
    };

    struct projectile : move
    {
        S32 flags;
        S32 damageToDo;
        F32 default_bound_offset;
        xVec3 initial_velocity;
        F32 bilinear[2];
        xVec3 vel;
        xVec3 centerPos;
        xVec3 centerVel;
        xVec3 rotVec;
        F32 angVel;
        F32 koTimer;
        F32 koTime;
        xVec3 blendFromPos;
        xVec3 blendToPos;
        xQuat blendFromOri;
        xQuat blendToOri;
        F32 blendFactor;
        zShrapnelAsset* deathFrag;
        zShrapnelAsset* hitFrag;
        xFXRibbon* ribbon;
        U32 waistBone;
        DeathType deathType;
        xMat4x3 rootToDraw;

        static S32 staticFlags;
        static xVec3 rootOffset[2][2];
        static xQuat rootQuat[2][2];

        void localToWaist(xVec3* local, xVec3* world);
        void reset_position(bool checkRay);
        void reset_position(S32 b1, S32 b2, bool checkRay);
        void ray_check_from_player();
        void setHurtAndRewardFlags(zCombatDamageInfo& damageInfo);
        void set_state_landing(const xVec3& world_contact_pos);
        void initial_damage();

        virtual const char* getName() { return "projectile"; }
        virtual bool punchable() { return false; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct home : npc_move
    {
        bool ran;
        F32 inner_radius_2;
        F32 outer_radius_2;

        virtual const char* getName() { return "home"; }
        virtual void add_states(xAnimTable* table);
        virtual void setup();
        virtual void reset();
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
    };

    struct patrol_movepoints : npc_move
    {
        bool alert;
        bool can_patrol;
        bool stop_on_detect;
#if !IN_JUL19
        bool entered;
#endif
        F32 delay;
        xMarkerAsset* marker;
        xMovePoint* movepoint;

        virtual const char* getName() { return "patrol_movepoints"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void add_states(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void reset();
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
    };

    struct busy : move
    {
        bool enabled;
        bool can_be_busy;
        bool alert;
        U8 play_wait;

        U32 set_anim_speed(xAnimTransition* tran, xAnimSingle* anim);
        U32 is_player_detected(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(busy, common, set_anim_speed)
        BEHAVIOR_ANIM_CALLBACK(busy, common, is_player_detected)

        virtual const char* getName() { return "busy"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
    };

    struct scramble : npc_move
    {
        bool enabled;
        bool been_done;
        bool performed_action;
        U8 play_anim;
        pointer_asset* pointer;

        virtual const char* getName() { return "scramble"; }
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
    };

    struct defend : npc_move
    {
#if IN_JUL19
        bool move_to_set;
        U8 wait_count;
        xVec3 position;
        F32 detect_radius;

        U32 move_to_defend(xAnimTransition* tran, xAnimSingle* anim);
        U32 has_arrived(xAnimTransition* tran, xAnimSingle* anim);
        U32 set_anim_speed(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(defend, common, move_to_defend)
        BEHAVIOR_ANIM_CALLBACK(defend, common, has_arrived)
        BEHAVIOR_ANIM_CALLBACK(defend, common, set_anim_speed)
#endif
        virtual const char* getName() { return "defend"; }
        virtual void add_states(xAnimTable* table);
#if IN_JUL19
        virtual void add_transitions(xAnimTable* table);
        virtual void setup();
#endif
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
    };

    struct carry : behavior_implementation<common>
    {
        bool entered;
        xVec3 prevCenter;
        xEnt* throwTarget;

        carry() { entered = false; }

        virtual const char* getName() { return "carry"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
    };

#if IN_JUL19
    struct ledge_thrown : behavior_implementation<common>
    {
        // GUESSED NAMES
        xVec3 direction;
        xVec3 start_position;
        bool below_hand;
        bool falling;

        ledge_thrown();

        virtual const char* getName() { return "ledge_thrown"; }
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        void UpdatePosition(F32 dt);
        void UpdatePositionFalling(F32 dt);
        void UpdateRotation(F32 dt);
    };
#endif

    struct run_attack : move
    {
        bool has_attacked;
        bool entered;
        bool dancing;
        bool player_above;
        bool player_attackable;
        F32 current_wait_time;
        F32 wait_time;
        F32 attack_radius;
        F32 above_attack_radius;
        F32 start_attack_delay;

        U32 wait_cb(xAnimTransition* tran, xAnimSingle* anim);
        void random_chooser(xAnimPlay* play, xAnimState* state);
        U32 is_player_attackable(xAnimTransition* tran, xAnimSingle* anim);
        U32 player_hit(xAnimTransition* tran, xAnimSingle* anim);
        U32 player_attackable_above(xAnimTransition* tran, xAnimSingle* anim);
        U32 set_dance(xAnimTransition* tran, xAnimSingle* anim);
        U32 done_dance(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(run_attack, common, wait_cb)
        BEHAVIOR_ANIM_CALLBACK(run_attack, common, is_player_attackable)
        BEHAVIOR_ANIM_CALLBACK(run_attack, common, player_hit)
        BEHAVIOR_ANIM_CALLBACK(run_attack, common, player_attackable_above)
        BEHAVIOR_ANIM_CALLBACK(run_attack, common, set_dance)
        BEHAVIOR_ANIM_CALLBACK(run_attack, common, done_dance)

        static void anrandom_chooser(xAnimPlay* play, xAnimState* state, void* object)
        {
            ((run_attack*)object)->random_chooser(play, state);
        }

        virtual const char* getName() { return "run_attack"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
    };

    struct npc_jump : npc_move
    {
        bool face_dir;
        F32 dust_emit_remaining;
        F32 dust_time;

        U32 land_cb(xAnimTransition* tran, xAnimSingle* anim);
        U32 not_in_jump(xAnimTransition* tran, xAnimSingle* anim);
        U32 past_jump_apex(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(npc_jump, common, land_cb)
        BEHAVIOR_ANIM_CALLBACK(npc_jump, common, not_in_jump)
        BEHAVIOR_ANIM_CALLBACK(npc_jump, common, past_jump_apex)

        virtual const char* getName() { return "npc_jump"; }
        virtual bool punchable() { return false; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual void update(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool grabbable(GrabType grabType);
    };

    struct stuck : npc_move
    {
        virtual const char* getName() { return "stuck"; }
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void update(F32 dt);
    };

    struct on_edge : npc_move
    {
        virtual const char* getName() { return "on_edge"; }
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void update(F32 dt);
    };

    struct taunt : npc_move
    {
        bool player_hit;

        virtual const char* getName() { return "taunt"; }
        virtual void setup();
        virtual void reset();
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void add_states(xAnimTable* table);
        virtual void exit_state();
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
    };

    struct back_away : npc_move
    {
        bool ran;
        F32 too_close_radius;
        F32 too_far_radius;

        virtual const char* getName() { return "back_away"; }
        virtual F32 delay() { return 0.2f; }
        virtual void add_states(xAnimTable* table);
        virtual void reset();
        virtual void setup();
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void update(F32 dt);
    };

    struct chase_base : npc_move
    {
        F32 detect_radius;
        F32 chase_radius;

        virtual const char* getName() { return "chase_base"; }
        virtual void setup();
        virtual bool runnable(F32 dt);
    };

    struct chase : chase_base
    {
        virtual const char* getName() { return "chase"; }
        virtual F32 delay() { return 0.2f; }
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void update(F32 dt);
        virtual bool grabbable(GrabType grabType);
    };

    struct double_chase : chase
    {
        F32 detect_radius2;
        F32 chase_radius2;

        virtual void setup();
        virtual bool runnable(F32 dt);
    };

    struct anim_chase : chase
    {
        bool go;

        static U32 anstarted(xAnimTransition* tran, xAnimSingle* anim, void* object); // UNUSED

        virtual const char* getName() { return "anim_chase"; }
        virtual void add_states(xAnimTable* table); // UNUSED
    };

    struct slow_approach : npc_move
    {
        F32 approach_radius;
        F32 too_close_radius;

        virtual const char* getName() { return "slow_approach"; }
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void setup();
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
    };

    struct melee : human_throwable
    {
        home home_state;
        patrol_movepoints patrol_state;
        busy busy_state;
        scramble scramble_state;
        defend defend_state;
        carry carry_state;
        run_attack run_attack_state;
        take_damage take_damage_state;
        projectile projectile_state;
#if IN_JUL19
        ledge_thrown ledge_thrown_state; // GUESSED NAME
#endif
        npc_jump npc_jump_state;
        stuck stuck_state;
        on_edge on_edge_state;
        taunt taunt_state;
        chase chase_state;
        slow_approach slow_approach_state;
        Weapon* weapon;

        melee();
        virtual const char* get_type_name() const { return "human|melee"; }
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
    };
} // namespace zNPC

#endif
