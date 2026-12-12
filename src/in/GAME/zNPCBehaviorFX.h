#ifndef ZNPCBEHAVIORFX_H
#define ZNPCBEHAVIORFX_H

#include "zNPCCommon.h"
#include "zEnergyStream.h"
#include "zUberLaser.h"
#include "zFlameThrower.h"
#include "xDecal.h"

struct zShrapnelAsset;
struct zDestructible;
struct zLaserBeam;
struct ptank_pool;
#if IN_JUL19
class xIm3DHelperQuadBuffer;
#endif

template <class T>
class array
{
public:
    S32 count;
    T* data;

    array()
    {
        count = 0;
        data = NULL;
    }

    void create(S32 size)
    {
        allocate(size);
    }

    S32 size() const
    {
        return count;
    }

    T& operator[](S32 index)
    {
        return data[index];
    }

    void allocate(S32 size)
    {
        data = new (eMemStaticType_0, 0) T[size];
        count = size;
    }
};

namespace zNPC
{
    class shrapnel_death : public behavior_implementation<common>
    {
    public:
        xModelInstance* base_model;
        xModelInstance* destroyed_model;
        zShrapnelAsset* shrapnel;
        xVec3 old_pos[2];
        F32 old_dt[2];
#if !IN_JUL19
        bool destroyed_collidable;
#endif

        virtual const char* getName() { return "shrapnel_death"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
    };

    // UNUSED: needed to match (speculative code)
    class destructible_behavior : public behavior_implementation<common>
    {
    public:
        U32 destID;
        zDestructible* dest;

        virtual const char* getName() { return "destructible_behavior"; }
        virtual void setup();
        virtual bool runnable(F32) { return true; }
    };

    class glare_bone : public behavior_implementation<common>
    {
    public:
        S32 position_bone;
        S32 aim_bone;
        xVec3 position;
        xModelTag tag;
        U32 glareID;
        S32 glareIdx;
        F32 glareSize;

        static void add_glare_bones(common* owner);

        virtual const char* getName() { return "glare_bone"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                  U32 toParamWidgetID);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }
    };

    class flash_bone : public behavior_implementation<common>
    {
    public:
        S32 position_bone;
        S32 aim_bone;
        union
        {
            xVec3 position;
            xModelTag tag;
        };
        U32 glareID;
        S32 glareIdx;
        F32 glareSize;
        F32 offset_size;

        static void add_flash_bones(common* owner, array<flash_bone>& bones);

