#ifndef ZCOMBATEFFECTS_H
#define ZCOMBATEFFECTS_H

#include "xMath3.h"
#include "xColor.h"
#include "xParticleBatch.h"

struct zAttackTableState;
struct xEnt;
struct xEntFrame;
struct xFXRibbon;
struct xSurface;

namespace zCombatEffects {

void init_emitters();
void hit_effect(const zAttackTableState* runningAttack, xSurface* surface, const xVec3* hit_loc, const xVec3* hit_norm,
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                const xVec3*, const xEnt* target);
#else
                const xVec3*, const xEnt* target, bool connect);
#endif
void update_hit_effects(F32 dt);
void init_slam_drop_ribbon();
void start_slam_drop_ribbon();
void update_slam_drop_ribbon(const xVec3& center, F32 dt);
void init_slam_land_ribbon();
void start_slam_land_ribbon();
void update_slam_land_ribbon(const xVec3& center, F32 dt);

class PunchEffect
{
public:
    enum { MAXIMUM_BONE_FX = 2 };

    static void SetPunchEffectColor(xColor color);
    static void Init();
    void Start(const zAttackTableState* runningAttack);
    void Continue(const zAttackTableState*);
    void Stop();
    void Update(const zAttackTableState* runningAttack, xEnt* attacker, F32 dt);
    void ProceduralUpdate(const zAttackTableState* runningAttack, xEnt* attacker, F32);
    void RenderModels();
    void RenderEffects();
    bool IsFinished() { return time < 0.0f; }

private:
    void updateRibbon(U32 index, const xVec3* cacheElement, const xEntFrame* frame, U32 addCount);

    xFXRibbon* up[MAXIMUM_BONE_FX];
    xFXRibbon* right[MAXIMUM_BONE_FX];
    F32 lastTime;
    F32 time;
    F32 distance[MAXIMUM_BONE_FX];
    xVec3 averageWidth[MAXIMUM_BONE_FX];
};

#if !IN_JUL19
class ParticleSystem
{
    S32 system_id;

protected:
    xVec3 loc;
    xVec3 dir;

public:
    F32 time;

    virtual void setup() = 0;
    virtual void reset(const xVec3& loc, const xVec3& dir) { this->loc = loc; this->dir = dir; }
    virtual void emit(F32 dt) = 0;
    virtual void add_tweaks(const char* prefix) = 0;
    virtual const char* tweak_name() = 0;
};

class SparkParticleSystem : public ParticleSystem
{
public:
    struct config
    {
        F32 spark_min_life;
        F32 spark_max_life;
        F32 spark_min_size;
        F32 spark_max_size;
        F32 spark_velocity;
        F32 spark_emit_rate;
        F32 spark_gravity;
        F32 spark_slow;
        F32 spark_fade_start;
        U8 spark_r;
        U8 spark_g;
        U8 spark_b;
        F32 spark_system_emit_time;
        F32 spark_glow;

        void set_defaults()
        {
            spark_min_life = 0.1f;
            spark_max_life = 0.5f;
            spark_min_size = 0.02f;
            spark_max_size = 0.05f;
            spark_velocity = 10.0f;
            spark_emit_rate = 200.0f;
            spark_gravity = 0.1f;
            spark_slow = 20.0f;
            spark_fade_start = 0.1f;
            spark_r = 0xFF;
            spark_g = 0xFF;
            spark_b = 0xFF;
            spark_system_emit_time = 0.1f;
            spark_glow = 1.0f;
        }
    };

    struct SparkParticle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 life;
        config* cfg;
        S32 pads[3];
    };

    config cfg;

    virtual void setup();
    virtual void reset(const xVec3& loc, const xVec3& dir);
    virtual void emit(F32 dt);
    virtual void add_tweaks(const char* prefix);
    virtual const char* tweak_name() { return "metal"; }

private:
    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

    S32 system_id;
    F32 emit_remaining;
    RwTexture* texture;
    xParticleBatchSystem batch_system;
};
#endif

} // namespace zCombatEffects

#endif
