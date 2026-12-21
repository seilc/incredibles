#ifndef ZFLAMETHROWER_H
#define ZFLAMETHROWER_H

#include "xBase.h"
#include "xMath3.h"
#include "xColor.h"
#include "xSnd.h"
#include "zLightWeight.h"
#include "zFlameThrowerAsset.h"

struct xBound;
struct xEnt;

#if IN_JUL19
#define FLAMETHROWER_MAX_PARTICLES 400 // GUESSED NAME
#else
#define FLAMETHROWER_MAX_PARTICLES 200 // GUESSED NAME
#endif
#define MAX_FLAMETHROWERS 10 // GUESSED NAME

struct zFlameThrowerCfg
{
    F32 SPRING_SPEED_POS;
    F32 SPRING_SPEED_QUAT;
    F32 PARTICLE_A_ANIMRATE;
    F32 PARTICLE_A_EMITRATE;
    F32 PARTICLE_A_SPEED;
    F32 PARTICLE_A_LIFE;
    F32 PARTICLE_A_START;
    F32 PARTICLE_A_FRICTION;
    F32 PARTICLE_A_GRAVITY;
    F32 PARTICLE_A_STARTSIZE;
    F32 PARTICLE_A_SIZEINC;
    F32 PARTICLE_A_UPVEL;
    F32 PARTICLE_A_EXPRANGE;
    F32 PARTICLE_A_EXPSHIFT;
    F32 PARTICLE_A_FADETIME;
    F32 PARTICLE_A_ALPHA;
    F32 PARTICLE_A_EXTEND;
    S32 PARTICLE_B_PROB;
    F32 PARTICLE_B_ANIMRATE;
    F32 PARTICLE_B_EMITRATE;
    F32 PARTICLE_B_SPEED;
    F32 PARTICLE_B_LIFE;
    F32 PARTICLE_B_LIFE_RANGE;
    F32 PARTICLE_B_FRICTION;
    F32 PARTICLE_B_GRAVITY;
    F32 PARTICLE_B_STARTSIZE;
    F32 PARTICLE_B_UPVEL;
    F32 PARTICLE_B_UPVEL_RANGE;
    F32 PARTICLE_B_EXPRANGE;
    F32 PARTICLE_B_EXPSHIFT;
    F32 PARTICLE_B_FADETIME;
    F32 PARTICLE_B_ALPHA;
};

enum FTParType
{
    TYPE_A,
    TYPE_B
};

struct FTParticle
{
    union
    {
        struct
        {
            xVec3 pos;
            xVec3 vel;
            xColor col;
            F32 life;
            F32 lifeAtStart;
            FTParType type;
            S32 gen;
            F32 w;
            F32 h;
            F32 startSize;
            F32 extendedStartSize;
            bool isActive;
            bool isExpSizeIncrease;
            bool isExtendedTime;
            U32 animFrame;
            F32 animTime;
            F32 gravity;
            F32 freeze_time;
        };
        U8 pad[96];
    };
};

class zFlameThrower
{
public:
    void* operator new(size_t size);
    void operator delete(void* mem);
    zFlameThrower(bool _doMgrUpdate, bool _doMgrRender, xTWEAKABLE zFlameThrowerCfg& cfg);
    ~zFlameThrower();
    void Init();
    void DoMgrUpdate(bool _doMgrUpdate);
    void DoMgrRender(bool _doMgrRender);
    inline bool IsMgrUpdate();
    inline bool IsShutDown();
    void ShutDown();
#if IN_JUL19
    void Update(F32 dt, xMat4x3& mat);
    void Update(F32 dt);
#else
    void Update(F32 dt, xMat4x3& mat, xVec3 velocity);
    void Update(F32 dt, xVec3 velocity);
#endif
    bool Cull();
    void AddTweaks(U32 number);
    void RemoveTweaks(U32 number);
    void UpdatePTankPool();
    F32 get_collide_distance(const xVec3& position, const xVec3& direction);
#if IN_JUL19
    void UpdateParticles(F32 dt);
#else
    void UpdateParticles(F32 dt, xVec3 velocity);
#endif
    void UpdateCollision();
    void Collide(const xBound& bound);
    static bool CollisionCB(xEnt& ent);

    xSndGroupHandle sndGroupHandle;
    iSndHandle sndHandle;
    F32 length;
    zFlameThrower* prev;
    zFlameThrower* next;

private:
    xTWEAKABLE zFlameThrowerCfg& cfg;
    FTParticle* particles;
    U8 particleMem[FLAMETHROWER_MAX_PARTICLES * sizeof(FTParticle) + 15];
    S32 counter;
    F32 texScroll;
    S32 nextParticle;
    bool isFirstUpdate;
    xVec3 emitterPos;
    xVec3 emitterDir;
    xColor color;
    F32 pitch;
    F32 friction;
    F32 gravity;
    xVec3 velLast;
    xVec3 posLast;
    xMat4x3 matLast;
    F32 totalTime;
    F32 emitTimeA;
    F32 emitTimeB;
    S32 enabled;
    bool doRender;
    xMat4x3 emitterMat;
    xMat4x3 emitterMatB;
    U32 count;
    xVec3 springResultPos;
    xQuat springResultQuat;
    xQuat quatLast;
    F32 springVpos;
    F32 springVquat;
    F32 springCurrPos;
    F32 cullFade;
    bool matLast_set;
    bool doShutDown;
    bool isShutDown;
    bool doMgrUpdate;
    bool doMgrRender;
    bool isCulled;
};

extern const zFlameThrowerCfg FTCfgDefault;

class zFlameThrowerWidget : private xBase
{
    F32 length;
    U32 flamethrower_handle;
    zFlameThrowerAsset* asset;

public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void Init(zFlameThrowerAsset* a);
    static void EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);
};

class zFlameThrowerMgr
{
    bool isFirstGet;
    zFlameThrower* freeList;
    zFlameThrower* usedList;

    static zFlameThrowerMgr* flameThrowerMgr;

public:
    void* operator new(size_t size);
    void operator delete(void* mem);
    inline static zFlameThrowerMgr* Get();
    static void Remove();
    static void Reset();
    zFlameThrowerMgr();
    ~zFlameThrowerMgr();
    zFlameThrower* GetMem(size_t size);
    void FreeMem(zFlameThrower* mem);
    static void Update(F32 dt);
    void _Update(F32 dt);
};

struct collision_particle
{
    xVec3 pos;
    F32 size;
    xVec3 vel;
    F32 life;
};

class flamethrower : public z::lightweight<flamethrower, MAX_FLAMETHROWERS>
{
    static const S32 max_coll_particle = 10;

    F32 emit_remaining;
    xVec3 position;
    xVec3 direction;
    F32 length;
    F32 time;
    xColor color;
    F32 coll_emit_remaining;
    F32 coll_emit_rate;
    S32 damage;
    F32 knockback;
    F32 damage_radius;
    collision_particle coll_particle[max_coll_particle];

public:
    flamethrower(const xVec3& position, const xVec3& direction, F32 length, F32 burst_time, const xColor& color,
                 S32 damage, F32 knockback, F32 damage_radius);
    flamethrower();

    static void setup();

    void update(F32 dt);
    void collide();
    void collision_emit(const xVec3& position, const xVec3& direction, const xVec3& velocity, F32 dt);
    void collision_update(F32 dt);

    void set_length(F32 new_length) { length = new_length; }
    void kill() { set_used(false); }
};

#endif
