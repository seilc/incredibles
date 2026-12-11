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
        virtual void culling_changed();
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
        virtual void add_states(xAnimTable* table);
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

        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
    };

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
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void update(F32 dt);
    };

    struct on_edge : npc_move
    {
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void update(F32 dt);
    };

    struct taunt : npc_move
    {
        bool player_hit;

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

        virtual void setup();
        virtual bool runnable(F32 dt);
    };

    struct chase : chase_base
    {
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

    struct slow_approach : npc_move
    {
        F32 approach_radius;
        F32 too_close_radius;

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
        npc_jump npc_jump_state;
        stuck stuck_state;
        on_edge on_edge_state;
        taunt taunt_state;
        chase chase_state;
        slow_approach slow_approach_state;
        Weapon* weapon;

        melee();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
    };
} // namespace zNPC

#endif
