#ifndef ZUBERLASER_H
#define ZUBERLASER_H

#include "xBase.h"
#include "xColor.h"
#include "xDynAsset.h"
#include "xMath3.h"
#include "xSndMgr.h"
#include "zExplosion.h"
#include "zFXEnergySystem.h"
#include "zLightWeight.h"

struct xEnt;
struct xModelInstance;
struct RwRaster;

class zUberLaser : public xBase
{
    xVec3* start;
    xVec3* end;
    F32 time;
    U32 id;

public:
    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    static void handle_event(xBase*, xBase* to, U32 event, const F32*, xBase* widget_param, U32);
};

// GUESSED NAMES
#define MAX_UBER_LASERS 5
#define MAX_UBER_LASER_TRAILS 40

namespace z {

enum uber_state
{
    CHARGE_START,
    CHARGE,
    CHARGE_EMIT,
    TARGET,
    FIRE,
    EXPLODE,
    FADE
};

class uber_laser : public lightweight<uber_laser, MAX_UBER_LASERS>
{
public:
    struct config
    {
        F32 ring_fade_speed;
        F32 ring_offset;
        F32 target_time;
        S32 use_num_trails;
        F32 start_ring_velocity;
        F32 ring_accel;
        xVec3 scale;
        F32 min_alpha;
        F32 thickness;
        F32 explode_alpha_delta;
        F32 explode_grow_max_size;
        F32 fire_alpha_delta;
        F32 switch_to_cylinder_distance;
        F32 switch_to_card_distance;
        F32 explosion_size_multiplier;
        F32 damage_sphere_multiplier;
        F32 orb_size_multiplier;
        F32 orb_y_offset;
        F32 charge_time;
        F32 width_start;
        F32 target_grow;
        F32 fire_time;
        F32 fire_grow;
        F32 target_max_size;
        F32 fire_slow;
        F32 charge_emit_time;
        F32 explode_time;
        F32 explode_grow;
        F32 fade_time;
        F32 explode_accel;
        F32 ring_speed_min;
        F32 target_time_grow;
        F32 rot_slow;
#if !IN_JUL19
        S16 target_damage;
        S16 explode_damage;
        S16 beam_damage;
#endif
        xColor color;
#if IN_JUL19
        xColor explosion_color;
#endif
        energy_system::config charge_config;
        energy_system::config fire_config;
    };

    static config default_config;
    static RwIm3DVertex* vert;
    static RwRaster* beam_raster;
    static S32 ring_explosion;
    static xSndGroupHandle shoot_charge;
    static xSndGroupHandle shoot;
    static xSndGroupHandle shoot_end;
    static xSndGroupHandle explode;

private:
    xTWEAKABLE config* cfg;
    xVec3 start;
    xVec3 end;
    xVec3 direction;
    F32 time;
    F32 width;
    F32 length;
    F32 explosion_size;
    F32 explosion_grow;
    F32 explosion_alpha;
#if IN_JUL19
    xModelInstance* orb_model;
#else
    xModelInstance* orb_model_inner;
    xModelInstance* orb_model_outer;
#endif
    xModelInstance* model;
    energy_system charge;
    energy_system fire;
    energy_system::config fire_config;
    iSndHandle shoot_sound_charge;
    iSndHandle shoot_sound;
    iSndHandle shoot_sound_end;
    iSndHandle explode_sound;
    enum
    {
        NONE,
        CYLINDER,
        CARD
    } laser_render_type;
    uber_state state;
    xEnt* owner;
    F32 alpha;
    F32 ring_size;
    F32 ring_delta;
    zExplosion::trail_emitter trail[MAX_UBER_LASER_TRAILS];

public:
    static void setup();
    uber_laser();
    void orient(const xVec3& start_pos, const xVec3& end_pos);
    uber_laser(xEnt* owner, const xVec3& start, const xVec3& end, F32, xTWEAKABLE config* cfg);
    void start_ring();
    void stop_ring();
    void update_ring(F32 dt);
    void update(F32 dt);
    void destroy();
    uber_laser& operator=(const uber_laser& ulaser);
    void render() const;
    static void post_render_start();
    void post_render_2d() const;
    static void post_render_end();

    void stop_firing() { xSndMgrStop(shoot_sound); state = FADE; time = 0.0f; }
    static bool state_change(F32 time) { return time < 0.0f; }

    F32 get_time() { return time; }
    uber_state get_state() { return state; }
};

} // namespace z

#endif
