#ifndef ZWATERHOSE_H
#define ZWATERHOSE_H

#include "xBase.h"
#include "xMath3.h"
#include "xColor.h"
#include "xPad.h"
#include "xDebugTweak.h"
#include "xSnd.h"
#include "zWaterhoseAsset.h"

#include <rwcore.h>

struct xBound;
struct xEnt;

// GUESSED NAMES
#define WATERHOSE_MAX_PARTICLES 500
#define WATERHOSE_MAX_LAYERS 1
#define WATERHOSE_MAX_SEGMENTS 10

class zWaterhose
{
public:
    struct Particle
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
                S32 gen;
                F32 w;
                F32 h;
                bool isActive;
            };
            U8 pad[64];
        };
    };

    struct Layer
    {
        xVec3 pos[20];
        xVec3 vel[20];
        bool isActive;
        bool isEnd;
        F32 life;
    };

    struct CrossCardMesh
    {
        xVec3 line[7][8];
        F32 segmentAngle[WATERHOSE_MAX_SEGMENTS];
        F32 segmentLength;
        F32 segmentLengthDelta;
        F32 targetSegmentLength;
    };

    void* operator new(size_t size);
    void operator delete(void* mem);
    void SetSegmentLength(F32 length);
    zWaterhose(xVec3& startPos, xVec3& endPos);
    zWaterhose(bool _doMgrUpdate, bool _doMgrRender);
    ~zWaterhose();
    void Init();
    void DoMgrUpdate(bool _doMgrUpdate);
    void DoMgrRender(bool _doMgrRender);
    inline bool IsMgrUpdate();
    inline bool IsMgrRender();
    inline bool IsShutDown();
    void ShutDown();
    void Update(F32 dt, xMat4x3& mat);
    void Update(F32 dt);
    bool Cull();
    void Render();
    void FirstPassInit();
    void AddTweaks(U32 number);
    void RemoveTweaks(U32 number);
    void UpdatePTankPool();
    void UpdateParticles(F32 dt);
    void UpdateCrossCards(F32 dt);
    void CreateCardEdge(S32 l, F32 dirX, F32 dirY);
    void GetSecondEmitterPoint();
    void RenderCrossCardSections();
    void RenderCrossCardSection(S32 i);
    inline void SetVert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, xColor color);
    void UpdateCollision();
    void Collide(const xBound& bound);
    static bool CollisionCB(xEnt& ent);
    void BeginRender();
    void EndRender();

    static RwRaster* textureRaster;
    static RwTexture* particleTex;

    xSndGroupHandle sndGroupHandle;
    iSndHandle sndHandle;
    zWaterhose* prev;
    zWaterhose* next;

private:
    Particle* particles;
    U8 particleMem[WATERHOSE_MAX_PARTICLES * sizeof(Particle) + 15];
    Layer layer[WATERHOSE_MAX_LAYERS];
    CrossCardMesh crossCardMesh;
    S32 nextLayer;
    S32 counter;
    F32 texScroll;
    S32 nextParticle;
    xPad* pad;
    bool isFirstPass;
    F32 angleLast;
    xVec3 emitterPos;
    xVec3 emitterDir;
    xColor color;
    F32 pitch;
    F32 friction;
    F32 gravity;
    F32 emitTime;
    S32 enabled;
    bool doRender;
    tweak_callback waterhoseStartCB;
    xMat4x3 emitterMat;
    xMat4x3 emitterMatB;
    F32 emitterAngle;
    U32 count;
    F32 cullFade;
    bool isShutDown;
    bool doMgrUpdate;
    bool doMgrRender;
    bool isCulled;
};

class zWaterhoseWidget : private xBase
{
    zWaterhose* waterhose;
    zWaterhoseAsset* asset;

public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void Init(zWaterhoseAsset* a);
    static void EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);
};

class zWaterhoseMgr
{
    bool isFirstGet;
    zWaterhose* freeList;
    zWaterhose* usedList;

    static zWaterhoseMgr* waterhoseMgr;

public:
    inline static zWaterhoseMgr* Get();
    static void Remove();
    static void Reset();
    void* operator new(size_t size);
    void operator delete(void* mem);
    zWaterhoseMgr();
    ~zWaterhoseMgr();
    zWaterhose* GetMem(size_t size);
    void FreeMem(zWaterhose* mem);
    static void Update(F32 dt);
    void _Update(F32 dt);
    static void Render();
    void _Render();
};

#endif
