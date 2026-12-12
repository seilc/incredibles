#ifndef ZROCKET_H
#define ZROCKET_H

#include "xMath3.h"
#include "xSnd.h"
#include "zLightWeight.h"

struct ptank_pool;
struct xEnt;
struct xModelInstance;
struct xSweptSphere;
struct zShrapnelAsset;

namespace z
{
    class rocket : public lightweight<rocket, 20>
    {
    public:
        F32 turn_speed;
        F32 time;
        xVec3 position;
        xVec3 velocity;
        xEnt* source;
        xModelInstance* model;
        xVec3* target_pos;
        F32 above_target_pos;
        iSndHandle flying_noise;
        mutable F32 emit_remaining;
        mutable F32 jet_emit_remaining;

        static zShrapnelAsset* shrapnel;
        static xSndGroupHandle flying_noise_group;
#if !IN_JUL19
        static xSndGroupHandle splash_soundgroup;
        static S32 splash;
#endif

        static void setup();
        void destroy();
        void collide(const xVec3& dpos, F32);
        void update(F32 dt);
#if IN_JUL19
        void detonate();
#else
        void detonate(xSweptSphere* sws);
#endif
        void set_model_matrix() const;
        void render() const;
        void post_render_2d() const;
        void post_render_3d() const;
        rocket(xVec3* target_pos, F32 above_target_pos, xEnt* source, const xVec3& position,
               const xVec3& direction, F32 turn_speed, F32 rocket_speed);
        rocket& operator=(const rocket& r);
        rocket();
    };

    class JetParticleSystem
    {
    public:
        struct config
        {
            F32 min_life;
            F32 max_life;
            F32 min_size;
            F32 max_size;
            F32 velocity;
            F32 emit_rate;
            F32 gravity;
            F32 slow;
            F32 fade_start;
            U8 r;
            U8 g;
            U8 b;
            F32 system_emit_time;
            F32 glow;
            F32 min_rot;
            F32 max_rot;
            F32 size_delta;
            F32 normal_emit_speed;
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
        static void emit(xVec3 position, xVec3 normal, F32& emit_remaining, xVec3 velocity, F32 dt,
                         xMat4x3* mat, config* cfg);
        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

        static bool need_setup;
        static config default_config;
        static S32 system_id;
    };

    class smoke_trail
    {
    public:
        struct smoke_config
        {
            F32 floor;
            F32 SMOKE_ALPHA_DELTA;
            F32 SMOKE_SIZE_DELTA;
            F32 SMOKE_START_SIZE;
            xVec3 SMOKE_VELOCITY;
            F32 SMOKE_EMIT_RATE;
            F32 SMOKE_ROTATION_DELTA_MIN;
            F32 SMOKE_ROTATION_DELTA_MAX;
            F32 SMOKE_COLOR;
            F32 VELOCITY_RANDOM;
            F32 START_ALPHA;
            bool distance_emit;
        };

        struct particle
        {
            xVec3 pos;
            F32 size;
            xVec3 vel;
            F32 rot;
            F32 a;
            F32 c;
            F32 rot_delta;
            smoke_config* cfg;
        };

        static void setup();
        static void scene_setup();
        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);
        static void emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, smoke_config* cfg);

        static S32 system_id;
        static smoke_config default_config;
    };
} // namespace z

#endif
