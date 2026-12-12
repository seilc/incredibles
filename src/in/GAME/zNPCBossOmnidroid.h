#ifndef ZNPCBOSSOMNIDROID_H
#define ZNPCBOSSOMNIDROID_H

#include "xDecal.h"
#include "xFX.h"
#include "xLaserBolt.h"
#include "xModelBlur.h"
#include "xShadowSimple.h"
#include "zBase.h"
#include "zDust.h"
#include "zExplosion.h"
#include "zFXEnergySystem.h"
#include "zNPCCommon.h"
#include "zRubbleSystem.h"
#include "zShrapnelEmitter.h"
#include "zTransientModel.h"

struct xSurface;
struct zCombatDamageInfo;

class zNPCBossOmnidroid : public zNPC::common
{
public:
    enum variant_enum
    {
        VARIANT_08,
        VARIANT_09,
        MAX_VARIANT,
        FORCE_INT = -1
    };

    enum
    {
        // GUESSED NAMES
        MAX_HEAD = 2,
        MAX_LEG = 5,
        MAX_CLAWRANG = 5
    };

    enum state_enum
    {
        STATE_INVALID = -1,
        STATE_IDLE,
        STATE_JUMP,
        STATE_HIT,
        STATE_BITCH_SLAP,
        STATE_DERVISH,
        STATE_BALL,
        STATE_SMASH_ROCK,
        STATE_THROW_ROCK,
        STATE_BOOMERANG,
        STATE_BEAM,
        STATE_BOLT,
        STATE_CLAW_SWING,
        STATE_STAB,
        STATE_BEATIT,
#if !IN_JUL19
        STATE_DEATH, // GUESSED NAME
#endif
        MAX_STATE,
        STATE_START = STATE_IDLE
    };

    enum action_enum
    {
        ACTION_INVALID = -1,
        ACTION_IDLE,
        ACTION_JUMP,
        ACTION_HIT,
        ACTION_BITCH_SLAP,
        ACTION_DERVISH,
        ACTION_BALL,
        ACTION_SMASH_ROCK,
        ACTION_THROW_ROCK,
        ACTION_BOOMERANG,
        ACTION_BEAM,
        ACTION_BOLT,
        ACTION_CLAW_SWING,
        ACTION_STAB,
        ACTION_BEATIT,
#if !IN_JUL19
        ACTION_COOLDOWN,
#endif
        ACTION_NEAR_BEATIT,
        ACTION_JUMP_NEAR,
        ACTION_JUMP_AWAY,
        ACTION_INTERMISSION,
        ACTION_DEATH,
        MAX_ACTION
    };

    enum anim_state_enum
    {
        AS_INVALID = -1,
        AS_IDLE,
        AS_IDLE_SYMMETRIC,
        AS_JUMP_BEGIN,
        AS_JUMP_LOOP,
        AS_JUMP_END,
        AS_BALL_BEGIN,
        AS_BALL_LOOP,
        AS_BALL_END,
        AS_BITCH_SLAP,
        AS_HIT_BALLS,
        AS_DERVISH_BEGIN,
        AS_DERVISH_LOOP,
        AS_DERVISH_END,
        AS_SMASH_ROCK,
        AS_THROW_ROCK,
        AS_BOOMERANG_SHOOT_BEGIN,
        AS_BOOMERANG_SHOOT_LOOP,
        AS_BOOMERANG_SHOOT_END,
#if IN_JUL19
        AS_BOOMERANG_WAIT_LOOP,
#endif
        AS_BOOMERANG_CATCH_BEGIN,
        AS_BOOMERANG_CATCH_LOOP,
        AS_BOOMERANG_CATCH_END,
        AS_CLAW_SWING,
        AS_STAB,
        AS_BEATIT,
        AS_HIT_LEG,
        AS_HIT_HEAD_TOP,
        AS_HIT_HEAD_BOTTOM,
        AS_HOP_BEGIN,
        AS_HOP_LOOP,
        AS_HOP_END,
#if !IN_JUL19
        AS_DEATH, // GUESSED NAME
#endif
        MAX_AS
    };

    enum hit_where_enum
    {
        HIT_WHERE_NONE = -1,
#if IN_JUL19
        HIT_WHERE_HEAVY, // GUESSED NAME
        HIT_WHERE_LIGHT, // GUESSED NAME
        HIT_WHERE_HEAD_TOP,
        HIT_WHERE_HEAD_BOTTOM,
#else
        HIT_WHERE_BODY,
        HIT_WHERE_BALLS,
        HIT_WHERE_LEG,
        HIT_WHERE_CLAW,
        HIT_WHERE_HEAD_TOP,
        HIT_WHERE_HEAD_BOTTOM,
        HIT_WHERE_CLAWRANG,
#endif
        MAX_HIT_WHERE
    };

    enum hit_response_enum
    {
        HIT_RESPONSE_NONE,
        HIT_RESPONSE_WAIT,
        HIT_RESPONSE_ANIMATE
    };

    struct collision_flags
    {
        U8 collType;
        U8 chkby;
        U8 penby;
    };

    struct perch_point
    {
        xMat4x3 mat;
        F32 yaw;
    };

    struct arena_extent
    {
        F32 angle;
        F32 radius;
        F32 x;
        F32 z;
        F32 nx;
        F32 nz;
    };

    struct debris_region
    {
        S32 emit_min;
        S32 emit_max;
        F32 radius;
        F32 radius_range;
    };

    struct action_choice_data
    {
        action_enum action;
        F32 probability;
#if !IN_JUL19
        F32 duration;
        F32 difficulty;
        S32 repeats;
        F32 cooldown;
#endif
    };

    struct intermission_stage
    {
        state_enum state;
        F32 duration;
#if !IN_JUL19
        F32 difficulty;
        S32 repeats;
#endif
    };

    struct child_entity_bound
    {
        xEnt ent;
        xModelInstance model;
        xMat4x3 mat;
        xMat4x3 rot_mat;
    };

#if IN_JUL19
    // GUESSED NAMES
    enum sequence_enum
    {
        SEQUENCE_START,
        SEQUENCE_V08_PHASE0,
        SEQUENCE_V08_PHASE1,
        SEQUENCE_V08_PHASE2,
        SEQUENCE_V08_PHASE3,
        SEQUENCE_V08_PHASE4,
        MAX_SEQUENCE
    };

    class sequence_type
    {
    public:
        sequence_enum id; // GUESSED NAME

        virtual void setup() {}
        virtual void reset() {}
        virtual void enter() {}
        virtual void exit() {}
        virtual void suspend() {}
        virtual void resume() {}
        virtual state_enum next_state() = 0;
    };

    class start_sequence_type : public sequence_type
    {
    public:
        virtual state_enum next_state();
    };

    class v08_phase0_sequence_type : public sequence_type
    {
    public:
        virtual state_enum next_state();
    };

    class v08_phase1_sequence_type : public sequence_type
    {
    public:
        virtual state_enum next_state();
    };

    class v08_phase2_sequence_type : public sequence_type
    {
    public:
        virtual state_enum next_state();
    };

    class v08_phase3_sequence_type : public sequence_type
    {
    public:
        virtual state_enum next_state();
    };

    class v08_phase4_sequence_type : public sequence_type
    {
    public:
        virtual state_enum next_state();
    };

    class rubble_system_type : public z::rubble_system
    {
    public:
        virtual void damage(const xVec3& pos, S32 flags);
        virtual bool collide_with(const xEnt& ent);
    };
#endif

    class state_type
    {
    public:
        state_enum id;

        virtual void setup() {}
        virtual void reset() {}
        virtual void death() {}
        virtual void enter() {}
        virtual void exit() {}
        virtual void update(F32 dt) = 0;
        virtual void render() {}
        virtual void render_extra() {}
        virtual void pre_animate(F32) {}
        virtual void post_animate(F32) {}
#if !IN_JUL19
        virtual void post_move(F32) {}
#endif
        virtual void transform_anim(xAnimPlay*, xQuat*, xVec3*, S32) {}
#if !IN_JUL19
        virtual bool override_hit() { return false; }
        virtual void phase_change() {}
#endif
    };

