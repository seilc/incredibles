#ifndef ZNPCVELOCIPOD_H
#define ZNPCVELOCIPOD_H

#include "zNPCCommon.h"
#include "zNPCBehaviorFX.h"
#include "zNPCBotLeap.h"
#include "zNPCFriendly.h"
#include "zNPCSmoke.h"
#include "xSndMgr.h"
#include "xString.h"
#include "zAssetTypes.h"

namespace zNPC
{
    struct hover_effect : behavior_implementation<common>
    {
        U8 was_last_over_ground;
        F32 hover_effect_height;
        F32 emit_remaining;
        xVec3 last_ground_pos;

        static light_dust::config dust_config;

        virtual const char* getName() { return "hover_effect"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt);

        void update_dust(const xVec3& position, const xVec3& normal, F32 dt);
    };

    struct marker_death : behavior_implementation<common>
    {
        xVec3* marker;
        zShrapnelAsset* shrapnel;

        virtual const char* getName() { return "marker_death"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }
        virtual bool damage(zCombatDamageInfo& damageInfo);

        void destroy();
    };

    struct collide_detect : behavior_implementation<common>
    {
        xVec3 last_position;
        zShrapnelAsset* death_shrapnel;
#if !IN_JUL19
        S32 player_damage;
#endif

        virtual const char* getName() { return "collide_detect"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }
    };

    struct follow_spline_path_tight : behavior_implementation<common>
    {
        zAsset::spline_path* path;
        xVec3 last_spline_end;
#if !IN_JUL19
        xVec3 last_direction;
#endif
        F32 u;
        F32 speed;
        F32 acceleration;
        F32 bank_force;
        F32 speed_force;
        enum
        {
            POSITIVE,
            NEGATIVE
        } direction;

        virtual const char* getName() { return "follow_spline_path_tight"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        void get_spline_direction();
#if !IN_JUL19
        void attach_to_spline();
#endif
    };

    struct follow_spline_path : move
    {
        bool freeze_;
        xVec3 last_spline_end;
#if !IN_JUL19
        xVec3 last_direction;
#endif
        zAsset::spline_path* start_path;
        zAsset::spline_path* path;
        F32 u;
        F32 speed;
        F32 acceleration;
        F32 allow_offset_distance;
        F32 hover_time;
        F32 bank_force;
        F32 speed_force;
        F32 position_blend_v;
        F32 orient_blend_v;
        F32 position_blend_speed;
        F32 orient_blend_speed;
        F32 max_offset;
        F32 offset_blend_k;
        F32 offset_v;
        F32 target_speed;
        xVec3 offset;
        xQuat current_orient;
        enum
        {
            POSITIVE,
            NEGATIVE
        } direction;

        virtual const char* getName() { return "follow_spline_path"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt)
        {
            return !freeze_ && path && path->spline &&
                   (!owner->get_combat() || owner->get_combat()->currentHitPoints > 0);
        }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        xVec3 get_future_position(F32 time) const;
        void get_spline_direction();
        void attach_to_spline();
        void unfreeze(F32 speed);
        xVec3 get_target_offset(const xVec3& position) const;

        void freeze()
        {
            freeze_ = true;
        }

        void set_speed(F32 new_speed)
        {
            speed = new_speed;
        }

        bool is_frozen()
        {
            return freeze_;
        }
    };

    struct exclusive_spline_path : follow_spline_path
    {
        virtual void add_states(xAnimTable* table);
        virtual bool exclusive() { return true; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct in_range_shoot : behavior_implementation<common>
    {
        S32 shots_left;
        S32 group_shots;
        F32 shot_delay;
        F32 group_delay;
        F32 time;
        F32 shoot_range;
        bone_container<aim_bone>& aim_bones;
        bone_container<laser_bone>& laser_bones;

        in_range_shoot(bone_container<aim_bone>& aim, bone_container<laser_bone>& laser)
            : aim_bones(aim), laser_bones(laser)
        {
        }

        virtual const char* getName() { return "in_range_shoot"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior* prev_behavior);
    };

    struct spiral_death : behavior_implementation<common>
    {
        xVec3* marker;
        xMat3x3 rotation_matrix;
        F32 spiral_death_speed;
        F32 spiral_death_rotation_speed;
        F32 rotation_accel_speed;
        F32 rotation_speed;
        zShrapnelAsset* death_shrapnel;
        zShrapnelAsset* final_hit_shrapnel;

        virtual const char* getName() { return "spiral_death"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior* prev_behavior);
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count);
    };

