#ifndef ZNPCCOMMON_H
#define ZNPCCOMMON_H

#include "xRand.h"
#include "zCombat.h"
#include "zNPC.h"
#include "zNPCGroup.h"
#include "zNPCNavigation.h"
#include "zBehavior.h"
#include "zNPCSenses.h"
#include "xShadowSimple.h"

struct zDuplicator;

namespace zNPC
{
    struct common : base
    {
        F32 move_speed_multiply;
        bool invincible;
        F32 near_target_radius;
        F32 mass;
        F32 cull_distance;
        group* group_data;
        struct
        {
            bool human : 1;
            bool cast_shadow : 1;
            bool complex_shadow : 1;
            bool active : 1;
            bool dying : 1;
            bool not_throw_target : 1;
            bool shouldGivePower : 1;
            bool hurtByPlayer : 1;

            bool carried : 1;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            bool pad2 : 7;
#else
            bool invincible : 1;
            bool pad2 : 6;
#endif

            bool pad3 : 8;

            U8 old_chkby : 8;
        } commonFlags;
        zDuplicator* duplicator;
        navigate* navigation_behavior;
        behavior_manager manager;
        Senses senses;
#if IN_JUL19 || IN_AUG05
        xShadowSimpleCache simpShadow_embedded;
#endif
        F32 shadow_radius;
#if IN_JUL19 || IN_AUG05
        xEntShadow entShadow_embedded;
#endif
        S16 incredi_power_points;
        S32 grab_bone;
        xVec3 grab_offset;

        common();
        virtual ~common();
        virtual void init_npc(xEntAsset* asset);
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual void scene_setup();
        virtual void render_extra();
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void activate();
        virtual void deactivate();
        virtual const char* get_type_name() const { return "other"; }
        virtual void BehaviorUpdate(F32 dt) {}
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void reset();
        virtual U32 get_throw_anim_code() { return 0; }
        virtual void render_npc();
        virtual bool static_object_carry() { return false; }
        virtual bool player_orient_carry() { return false; }
        virtual void damage(const zCombatDamageInfo& damageInfo);
        virtual void deliver_damage(const zCombatDamageInfo& damageInfo);
        virtual bool valid_damage(const zCombatDamageInfo& damageInfo);
#if IN_JUL19
        virtual void kill();
#else
        virtual void kill(bool still_collide = false);
#endif
        virtual bool grabbable(GrabType grabType);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        virtual bool giveBonus() { return true; }
#endif
        virtual bool punchable();
        virtual void culling_changed() {}
        virtual xEnt* get_target_ent() const { return senses.targetEnt; }
        virtual const xVec3& get_target_pos() const { return senses.targetPos; }
        virtual const xVec3& get_target_dir() const { return senses.targetDir; }
        virtual F32 get_target_dist() const { return senses.targetDist; }
        virtual const xVec2& get_target_dir_2d() const { return senses.targetDir2d; }
        virtual F32 get_target_dist_2d() const { return senses.targetDist2d; }
        virtual const xVec3& get_aim_pos() const { return senses.aimPos; }
        virtual const xVec3& get_aim_dir() const { return senses.aimDir; }
        virtual F32 get_aim_dist() const { return senses.aimDist; }
        virtual U8 get_target_priority() const { return 10; }
        virtual void debug_render();
        virtual void move() {}

        void apply_anim_physics();
        bool can_attack();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool can_attack_cinematic();
#endif
        void check_transient_damage();
        zCombat* get_combat();

        static void BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);

        void revive();
        void imminent_death();
        bool alive();
        S32 grabOffset(xVec3* offset);
        void set_shadow_strength(F32 percent);
        void set_update_cull();

        template <class T>
        void add_behavior(behavior_implementation<T>* new_behavior, S8 priority = -1)
        {
            manager.add_behavior(new_behavior, this, priority);
        }

        void remove_behavior(behavior* which)
        {
            manager.remove_behavior(which);
        }

        behavior* get_behavior(U32 type)
        {
            return manager.get_behavior(type);
        }

        behavior* get_current_behavior()
        {
            return manager.get_current_behavior();
        }

        const behavior* get_current_behavior() const
        {
            return manager.get_current_behavior();
        }

        void set_behavior(behavior* new_behavior)
        {
            manager.set_behavior(new_behavior);
        }

        void reset_behavior(behavior* new_behavior)
        {
            manager.reset_behavior(new_behavior);
        }

        bool is_human()
        {
            return commonFlags.human;
        }

        void attack()
        {
            if (group_data) {
                group_data->attack();
            }
        }

        void finished_attack()
        {
            if (group_data) {
                group_data->finished_attack();
            }
        }

        F32 get_mass()
        {
            return mass;
        }

        bool carried()
        {
            return commonFlags.carried;
        }
    };

    inline void group_attack::attack(common* owner)
    {
        attacking = true;
        owner->attack();
    }

    inline void group_attack::finished_attack(common* owner)
    {
        attacking = false;
        owner->finished_attack();
    }

    inline void group_attack::exit_state(common* owner)
    {
        if (attacking) {
            attacking = false;
            owner->finished_attack();
        }
    }

    void set_update_cull();
    void init_system();
} // namespace zNPC

#endif
