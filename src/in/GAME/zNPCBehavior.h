#ifndef ZNPCBEHAVIOR_H
#define ZNPCBEHAVIOR_H

#include "zBehavior.h"

struct xMovePoint;

namespace zNPC {

struct common;

class move : public behavior_implementation<common>
{
public:
    virtual const char* getName() { return "move"; }
    virtual void setup();
    virtual void reset();

    bool is_facing_player(F32 min_facing_cos);
    F32 face_player(F32 dt, F32 turning_speed);
    F32 get_angle_difference(const xVec3* direction) const;
    void turn(F32 angle_difference);
    F32 turn_to_face(const xVec3* direction, F32 dt, F32 turning_speed = -1.0f);
    F32 apply_angle_diff(F32 angle_difference, F32 dt, F32 turning_speed);
    void accelerate(F32 dt, const xVec3& direction, bool change_anim_speed, F32 move_speed);
    void stop();

protected:
    F32 turn_speed;
    F32 move_speed;
    F32 min_speed;
    F32 acceleration;
    F32 speed;
};

class take_damage : public behavior_implementation<common>
{
public:
    take_damage()
    {
        hasBeenDamaged = false;
    }

    virtual void add_states(xAnimTable* table);
    virtual const char* getName() { return "take_damage"; }
    virtual void enter_state(const behavior_implementation<common>*);
    virtual void setup();
    virtual void reset();
    virtual bool runnable(F32 dt);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual bool grabbable(GrabType grabType);

private:
    bool hasBeenDamaged;
    xVec3 contact;
    xVec3 direction;
};

class follow_movepoints : public behavior_implementation<common>
{
public:
    bool orient;
    bool orient3d;
    bool stop;
    F32 mass_accel_adjust;
    F32 stop_distance_start;
    F32 speed_force;
    F32 angle_change;
    xMovePoint* movepoint;
    xMovePoint* next_movepoint;
    F32 speed;
    F32 velocity_blend_k;
    F32 orientation_blend_k;
    F32 velocity_v;
    F32 orientation_v;
    F32 arrive_threshold;
    F32 begin_turn_distance;
    F32 bank_force;
    F32 bank;
    F32 bank_v;
    F32 bank_blend_k;
    F32 tilt;
    F32 time;
    F32 pivot_distance;
    xQuat bank_quat;
    xVec3 position;
    xVec3 velocity;
    xVec3 offset;

    virtual const char* getName() { return "follow_movepoints"; }
    virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                              U32 toParamWidgetID);
    virtual void update(F32 dt);
    virtual void setup();
    virtual void reset();
    virtual bool exclusive() { return false; }
    virtual bool runnable(F32 dt);
    virtual void get_next_movepoint();
    virtual void set_start_movepoint();
    virtual void get_orientation(xMat3x3* mat, F32 distance);

    xQuat calc_orientation(const xVec3& current, const xVec3& next, F32 force);
    xQuat calc_orientation(const xVec3& direction, F32 force);
    void set_speed(F32 new_speed);
    void set_orient_to_path() { orient = true; }
    void set_orient_to_player() { orient = false; }

    F32 get_speed() const
    {
        return speed;
    }
};

void setup_teeth();

}

#endif
