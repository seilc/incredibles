#ifndef ZNPCMELEESHIELDED_H
#define ZNPCMELEESHIELDED_H

#include "zNPCMelee.h"

namespace zNPC
{
    struct shield : xEnt, behavior_implementation<common>
    {
        xMat4x3 mat;
        bool shielded;
        zShrapnelAsset* shrapnel;
        S32 shield_damage;
        F32 emit_remaining;
        F32 offset;
        F32 shift;
        xVec3 start;
        xVec3 end;
        xVec3 right;

        shield() {}

        virtual const char* getName() { return "shield"; }
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return shielded; }
        virtual void setup();
        virtual void reset();
        virtual void update(F32 dt);
        virtual bool damage(zCombatDamageInfo& damageInfo);
#if !IN_JUL19
        virtual void kill();
#endif

        void destroy();
        void get_hit_position(xVec3& pos, xVec3& dir);
        void player_collide();
        void ent_system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                              U32 toParamWidgetID);

        bool isShielded() { return shielded; }
        common* get_owner() { return owner; }
    };

    struct shield_protect : npc_move
    {
        shield& owners_shield;
        F32 high_block_radius;
        F32 high_block_height;

        shield_protect(shield& s) : owners_shield(s) {}

        virtual const char* getName() { return "shield_protect"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt) { return owners_shield.runnable(dt); }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        U32 high_block(xAnimTransition* tran, xAnimSingle* anim);
        U32 dont_high_block(xAnimTransition* tran, xAnimSingle* anim);
        U32 arrived(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(shield_protect, common, dont_high_block)
        BEHAVIOR_ANIM_CALLBACK(shield_protect, common, high_block)
        BEHAVIOR_ANIM_CALLBACK(shield_protect, common, arrived)
    };

    struct melee_shielded : melee
    {
        shield_protect protect_state;
        shield shield_state;

        melee_shielded();
        virtual void setup();
        virtual const char* get_type_name() const { return "human|melee_shielded"; }
        virtual void reset();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        virtual bool giveBonus() { return !shield_state.isShielded(); }
#endif
    };
} // namespace zNPC

#endif