        virtual const char* getName() { return "flash_bone"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                  U32 toParamWidgetID);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }
        virtual void flash();
    };

    class bone_behavior : public behavior_implementation<common>
    {
    public:
        S32 index;

        void set_index(S32 new_index)
        {
            index = new_index;
        }

        static bool is_valid_bone(common* npc, S32 index, const char* name)
        {
            S32 bone;
            return npc->get_parameter(name, index, &bone, -1);
        }
    };

    class firing_bone : public bone_behavior
    {
    public:
        S32 position_bone;
        S32 aim_bone;
        S32 atomic_num;
        union
        {
            xModelTag tag;
            xVec3 bone_offset;
        };
        xVec3 fire_direction;

        void setup_base(const char* prefix);
        xVec3 get_position();
        xVec3 get_direction();
    };

    class flame_bone : public firing_bone
    {
    public:
        bool invert;
        zFlameThrower* flamethrower;
        const zFlameThrowerCfg* cfg;

        flame_bone()
        {
            cfg = &FTCfgDefault;
            flamethrower = NULL;
        }

        virtual const char* getName() { return "flame_bone"; }
        virtual void setup();
        virtual void reset();
#if IN_JUL19
        virtual void update(F32 dt);
#else
        virtual void render();
#endif
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt);

        void turn_on();
        void turn_off();

        void set_config(const zFlameThrowerCfg& new_cfg)
        {
            cfg = &new_cfg;
        }

        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "FlameAimBone");
        }
    };

    class muzzel_flash
    {
    public:
        struct config
        {
            U8 on;
            U8 color_r;
            U8 color_g;
            U8 color_b;
            U8 color_a;
            F32 emit_rate;
            F32 life;
            F32 speed;
            F32 size;
            F32 min_rot;
            F32 max_rot;
            F32 fade_time;
        };

        struct particle
        {
            xVec3 pos;
            F32 size;
            xVec3 vel;
            F32 life;
            F32 rot;
            F32 rot_delta;
            F32 pad2;
            config* cfg;
        };

#if !IN_JUL19
        static bool need_setup;
#endif
        static config default_config;
        static S32 system_id;

        static void setup();
#if !IN_JUL19
        static void static_setup();
#endif
        static void emit(const xVec3& position, const xVec3& normal, F32& emit_remaining, F32 dt, config* cfg);
        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void* context);
    };

    class laser_bone : public firing_bone
    {
    public:
        bool has_muzzel_flash;
        F32 laser_speed;
        F32 laser_length;
        F32 laser_thickness;
        S32 laser_damage;
        F32 laser_shake;
        F32 fire_shake;
        F32 fire_shake_radius;
        F32 max_laser_distance;
        F32 muzzel_flash_emit;
        F32 flash_time;
        F32 muzzel_flash_time;
        F32 flash_delay;
        U32 hitmarktextureid;
#if !IN_JUL19
        S32 explosion_type;
#endif
        xVec3 position;
        xVec3 direction;
        xColor color;
        muzzel_flash::config muzzel_flash_config;

        virtual const char* getName() { return "laser_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }

        void fire(F32 dt);
        void fire(const xVec3& direction, F32 dt);
        F32 get_laser_speed()
        {
            return laser_speed;
        }

        S32 get_bone()
        {
            return aim_bone;
        }

        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "FireAimBone");
        }
    };

    class auto_laser_bone : public laser_bone
    {
    public:
        F32 round_delay;
        F32 timer;
        bool firing;

        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset()
        {
            timer = 0.0f;
            firing = false;
        }

        void set_firing(bool on)
        {
            firing = on;
        }
    };

    class aim_bone : public bone_behavior
    {
    public:
        S32 affect;
        S32 aim_position_bone;
        xModelTag tag;
        xVec3 aim_direction;
        xVec3 axis;
        xQuat rotation;
        F32 rotation_speed;
        F32 max_rotation;
        F32 min_rotation;
        F32 current_rotation;
        bool do_reset;

        virtual const char* getName() { return "aim_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual void before_anim_matrices(xAnimPlay*, xQuat* pQuat, xVec3*, S32);
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }

        xVec3 bone_pos();
        bool aim_reset(F32 dt);
#if IN_JUL19
        bool aim_at(const xVec3& target, F32 dt);
        bool aim(const xVec3& direction, F32 dt) { return aim(current_rotation + angle_diff(direction), dt); }
#else
        F32 aim_at(const xVec3& target, F32 dt);
        F32 aim(const xVec3& direction, F32 dt) { return aim(current_rotation + angle_diff(direction), dt); }
#endif
        F32 angle_diff_model_space(xVec3 direction);
        F32 angle_diff(xVec3 direction);
        bool is_aimed(const xVec3& direction);
        bool is_aimed(F32 angle);
        bool is_aimed_model_space(const xVec3& direction);
#if IN_JUL19
        bool aim(F32 angle, F32 dt);
#else
        F32 aim(F32 angle, F32 dt);
#endif

#if IN_JUL19
        bool aim_model_space(const xVec3& direction, F32 dt)
#else
        F32 aim_model_space(const xVec3& direction, F32 dt)
#endif
        {
            return aim(current_rotation + angle_diff_model_space(direction), dt);
        }

        void auto_reset()
        {
            do_reset = true;
        }

        S32 get_bone()
        {
            return affect;
        }

        F32 get_min_rotation()
        {
            return min_rotation;
        }

        F32 get_max_rotation()
        {
            return max_rotation;
        }

        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "AimAffectBone");
        }
    };

    // UNUSED: needed to match (speculative code)
    class translate_bone : public behavior_implementation<common>
    {
    public:
        xVec3 max_translation;
        F32 amount;
        U8 bone;

        virtual const char* getName() { return "translate_bone"; }
        virtual bool runnable(F32) { return true; }
    };

    class flashing_light_bone : public bone_behavior
    {
    public:
        xColor color;
        F32 half_size;
        xModelTag tag;
        F32 period;
        F32 timer;

#if IN_JUL19
        static xIm3DHelperQuadBuffer quad_buffer;
#endif

        virtual const char* getName() { return "flashing_light_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void exit();
        virtual void reset();
        virtual void render_extra();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }

        static bool is_valid_bone(common* npc, S32 index)
        {
            xVec3 position;
            return npc->get_parameter("FlashingLightPosition", index, &position, xVec3::m_Null);
        }
    };

    class energy_bone : public firing_bone
    {
    public:
        xVec3 last_position;
        bool last_frame_on;
        bool on;
        bool active_streams;
        bool had_last_point;
        S32 damage;
        S32 energy_bone_id;
        S32 energy_aim_bone;
        xModelTag tag;
        xVec3 last_decal_point;
        xVec3 stream_end;
        xVec3 stream_start;
        U32 stream_handles[3];
        F32 emit_remaining;
        F32 burn_mark_size;

        static EnergyStream::config energy_config;
        static xDecal::emit_context context;

        virtual const char* getName() { return "energy_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual void enter_state(const behavior_implementation<common>*);
        virtual void exit_state();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }

        static void static_scene_setup();

        // GUESSED NAMES: args
        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "EnergyAimBone");
        }

        // GUESSED NAMES: args
        void fire(bool firing)
        {
            on = firing;
        }

        void recalculate_streams();
        void emit_decal(const xVec3& point, const xVec3& direction);
    };

    class uber_laser_bone : public firing_bone
    {
    public:
        F32 current_target_dist;
        F32 timer;
        U32 uber_laser_handle;
        F32 max_laser_distance;
#if IN_JUL19
        const z::uber_laser::config* cfg;
#else
        z::uber_laser::config cfg;
#endif

        uber_laser_bone()
        {
#if IN_JUL19
            cfg = &z::uber_laser::default_config;
#else
            cfg = z::uber_laser::default_config;
#endif
        }

        virtual const char* getName() { return "uber_laser_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset() { uber_laser_handle = 0; }
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return is_firing(); }

        void fire();
#if !IN_JUL19
        void fire(const xVec3& dest);
#endif
        void stop_firing();
        bool is_firing() { return uber_laser_handle != 0; }
#if IN_JUL19
        // GUESSED NAMES: args
        void set_config(const z::uber_laser::config* new_cfg)
        {
            cfg = new_cfg;
        }
#else
        z::uber_laser::config& get_config()
        {
            return cfg;
        }
#endif

        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "UberLaserAimBone");
        }
    };

    // UNUSED: needed to match (speculative code)
    class laser_beam_bone : public bone_behavior
    {
    public:
        zLaserBeam* laser_beam;
        xModelTag tag;

        virtual const char* getName() { return "laser_beam_bone"; }
        virtual void setup();
    };

    template <class T>
    class bone_container : public behavior_implementation<common>
    {
    public:
        T* array;
        S32 size_;

        bone_container() {}

        virtual void init()
        {
            owner->remove_behavior(this);

            size_ = 0;
            while (true) {
                if (!T::is_valid_bone(owner, size_ + 1)) {
                    break;
                }
                size_++;
            }

            if (size_ != 0) {
                array = new (eMemStaticType_0, 0) T[size_];
                for (S32 i = 0; i < size(); i++) {
                    owner->add_behavior(&array[i], -1);
                    array[i].set_index(i + 1);
                    array[i].init();
                }
            }
        }

        virtual bool runnable(F32 dt)
        {
            return false;
        }

        S32 size()
        {
            return size_;
        }

        T& operator[](S32 index)
        {
            return array[index];
        }
    };
} // namespace zNPC

#endif