    class idle_state_type : public state_type
    {
    public:
        F32 delay;

        void set_delay(F32 delay) { this->delay = delay; } // GUESSED NAME: delay

        virtual void reset();
        virtual void enter();
        virtual void update(F32 dt);
    };

    class jump_state_type : public state_type
    {
    public:
        enum substate_enum
        {
            SS_WAIT,
#if !IN_JUL19
            SS_WINDUP,
#endif
            SS_FLY,
            SS_LAND,
            MAX_SS
        };

#if IN_JUL19
        S32 flags;
#else
        struct
        {
            bool have_target;
            bool legs_damaging;
        } flag;
#endif
        substate_enum substate;
        xVec3 target;
        xVec3 vel;
        F32 air_time;
        F32 delay;
#if !IN_JUL19
        iSndHandle wind_sound; // GUESSED NAME
#endif

        virtual void reset();
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);

#if IN_JUL19
        void set_target(const xVec3& target);
#else
        void set_target(const xVec3& target, bool clamp);
#endif
        void set_target_perimeter();
        void set_target_perch(S32 perch);
        void set_target_near();
        void set_target_away();
        F32 compute_jump_velocity(xVec3& vel, const xVec3& target) const;
#if !IN_JUL19
        void scan_arena_border(F32& x, F32& z, S32 extent, F32 x0, F32 z0, F32 min_dist2, F32 px, F32 pz,
                               F32 away_dist2, F32 expand) const;
#endif
        void apply_motion(F32 dt);
#if !IN_JUL19
        void leg_damage_disable();
        void leg_damage_enable();
#endif
    };

    class hit_state_type : public state_type
    {
    public:
#if IN_JUL19
        hit_where_enum where; // GUESSED NAME
#endif
        hit_where_enum was_where;
#if IN_JUL19
        S32 index; // GUESSED NAME
#endif
        bool started;
        bool head_shutting;

#if IN_JUL19
        virtual void reset();
#endif
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);
    };

    class bitch_slap_state_type : public state_type
    {
    public:
        bool started;

        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);

        bool detect_player() const;
    };

    class dervish_state_type : public state_type
    {
    public:
        enum substate_enum
        {
            SS_WINDUP,
            SS_SPIN,
            SS_STOP,
            MAX_SS
        };

#if !IN_JUL19
        struct
        {
            bool damaging;
            bool player_repelled;
            bool reprieve;
        } flag;
#endif
        substate_enum substate;
        bool track_player;
        F32 delay;
        F32 vel;
#if !IN_JUL19
        F32 accel;
#endif
        F32 yaw;
        F32 yaw_vel;
#if !IN_JUL19
        F32 time_attack;
        xEnt coll_ent;
        F32 damage_radius;
        xVec3 spin_axis;
        F32 blend_transform;
        F32 reprieve_time;

        virtual void setup();
        virtual void reset();
#endif
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);
#if !IN_JUL19
        virtual void post_animate(F32 dt);
        virtual void transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
#endif

        void blur_begin();
        void blur_end();
        void damage_disable();
        void damage_enable();
        void update_motion(F32 dt);
        void update_motion_follow(const xVec3& target, F32 dt);
        void update_motion_halt(F32 dt);
#if !IN_JUL19
        void setup_collision();
        void refresh_damage_radius();
        void refresh_collision();
        void repel_player(F32 dt);
        void apply_damage();
        void update_banking(F32 dt);
        bool detect_player() const;
#endif
    };

    class ball_state_type : public state_type
    {
    public:
        enum substate_enum
        {
            SS_WAIT,
#if !IN_JUL19
            SS_WINDUP,
#endif
            SS_CHARGE,
#if !IN_JUL19
            SS_PREPARE_STOP,
#endif
            SS_STOP,
            MAX_SS
        };

#if !IN_JUL19
        struct
        {
            bool charge_neared;
            bool charge_passed;
            bool charge_blocked;
            bool halting;
            bool target_outside;
        } flag;
#endif
        substate_enum substate;
#if IN_JUL19
        bool track_player; // GUESSED NAME
#else
        S32 charges;
#endif
        F32 delay;
        F32 vel;
        F32 yaw;
        F32 yaw_vel;
        F32 base_yaw;
        F32 roll;
#if !IN_JUL19
        F32 stop_roll;
        F32 charge_neared_dx;
        F32 charge_neared_dz;
        F32 charge_neared_yaw;
        F32 givup_timer;
        F32 total_dist;
#endif
        xVec3 roll_axis;
#if !IN_JUL19
        xVec3 track_target;
        xQuat start_quat;
        F32 blend_transform;
        iSndHandle roll_sound; // GUESSED NAME
#endif

        struct
        {
            F32 x;
            F32 z;
            F32 xdir;
            F32 zdir;
            F32 yaw;
            F32 dist;
        } goal;
#if IN_JUL19
        xModelBlur::config_data blur_cfg;
#endif
        xModelBlur blur;
#if !IN_JUL19
        zDustRingEmitter::config_type dust_ring_cfg;
        zDustRingEmitter dust_ring;
#endif

        virtual void setup();
#if !IN_JUL19
        virtual void reset();
#endif
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);
#if !IN_JUL19
        virtual void post_move(F32 dt);
#endif
        virtual void transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);

        void begin_roll();
#if IN_JUL19
        void begin_halt();
        void update_motion_follow(F32 dt);
        void update_motion_halt(F32 dt);
#else
        void reset_roll(F32 yaw, F32 roll);
        void begin_charge();
        bool get_charge_target(xVec3& target) const;
        void update_charge(F32 dt);
        void update_track(F32 dt);
        void update_halt(F32 dt);
        void begin_prepare_stop();
#endif
        void refresh_goal(const xVec3& target);
        bool detect_player() const;
        void check_damage_player();
#if !IN_JUL19
        void refresh_dust_ring_config();
        void update_dust(F32 dt);
#endif
    };

    class smash_rock_state_type : public state_type
    {
    public:
        xVec3 epicenter[5];
        z::rubble_system::bomb_list::node_type* bomb;
#if !IN_JUL19
        xDecal::emit_context decal;
#endif
        bool started;
        bool fling;
        bool rocked;
#if !IN_JUL19
        debris_region debris;

        struct
        {
            xResponseCurve shrap_rate_curve;
            xResponseCurve debris_rate_curve;
            xResponseCurve puff_rate_curve;
            xResponseCurve trail_rate_curve;
        } grab;
#endif

        virtual void setup();
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);

        bool detect_player() const;
        void refresh_decal(); // UNUSED
        void create_rock();
        void start_fling();
        void stop_fling();
#if !IN_JUL19
        void refresh_debris();
#endif
    };

    class throw_rock_state_type : public state_type
    {
    public:
        z::rubble_system::bomb_list::node_type* bomb;
        bool started;
        bool fling;
        bool rocked;
#if !IN_JUL19
        xDecal::emit_context decal;
        debris_region debris;

        struct
        {
            xResponseCurve shrap_rate_curve;
            xResponseCurve debris_rate_curve;
            xResponseCurve puff_rate_curve;
            xResponseCurve trail_rate_curve;
        } grab;
#endif

        virtual void setup();
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);

        void create_rock();
        void start_fling();
        void stop_fling();
#if !IN_JUL19
        void refresh_debris();