    struct hover_bob : behavior_implementation<common>
    {
        F32 max_offset;
        F32 max_speed;
        F32 max_angle;
        F32 max_angle_speed;
        F32 target_offset;
        F32 offset;
        F32 velocity;
        F32 velocity_v;
        F32 velocity_blend_k;
        xVec3 angle_velocity;
        F32 angle_velocity_v;
        F32 angle_velocity_blend_k;
        xVec3 target_up;
        xVec3 up;

        virtual const char* getName() { return "hover_bob"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* model_quat, xVec3* tran,
                                          S32 boneCount);
    };

    class blade_bone : public bone_behavior
    {
    public:
        bool enabled;
        S32 bone;
        S32 blade_orientation_bone;
        S32 position_bone;
        S32 orientation_bone;
        F32 speed;
        F32 rotation1;
        F32 rotation2;
        xVec3 axis;
        union
        {
            xVec3 offset;
            xModelTag tag;
        };
        xModelInstance* rotor;

        virtual const char* getName() { return "blade_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void exit();
        virtual void reset();
        virtual void render();
        virtual bool runnable(F32 dt) { return true; }
        virtual bool exclusive() { return false; }
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran,
                                          S32 boneCount);

        void disable()
        {
            enabled = false;
        }

        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "BladeBone");
        }
    };

    class rocket_bone : public firing_bone
    {
    public:
        F32 speed;
        F32 turn_speed;

        virtual const char* getName() { return "rocket_bone"; }
        virtual void setup();
        virtual bool runnable(F32 dt) { return false; }

#if IN_JUL19
        void fire();
#else
        void fire(xEnt* target);
#endif

        static bool is_valid_bone(common* npc, S32 index)
        {
#if IN_JUL19
            return bone_behavior::is_valid_bone(npc, index, "FireAimBone");
#else
            return bone_behavior::is_valid_bone(npc, index, "RocketAimBone");
#endif
        }
    };

    template <class T>
    struct flying_npc_generic : T
    {
        const behavior_implementation<common>& death_state;
        xSndGroupHandle flying_noise_group;
        iSndHandle flying_noise;
        bool started;

        flying_npc_generic(const behavior_implementation<common>& death) : death_state(death)
        {
        }

        virtual void setup()
        {
            started = false;
            const char* noise_name;
            get_parameter("FlyingNoiseGroup", &noise_name, "FlyingNoise");
            flying_noise_group = xSndMgrGetSoundGroup(xStrHash(noise_name));
            flying_noise = ISNDHANDLE_INVALID;
            T::setup();
        }

        virtual void reset()
        {
            started = false;
            T::reset();
        }

        virtual void update_npc(F32 dt)
        {
            T::update_npc(dt);
#if !IN_JUL19
            if (commonFlags.active) {
#endif
                if (!started) {
                    started = true;
                    if (flying_noise == ISNDHANDLE_INVALID) {
                        flying_noise = xSndMgrPlay(flying_noise_group, xSnd_FOLLOW, NULL, NULL, this);
                    }
                } else if (get_current_behavior() == &death_state) {
#if IN_JUL19
                    xSndMgrStop(flying_noise);
#else
                    stop_sound();
#endif
                }
#if !IN_JUL19
            }
#endif
        }

#if !IN_JUL19
        void stop_sound()
        {
            if (flying_noise != ISNDHANDLE_INVALID) {
                xSndMgrStop(flying_noise);
                flying_noise = ISNDHANDLE_INVALID;
            }
        }
#endif

#if IN_JUL19
        virtual void kill()
#else
        virtual void kill(bool still_collide = false)
#endif
        {
#if IN_JUL19
            T::kill();
            xSndMgrStop(flying_noise);
#else
            T::kill(still_collide);
            stop_sound();
#endif
        }

