#ifndef ZDASHPLAYER_H
#define ZDASHPLAYER_H

#include "zPlayer.h"
#include "zBehavior.h"
#include "zDashCam.h"
#include "zHudDashMeter.h"
#include "zUIIncredibles.h"

struct zTimedSplashAsset;
struct zSurfaceProps;

namespace x
{
    struct NURBS;
}

namespace xRumble
{
    struct effect;
}

namespace zHud
{
    class TextureFlasher;
}

namespace zDash
{
    struct blur_data;

    class player : public zPlayer
    {
    public:
        enum track_cast
        {
            LEFT,
            RIGHT,
            NONE
        };

        bool dead;
        bool cheating;
#if IN_AUG10
        bool upside_down_air;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        iSndHandle wind_sound; // GUESSED NAME
#endif
        F32 DASH_SETTLE_RATE;
        F32 speed;
        F32 friction;
        F32 dpos_diff;
        F32 last_floor_height;
        F32 floor_height_v;
        F32 scale;
        xVec3 velocity;
        xVec3 impulse;
        xVec3 floor_position;
        camera cam;
        behavior_manager manager;
        xSndGroupHandle dash_dead_soundgroup;
        blur_data* blur;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool arrived; // GUESSED NAME
#endif
        track_cast track_cast_clamp;

        virtual void Init(xEntAsset* asset);
        virtual void BoundUpdate(xVec3* pos);
        virtual void Update(F32 dt);
        virtual void EndUpdate(F32 dt);
        virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
        virtual void Render();
        virtual void HandleEvent(xBase* from, U32 thisEvent, const F32* toParam, xBase* toParamWidget,
                                 U32 toParamWidgetID);
        virtual void Reset();
        virtual bool IsDead() const;
        virtual void Exit();
        virtual bool Damage(const zCombatDamageInfo& damageInfo);
        virtual bool CanTakeDamage() const;
        virtual void SetCamera();
        virtual const xVec3* GetFloorPosition() const { return &floor_position; }
        virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby);
        virtual void FindStaticCollisions(const xSphere& sphere);
        virtual bool CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
        virtual void RegisterCollision(const SphereCollisionResults& scene_collide);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
#if !IN_JUL19
        virtual bool NeedsHealth() const { return true; }
        virtual bool NeedsIncrediPower() const { return true; }
        virtual void GiveHealth(S32 hitpoints, bool);
        virtual void GiveIncrediPower(S16 amount, bool);
        virtual S32* GetHeadBones();
#endif

        void reset_blur();
        void refresh_blur();
        void kill();
        void find_floor_position(F32 dt);
        void assign_floor_normal();
        void set_new_orientation(F32 dt);
#if IN_JUL19
        void set_impulse(const xVec3& new_impulse)
        {
            impulse = (cam.mat.at.dot(new_impulse) < 0.0f) ? -new_impulse : new_impulse;
        }
#else
        void set_impulse(const xVec3& new_impulse);
#endif

        template <class T>
        void add_behavior(behavior_implementation<T>* new_behavior, S8 priority = -1)
        {
            manager.add_behavior(new_behavior, this, priority);
        }

        behavior* get_current_behavior() { return manager.get_current_behavior(); }
        camera& get_camera() { return cam; }
        const F32& get_speed() const { return speed; }
        const F32& get_friction() const { return friction; }
        F32& get_dpos_diff() { return dpos_diff; }
        const xVec3& get_velocity() const { return velocity; }
        const xVec3& get_impulse() const { return impulse; }
        const bool& is_cheating() const { return cheating; }
        track_cast get_track_cast() { return track_cast_clamp; }
        void set_track_cast(track_cast new_cast) { track_cast_clamp = new_cast; }

        void add_friction(F32 amount)
        {
            friction = CLAMP(friction + amount, 0.0f, 1.0f);
            stats::add("Total Friction", MIN(amount, 1.0f - amount));
        }

        void set_velocity(const xVec3& new_velocity)
        {
            velocity = new_velocity;
            speed = new_velocity.length();
        }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        void enable_cheat()
        {
            cheating = true;
            get_camera().enable_cheat();
        }

        void disable_cheat()
        {
            cheating = false;
            get_camera().disable_cheat();
        }
#endif
    };
} // namespace zDash