#endif
    };

    class boomerang_state_type : public state_type
    {
    public:
        enum substate_enum
        {
#if !IN_JUL19
            SS_NONE,
#endif
            SS_STARTING,
            SS_WARMUP,
            SS_SPINUP,
            SS_WAIT,
#if !IN_JUL19
            SS_CATCH,
#endif
            SS_SPINDOWN,
            SS_STOPPING
        };

        // GUESSED NAMES
        enum catch_substate_enum
        {
            CSS_TURN,
            CSS_BEGIN,
            CSS_END
        };

#if !IN_JUL19
        S32 launch_left;
        S32 charges;
#endif
        substate_enum substate;
        S32 active_clawrang;
        F32 time;
#if !IN_JUL19
        F32 launch_timer;

        // GUESSED NAMES
        catch_substate_enum catch_substate;
        S32 catching[MAX_CLAWRANG];
        S32 catch_first;
        S32 catch_size;
#endif

#if IN_JUL19
        virtual void setup();
#else
        virtual void reset();
#endif
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);
#if !IN_JUL19
        virtual bool override_hit();
        virtual void phase_change();

        void start_launch();
        void start_wait();
        F32 get_catch_finish_time() const;
        S32 find_catchable() const;
        S32 get_clawrangs_started() const;
        void start_catch(S32 which);
        void update_catching(F32 dt);
#endif
    };

    class beam_state_type : public state_type
    {
    public:
        enum substate_enum
        {
            SS_STOP,
            SS_FOCUS,
            SS_FIRE,
            SS_UNFOCUS,
            SS_DONE
        };

        struct path_node
        {
            xVec3 loc;
            F32 life;
        };

        struct flare_data
        {
            F32 width;
            F32 height;
            F32 alpha;
            F32 glow;
        };

        struct flare_curve_node
        {
            F32 t;
            flare_data data;
        };

        struct
        {
            F32 radius;
            F32 theta;
            F32 dradius;
            F32 dtheta;
            F32 t;
            F32 dist;
            F32 vel;
        } spiral;
        substate_enum substate;
        S32 flags;
        S32 charges;
        F32 delay;
#if !IN_JUL19
        F32 focus_time;
#endif
        xVec3 launch_point;
        xFXRibbon eye_scorch;
        RwRaster* laser_raster;
        xFXRibbon::config_type eye_scorch_cfg;
        path_node path[64];
        S32 path_start;
        S32 path_size;
        xVec3 start_loc;
        S32 ribbon_flags;
        F32 laser_alpha;
        xVec3 segments[16];
        S32 segments_size;
        xVec3 last_loc;
        F32 last_dist;
#if !IN_JUL19
        energy_system ensys;
        xResponseCurve flare_curve;
        flare_data flare;

        // GUESSED NAMES
        S32 blast_count;
        xVec3 impact_sound_loc;
        xSndGroupHandle eye_sound_group;
        xSndGroupHandle impact_sound_group;
        xSndGroupHandle charge_sound_group;
        xSndGroupHandle fire_sound_group;
        iSndHandle eye_sound;
        iSndHandle impact_sound;
        iSndHandle charge_sound;
        iSndHandle fire_sound;
#endif

        virtual void setup();
        virtual void reset();
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);
        virtual void render_extra();

#if !IN_JUL19
        bool detect_player() const;
#endif
        void update_stop(F32 dt);
        void update_focus(F32 dt);
        void update_fire(F32 dt);
        void update_unfocus(F32 dt);
#if !IN_JUL19
        void extend_to_ground(xVec3& loc, const xVec3& start, const xVec3& end) const;
#endif
        void lock_launch_point();
        void lock_target();
        void aim_beam(const xVec3& target);
        void update_beam(F32 dt);
        F32 get_path_length() const;
        void update_path(F32 dt);
        void refresh_beam();
        void add_segment(F32 x, F32 z);
#if IN_JUL19
        void start_effects(F32 dt); // GUESSED NAME: dt
#endif
        void add_blast_effects(const xVec3& loc, F32 dt);
        void render_beam();
#if IN_JUL19
        // GUESSED NAMES: args
        void render_beam(RxObjSpace3DVertex* verts, const xVec3& loc, F32 alpha, F32 glow);
#else
        void update_flare(F32 dt);
#endif
        void apply_beam_damage();
    };

    class bolt_state_type : public state_type
    {
    public:
        struct flare_data
        {
            F32 width;
            F32 height;
            F32 alpha;
            F32 glow;
        };

        struct flare_curve_node
        {
            F32 t;
            flare_data data;
        };

#if !IN_JUL19
        // GUESSED NAMES
        bool waiting;
        F32 delay;
        F32 hit_time;
#endif

        F32 time;
#if !IN_JUL19
        F32 end_time;
#endif
        F32 emitted;
#if !IN_JUL19
        F32 cooldown;
#endif
        xMat3x3 pitch_mat;
#if !IN_JUL19
        F32 flare_time;
        xVec3 target;
        xResponseCurve flare_curve;

        virtual void setup();
#endif
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);
#if !IN_JUL19
        virtual void render_extra();
        virtual bool override_hit();

        void start_firing();
        void refresh_target();
#endif
        void emit_bolts(F32 dt);
    };

    class claw_swing_state_type : public state_type
    {
    public:
        bool started;
#if !IN_JUL19
        iSndHandle swing_sound; // GUESSED NAME
#endif

        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);

        bool detect_player() const;
    };

    class stab_state_type : public state_type
    {
    public:
        xMat4x3 pivot_mat[5];
        xQuat hip_quat[5];
        bool started;
        bool aimed;
        bool returned;
        F32 time;

        virtual void setup();
        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);

        bool detect_player() const;
        void start_aim();
    };

    class beatit_state_type : public state_type
    {
    public:
        bool started;
        xVec3 knockback_dir;

        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);

        bool detect_player() const;
    };

#if !IN_JUL19
    class death_state_type : public state_type
    {
    public:
        // GUESSED NAMES
        bool started;
        bool finished;

        virtual void enter();
        virtual void exit();
        virtual void update(F32 dt);
    };
#endif

    class action_type
    {
    public:
        action_enum id;

        virtual void setup() {}
        virtual void reset() {}
        virtual void death() {}
        virtual void update(F32 dt) {}
        virtual void refresh() {}
#if IN_JUL19
        virtual void initiate() {}
#else
        virtual void initiate(action_choice_data&) {}
#endif
        virtual S32 priority() const { return 0; }
        virtual bool ready() const { return true; }
#if !IN_JUL19
        virtual bool historically_significant() const { return true; }
#endif
#if IN_JUL19
        virtual F32 adjust_probability(F32 prob) const { return prob; }
#else
        virtual F32 adjust_probability(F32 probability) const;
#endif
        virtual state_enum get_state() const = 0;
    };

    class idle_action_type : public action_type
    {
    public:
        virtual state_enum get_state() const;
    };

    class jump_action_type : public action_type
    {
    public:
        virtual state_enum get_state() const;
    };

    class hit_action_type : public action_type
    {
    public:
        virtual state_enum get_state() const;
    };

    class bitch_slap_action_type : public action_type
    {
    public:
        virtual bool ready() const;
        virtual state_enum get_state() const;
    };

    class dervish_action_type : public action_type
    {
    public:
#if !IN_JUL19
        virtual bool ready() const;
        virtual F32 adjust_probability(F32 probability) const;
#endif
        virtual state_enum get_state() const;
    };

    class ball_action_type : public action_type
    {
    public:
        virtual bool ready() const;
        virtual state_enum get_state() const;
    };

    class smash_rock_action_type : public action_type
    {
    public:
#if IN_JUL19
        virtual bool ready() const;
        virtual state_enum get_state() const;
#else
        S32 _priority;
        bool _ready;
        F32 prob_min;
        F32 prob_mul;

        virtual void refresh();
        virtual S32 priority() const { return _priority; }
        virtual bool ready() const { return _ready; }
        virtual F32 adjust_probability(F32 probability) const;
        virtual state_enum get_state() const { return STATE_SMASH_ROCK; }
#endif
    };

    class throw_rock_action_type : public action_type
    {
    public:
        virtual state_enum get_state() const;
    };

    class boomerang_action_type : public action_type
    {
    public:
#if !IN_JUL19
        state_enum state;
        bool locked;

        virtual void reset();
        virtual void initiate(action_choice_data& choice);
        virtual S32 priority() const;
#endif
        virtual state_enum get_state() const;
    };

    class beam_action_type : public action_type
    {
    public:
#if !IN_JUL19
        virtual bool ready() const;
#endif
        virtual state_enum get_state() const;
    };

    class bolt_action_type : public action_type
    {
    public:
        virtual state_enum get_state() const;
    };

    class claw_swing_action_type : public action_type
    {
    public:
        virtual bool ready() const;
        virtual state_enum get_state() const;
    };

    class stab_action_type : public action_type
    {
    public:
        virtual bool ready() const;
#if !IN_JUL19
        virtual F32 adjust_probability(F32 probability) const;
#endif
        virtual state_enum get_state() const;
    };

    class beatit_action_type : public action_type
    {
    public:
        virtual state_enum get_state() const;
    };

