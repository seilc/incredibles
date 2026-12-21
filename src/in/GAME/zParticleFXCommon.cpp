#include "xCommon.h"
#include "zParticleFXCommon.h"

#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zHashes.h"
#include "zParticleSystemHelper.h"

class EnergyPulseSystem : public RegisterOnFirstEmitSystem<zParticleUVStaticTile<3, 3, zParticleEmitterConeSurface<zParticleColorWhiteFadeOut<zParticleMoverLinearDecel<zParticleRadiusConst<zParticlePoolType<ptank_pool__pos_color_size_uv2, zParticleBase> > > > > >, EnergyPulseSystem>
{
    void Register()
    {
        U32 texture_name_hash = HASH_electricity;

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, ptank_pool::FLAG_BRIGHT,
                                       NULL, texture);
    }
};

static EnergyPulseSystem energy_pulse_system;

#if IN_JUL19
void zParticleFXCommon_EmitEnergyPulse(F32 num_particles, const xVec3& pos, const xVec3& dir, F32 base_radius, F32 base_time, F32 base_rise)
#else
void zParticleFXCommon_EmitEnergyPulse(F32 num_particles, const xVec3& pos, const xVec3& dir, F32 base_radius, F32 base_time, F32 base_rise, F32 radius)
#endif
{
    EnergyPulseSystem::EmitState emit_state;

#if IN_JUL19
    emit_state.radius = 0.4f;
#else
    emit_state.radius = radius;
#endif
    emit_state.start = pos;
    emit_state.life = 0.7f * base_time;
    emit_state.life_rand = 0.3f * base_time;
    emit_state.dist = 0.0f;
    emit_state.dist_rand = base_radius;
#if IN_JUL19
    xMat3x3LookVec(emit_state.dir, emit_state.plane_x, emit_state.plane_y); // BUG: dir not set yet
#else
    xMat3x3LookVec(dir, emit_state.plane_x, emit_state.plane_y);
#endif
    emit_state.dir = dir;
    emit_state.out = 0.7f * base_rise;
    emit_state.out_rand = 0.3f * base_rise;

    energy_pulse_system.Emit(num_particles, emit_state);
}

// GUESSED NAMES
typedef zParticlePoolType<ptank_pool__pos_color_size, zParticleBase> pos_color_size_particle;
typedef zParticleRadiusPercent<pos_color_size_particle> radius_percent_particle;

class RubbleSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeSurface<zParticleColorWhiteOpaque<zParticleMoverGravity<radius_percent_particle> > >, RubbleSystem>
{
    void Register()
    {
        U32 texture_name_hash = HASH_Rubble_Sprite;

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, NULL, texture);
    }
};

static RubbleSystem rubble_system;

void zParticleFXCommon_EmitRubble(F32 num_particles, const xVec3& pos, const xVec3& normal, F32 vel, F32 gravity, F32 angle, F32 lifetime, F32 start_radius, F32 end_radius)
{
    RubbleSystem::EmitState emit_state;

    emit_state.radius_start = start_radius;
    emit_state.radius_end = end_radius;
    emit_state.vel = 0.7f * vel;
    emit_state.vel_rand = 0.3f * vel;
    emit_state.start = pos;
    emit_state.life = lifetime;
    emit_state.life_rand = 0.0f;
    emit_state.gravity = gravity;
    xMat3x3LookVec(normal, emit_state.plane_x, emit_state.plane_y);
    emit_state.dir = normal;
    emit_state.out = 0.0f;
    emit_state.out_rand = icos(angle);

    rubble_system.Emit(num_particles, emit_state);
}

typedef zParticleMoverLinearVel<radius_percent_particle> linear_vel_particle; // GUESSED NAME

class FlameConeSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorToBlackFadeOut<linear_vel_particle> >, FlameConeSystem>
{
    void Register()
    {
        U32 texture_name_hash = HASH_procedural_flame;

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, ptank_pool::FLAG_BRIGHT, NULL,
                                       texture);
    }
};

