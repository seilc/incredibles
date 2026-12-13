#ifndef ZLASERBEAM_H
#define ZLASERBEAM_H

#include "xBase.h"
#include "xColor.h"
#include "xDynAsset.h"
#include "xFX.h"
#include "xModel.h"
#include "xVec3.h"

struct xEnt;
struct xMovePoint;
struct xSpline3;
struct RwRaster;

struct zLaserBeamAsset : xDynAsset
{
    enum
    {
        VERSION = 2
    };

    static char* type_name() { return "game_object:laser_beam"; }

    // flags
    enum
    {
        FLAG_ON = 0x1,
        FLAG_ROTATE_ATTACH_TO = 0x2,
        FLAG_ONE_PER_FRAME = 0x4,
        FLAG_PASS_SPLINE = 0x8,
        FLAG_COLLIDE_PLAYER = 0x10,
        FLAG_COLLIDE_NPC = 0x20,
        FLAG_COLLIDE_ENV = 0x40,
        FLAG_COLLIDE_OTHER = 0x80,
        FLAG_RANDOM_COLOR_ANIM_TIME = 0x100,
        FLAG_PERP_DAMAGE = 0x200,
        FLAG_DAMAGE_DIR_LEFT = 0x400,
        FLAG_DAMAGE_DIR_RIGHT = 0x800,
        FLAG_ILLUMINATES_GROUND = 0x1000,
        FLAG_CONTINUOUS = 0x2000
    };

    enum
    {
        BM_AVERAGE,
        BM_ADDITIVE,
        BM_OPAQUE,
        BM_ONEONE,
        MAX_BM
    };

    enum
    {
        MT_LOOP,
        MT_REVERSE,
        MT_STOP,
        MAX_MT
    };

    enum
    {
        BV_CARD,
        BV_CONE,
        MAX_BV
    };

    enum
    {
        RO_PLANAR,
        RO_TANGENT,
        MAX_RO
    };

    enum
    {
        RC_BURN,
        RC_FADE,
        MAX_RC,
        RC_DEFAULT = RC_BURN
    };

    enum
    {
        CA_NONE,
        CA_PULSE,
        CA_FLICKER,
        MAX_CA
    };

    enum
    {
        FI_IMMEDIATE,
        FI_LINEAR,
        FI_OVERSHOOT,
        MAX_FI
    };

    enum
    {
        FO_IMMEDIATE,
        FO_LINEAR,
        FO_BLINK,
        MAX_FO
    };

    struct color_anim_none_data
    {
    };

    struct color_anim_pulse_data
    {
        F32 frequency;
        F32 intensity_min;
        F32 intensity_max;
        F32 glow_min;
        F32 glow_max;
    };

    struct color_anim_flicker_data
    {
        F32 dummy;
    };

    U32 flags;
    U32 attach_to;
    U32 target;
    U32 origin_emitter;
    U32 strike_emitter;
    xVec3 origin;
    F32 speed;
    F32 segment_dist;
    F32 knockback;
    U8 movement;
    U8 attach_bone;
    U8 target_bone;
    U8 color_anim_type;
    U8 fade_in_type;
    U8 fade_out_type;
    U8 pad1;
    U8 pad2;
    F32 fade_in_time;
    F32 fade_out_time;
    struct
    {
        F32 player;
        F32 npc;
        F32 other;
    } damage;
    struct
    {
        U32 texture;
        F32 thickness;
        F32 fade_dist;
        F32 max_dist;
        F32 taper;
        U8 volume;
        U8 blend_mode;
        U8 pad1;
        U8 pad2;
        xColor color;
    } beam;
    struct
    {
        U32 texture;
        F32 life_time;
        F32 scale;
        U8 orient;
        U8 response_curve;
        U8 blend_mode;
        U8 glow;
    } ribbon;
    union
    {
        color_anim_none_data none;
        color_anim_pulse_data pulse;
        color_anim_flicker_data flicker;
    } color_anim;
};

#define MAX_SUBDIV 8 // GUESSED NAME

struct zLaserBeam : xBase
{
    typedef zLaserBeamAsset asset_type;