#if !IN_JUL19
class zTimedSplash : private xBase
{
public:
    S32 splash;
    xSndGroupHandle soundgroup;
    zTimedSplashAsset* asset;

    static void Init(xBase& data, xDynAsset& asset, size_t);
    void Init(zTimedSplashAsset* asset);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
};

extern U8 DASH_LEVEL;
#endif

xVec3 calculate_normal(xVec3* vertex, xVec3* normal, const xVec3& point);

namespace zDash
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    struct uv_animated_model
    {
        RpAtomic* model;
        RwTexCoords* uv;
        S32 uvsize;
        xVec2 offset;
        xVec2 offset_vel;

        bool init(RpAtomic* m)
        {
            model = m;
            if (!m) {
                return false;
            }
            if (!clone_uv(uv, uvsize, m)) {
                return false;
            }
            offset.assign(0.0f, 0.0f);
            offset_vel.assign(0.0f, 0.0f);
            return true;
        }

        bool clone_uv(RwTexCoords*& coords, S32& size, RpAtomic* m) const
        {
            RwTexCoords* src;
            if (!get_uv(src, size, m)) {
                return false;
            }
            coords = (RwTexCoords*)xMEMALLOC(size * sizeof(RwTexCoords), 0);
            if (!coords) {
                return false;
            }
            memcpy(coords, src, size * sizeof(RwTexCoords));
            return true;
        }

        bool get_uv(RwTexCoords*& coords, S32& size, RpAtomic* m) const
        {
            coords = NULL;
            size = 0;
            RpGeometry* geom = m->geometry;
            if (!geom) {
                return false;
            }
            size = geom->numVertices;
            if (size <= 0) {
                return false;
            }
            coords = geom->texCoords[0];
            return coords != NULL;
        }

        void update(F32 dt)
        {
            if (offset_vel.x != 0.0f || offset_vel.y != 0.0f) {
                offset += offset_vel * dt;
                offset.x = xfmod(offset.x, 1.0f);
                offset.y = xfmod(offset.y, 1.0f);
                refresh();
            }
        }

        void refresh()
        {
            RpGeometry* geom = model->geometry;
            RwTexCoords* src = uv;
            RwTexCoords* end = uv + uvsize;
            RwTexCoords* dst = geom->texCoords[0];
            RpGeometryLock(geom, rpGEOMETRYLOCKTEXCOORDS);
            while (src < end) {
                dst->u = src->u + offset.x;
                dst->v = src->v + offset.y;
                src++;
                dst++;
            }
            RpGeometryUnlock(geom);
        }
    };
#endif

    class water;
    class boost;
    class friction_death;

    class dash_move : public behavior_implementation<player>
    {
    public:
        F32 direction_v;

        static F32 GRAVITY;
        static F32 LOOK_AHEAD;
        static F32 SPEED_FAST;
        static F32 SPEED_NORMAL;
        static F32 SPEED_SLOW;
        static F32 time_since_start;

        virtual const char* getName() { return "dash_move"; }
        virtual void setup();
        virtual void reset();
        virtual void adjust_desired_direction(xVec3& desired_direction, F32 dt);

        void set_rotation_delta(F32 dt);
        xVec3 get_desired_direction(F32& controller_magnitude);
        void apply_gravity(F32 dt);
        void calculate_velocity(F32 dt);
    };

    class dash_jump : public ::jump
    {
    public:
#if !IN_JUL19
        F32 old_fall_gravity;
        F32 old_fall_gravity_blend_time;
        F32 old_height;
#endif

        virtual void Update(F32 dt);

#if !IN_JUL19
        void setup();
        void reset();
#endif
        void set(F32 fall_gravity, F32 fall_gravity_blend_time, F32 height);
    };

// GUESSED NAME
#define DASH_BEHAVIOR_CALLBACK(type, owner_type, method)                                          \
    static U32 an##method(xAnimTransition* tran, xAnimSingle* anim, void* object)                 \
    {                                                                                             \
        owner_type* p = (owner_type*)object;                                                      \
        if (p->get_current_behavior() == NULL) {                                                  \
            return 0;                                                                             \
        }                                                                                         \
        return ((type*)p->get_current_behavior())->method(tran, anim);                            \
    }

    class jump : public dash_move
    {
    public:
        dash_jump normal_jump;

        virtual const char* getName() { return "jump"; }
        virtual bool system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                  xBase* to_param_widget, U32 to_param_widget_id);
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
#if !IN_JUL19
        virtual void reset();
