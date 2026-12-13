#ifndef ZNPCCAR_H
#define ZNPCCAR_H

#include "zNPCCommon.h"
#include "zNPCBehavior.h"
#include "zNPCVelocipod.h"

#if IN_JUL19
class xIm3DHelperQuadBuffer;
#endif

namespace zNPC
{
    struct car;

    struct CarStop : behavior_implementation<common>
    {
        bool isStopped;
        F32 timer;
        car* pCar;
        F32 oldSpeed;
        RwTexture* streakTexture;
        F32 xSize;
        F32 ySize;
        xSndGroupHandle brakesNoiseGroup;
        xSndGroupHandle crashNoiseGroup;

        static xResponseCurve curve;

        CarStop()
        {
            pCar = NULL;
            reset();
        }

        virtual const char* getName() { return "CarStop"; }
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        void emitSurfaceDecal(const xVec3& loc);
    };

#define MAX_BRAKE_LIGHTS 2 // GUESSED NAME

    struct BrakeLights : behavior_implementation<common>
    {
        xVec3 lightOffset[MAX_BRAKE_LIGHTS];
        S32 lightCount;
        F32 halfWidth;
        F32 halfHeight;
        bool slowing;

#if IN_JUL19
        static xIm3DHelperQuadBuffer quadBuffer;
#endif

        virtual void update(F32 dt);
        virtual void setup();
        virtual void exit();
        virtual void render_extra();
        virtual bool runnable(F32 dt);
        virtual bool exclusive() { return false; }
        virtual void reset() { slowing = false; }
        virtual const char* getName() { return "BrakeLights"; }

        void slowing_down()
        {
            slowing = true;
        }
    };

    struct CarDrive : follow_movepoints
    {
        bool at_end;

        CarDrive();
        virtual const char* getName() { return "CarDrive"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                  U32 toParamWidgetID);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32) { return true; }
        virtual bool exclusive() { return true; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        virtual void set_speed(F32 speed)
        {
            follow_movepoints::set_speed(speed);
        }

        bool at_end_of_movepoints()
        {
            return at_end;
        }
    };

    struct car : common
    {
        F32 initialSpeed;
        F32 emit_remaining;
        CarStop carStopState;
        BrakeLights carBrakeLightsState;
        exclusive_spline_path carFollowSplinePathState;
        CarDrive carDriveState;
        bool prevDriving;
        xVec3 exhaustPos;
        xVec3 lastPositionSmoke;
        F32 intensityFactor;
        F32 active_radius;
        F32 pitchModifier;
        F32 prevSpeed;
        F32 inner_slow_radius;
        F32 outer_slow_radius;
        F32 move_speed;
        xSndGroupHandle engineNoiseGroup;
        iSndHandle engineNoise;
        xSndGroupHandle gearShiftNoiseGroup;
        xSphere collisionSphere;
        bool has_started;

        car();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual void scene_setup();
        virtual bool system_event(xBase* pFrom, xBase* pTo, U32 toEvent, const F32* toParam, xBase* to_parawidget,
                                  U32 to_parawidget_id);
        virtual const char* get_type_name() const { return "dash|car"; }
        virtual void add_states(xAnimTable* pTable);
        virtual void reset();
        virtual void damage(const zCombatDamageInfo& damageInfo);
        virtual void move();

        void emitExhaust(F32 dt);

        void SetSpeed(F32 speed)
        {
            carDriveState.set_speed(speed);
        }

        F32 GetSpeed()
        {
            return carDriveState.get_speed();
        }

        bool driving()
        {
            return get_current_behavior() == &carDriveState || get_current_behavior() == &carFollowSplinePathState;
        }

        F32 get_active_radius()
        {
            return active_radius;
        }

        bool started() const
        {
            return has_started;
        }
    };
} // namespace zNPC

#endif
