#ifndef ZPARTICLESYSTEMWATERFALL_H
#define ZPARTICLESYSTEMWATERFALL_H

#include "xParticleBatch.h"
#include "zParticleGenerator.h"
#include "zParticleLocator.h"

struct zParticleGeneratorWaterfall;
struct zParticleGeneratorWaterfallMist;
struct zParticleGeneratorWaterfallSplash;

class zParticleSystemWaterfall : public zParticleSystem
{
    xParticleBatchGroup batch_group;

public:
    struct particle_instance
    {
        xVec3 loc;
        F32 width;
        xColor color;
        xVec3 vel;
        F32 pad1;
        F32 pad2;
        F32 gravity;
        F32 ymin;
        F32 height;
        F32 height_vel;
        F32 height_accel;
        F32 height_max;
    };

    struct asset_data
    {
        // flags
        enum
        {
            FLAG_TRANSFORM_VELOCITY = 0x1
        };

        U32 flags;
        F32 width_min;
        F32 width_max;
        F32 vel_min;
        F32 vel_max;
        struct
        {
            F32 yaw;
            F32 pitch;
            F32 roll;
        } vel_dir;
        F32 vel_dir_vary;
        F32 height_start_min;
        F32 height_start_max;
        F32 height_vel;
        F32 height_accel;
        F32 height_max;
        F32 intensity_min;
        F32 intensity_max;
        xColor color;
        F32 gravity;
        F32 kill_yoffset;
    };

    zParticleSystemWaterfall() : zPARTICLESYSTEM(zParticleAsset::SYSTEM_WATERFALL, NEED_SCENE_ENTER | NEED_UPDATE) {}

    virtual zParticleGenerator* create_generator(zParticleAsset& asset);
    virtual void scene_enter();
    virtual void update(F32 dt);
    virtual S32 get_asset_size() const;
    static S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context);

    friend struct zParticleGeneratorWaterfall;
};

struct zParticleGeneratorWaterfall : zParticleGenerator
{
    void update(F32 dt);
    void create(zParticleSystemWaterfall& system, zParticleAsset& asset);
    virtual void reset();
    virtual void activate();
    virtual void deactivate();

protected:
    zParticleSystemWaterfall* system;
    xEnt* attach_to;
    F32 emitted;
    zParticleLocator locator;
    S32 batch_id;
    xVec3 vel_dir;

    friend class zParticleSystemWaterfall;
};

class zParticleSystemWaterfallMist : public zParticleSystem
{
    xParticleBatchGroup batch_group;

public:
    struct particle_instance
    {
        F32 age;
        F32 age_rate;
        F32 x;
        F32 y;
        F32 z;
        F32 w;
        F32 dx;
        F32 dy;
        F32 dz;
        F32 dw;
        xColor color;
        F32 rot;
        F32 rot_vel;
    };

    struct asset_data
    {
        F32 life_min;
        F32 life_max;
        F32 size_birth;
        F32 size_death;
        F32 size_vary;
        F32 vel_min;
        F32 vel_max;
        F32 vel_pitch_max;
        F32 rot_vel_min;
        F32 rot_vel_max;
        F32 intensity_min;
        F32 intensity_max;
        xColor color;
    };

    zParticleSystemWaterfallMist() : zPARTICLESYSTEM(zParticleAsset::SYSTEM_WATERFALL_MIST, NEED_SCENE_ENTER | NEED_UPDATE) {}

    virtual zParticleGenerator* create_generator(zParticleAsset& asset);
    virtual void scene_enter();
    virtual void update(F32 dt);
    virtual S32 get_asset_size() const;
    static S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context);

    friend struct zParticleGeneratorWaterfallMist;
};

struct zParticleGeneratorWaterfallMist : zParticleGenerator
{
    void update(F32 dt);
    void create(zParticleSystemWaterfallMist& system, zParticleAsset& asset);
    virtual void reset();
    virtual void activate();
    virtual void deactivate();

protected:
    zParticleSystemWaterfallMist* system;
    xEnt* attach_to;
    F32 emitted;
    zParticleLocator locator;
    S32 batch_id;

    friend class zParticleSystemWaterfallMist;
};

class zParticleSystemWaterfallSplash : public zParticleSystem
{
    xParticleBatchGroup batch_group;

public:
    struct particle_instance
    {
        F32 age;
        F32 age_rate;
        F32 x;
        F32 y;
        F32 z;
        F32 w;
        F32 dx;
        F32 dy;
        F32 dz;
        F32 dw;
        F32 ay;
        F32 ymin;
        xColor color;
        F32 rot;
    };

    struct asset_data
    {
        F32 life_min;
        F32 life_max;
        F32 size_birth;
        F32 size_death;
        F32 size_vary;
        F32 vel_min;
        F32 vel_max;
        F32 vel_pitch_min;
        F32 vel_pitch_max;
        F32 intensity_min;
        F32 intensity_max;
        xColor color;
        F32 gravity;
        F32 kill_yoffset;
    };

    zParticleSystemWaterfallSplash() : zPARTICLESYSTEM(zParticleAsset::SYSTEM_WATERFALL_SPLASH, NEED_SCENE_ENTER | NEED_UPDATE) {}

    virtual zParticleGenerator* create_generator(zParticleAsset& asset);
    virtual void scene_enter();
    virtual void update(F32 dt);
    virtual S32 get_asset_size() const;
    static S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context);

    friend struct zParticleGeneratorWaterfallSplash;
};

struct zParticleGeneratorWaterfallSplash : zParticleGenerator
{
    void update(F32 dt);
    void create(zParticleSystemWaterfallSplash& system, zParticleAsset& asset);
    virtual void reset();
    virtual void activate();
    virtual void deactivate();

protected:
    zParticleSystemWaterfallSplash* system;
    xEnt* attach_to;
    F32 emitted;
    zParticleLocator locator;
    S32 batch_id;

    friend class zParticleSystemWaterfallSplash;
};

#endif
