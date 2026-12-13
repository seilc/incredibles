#ifndef ZINCREDISLAM_H
#define ZINCREDISLAM_H

#include "xMath.h"
#include "xMath3.h"
#include "xColor.h"
#include "xDecal.h"
#include "xSnd.h"

#include <rwcore.h>

struct xEnt;

namespace xRumble {
struct effect;
}

// GUESSED NAMES
#define INCREDISLAM_MAX_WAVES 3
#define INCREDISLAM_WAVE_LAYERS 9
#define INCREDISLAM_LAYER_POINTS 20
#define INCREDISLAM_MAX_PARTICLES 140

class zIncrediSlam
{
public:
    struct config
    {
        S32 num_waves;
        RwRaster* textureRaster;
        RwTexture* particleTex;
#if !IN_JUL19
        RwTexture* decalDefault;
        RwTexture* decalConcrete;
        RwTexture* decalDirt;
#endif
        bool use_scroll;
        F32 gravity;
        F32 start_alpha;
        F32 genParTime;
        F32 delta_rot;
#if !IN_JUL19
        F32 decal_size;
#endif
        struct
        {
            xVec3 pos;
            xVec3 velMul;
            xVec3 velAdd;
            F32 plife;
            F32 pfadetime;
            F32 timeInit;
            F32 time;
            F32 genTimeInit;
            F32 genTime;
            F32 radius;
            F32 startSize;
            F32 endSize;
            F32 decalTime;
            U32 enable;
        } center;
        struct
        {
            xVec3 velMul;
            xVec3 velAdd;
            F32 life;
            F32 plife;
            F32 pfadetime;
            F32 speed;
            F32 fadetime;
            F32 gentime;
            F32 parGenProb;
            F32 startSize;
            F32 endSize;
            F32 height;
            F32 scrollSpeed;
        } waveParams;
    };

    struct Point
    {
        xVec3 pos;
        xVec3 vel;
    };

    struct WaveLayer
    {
        Point point[INCREDISLAM_LAYER_POINTS];
    };

    struct Wave
    {
        bool enabled;
        F32 life;
        F32 alpha;
        WaveLayer layer[INCREDISLAM_WAVE_LAYERS];
        F32 particleGenTime;
        F32 particleGenDeltaTime;
    };

    struct WaveParticle
    {
        union
        {
            struct
            {
                xVec3 pos;
                xVec3 vel;
                xColor col;
                F32 life;
                F32 rot;
                F32 deltaRot;
                F32 lifeAtStart;
                S32 gen;
                F32 w;
                F32 h;
                F32 deltaSize;
                F32 fadeTime;
                F32 alpha;
                U8 active;
            };
            U8 pad[80];
        };
    };

    static config default_config;
    static S32 isStartOnKey;

    zIncrediSlam* prev;
    zIncrediSlam* next;

    static void* operator new(size_t size);

    zIncrediSlam();

    void Update(F32 dt);
    bool Cull();
    void Render();
    void Init();
    static void AddTweaks(const char* prefix, config* slam);
    void UpdatePTankPool();
    void GenerateParticle(xVec3& pos, xVec3& vel, F32 size, F32 deltaSize, F32 life, F32 fadeTime, F32 alpha);
    void UpdateParticles(F32 dt);
    void Start(const xMat4x3& _startMat, F32 _hitRadius, S16 _hitPoints, config* new_cfg, xEnt* _owner, bool drawDecal);
    void UpdateWaves(F32 dt);
    void RenderWave();
    void SetVert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, xColor color);
    void SendDamage();
    void BeginRender();
    void EndRender();
    void SetInactive();
    bool IsActive();

private:
    config* cfg;
    xEnt* owner;
    Wave wave[INCREDISLAM_MAX_WAVES];
    xMat4x3 startMat;
    F32 scaleOfEffect;
    bool isFirstPass;
    bool isActive;
    bool isFinished;
    bool isCulled;
    WaveParticle* particles;
    U8 particleMem[INCREDISLAM_MAX_PARTICLES * sizeof(WaveParticle) + 15];
    F32 waveTimer;
    S32 nextWave;
    F32 texScroll;
    S32 nextParticle;
    xColor color;
    F32 friction;
    F32 cullFade;
#if IN_JUL19
    RwTexture* decalDefault;
    RwTexture* decalConcrete;
    RwTexture* decalDirt;
#endif
    xResponseCurve curve;
    xDecal::emit_context ec;
    xSndGroupHandle sound;
    S32 hitPoints;
    F32 hitRadius;
};

class zIncrediSlamMgr
{
public:
    static zIncrediSlamMgr* Get();
    static void Remove();
    static void Reset();

    static void* operator new(size_t size);
    static void operator delete(void* mem);

    zIncrediSlamMgr();
    ~zIncrediSlamMgr();

    zIncrediSlam* GetMem(size_t size);

    static void Update(F32 dt);
    void _Update(F32 dt);
    static void Render();
    void _Render();
    static bool StartSlam(const xMat4x3& startMat, F32 hitRadius, S16 hitPoints, zIncrediSlam::config* cfg, xEnt* owner, bool drawDecal);
    bool _StartSlam(const xMat4x3& startMat, F32 hitRadius, S16 hitPoints, zIncrediSlam::config* cfg, xEnt* owner, bool drawDecal);

private:
    static zIncrediSlamMgr* incrediSlamMgr;

    bool isFirstGet;
    zIncrediSlam* freeList;
    zIncrediSlam* usedList;
    xRumble::effect* rumble;
};

#endif
