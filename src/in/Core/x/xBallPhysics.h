#ifndef XBALLPHYSICS_H
#define XBALLPHYSICS_H

#include "xMath3.h"
#include "iSnd.h"

struct xEnt;
struct xSurface;
struct xSweptSphere;

struct xBallPhysicsProperties
{
    F32 damp_percent;
    F32 damp;
    F32 friction;
    F32 horizontal_damp;
    F32 gravity;
#if !IN_JUL19
    F32 rotation_factor;
#endif
    char* splash_name;
#if !IN_JUL19
    // GUESSED NAMES
    U32 bounce_group;
    U32 roll_group;
    F32 bounce_min_speed;
    F32 bounce_max_speed;
#endif
};

struct xBallPhysics
{
    const xBallPhysicsProperties* properties;
    xVec3 velocity;
    xVec3 rotation_velocity;
    xVec3 ground_normal;
#if !IN_JUL19
    xVec3 impact_loc;
#endif
    F32 radius;
#if !IN_JUL19
    F32 splash_y;
    xSurface* collision_surface;
    // GUESSED NAMES
    iSndHandle roll_sound;
    F32 air_time;
    F32 roll_time;
#endif
    bool live;
    bool splashed;
    bool collision;
    bool grounded;

    virtual bool collided(const xSweptSphere&) { return true; }

    bool use_cheaper_collision;

    xBallPhysics(const xBallPhysicsProperties& properties, const xVec3& velocity, const xVec3& rotation_velocity,
                 const xVec3& ground_normal, F32 radius, bool live)
        : properties(&properties), velocity(velocity), rotation_velocity(rotation_velocity),
          ground_normal(ground_normal), radius(radius), live(live), splashed(false)
    {
#if !IN_JUL19
        roll_sound = ISNDHANDLE_INVALID;
        air_time = 0.0f;
        roll_time = 0.0f;
#endif
    }

    xBallPhysics(const xBallPhysicsProperties& properties) : properties(&properties), use_cheaper_collision(false)
    {
#if IN_JUL19
        rotation_velocity = xVec3::m_Null;
        velocity = xVec3::m_Null;
        ground_normal = xVec3::m_UnitAxisY;
#endif
        radius = 0.0f;
#if IN_JUL19
        live = true;
        splashed = false;
#else
        reset_physics();
#endif
    }

    xBallPhysics() : use_cheaper_collision(false) {}

    bool get_splashed() const { return splashed; }
#if !IN_JUL19
    const xVec3& get_impact_location() const { return impact_loc; }
    xSurface* get_collision_surface() const { return collision_surface; }
#endif

    void reset_physics();
#if !IN_JUL19
    void die();
#endif
    bool hit_water(const xSweptSphere& sws);
#if !IN_JUL19
    void play_bounce(const xVec3& loc, const xVec3& normal);
    void play_roll(xEnt* ent);
    void update_sounds(xEnt* ent, F32 dt);
#endif
    void update_rotation(xMat4x3& mat, const xVec3& rot_center, F32 dt);
    void update_ent(xEnt* ent, F32 dt);
    void update_position(xEnt* ent, xVec3& position, F32 dt);
    bool collide(xEnt* ent, xVec3& position, xVec3& collide_pos, const xVec3& dpos, F32);
    bool on_ground(xEnt* ent, const xVec3& position);

    xVec3 get_normal()
    {
        return ground_normal;
    }

    bool had_collision()
    {
        return collision;
    }
};

#endif