#if !IN_JUL19
    class cooldown_action_type : public action_type
    {
    public:
        F32 cooldown;

        virtual void refresh();
        virtual void initiate(action_choice_data& choice);
        virtual S32 priority() const { return 99; }
        virtual bool ready() const { return cooldown > 0.0f; }
        virtual bool historically_significant() const { return false; }
        virtual state_enum get_state() const { return STATE_IDLE; }
    };
#endif

    class near_beatit_action_type : public action_type
    {
    public:
        virtual S32 priority() const { return 2; }
        virtual bool ready() const;
        virtual state_enum get_state() const;
    };

    class jump_near_action_type : public action_type
    {
    public:
        F32 delay;

        virtual void reset();
        virtual void update(F32 dt);
#if IN_JUL19
        virtual void initiate();
#else
        virtual void initiate(action_choice_data& choice);
#endif
        virtual S32 priority() const;
        virtual bool ready() const;
#if !IN_JUL19
        virtual F32 adjust_probability(F32 probability) const;
#endif
        virtual state_enum get_state() const;

        void delay_action();
    };

    class jump_away_action_type : public action_type
    {
    public:
        F32 delay;

        virtual void reset();
        virtual void update(F32 dt);
#if IN_JUL19
        virtual void initiate();
#else
        virtual void initiate(action_choice_data& choice);
#endif
        virtual bool ready() const;
#if !IN_JUL19
        virtual F32 adjust_probability(F32 probability) const;
#endif
        virtual state_enum get_state() const;

        void delay_action();
    };

    class intermission_action_type : public action_type
    {
    public:
        state_enum state;
        S32 last_phase;
        S32 stage_index;
        S32 rock_throws;
        S32 next_perch;

        virtual void reset();
        virtual void refresh();
#if IN_JUL19
        virtual void initiate();
#else
        virtual void initiate(action_choice_data& choice);
#endif
        virtual S32 priority() const { return 10; }
        virtual state_enum get_state() const;
    };

    class death_action_type : public action_type
    {
    public:
#if IN_JUL19
        virtual void initiate();
#endif
        virtual S32 priority() const { return 1000; }
#if IN_JUL19
        virtual state_enum get_state() const { return STATE_IDLE; }
#else
        virtual state_enum get_state() const { return STATE_DEATH; }
#endif
    };

    class head_type
    {
    public:
        child_entity_bound bound;
#if !IN_JUL19
        xVec3 eye_loc; // GUESSED NAME
        S32 unused;
#endif
        S32 flags;
#if !IN_JUL19
        F32 yaw_accel;
        F32 yaw_max_vel;
        F32 pitch_accel;
        F32 pitch_max_vel;
#endif
        F32 yaw;
        F32 yaw_goal;
        F32 yaw_vel;
        F32 pitch;
        F32 pitch_goal;
        F32 pitch_vel;
        F32 pitch_blend;
        xVec3 target;
        xVec3 throw_target;
        xModelInstance* eye_model;
#if !IN_JUL19
        RwRaster* flare_raster;
#endif

        struct
        {
            F32 blend_rate;
            F32 blend;
            F32 s;
            F32 height;
            F32 height_goal;
            F32 height_vel;
        } ghog;

#if !IN_JUL19
        struct
        {
            F32 time;
            xResponseCurve curve;
            F32 height;
        } hit_anim;

        struct
        {
            S32 type;
            F32 time;
            F32 rate;
            zExplosion::trail_emitter emitter;
        } hit_explosion; // GUESSED NAME
#endif

        void setup();
        void reset();
        void post_reset();
        void death();
        void update(F32 dt);
        void render();
        void render_extra();
        bool protruded() const
        {
            return flags & 0x2;
        }

#if !IN_JUL19
        bool vulnerable() const
        {
            return protruded();
        }
#endif

        void get_eye_surface_loc(xVec3& loc) const;
#if IN_JUL19
        void get_eye_matrix(xMat4x3& mat) const;
#else
        void get_eye_matrix(xMat3x3& mat) const;
        void get_eye_matrix_scaled(xMat4x3& mat) const;
#endif
        void face_player(bool snap);
        void snap_facing()
        {
            flags |= 0x4;
        }

        void face_target(const xVec3& target, bool snap);
        void set_height(F32 height, F32 blend_time);
        void reset_height(F32 blend_time);
#if !IN_JUL19
        void play_hit_anim();
        void render_flare(F32 width, F32 height, F32 alpha, F32 glow);
        void set_turn_speed(F32 yaw_accel, F32 yaw_max_vel, F32 pitch_accel, F32 pitch_max_vel);
        void reset_turn_speed();
        void update_hit_anim(F32 dt);
        void update_hit_explosion(F32 dt);
#endif
        void update_height(F32 dt);
        void apply_height();
        void refresh_goal();
        void interpolate_rotation(F32 dt);
        void apply_rotation();
        void setup_collision();
        void refresh_collision();
        bool turning() const
        {
            return (flags & 0x2) && (yaw_vel != 0.0f || pitch_vel != 0.0f);
        }

        void event_handler(xBase* from, xBase* to, U32 event, const F32* param, xBase* param_widget,
                           U32 param_widget_id);

        static void event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param,
                                           xBase* param_widget, U32 param_widget_id);
    };

    class leg_type
    {
    public:
        union
        {
            struct
            {
                child_entity_bound segment_bounds[6];
                child_entity_bound claw_bounds[4];
            };
            child_entity_bound bounds[10];
        };
#if IN_JUL19
        xQuat base_quat;
        xMat4x3 base_mat;
        S32 flags;
#else
        xMat4x3 base_mat;
        xQuat base_quat;

        struct
        {
            bool touch_damage;
            bool hide_claw;
            bool hip_pivot;
            bool disable_collision;
            bool claw_grounded;
            bool invulnerable;
            bool targetable; // GUESSED NAME
        } flag;
#endif
        S32 damage;
        F32 knockback;
        F32 claw_radius;
#if !IN_JUL19
        xVec3 throw_target; // GUESSED NAME
#endif
        const xVec3* knockback_dir;

        struct
        {
            xQuat start;
            xQuat end;
            F32 blend_rate;
            F32 blend;
        } hip_pivot;

#if !IN_JUL19
        struct
        {
            xVec3 last_loc;
            xVec3 center;

            // GUESSED NAMES
            xSndGroupHandle weak_sound;
            xSndGroupHandle hard_sound;

            struct
            {
                F32 rate;
                F32 emitted;
            } dust;

            struct
            {
                F32 rate;
                F32 emitted;
            } pebble;
        } stomp;
#endif

        void setup();
        void reset();
        void death();
        void update(F32 dt);
        void pre_animate(F32 dt);
        void transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
        void render();
#if !IN_JUL19
        bool vulnerable() const
        {
            return !flag.invulnerable && !flag.disable_collision && !flag.touch_damage;
        }
#endif

        void set_hip_pivot(const xQuat& rot, F32 blend_time);
        void damage_enable(S32 damage, F32 knockback, F32 claw_radius, const xVec3* knockback_dir);
        void damage_disable();
#if IN_JUL19
        bool damage_enabled() const
        {
            return flags & 0x1;
        }

        void hide_claw()
        {
            flags |= 0x2;
        }

        void show_claw()
        {
            flags &= ~0x2;
        }
#else
        bool damage_enabled() const
        {
            return flag.touch_damage;
        }

        void hide_claw()
        {
            flag.hide_claw = true;
        }

        void show_claw()
        {
            flag.hide_claw = false;
        }

        void collision_enable()
        {
            flag.disable_collision = false;
        }

        void collision_disable()
        {
            flag.disable_collision = true;
        }
#endif

        void setup_collision();
        void reset_collision();
        void refresh_collision();
        void get_claw_sphere(xSphere& sphere) const;
        bool hit_test_player(const xSphere& claw_sphere);
#if !IN_JUL19
        void setup_stomp();
        void reset_stomp();
        void update_stomp(F32 dt);
        F32 get_stomp_rate(F32 yvel, F32 xzvel, F32 down_vel_min, F32 down_vel_scale, F32 down_rate_min,
                           F32 down_rate_range, F32 up_vel_min, F32 up_vel_scale, F32 up_rate_min, F32 up_rate_range,
                           F32 side_vel_min, F32 side_vel_scale, F32 side_rate_min, F32 side_rate_range) const;
#endif
        void event_handler(xBase* from, xBase* to, U32 event, const F32* param, xBase* param_widget,
                           U32 param_widget_id);

        static void event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param,
                                           xBase* param_widget, U32 param_widget_id);
    };

    class clawrang_type
    {
    public:
        enum state_enum
        {
            STATE_INACTIVE,
            STATE_SPINUP,
            STATE_LAUNCH,
            STATE_CHARGE,
            STATE_ORBIT,
            STATE_RETURN,
            STATE_SPINDOWN,
            MAX_STATE
        };

#if IN_JUL19
        S32 flags;
        state_enum state;
        xMat4x3 mat;
        xModelInstance* claw_model;
        xModelBlur blur;
        F32 timer;
        F32 spinup_time_left;
        F32 flying_time_left;
        F32 spindown_time_left;
        F32 rot;
        F32 rot_vel;
        F32 rot_accel;
        xVec3 remount_loc; // GUESSED NAME
        xVec3 vel;
        xVec3 cyl_loc;
        xVec3 cyl_vel;
        F32 orbit_goal;
        F32 return_itime;
        S32 charges;
#else
        child_entity_bound cebound;
        xMat4x3 mat;
        xMat4x3 remount_mat;
        S32 flags;
        S32 hits; // GUESSED NAME
        state_enum state;
        xModelInstance* claw_model;
        xModelInstance* blur_model;
        xModelBlur blur;
        F32 blur_lifetime;
        xModelBlur::config_data blur_cfg;
        F32 timer;
        F32 spinup_time_left;
        F32 flying_time_left;
        F32 spindown_time_left;
        F32 spindown_itime;
        F32 rot;
        F32 rot_vel;
        F32 rot_accel;
        xVec3 vel;
        xVec3 accel;
        xVec3 vel_dir;
        xVec3 cyl_loc;
        xVec3 cyl_vel;
        xVec3 spin_axis;
        F32 spin_axis_mul;
        F32 bank_vel;
        F32 orbit_goal;
        F32 orbit_accel;
        F32 return_itime;
        F32 scale;
        F32 hurt_fader;
        S32 charges;
        F32 blend;
        F32 charge_neared_dx;
        F32 charge_neared_dz;

        struct
        {
            // GUESSED NAMES
            F32 accel_min;
            F32 accel_max;
            F32 maxv;
        } charge_ymove; // GUESSED NAME
        xVec3 blend_loc;
        xQuat blend_dir;
        xVec3 strafe_loc;

        struct
        {
            F32 spark;
            F32 glint;
            F32 pebble;
            F32 dust;
        } emitted;
        xFXRibbon ribbon_center_right;
        xFXRibbon ribbon_center_up;
        xFXRibbon ribbon_wake[2];
        zExplosion::trail_emitter hurt_trail_emitter;
        xShadowSimpleCache shadow_cache;
        xMat4x3 shadow_mat;
        xQuat attach_quat;
        F32 attach_drot;

        // GUESSED NAMES
        xSndGroupHandle spin_sound_group;
        xSndGroupHandle strafe_sound_group;
        iSndHandle spin_sound;
        iSndHandle strafe_sound;
#endif

        void setup();
        void reset();
        void death();
        void update(F32 dt);
#if IN_JUL19
        void render();
        void replace_claw();
        void restore_claw();
        void blur_begin(F32 lifetime);
        void blur_end();
        void start();
        void stop();
#else
        void transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
        void render();
        void replace_claw(bool, bool);
        void restore_claw();
        void set_blur_config(F32 lifetime, const xModelBlur::config_data& cfg);
        void blur_begin();
        void blur_end();
        void streak_begin();
        void streak_end();
        void start(S32 charges);
        void stop();
        void return_now();
        bool started() const { return state != STATE_INACTIVE; }
#endif
        bool visible() const { return flags & 0x1; }
#if !IN_JUL19
        bool can_return() const { return state == STATE_ORBIT && !(flags & 0x800); }
        S32 get_charges() const { return charges; }
        void set_charges(S32 charges) { this->charges = charges; } // GUESSED NAME: charges

        // GUESSED NAMES: args
        void set_autocharge(bool on)
        {
            flags &= ~0x10000;
            if (on) {
                flags |= 0x10000;
            }
        }
#endif
        F32 get_spinup_time_left() const { return spinup_time_left; }
        F32 get_flying_time_left() const { return flying_time_left; }
        F32 get_spindown_time_left() const { return spindown_time_left; }
        void get_remount_loc(xVec3& loc) const;
#if IN_JUL19
        // GUESSED NAMES: args
        F32 get_orbit_goal(const xVec3& loc, const xVec3& dir) const;
        F32 get_return_orbit_goal() const;
        F32 get_charge_orbit_goal() const;
        void apply_damage() const;
#else
        void get_remount_dir(xQuat& dir) const;
        bool too_close() const;
        bool on_screen() const;
        bool player_outside_orbit() const;
        bool at_far_side() const;
        F32 estimate_time_to_target() const;
        bool charge_ready() const;
        bool in_slam_volume() const;
        void apply_damage();
        void refresh_shadow();
        void render_shadow();
        void refresh_vulnerability();
        void setup_collision();
        void refresh_collision();
        void event_handler(xBase* from, xBase* to, U32 event, const F32* param, xBase* param_widget,
                           U32 param_widget_id);
        S32 check_slam_hit(const zCombatDamageInfo& info) const;
        S32 check_slam_hit() const;
        void apply_slam_hit(S32 damage);
#endif
        void start_spinup();
        void update_spinup(F32 dt);
        void start_launch();
        void update_launch(F32 dt);
#if IN_JUL19
        void start_charge();
#else
        void start_charge(bool);
#endif
        void update_charge(F32 dt);
        void start_orbit();
        void update_orbit(F32 dt);
#if !IN_JUL19
        F32 calc_stop_time() const;
        F32 calc_spindown_time() const;
        F32 calc_return_time() const;
#endif
        void start_return();
        void update_return(F32 dt);
#if !IN_JUL19
        void apply_blend(xMat4x3& mat, const xVec3& loc, const xQuat& dir, F32 blend) const;
#endif
        void start_spindown();
        void update_spindown(F32 dt);
#if !IN_JUL19
        void update_banking(F32 dt);
        bool need_focus() const;
        void update_focus(F32 dt);
        void update_blur_spin(F32 dt);
        void update_blur_spacial(F32 dt);
        void update_streak_effects(F32 dt);
        void update_strafe_effects(F32 dt);
        void update_sounds(F32 dt);
        void emit_sparks(F32, F32, F32, F32, F32, F32, F32, const xVec3&, F32, F32, F32, F32);
        void emit_glints(F32, F32, F32, F32, F32, F32, F32, const xVec3&, F32, F32, F32, F32);
        void emit_pebbles(F32, F32, F32, F32, F32, F32, F32, const xVec3&, F32, F32, F32, F32);
        void emit_dust(F32, F32, F32, F32, F32, F32, F32, const xVec3&, F32, F32, F32, F32);

        static void event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param,
                                           xBase* param_widget, U32 param_widget_id);