#endif
        virtual bool runnable(F32 dt);

        DASH_BEHAVIOR_CALLBACK(jump, player, landed)

        U32 landed(xAnimTransition* tran, xAnimSingle* anim);
    };

    struct dust_particle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 rot;
        F32 a;
        F32 c;
        F32 rot_change;
        F32 vel_change;
    };

    class dust : public behavior_implementation<player>
    {
    public:
        dust_particle* particle;
        const water& water_behavior;
        RwTexture* texture;
        xVec3 last_position;
        F32 emit_remaining;

        dust(const water& w) : water_behavior(w) {}

        virtual const char* getName() { return "dust"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt);

        void update_particles(F32 dt);
        void emit_particles(F32 dt);
        void add_particles_to_ptank();
    };

    class run : public dash_move
    {
    public:
#if !IN_JUL19
        bool in_ft01;
#endif
        F32 animation_very_slow_speed;
        F32 animation_boost_speed;
        F32 turn_lean_k;
        F32 turn_lean_v;
        F32 speed_lean_k;
        F32 speed_lean_v;
        F32 slow_adjust_multiplier;

        virtual const char* getName() { return "run"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);

        F32 get_target_x_lean();
        F32 get_target_y_lean();
    };

    class water_spray
    {
    public:
        struct config
        {
            F32 min_life;
            F32 max_life;
            F32 min_size;
            F32 radius;
            F32 max_size;
            F32 velocity;
            F32 emit_rate;
            F32 fade_start;
            F32 gravity;
            U8 r;
            U8 g;
            U8 b;
            F32 glow;
            F32 min_rot;
            F32 max_rot;
            F32 size_delta;
            xVec3 start_velocity;
        };

        struct particle
        {
            xVec3 pos;
            F32 size;
            xVec3 vel;
            F32 life;
            F32 rot;
            F32 rot_delta;
            xMat4x3* mat;
            config* cfg;
        };

        static void setup();
        static void scene_setup();
        static void emit(xVec3 position, xVec3 normal, F32& emit_remaining, F32 dt, xMat4x3* mat, config* cfg);
        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

        static S32 system_id;
        static bool need_setup;
        static config default_config;
    };

    class friction_effects : public behavior_implementation<player>
    {
    public:
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool enabled; // GUESSED NAME
#endif
        U8 flash_alpha;
        F32 near_death_threshold;
        F32 smoke_emit_remaining;
        F32 ahead_smoke_emit;
        xSndGroupHandle dash_too_hot_soundgroup;
        xSndGroupHandle dash_cool_down_soundgroup;

        virtual const char* getName() { return "friction_effects"; }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        virtual void exit_state();
#endif
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt);
        virtual void update(F32 dt);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        void disable() { enabled = false; }
#endif
    };

    class timer : public behavior_implementation<player>
    {
    public:
        bool use_velocipod;
        bool dead;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool out_of_time; // GUESSED NAME
#endif
        F32 outer_radius;
        F32 inner_radius;
        F32 dash_position;
        F32 following_npc_position;
        F32 reached_point;
        F32 next_point;
        F32 u;
        F32 start_u;
#if IN_JUL19
        x::NURBS* spline;
        F32 last_time;
#else
        F32 last_time;
#if !IN_AUG05 && !IN_AUG10
        iSndHandle dash_low_on_time_sound; // GUESSED NAME
#endif
        x::NURBS* spline;
#endif
        F32 time;
        S32 shots_left;
        F32 shot_time;
        zHud::DashMeter* dash_meter;
        xSndGroupHandle dash_low_on_time_soundgroup;
#if !IN_JUL19
        boost& boost_state;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        // GUESSED NAMES
        friction_effects& friction_effects_state;
        friction_death& friction_death_state;
#endif
        enum
        {
            FORWARD,
            BACKWARD
        } direction;
        enum
        {
            // GUESSED NAMES
            CHECKPOINT_FORWARD,
            CHECKPOINT_BACKWARD
        } checkpoint_direction;

#if IN_AUG05 || IN_AUG10
        timer(boost& b) : boost_state(b) {}
#elif !IN_JUL19
        timer(boost& b, friction_effects& f, friction_death& d)
            : boost_state(b), friction_effects_state(f), friction_death_state(d)
        {
        }
#endif

        virtual const char* getName() { return "timer"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32) { return true; }
        virtual bool exclusive() { return false; }
        virtual bool system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                  xBase* to_param_widget, U32 to_param_widget_id);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        void set_checkpoint();
