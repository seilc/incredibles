#ifndef ZNPCPLAYERS_H
#define ZNPCPLAYERS_H

#include "zNPCCommon.h"
#include "zNPCFriendly.h"
#include "zNPCVelocipod.h"

namespace zNPC
{
    struct player : common
    {
#if IN_JUL19
        virtual xVec3 predict(F32 time) const = 0;
#else
        follow_spline_path follow_state;

        virtual void setup()
        {
            common::setup();
            commonFlags.not_throw_target = true;
        }

        virtual void reset()
        {
            common::reset();
            commonFlags.not_throw_target = true;
        }

        virtual void damage(const zCombatDamageInfo& damageInfo)
        {
            if (damageInfo.source != zHS_FIRE) {
                common::damage(damageInfo);
            }
        }

        xVec3 predict_foot(F32 time) const
        {
            return follow_state.get_future_position(time);
        }

        xVec3 predict(F32 time) const
        {
            xVec3 pos = follow_state.get_future_position(time);
            pos.y += bound.sph.r;
            return pos;
        }
#endif
    };

    struct health_hud : behavior_implementation<common>
    {
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32) { return true; }
        virtual bool exclusive() { return false; }
    };

    struct incrediball : player
    {
        idle idle_state;
#if IN_JUL19
        follow_spline_path follow_state;
#endif
        health_hud hud_state;
#if IN_JUL19
        xModelInstance* da_ball_model; // GUESSED NAME
#else
        xMat4x3 effect_mat;
#endif

        incrediball();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "incrediball"; }
#if IN_JUL19
        virtual xVec3 predict(F32 time) const { return follow_state.get_future_position(time); }
#else
        inline xVec3 predict(F32 time) const;
#endif
        virtual void render_npc();
#if !IN_JUL19
        virtual void damage(const zCombatDamageInfo& damageInfo);

        void regular_setup();
        static void render_inards_callback(void* context);
        void render_inards();
        void update_effect(F32 dt);
#endif
    };

    struct elastigirl : player
    {
        idle idle_state;
#if IN_JUL19
        follow_spline_path follow_state;
#endif
        health_hud hud_state;

        elastigirl();
#if IN_JUL19
        virtual const char* get_type_name() const { return "elastigirl"; }
        virtual xVec3 predict(F32) const { return frame->mat.pos; }
#else
        inline virtual const char* get_type_name() const;
        inline xVec3 predict(F32) const;
#endif
    };

#if !IN_JUL19
    struct ice_effect : behavior_implementation<common>
    {
        F32 predict_time; // GUESSED NAME

        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32) { return xEntIsVisible(owner) != 0; }
    };
#endif

    struct frozone : player
    {
        idle idle_state;
#if IN_JUL19
        follow_spline_path follow_state;
#endif
        health_hud hud_state;
#if !IN_JUL19
        ice_effect ice_state; // GUESSED NAME
#endif

        frozone();
#if !IN_JUL19
        virtual void setup();
#endif
        virtual const char* get_type_name() const { return "frozone"; }
#if IN_JUL19
        virtual xVec3 predict(F32 time) const { return follow_state.get_future_position(time); }
#else
        inline xVec3 predict(F32 time) const;
#endif
    };
} // namespace zNPC

#endif