#endif
    };

    struct
    {
        bool ready_to_die;
        bool dead;
        bool face_player;
        bool invulnerable;
#if !IN_JUL19
        bool legs_invulnerable;
        bool camera_focus;
        bool fake_reset;
        bool phase_locked;
        bool body_damage;

        // GUESSED NAMES
        bool targetted;
        bool paused;
#endif
    } flag;
    bool need_post_setup;
    bool need_post_reset;
    xMat4x3 mat;
    state_type* states[MAX_STATE];
    state_type* active_state;
    xAnimState* anim_states[MAX_AS];
#if IN_JUL19
    // GUESSED NAMES
    sequence_type* sequences[MAX_SEQUENCE];
    sequence_type* sequence_stack[MAX_SEQUENCE];
#endif
    action_type* actions[MAX_ACTION];
#if IN_JUL19
    S32 sequence_stack_size; // GUESSED NAME
#endif
    variant_enum variant;
    F32 state_time;
    F32 hurt;
    perch_point* perches;
    S32 perches_size;
#if IN_JUL19
    xLaserBoltEmitter bolt;
#endif
    S32 phase;
#if IN_JUL19
    action_choice_data choices[19];
#else
    action_choice_data choices[20];
#endif
    S32 choices_size;
    S32 choice_priority;
