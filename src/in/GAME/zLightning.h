#ifndef ZLIGHTNING_H
#define ZLIGHTNING_H

#include "iSnd.h"
#include "xBase.h"
#include "xColor.h"
#include "xVec3.h"
#include "zLightningAsset.h"

#include <rwcore.h>

struct xBound;
struct xEnt;
struct zLightning;

class zLightningWidget : private xBase
{
public:
    zLightning* l;

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void Init(zLightningAsset* a);
    static void EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32);

private:
    zLightningAsset* asset;
};

typedef enum _tagLightningType
{
    eLT_Line,
    eLT_Rotating,
    // GUESSED NAMES
    eLT_Zeus,
    eLT_Func
} LightningType; // GUESSED NAME

// zLightning::flags
// GUESSED NAMES, except f_LIGHTNING_PERSIST
#define f_LIGHTNING_ACTIVE (1u<<0)
#define f_LIGHTNING_NODECAY (1u<<4)
#define f_LIGHTNING_VISIBLE (1u<<6)
#define f_LIGHTNING_FADEOUT (1u<<7)
#define f_LIGHTNING_PERSIST (1u<<8)
#define f_LIGHTNING_TAPER_SET (1u<<9)
#define f_LIGHTNING_TAPER_SHIFT 10
#define f_LIGHTNING_TAPER_MASK 0x3
#define f_LIGHTNING_BRANCH (1u<<13)

#if IN_JUL19 || IN_AUG05 || IN_AUG10
struct zLightningParticle
{
    union
    {
        struct
        {
            xVec3 pos;
            xVec3 vel;
            xColor col;
            F32 life;
            F32 w;
            F32 h;
            bool isActive;
        };
        U8 pad[48];
    };
};
#endif

struct zLightning
{
    U32 type;
    U32 flags;
    struct
    {
        xVec3 endPoint[2];
        xVec3 endPointB;
        xVec3 direction;
        F32 length;
        F32 scale;
        F32 width;
        F32 endParam[2];
        F32 endVel[2];
        F32 paramSpan[2];
    } func;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zLightningWidget* widget;
#endif
    U32 numStrips;
    F32 alphaRamp;
    xColor color;
    F32 time_left;
    F32 time_total;
    zLightning* nextBranch;
    zLightning* prevBranch;
    F32 parentSegment;
    F32 lastParentSegment;
    F32 segmentsPerMeter;
    F32 branchSpeed;
    S32 damage;
    F32 knockBackSpeed;
    RwRaster* mainTexture;
    RwRaster* branchTexture;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zLightningParticle* particle;
    S32 nextParticle;
#endif
    F32 sparkTimer;
    xVec3 collisionPoint;
    F32 genTime;
    bool randomizeBranchEndPoint;
    bool collisionEnabled;
    iSndHandle sndHandle;
    xEnt* followStart;
    xVec3 followStartOffset;
    xEnt* followEnd;
    xVec3 followEndOffset;
    void (*renderCB)(zLightning*, RwIm3DVertex*, RwIm3DVertex*, U32);
    void* context;
    F32 weightParam[12];
};

typedef struct _tagLightningAdd
{
    U32 type;
    F32 setup_degrees;
    F32 move_degrees;
    F32 rot_radius;
    xVec3* start;
    xVec3* end;
    S16 total_points;
    S16 end_points;
    F32 time;
    F32 arc_height;
    F32 thickness;
    F32 segmentsPerMeter;
    xColor color;
    F32 rand_radius;
    U32 flags;
    F32 zeus_normal_offset;
    F32 zeus_back_offset;
    F32 zeus_side_offset;
    F32 branchSpeed;
    U32 mainTexture;
    U32 branchTexture;
    S32 damage;
    F32 knockBackSpeed;
    xEnt* followStart;
    xEnt* followEnd;
    iSndHandle sndHandle;
    bool collisionEnabled;
    bool isMain;
} LightningAdd; // GUESSED NAME

zLightning* lightningStart(zLightningAsset* asset);
void lightningAddTweaks(zLightning* l);
void zLightningInit();
void zLightningReset();
zLightning* zLightningAdd(LightningAdd* add);
zLightning* _zLightningAdd(LightningAdd* add);
void zLightningUpdate(F32 dt);
bool zLightningCull(zLightning* l, F32& distanceFade);
void zLightningRender();
void zLightningKill(zLightning* l);
void _zLightningKill(zLightning* l);
void zLightningModifyEndpoints(zLightning* l, const xVec3* start, const xVec3* end);
void zLightningModifyEndpoints(zLightning* l, const xVec3* start, const xVec3* end, F32 scalePerLength);
void zLightningUpdateParticles(zLightning* l, F32 dt);
void zLightningUpdatePTankPool(zLightning* l);
void zLightningCollision(zLightning* l, xVec3& start, xVec3& end);
void zLightningCollide(const xBound& bound);
bool zLightningCollisionCB(xEnt& ent);

#endif