#endif
        void set_offset(zHud::DashMeter::eDashMeterLayer layer, F32 offset);
    };

    class wall_hit : public dash_move
    {
    public:
        bool hit;
        bool last_collision_trip;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool object_collision; // GUESSED NAME
#endif
#if !IN_JUL19
        F32 splash_time;
        S32 dash_splash;
        xSndGroupHandle splash_soundgroup;
#endif
        xSndGroupHandle dash_impact_soundgroup;
        F32 speed;
        F32 slow;
        xVec3 impact_point;
        xVec3 impact_normal;
        F32 dust_emit_time;
        F32 time;
        F32 dust_emit_remaining;
#if !IN_JUL19
        F32 damage_wait_time;
#endif
        xVec3 last_position;
        xRumble::effect* rumble_effect;
        const water& water_state;

        wall_hit(const water& w) : water_state(w) {}

        virtual const char* getName() { return "wall_hit"; }
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
#if !IN_JUL19 && !IN_AUG05
        virtual void exit_state();
#endif
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void register_collision(const SphereCollisionResults& scene_collide);
    };

    class trip : public dash_move
    {
    public:
        bool tripping;
        S32 button_count;
        F32 time;
        F32 speed;
        F32 slow;
        F32 time_ignore_button;

        virtual const char* getName() { return "trip"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void register_collision(const SphereCollisionResults& scene_collide);

        DASH_BEHAVIOR_CALLBACK(trip, player, death)
        DASH_BEHAVIOR_CALLBACK(trip, player, recover)
        DASH_BEHAVIOR_CALLBACK(trip, player, no_recover_cb)

        U32 death(xAnimTransition* tran, xAnimSingle* anim);
        U32 recover(xAnimTransition* tran, xAnimSingle* anim);
        U32 no_recover_cb(xAnimTransition* tran, xAnimSingle* anim);
    };

    class friction_death : public dash_move
    {
    public:
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool out_of_time; // GUESSED NAME
#endif
        F32 speed;
        F32 slow;

        virtual const char* getName() { return "friction_death"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        virtual void setup();
        virtual void reset();
#endif
        virtual bool runnable(F32 dt);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        F32 start_fade_time();
        void set_out_of_time() { out_of_time = true; }
#endif
    };

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    class fall : public behavior_implementation<player>
#else
    class fall : public dash_move
#endif
    {
    public:
        virtual const char* getName() { return "fall"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
#if !IN_JUL19
        virtual void update(F32 dt);
#endif
        virtual bool runnable(F32 dt);
        virtual bool collision_response(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                        xVec3& response_dpos, bool collide_on);
    };

    class loop : public run
    {
    public:
        bool right_loop;

        virtual const char* getName() { return "loop"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
        virtual void adjust_desired_direction(xVec3& desired_direction, F32 dt);
    };

    class boost : public behavior_implementation<player>
    {
    public:
        F32 WARP_INTENSITY;
        F32 WARP_DURATION;
        F32 WARP_RADIUS;
        F32 BOOST_SPEED;
        F32 BOOST_FRICTION_RATE;
        F32 BOOST_FRICTION_CONSTANT;
        F32 BOOST_LEVEL_TIME;
        F32 BOOST_START_SPEED;
        F32 BOOST_WAIT_TIME;
        F32 boost_blur;
        F32 fire_emit_remaining;
        bool playing_loop_sound;
        iSndHandle start_sound;
        iSndHandle loop_sound;
        iSndHandle end_sound;
        xSndGroupHandle boost_start_soundgroup;
        xSndGroupHandle boost_loop_soundgroup;
        xSndGroupHandle boost_end_soundgroup;
        const water& water_state;
        const run& run_state;
        F32 time;
        F32 wait_time;

        boost(const water& w, const run& r) : water_state(w), run_state(r) {}

        virtual const char* getName() { return "boost"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt);
    };

    class sink : public behavior_implementation<player>
    {
    public:
        bool sinking;

        virtual const char* getName() { return "sink"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);

        void start();
    };

    class airborne : public dash_move
    {
    public:
        virtual const char* getName() { return "airborne"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
    };

    class incredimeter_hud : public behavior_implementation<player>
    {
    public:
        static bool should_flash_static(void* context, zHud::TextureFlasher* pFlasher);

        virtual const char* getName() { return "incredimeter"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }

        bool should_flash(zHud::TextureFlasher* pFlasher);

#if !IN_JUL19 && !IN_AUG05
        xSndGroupHandle flash_sound_loop;
        iSndHandle flash_sound_loop_handle;
#endif
    };

    class water : public dash_move
    {
    public:
        bool in_water;
        xBound bound;
        sink& sink_behavior;
        F32 distance;
        F32 residual_cool_time;
        xEnt* last_entity;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        // GUESSED NAMES
        xModelInstance* feet_model;
        xModelInstance* hand_model;
        uv_animated_model feet_uv;
        uv_animated_model hand_uv;
#endif
#if !IN_JUL19
        xSndGroupHandle water_run_soundgroup;
        iSndHandle water_run_sound;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        F32 unk_BC;
        F32 unk_C0;
#endif

        water(sink& s) : sink_behavior(s) {}

        virtual const char* getName() { return "water"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
#if !IN_JUL19
        virtual void exit_state();
#endif
        virtual void update(F32 dt);
        virtual void setup();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        virtual void exit();
#endif
        virtual void reset();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        virtual void render();
#endif
        virtual bool runnable(F32 dt);

        bool check_for_water(xEnt* ent, zSurfaceProps* props);
        bool operator()(xEnt& ent);
        bool active() const;
    };

    class proximity : public behavior_implementation<player>
    {
    public:
        xBound bound;

        virtual const char* getName() { return "proximity"; }
        virtual void update(F32 dt); // UNUSED
    };

    class car_check : public behavior_implementation<player>
    {
    public:
        xBound bound;

        virtual const char* getName() { return "car_check"; }
        virtual void update(F32 dt);
        virtual bool runnable(F32) { return true; }
        virtual bool exclusive() { return false; }

        bool operator()(xEnt& ent);
    };

    class chase_lasers : public behavior_implementation<player>
    {
    public:
        bool shots_on;
        F32 next_burst_time;
        F32 next_shot_time;
        S32 shots_left;
#if !IN_JUL19 && !IN_AUG05
        S32 explosion[3];
        S32 rockets_left;
        xVec3 rocket_point[5];
#endif
        xVec3 random_start_offset;
        xVec3 random_end_offset;

        virtual const char* getName() { return "chase_lasers"; }
        virtual bool system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                  xBase* to_param_widget, U32 to_param_widget_id);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt);

        xVec3 get_random_offset(F32 t);
    };

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    class cheat : public behavior_implementation<player>
    {
    public:
        bool active; // GUESSED NAME
        F32 unk_14;

        virtual const char* getName() { return "cheat"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);

        xVec3 get_desired_direction(F32 dt);
    };
#endif

    class dash : public player
    {
    public:
        boost boost_state;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool updated; // GUESSED NAME
#endif
        F32 emit_remaining;
        F32 rings_emit_remaining;
        F32 lean_water_emit_offset;
#if !IN_JUL19
        F32 footstep_time;
        F32 footstep_delay[4];
        xSndGroupHandle footstep_soundgroup;
#endif
#if IN_AUG10
        xSndGroupHandle checkpoint_soundgroup;
#endif
        friction_effects friction_effects_state;
        run run_state;
        jump jump_state;
        trip trip_state;
        water water_state;
        fall fall_state;
        wall_hit wall_hit_state;
        sink sink_state;
        loop loop_state;
        timer timer_state;
        car_check car_check_state;
        incredimeter_hud incredimeter_state;
        friction_death friction_death_state;
        airborne airborne_state;
        dust dust_state;
        chase_lasers chase_lasers_state;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        cheat cheat_state; // GUESSED NAME
#endif

        dash();

#if !IN_JUL19
        virtual void Init(xEntAsset* asset);
#endif
        virtual void Update(F32 dt);
#if !IN_JUL19
        virtual void Reset();
#endif
        virtual void LoadCheckPoint();
        virtual void StoreCheckPoint();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        virtual F32 StartScreenFadeAt();
#endif
    };
} // namespace zDash

#endif