    struct motion_data
    {
        S32 flags;
        xVec3 start;
        xVec3 end;
        xVec3 dir;
        xVec3 heading;
        F32 dist;
        F32 end_dist;
    };

    static zLaserBeam* additional_lasers;

    asset_type* asset;
    struct
    {
        bool active;
        bool use_tag;
        bool rotate_attach_to;
        bool motionless;
    } flag;
    S32 aim_bone;

    static void scene_enter();
    static void scene_exit();
    static void setup_all();
    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    static void update_all(F32 dt);
    static void reset_all();
    static void render_all();
    void load(const asset_type& a, bool use_tag);
    void setup();
    void reset();
    void update_motionless(F32);
    void update_motion(F32 dt);
    void update_collision(F32);
    void update_effects(F32 dt);
    void activate(F32 time);
    void deactivate(F32 time);
    void reload_asset();
    void refresh_ribbon();
    void load_attach_to(U32 id);
    void load_target(U32 id);
    void load_target_direct();
    void load_target_movepoint(xMovePoint* mp);
    void load_target_entity(xEnt* ent);
    void load_beam_raster();
    void load_ribbon();
    xVec3 get_start_loc() const;
    void next_point(F32 ddist);
    void apply_motion_direct(F32 start_subdist, F32 subdist, S32 motion_flags);
    void apply_motion_movepoint(F32 start_subdist, F32 subdist, S32 motion_flags);
    void update_target(F32 dt);
    void reset_color_anim();
    void update_color_anim(F32 dt);
    void get_color_anim(F32& intensity, F32& glow);
    void update_fade(F32 dt);
    void get_fade(F32& intensity, F32& glow);
    void refresh_color();
    void update_ribbon();
    void store_motion(motion_data& m);
    void collide(motion_data& m);
    void apply_damage(const motion_data& m, xEnt* ent);
    void render_beam_card(const motion_data& beam, xColor color);
    void render();
    void dispatch(xBase*, U32 event, const F32* argf, xBase*, U32);
    static void cb_dispatch(xBase* from, xBase* to, U32 event, const F32* argf, xBase* argw, U32 argwi);
    void debug_init() {}
    void add_tweaks() {}

private:
    enum path_type_enum
    {
        PT_DIRECT,
        PT_MOVEPOINT,
        PT_ENTITY
    };

    enum fade_state_enum
    {
        FADE_NONE,
        FADE_IN,
        FADE_OUT
    };

    struct
    {
        path_type_enum type;
        xVec3 loc;
        xVec3 heading;
        F32 segment_dist;
        F32 target_dist;
        union
        {
            struct
            {
                xMovePoint* initial_mp;
                xMovePoint* start_mp;
                xMovePoint* end_mp;
                xSpline3* spline;
                F32 dist;
                F32 max_dist;
                F32 imax_dist;
            };
            struct
            {
                xEnt* ent;
                xVec3 target_loc;
                xVec3 offset;
            };
        };
    } path;
    xEnt* attach_ent;
    xVec3 attach_loc;
    S32 attach_bone;
    union
    {
        xVec3 origin;
        xModelTag origin_tag;
    };
    S32 origin_emitter_begin;
    S32 origin_emitter_size;
    S32 strike_emitter_begin;
    S32 strike_emitter_size;
    xFXRibbon::config_type ribbon_cfg;
    xFXRibbon* ribbon;
    RwRaster* beam_raster;
    S32 ribbon_flags;
    S32 prev_ribbon_flags;
    bool passed_segment;
    xColor beam_color;
    fade_state_enum fade_state;
    union
    {
        struct
        {
            F32 age;
            F32 rate;
        } in;
        struct
        {
            F32 intensity;
            F32 glow;
            F32 intensity_vel;
            F32 glow_vel;
        } out;
    } fade;
    union
    {
        struct
        {
            F32 phase;
        } pulse;
        struct
        {
        } flicker;
    } color_anim;
    motion_data all_motion[1];
    motion_data motion[MAX_SUBDIV];
    size_t subdiv;
    F32 isubdiv;
    zLaserBeam* next;
};

#endif