static FlameConeSystem flame_cone_system;

void zParticleFXCommon_EmitFlameCone(F32 num_particles, const xVec3& pos, const xVec3& normal, F32 vel, F32 angle, F32 lifetime)
{
    FlameConeSystem::EmitState emit_state;

    emit_state.radius_start = 0.5f;
    emit_state.radius_end = 2.0f;
    emit_state.start = pos;
    emit_state.life = lifetime;
    emit_state.life_rand = 0.0f;
    emit_state.vel = vel;
    emit_state.vel_rand = 0.0f;
    emit_state.initial_color = 200.0f;
    emit_state.initial_alpha = 200.0f;
    emit_state.dir = normal;
    emit_state.dir_random = isin(angle) / (icos(angle) + isin(angle));

    flame_cone_system.Emit(num_particles, emit_state);
}

class SmokePuffSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorToBlackFadeOut<linear_vel_particle> >, SmokePuffSystem>
{
    void Register()
    {
        // BUG: hash of "procedural_flame", not "Particle_cloud"
        U32 texture_name_hash = HASH_procedural_flame;

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, 0, NULL, texture);
    }
};

static SmokePuffSystem smoke_puff_system;

class LavaDripSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorWhiteFadeOut<linear_vel_particle> >, LavaDripSystem>
{
    void Register()
    {
        U32 texture_name_hash = HASH_spark_single_muzzle;

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, ptank_pool::FLAG_BRIGHT, NULL, texture);
    }
};

static LavaDripSystem lava_drip_system;

void zParticleFXCommon_EmitLavaDrip(F32& num_particles, const xVec3& pos, const xVec3& normal, F32 lifetime)
{
    LavaDripSystem::EmitState emit_state;

    emit_state.radius_start = 0.15f;
    emit_state.radius_end = 0.2f;
    xVec3AddScaled(emit_state.start, pos, normal, 0.02f);
    emit_state.life = lifetime;
    emit_state.life_rand = 0.0f;
    emit_state.vel = 0.4f;
    emit_state.vel_rand = 0.0f;
    xVec3Init(emit_state.dir, 0.0f, -1.0f, 0.0f);
    emit_state.dir_random = 0.02f;

    lava_drip_system.Emit(num_particles, emit_state);
}

class SparkSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorWhiteFadeOut<zParticleMoverGravity<zParticleRadiusConst<pos_color_size_particle> > > >, SparkSystem>
{
    void Register()
    {
        U32 texture_name_hash = HASH_spark_single_muzzle;

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, 0, NULL, texture);
    }
};

static SparkSystem spark_system;

void zParticleFXCommon_EmitSparks(F32 num_particles, const xVec3& pos, const xVec3& normal, F32 vel_min, F32 vel_vary, F32 gravity, F32 angle, F32 life_min, F32 life_vary)
{
    SparkSystem::EmitState emit_state;

    emit_state.radius = 0.15f;
    emit_state.vel = vel_min;
    emit_state.vel_rand = vel_vary;
    emit_state.start = pos;
    emit_state.life = life_min;
    emit_state.life_rand = life_vary;
    emit_state.gravity = gravity;
    emit_state.dir = normal;
    emit_state.dir_random = isin(angle) / (icos(angle) + isin(angle));

    spark_system.Emit(num_particles, emit_state);
}

void zParticleFXCommon_SceneInit()
{
    new (&energy_pulse_system) EnergyPulseSystem;
    new (&rubble_system) RubbleSystem;
    new (&flame_cone_system) FlameConeSystem;
    new (&smoke_puff_system) SmokePuffSystem;
    new (&lava_drip_system) LavaDripSystem;
    new (&spark_system) SparkSystem;

    energy_pulse_system.SceneInit();
    rubble_system.SceneInit();
    flame_cone_system.SceneInit();
    smoke_puff_system.SceneInit();
    lava_drip_system.SceneInit();
    spark_system.SceneInit();
}