#if !IN_JUL19
    action_choice_data action_chosen;
    action_choice_data action_history[64];
    S32 action_history_start;
    S32 action_history_size;
    F32 ground_y;
    S32 body_damage;
    F32 body_knockback;
    zTransientModelEmitter bomb_debris_emitter;
    F32 balls_ache_timer;
    S32 balls_hits; // GUESSED NAME
    xEntShadow entShadow_embedded;
    xShadowSimpleCache simpShadow_embedded;

    // GUESSED NAMES
    xMat4x3 shadow_mat;
    xModelInstance* shadow_model;
    xModelInstance* active_model;
    xModelInstance* ball_model;

    z::rubble_system rubble_system;
    iSndHandle ambience_sound; // GUESSED NAME
#endif

    struct
    {
        xVec3 center;
        F32 radius;
#if !IN_JUL19
        arena_extent* extents;
        S32 extents_size;
#endif
    } arena;

    struct
    {
        S32 prev;
        S32 current;
        S32 next;
        F32 blend;
#if !IN_JUL19
        F32 blend_time;
#endif
    } facing;

#if !IN_JUL19
    struct
    {
        hit_where_enum where;
        hit_where_enum where_original;
        F32 damage;
        F32 damage_original;
        S32 index;
        F32 rehit_time;
        F32 exit_time;
        F32 timer;
        anim_state_enum anim_state;
        hit_response_enum response_state;
    } hit_context;

    struct
    {
        collision_flags body;
        collision_flags head[2];
        collision_flags leg[5][10];
    } colltemp;

    struct
    {
        xLaserBoltEmitter laser;
        xLaserBoltEmitter::effect_data launch_effect[1]; // GUESSED NAME
        xLaserBoltEmitter::effect_data head_effect[2];
        xLaserBoltEmitter::effect_data impact_effect[2];
        xDecalEmitter trail;
        S32 impact_explosion;
        xDecal::emit_context decal_player;
        xResponseCurve decal_player_curve;
        xDecal::emit_context decal_env;
        xResponseCurve decal_env_curve;
        F32 hit_player_timer;
    } bolt;

    struct
    {
        xResponseCurve curve[MAX_VARIANT];
    } impact_decal;

    struct
    {
        xVec3 ground_loc;
        zShrapnelEmitterSphere shrap_emitter;
        debris_region debris;
        const xResponseCurve* shrap_rate_curve;
        const xResponseCurve* debris_rate_curve;
        const xResponseCurve* puff_rate_curve;
        const xResponseCurve* trail_rate_curve;
        F32 shrap_emitted;
        F32 debris_emitted;
        F32 puff_emitted;
        F32 trail_emitted;
        xDecal::emit_context decal;
    } rock_grab;
#endif

    head_type heads[MAX_HEAD];
    leg_type legs[MAX_LEG];
    clawrang_type clawrangs[MAX_CLAWRANG];
#if IN_JUL19
    rubble_system_type rubble_system;

    // GUESSED NAMES
    start_sequence_type start_sequence;
    v08_phase0_sequence_type v08_phase0_sequence;
    v08_phase1_sequence_type v08_phase1_sequence;
    v08_phase2_sequence_type v08_phase2_sequence;
    v08_phase3_sequence_type v08_phase3_sequence;
    v08_phase4_sequence_type v08_phase4_sequence;
#endif
    idle_state_type idle_state;
    jump_state_type jump_state;
    hit_state_type hit_state;
    bitch_slap_state_type bitch_slap_state;
    dervish_state_type dervish_state;
    ball_state_type ball_state;
    smash_rock_state_type smash_rock_state;
    throw_rock_state_type throw_rock_state;
    boomerang_state_type boomerang_state;
    beam_state_type beam_state;
    bolt_state_type bolt_state;
    claw_swing_state_type claw_swing_state;
    stab_state_type stab_state;
    beatit_state_type beatit_state;
#if !IN_JUL19
    death_state_type death_state; // GUESSED NAME
#endif
    idle_action_type idle_action;
    jump_action_type jump_action;
    hit_action_type hit_action;
    bitch_slap_action_type bitch_slap_action;
    dervish_action_type dervish_action;
    ball_action_type ball_action;
    smash_rock_action_type smash_rock_action;
    throw_rock_action_type throw_rock_action;
    boomerang_action_type boomerang_action;
    beam_action_type beam_action;
    bolt_action_type bolt_action;
    claw_swing_action_type claw_swing_action;
    stab_action_type stab_action;
    beatit_action_type beatit_action;
#if !IN_JUL19
    cooldown_action_type cooldown_action;
#endif
    near_beatit_action_type near_beatit_action;
    jump_near_action_type jump_near_action;
    jump_away_action_type jump_away_action;
    intermission_action_type intermission_action;
    death_action_type death_action;

#if IN_JUL19
    static const S32 max_phase[MAX_VARIANT];
    static const action_choice_data standard_action_choices[5];
#else
    static const action_choice_data standard_action_choices[6];
#endif
    static const action_choice_data phase_action_choices[2][8][10];
    static const intermission_stage intermission_sequence[2][3][10];

    zNPCBossOmnidroid();
    ~zNPCBossOmnidroid();

    void debug_init() {}
    void destroy();
    virtual void add_states(xAnimTable* table);
    virtual void add_transitions(xAnimTable* table);
    virtual void init_npc(xEntAsset* asset);
#if !IN_JUL19
    virtual void scene_setup();