        virtual void deactivate()
        {
            started = false;
#if IN_JUL19
            xSndMgrStop(flying_noise);
#else
            stop_sound();
#endif
            T::deactivate();
        }

#if !IN_JUL19
        virtual xVec3 get_future_position(F32 time) const
        {
            return frame->mat.pos;
        }
#endif

        virtual U8 get_target_priority() const
        {
            return 20;
        }
    };

    struct dash_velocipod : flying_npc_generic<common>
    {
        idle idle_state;
        shrapnel_death shrapnel_death_state;
        hover_effect hover_effect_state;
        follow_spline_path_tight follow_spline_path_tight_state;
        marker_death marker_death_state;
#if !IN_JUL19
        S32 blade_bone; // GUESSED NAME
#endif
        xQuat blade_rotation;
        xQuat orientation;
        F32 fire_radius;
#if !IN_JUL19
        // GUESSED NAMES
        xModelTag tag;
        xModelInstance* rotor;
#endif

        dash_velocipod();
#if !IN_JUL19
        virtual ~dash_velocipod();
#endif
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "dash|velocipod"; }
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count);
#if !IN_JUL19
        virtual void render_npc();
#endif
    };

    struct missile : flying_npc_generic<common>
    {
        follow_spline_path_tight follow_spline_path_tight_state;
        marker_death marker_death_state;
        F32 emit_remaining;
        F32 jet_emit_remaining;
        xVec3 last_position;

        missile();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "dash|missile"; }
        virtual void reset();

        static void static_scene_setup();
    };

    struct velocipod : flying_npc_generic<common>
    {
        idle idle_state;
        take_damage take_damage_state;
        hover_effect hover_effect_state;
        follow_spline_path follow_spline_path_state;
        spiral_death spiral_death_state;
        in_range_shoot in_range_shoot_state;
        collide_detect collide_detect_state;
        NPCSmokeBehavior NPCSmokeBehaviorState;
        bone_container<aim_bone> aim_bones;
        bone_container<laser_bone> laser_bones;
        xQuat blade_rotation;
        xQuat orientation;
        xModelTag tag;
        xModelInstance* rotor;
        F32 fire_radius;
        S32 blade_bone;

        velocipod();
#if !IN_JUL19
        virtual ~velocipod();
#endif
        virtual void damage(const zCombatDamageInfo& damageInfo);
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "velocipod-velocibot"; }
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count);
        virtual void render_npc();
#if IN_JUL19
        xVec3 get_future_position(F32 time) const;
#else
        virtual xVec3 get_future_position(F32 time) const;
#endif
    };

    struct viper : flying_npc_generic<common>
    {
        idle idle_state;
        take_damage take_damage_state;
        hover_effect hover_effect_state;
        follow_movepoints follow_movepoints_state;
        bone_container<blade_bone> blade_bones;
        hover_bob bob_state;
        spiral_death spiral_death_state;
        shrapnel_death shrapnel_death_state;
        bone_container<aim_bone> aim_bones;
        bone_container<laser_bone> laser_bones;
        bone_container<rocket_bone> rocket_bones;
        bool has_set_stage;
        bool aim_at_player;
        bool use_boss_hud;
        F32 speed;
        F32 tilt;
        S32 shots_left;
        F32 shot_delay;
        F32 shot_time;
        xEnt* target;
        S32 target_shrapnel_hp;
        S32 shrapnel_hitpoint_step;
        zShrapnelAsset* hit_shrapnel;
        mutable xVec3 adjusted_aim_direction;
#if !IN_JUL19
        F32 anim_blend_angle;
#endif
        enum
        {
            LASER,
            ROCKET
        } shot_type;

        viper();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                  U32 toParamWidgetID);
        virtual const char* get_type_name() const { return "viper"; }
        virtual void reset();
        virtual void damage(const zCombatDamageInfo& damageInfo);
#if IN_JUL19
        virtual void kill();
#else
        virtual void kill(bool still_collide = false);
#endif
        virtual const xVec3& get_aim_dir() const;
    };

    struct monopod : common
    {
        idle idle_state;
        follow_movepoints follow_movepoints_state;
        collide_detect collide_detect_state;

        monopod();
        virtual const char* get_type_name() const { return "monopod"; }
        virtual void damage(const zCombatDamageInfo& damageInfo);
    };
} // namespace zNPC

#endif
