#ifndef ZNPCLOBBER_H
#define ZNPCLOBBER_H

#include "xEvent.h"
#include "zNPCCommon.h"
#include "zNPCBehavior.h"
#include "zNPCMelee.h"
#include "zNPCBehaviorFX.h"

namespace zNPC
{
    xVec3 get_lob_velocity(const xVec3& bomb_position, const xVec3& target_position, const xVec3& target_velocity,
                           F32 bomb_speed, F32 bomb_gravity);

    template <class T>
    struct firing_attack_generic : T
    {
        group_attack attacker;
        F32 facing_cos;
        bool facing_player;

        virtual void update(F32 dt)
        {
            xVec2 at = { 0.0f, 0.0f };
            at.x = owner->frame->mat.at.x;
            at.y = owner->frame->mat.at.z;
            at.normalize();
            facing_player = at.dot(owner->get_target_dir_2d()) >= facing_cos;
        }

        virtual void setup()
        {
            F32 angle;
            owner->get_parameter("FiringCone", &angle, 60.0f);
            angle = DEG2RAD(angle);
            facing_cos = icos(angle / 2.0f);
            facing_player = false;
            T::setup();
        }

        virtual void reset()
        {
            facing_player = false;
            T::reset();
        }

        U32 not_facing_player(xAnimTransition* tran, xAnimSingle* anim)
        {
            return !facing_player;
        }

        U32 is_facing_player(xAnimTransition* tran, xAnimSingle* anim)
        {
            return facing_player;
        }

        U32 can_shoot_player(xAnimTransition*, xAnimSingle*)
        {
            return facing_player && owner->senses.CanSeeTarget() && owner->can_attack();
        }
    };

    template <class T>
    struct lob_generic : firing_attack_generic<T>
    {
        bool use_tag;
        char* lob_anim;
        F32 inner_radius;
        F32 outer_radius;
        F32 last_dt;
        F32 delay;
        F32 in_front_distance;
        xVec3 direction;
        array<flash_bone>* flash_bones;
        xModelTag gun_tag;
        S32 gun;
        xVec3 gun_offset;

        lob_generic(array<flash_bone>* bones)
        {
            flash_bones = bones;
        }

        virtual const char* getName() { return "lob"; }
        virtual void exit_state()
        {
            attacker.exit_state(owner);
        }

        virtual bool system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                  xBase* to_param_widget, U32 to_param_widget_id)
        {
            switch (to_event) {
            case eEventSetShotDelay:
                delay = *to_param;
                break;
            }

            return false;
        }

        virtual void setup()
        {
            xVec3 sentinel = { -1234.5f, -1234.5f, -1234.5f };
            xVec3 pos;
            owner->get_parameter("GunPosition", &pos, sentinel);
            use_tag = !xVec3Equals(&pos, &sentinel);
            if (use_tag) {
                xModelTagSetup(&gun_tag, owner->model, &pos);
            } else {
                owner->get_parameter("GunOffset", &gun_offset, xVec3::m_Null);
                owner->get_parameter("GunBone", &gun, 0);
            }
            owner->get_parameter("LobDelayTime", &delay, 6.0f);
            owner->get_parameter("InFrontDistance", &in_front_distance, 0.0f);
            firing_attack_generic<T>::setup();
        }

        virtual void reset()
        {
            owner->get_parameter("LobDelayTime", &delay, 6.0f);
        }

        U32 start_attack(xAnimTransition*, xAnimSingle*)
        {
            attacker.attack(owner);
            return 0;
        }

        xVec3 get_gun_pos()
        {
            if (use_tag) {
                xVec3 pos;
                xModelTagEval(owner->model, &gun_tag, &pos);
                return pos;
            }
            return owner->get_bone_world_position_offset(gun, gun_offset);
        }
    };

    struct human_lob : lob_generic<move>
    {
        F32 wait;
        F32 blast_radius;
        S32 bomb_damage;
        F32 flash_time;
        F32 gravity;
        F32 total_flash_time;
        F32 emit_remaining;
        xVec3 bomb_pos_start;
        xVec3 bomb_pos_end;
        F32 lob_timeout;
        F32 retry_wait_time;

        human_lob() : lob_generic<move>(NULL)
        {
        }

        U32 lob_bomb(xAnimTransition*, xAnimSingle*);

        BEHAVIOR_ANIM_CALLBACK(human_lob, common, lob_bomb)
        BEHAVIOR_ANIM_CALLBACK(human_lob, common, start_attack)
        BEHAVIOR_ANIM_CALLBACK(human_lob, common, can_shoot_player)

        virtual const char* getName() { return "human_lob"; }
#if !IN_JUL19
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
#endif
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void launch();
    };

    struct lobber : human_throwable
    {
        patrol_movepoints patrol_movepoints_state;
        defend defend_state;
        carry carry_state;
        human_lob lob_state;
        run_attack run_attack_state;
        take_damage take_damage_state;
        projectile projectile_state;
        taunt taunt_state;
        on_edge on_edge_state;
        stuck stuck_state;
        home home_state;
        scramble scramble_state;
#if IN_JUL19
        ledge_thrown ledge_thrown_state; // GUESSED NAME
#endif
        npc_jump npc_jump_state;
        chase chase_state;
        busy busy_state;
        back_away back_away_state;

        lobber();
        virtual void setup();
        virtual const char* get_type_name() const { return "human|lobber"; }
    };
} // namespace zNPC

#endif