#endif
    virtual void setup();
    virtual void reset();
    virtual void render_extra();
    virtual void activate();
    virtual void deactivate();
    virtual void damage(const zCombatDamageInfo& damageInfo);
    void event_handler(xBase* from, U32 event, const F32* param, xBase* param_widget, U32 param_widget_id);
    void update(F32 dt);
    void debug_update(F32) {}
    void debug_pre_update(F32) {}
    void post_setup();
    void post_reset();
    void render();
    void debug_render_internal() {}

    static void event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param, xBase* param_widget,
                                       U32 param_widget_id);
    static void update_callback(xEnt* ent, xScene* scene, F32 dt);
    static void render_callback(xEnt* ent);
    static void before_anim_matrices_callback(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    static void process_leg_bones_callback(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
#if !IN_JUL19
    static void bolt_impact_callback(xLaserBoltEmitter::bolt& b, void* context);
    static void bomb_exploded(z::rubble_bomb& bomb, F32 ground_y, void* context);
    static bool allow_rubble_pickup_spawn(const xVec3& loc);
#endif

    // GUESSED NAMES: args
    void anim_set_state(anim_state_enum state, F32 blend, bool restart)
    {
        anim_set_state(anim_states[state], blend, restart);
    }

    void anim_set_state(xAnimState* state, F32 blend, bool restart);
    xAnimState* anim_get_state() const
    {
        return model->Anim->Single->State;
    }

    anim_state_enum anim_get_state_id() const
    {
        return (anim_state_enum)anim_get_state()->UserFlags;
    }

    void anim_slam_state(xAnimState* state, F32 time);
    // GUESSED NAMES: args
    void anim_slam_state(anim_state_enum state, F32 time)
    {
        anim_slam_state(anim_states[state], time);
    }

    // GUESSED NAMES: args
    F32 anim_duration(anim_state_enum state) const
    {
        return anim_duration(anim_states[state]);
    }

    // GUESSED NAMES: args
    F32 anim_duration(xAnimState* state) const
    {
        return state->Data->Duration;
    }

    F32 anim_duration() const
    {
        return anim_get_state()->Data->Duration;
    }

    F32 anim_time_remaining() const
    {
        return anim_duration() - anim_time_current();
    }

    F32 anim_time_current() const
    {
        return model->Anim->Single->Time;
    }

    void load_waypoints();
    void load_models();
#if !IN_JUL19
    void load_textures();
#endif
    void reset_models();
    void set_state(state_enum state, bool force);
    void refresh_collision_volumes();
    void transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    void pre_animate(F32 dt);
    void post_animate(F32 dt);
#if !IN_JUL19
    void post_move(F32 dt);
#endif
    void reorient_bones(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    void eval_leg_points(xVec3* points, S32 leg, S32 count);
    // GUESSED NAMES: args, locals
    S32 get_leg_index(S32 leg) const
    {
        S32 index = leg + get_facing();
        if (index >= MAX_LEG) {
            index -= MAX_LEG;
        }
        return index;
    }

    S32 get_facing() const { return facing.next; }
    void eval_leg_matrices(xMat4x3* mats, S32 leg, S32 count);
#if !IN_JUL19
    void refresh_simple_shadow();
    void setup_simple_shadow();
    void render_simple_shadow();
    void pause();
    void unpause();
#endif
    bool sphere_hits_player(const xSphere& sphere);
    bool bound_hits_player(const xBound& bound);
    bool ray_hits_player(const xRay3& ray);
#if IN_JUL19
    void hurt_player(S32 damage, F32 knockback)
    {
        hurt_player(damage, knockback, mat.pos);
    }

    void hurt_player(S32 damage, F32 knockback, F32 dx, F32 dz);
    void hurt_player(S32 damage, F32 knockback, const xVec3& from);
    void damage_scene(const xSphere& sphere, S32 damage);
    void damage_scene(const xRay3& ray, S32 damage);
    void damage_all(const xSphere& sphere, S32 damage, F32 knockback)
    {
        damage_all(sphere, damage, knockback, mat.pos);
    }

    void damage_all(const xSphere& sphere, S32 damage, F32 knockback, F32 dx, F32 dz);
    void damage_all(const xSphere& sphere, S32 damage, F32 knockback, const xVec3& from);
    void damage_all(const xBound& bound, S32 damage, F32 knockback, F32 dx, F32 dz);
    void damage_all(const xRay3& ray, S32 damage, F32 knockback, F32 dx, F32 dz);
    void damage_all(const xRay3& ray, S32 damage, F32 knockback, const xVec3& from);
#else
    bool hurt_player(S32 damage, F32 knockback, zHitSource source)
    {
        return hurt_player(damage, knockback, mat.pos, source);
    }

    bool hurt_player(S32 damage, F32 knockback, F32 dx, F32 dz, zHitSource source, F32 sin_pitch, F32 cos_pitch);
    bool hurt_player(S32 damage, F32 knockback, F32 dx, F32 dz, zHitSource source);
    bool hurt_player(S32 damage, F32 knockback, const xVec3& from, zHitSource source);
    void damage_scene(const xSphere& sphere, S32 damage, zHitSource source);
    void damage_scene(const xRay3& ray, S32 damage, zHitSource source);
    void damage_scene(const xBound& bound, S32 damage, zHitSource source);
    bool damage_all(const xSphere& sphere, S32 damage, F32 knockback, zHitSource source)
    {
        return damage_all(sphere, damage, knockback, mat.pos, source);
    }

    bool damage_all(const xSphere& sphere, S32 damage, F32 knockback, F32 dx, F32 dz, zHitSource source);
    bool damage_all(const xSphere& sphere, S32 damage, F32 knockback, const xVec3& from, zHitSource source);
    bool damage_all(const xRay3& ray, S32 damage, F32 knockback, F32 dx, F32 dz, zHitSource source);
    void body_damage_enable(S32 damage, F32 knockback);
    void body_damage_disable();
    static void get_collision_flags(collision_flags& flags, const xEnt& ent);
    static void set_collision_flags(const collision_flags& flags, xEnt& ent);
    void colltemp_off();
    void colltemp_restore();
#endif
    bool player_in_cylinder(F32 min_radius, F32 max_radius, F32 predict_time);
    void reset_facing();
    void update_facing(F32 dt);
#if IN_JUL19
    void set_facing(S32 to, bool immediate);
#else
    F32 get_facing_blend_time() const;
    void set_facing(S32 facing, F32 blend_time);
    void cancel_next_facing();
#endif
    void update_auto_facing(F32 dt);
    S32 get_nearest_facing(const xVec3& target, F32 yaw_offset) const;
    bool blending_facing() const
    {
        return facing.blend < 1.0f || facing.next != facing.current;
    }

#if IN_JUL19
    void setup_sequences();
    void reset_sequences();
#endif
    void setup_states();
    void reset_states();
    void update_states(F32 dt);
    void setup_actions();
    void reset_actions();
    head_type& get_top_head()
    {
        return heads[0];
    }

    head_type& get_bottom_head()
    {
        return heads[1];
    }

    void setup_heads();
    void reset_heads();
    void update_heads(F32 dt);
    // GUESSED NAMES: args
    leg_type& get_leg(S32 index)
    {
        return legs[get_leg_index(index)];
    }

    void setup_legs();
    void process_leg_bones(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    void reset_legs();
    void update_legs(F32 dt);
#if !IN_JUL19
    void reset_bolts();
    void update_bolts(F32 dt);
    // GUESSED NAMES: args
    bool within_arena(const xVec3& loc, F32 radius) const
    {
        return within_arena(loc.x - arena.center.x, loc.z - arena.center.z, radius);
    }
    bool within_arena(F32 Cx, F32 Cz, F32 expand) const;
    void set_rubble_config(z::rubble_system_config& config);
#endif
    void setup_rubble();
    void setup_bolt_emitter();
#if !IN_JUL19
    void refresh_bolt_decals();
    void setup_debris();
    void reset_debris();
    void update_debris(F32 dt);
    void emit_debris(const debris_region& region, const xVec3& center);
    void setup_rock_grab();
    void reset_rock_grab();
    void update_rock_grab(F32 dt);
    void start_rock_grab_effects(const xResponseCurve& shrap_rate_curve, const xResponseCurve& debris_rate_curve,
                                 const xResponseCurve& puff_rate_curve, const xResponseCurve& trail_rate_curve);
    void stop_rock_grab_effects();
    void update_rock_grab_effects(F32 dt, F32 t);
    void setup_impact_decal();
    void refresh_impact_decal(xDecal::emit_context& context, F32 scale);
#endif
    void refresh_phase();
#if IN_JUL19
    void hit_body(F32 damage, zHitSource source);
    void hit_head(S32 index, F32 damage, zHitSource source);
    void hit_leg(S32 index, F32 damage, zHitSource source);
    void hit_claw(S32 index, F32 damage, zHitSource source);
#else
    void refresh_hud();
    void hit(hit_where_enum where, F32 damage, S32 index);
    F32 hit_response_time() const;
    void hit_respond();
    void hit_update(F32 dt);
    void hit_cancel();
    bool hit_finished() const;
#endif
    void get_scaled_matrix(xMat4x3& scaled_mat) const;
#if IN_JUL19
    void clamp_by_arena(xVec3& loc) const;
#else
    void clamp_by_arena_circle(xVec3& loc) const;
    bool clamp_by_arena_extent(xVec3& loc, F32 expand) const;
    void nearest_arena_border_point(xVec3& loc, F32 expand) const;
    // GUESSED NAMES: args
    void get_arena_point(F32& x, F32& z, const arena_extent& extent, F32 expand) const
    {
        x = extent.x * extent.radius + extent.nx * expand;
        z = extent.z * extent.radius + extent.nz * expand;
    }

    F32 clip_ray_by_arena(F32 Cx, F32 Cz, F32 Vx, F32 Vz, F32 dist, F32 expand) const;
    F32 clip_ray_by_arena_far(F32 Cx, F32 Cz, F32 Vx, F32 Vz, F32 expand, S32* extent) const;
#endif
    F32 get_yaw_to_target(const xVec3& target) const;
    F32 get_body_radius() const;
#if IN_JUL19
    F32 get_ground_y() const;
#else
    F32 get_ground_y() const
    {
        return ground_y;
    }

    void refresh_ground_y();
    void update_targetting();
#endif
    S32 at_perch() const;
    bool near_player() const;
    void die();
#if IN_JUL19
    // GUESSED NAMES: args
    clawrang_type& get_clawrang(S32 index)
    {
        return clawrangs[get_clawrang_index(index)];
    }

    // GUESSED NAMES: args
    S32 get_clawrang_index(S32 index) const
    {
        return get_leg_index(index);
    }
#else
    void get_stomp_placement(xVec3* loc, xVec3* vel, S32 size, const xVec3& center, F32 radius, F32 xzvel_min,
                             F32 xzvel_max, F32 yvel_min, F32 yvel_max) const;
    bool check_hit_connect(xEnt& ent, zCombatDamageInfo& info) const;
    // GUESSED NAMES: args
    S32 get_clawrang(const xEnt& ent) const
    {
        if ((const void*)&ent < clawrangs || (const void*)&ent >= clawrangs + MAX_CLAWRANG) {
            return -1;
        }

        return ent.id;
    }

    // GUESSED NAMES: args, locals
    S32 get_leg(const xEnt& ent) const
    {
        if ((const void*)&ent < legs || (const void*)&ent >= legs + MAX_LEG) {
            return -1;
        }

        S32 leg, segment;
        get_leg_segment(leg, segment, ent.id);
        return leg;
    }
#endif

    // GUESSED NAMES: args
    void get_leg_segment(S32& leg, S32& segment, U32 id) const
    {
#if IN_JUL19
        leg = id >> 8;
#else
        leg = (id >> 8) & 0xFF;
#endif
        segment = id & 0xFF;
    }

#if !IN_JUL19
    // GUESSED NAMES: args
    S32 get_head(const xEnt& ent) const
    {
        if ((const void*)&ent < heads || (const void*)&ent >= heads + MAX_HEAD) {
            return -1;
        }

        return ent.id;
    }
#endif

    // GUESSED NAMES: args
    U32 get_claw_id(S32 leg, S32 claw) const
    {
        return (leg << 8) | 0x10000 | claw;
    }

    // GUESSED NAMES: args
    U32 get_leg_segment_id(S32 leg, S32 segment) const
    {
        return (leg << 8) | segment;
    }

    // GUESSED NAMES: args
    bool is_claw_id(U32 id) const
    {
        return (id >> 16) & 0x1;
    }

    // GUESSED NAMES: args
    bool partofme(const xEnt& ent) const
    {
#if IN_JUL19
        return &ent == this || ent.baseType == eBaseTypeNPCAdditionalObj;
#else
        return &ent == this || ent.baseType == eBaseTypeOmnidroidal;
#endif
    }

#if IN_JUL19
    // GUESSED NAMES: args
    bool ownedbyme(const xEnt& ent) const
    {
        return partofme(ent) || ent.baseType == eBaseTypeOmnidroidal;
    }
#else
    F32 gimme_throw_delay() const;
#endif
    state_enum next_state();
#if !IN_JUL19
    void add_action_history(const action_choice_data& choice);
    F32 get_historical_probability(action_enum id) const;
    S32 get_last_usage(action_enum action, S32 history) const;
#endif
    void start_choice();
    void add_choices(const action_choice_data* action_choices);
#if IN_JUL19
    action_enum make_choice();
#else
    action_choice_data& make_choice();
#endif

    virtual const char* get_type_name() const { return "boss|omnidroid"; }
    virtual void BehaviorUpdate(F32) {}
    virtual void update_npc(F32) {}
    virtual void render_npc() {}
    virtual void update_bounds() {}
    virtual U32 get_throw_anim_code() { return 0; }
    virtual bool static_object_carry() { return false; }
    virtual bool player_orient_carry() { return false; }
    virtual bool grabbable(GrabType grabType) { return false; }
    virtual bool punchable() { return false; }
#if IN_JUL19
    virtual void culling_changed() {}
#else
    virtual void culling_changed() { baseFlags &= (U8)~k_XBASE_IS_UPDATE_CULLED; }
#endif
    virtual xEnt* get_target_ent() const { return NULL; }
    virtual const xVec3& get_target_pos() const { return xVec3::m_Null; }
    virtual const xVec3& get_target_dir() const { return xVec3::m_Null; }
    virtual F32 get_target_dist() const { return 0.0f; }
    virtual const xVec2& get_target_dir_2d() const { return *(const xVec2*)&xVec3::m_Null; }
    virtual F32 get_target_dist_2d() const { return 0.0f; }
    virtual const xVec3& get_aim_pos() const { return xVec3::m_Null; }
    virtual const xVec3& get_aim_dir() const { return xVec3::m_Null; }
    virtual F32 get_aim_dist() const { return 0.0f; }
    virtual const xVec3& get_aim_offset() const { return xVec3::m_Null; }
    virtual void move() {}
    virtual void change_bounds(F32, xVec3, bool) {}
    virtual void deliver_damage(const zCombatDamageInfo&) {}
    virtual bool valid_damage(const zCombatDamageInfo&) { return false; }
    // GUESSED NAMES: args
    virtual bool system_event(xBase* from, xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                              U32 toParamWidgetID)
    {
        event_handler(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        return true;
    }
    virtual void before_anim_matrices(xAnimPlay*, xQuat*, xVec3*, S32) {}
    virtual void debug_render() {}
};

void hack_ni03_mine_damage_player(const xVec3& pos);
bool hack_omnidroid_check_hit_connect(xEnt&, zCombatDamageInfo&);
void hack_nj03_lava_damage_player(const xSurface& surface, const zCombatDamageInfo& info);

#endif
