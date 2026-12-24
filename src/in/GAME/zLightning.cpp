#include "xCommon.h"
#include "zLightning.h"

#include "xEnt.h"
#include "xFXHighDynamicRange.h"
#include "xIM.h"
#include "xPtankPool.h"
#include "xRenderBuffer.h"
#include "xSndMgr.h"
#include "zCam.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"

#include "decomp.h"

struct zParEmitter;

#define MAX_LIGHTNING 80 // GUESSED NAME
#define MAX_LIGHTNING_POINTS 100
#define LFUNC_PERIOD 10
#if IN_JUL19 || IN_AUG05 || IN_AUG10
#define MAX_LIGHTNING_PARTICLES 80 // GUESSED NAME
#endif

// GUESSED NAME
#define LIGHTNING_FDIFF_INIT(name, idx, scale)                                                                                                      \
    F32 name, name##B, name##C, name##D, name##End;                                                                                                 \
    {                                                                                                                                               \
        F32 _scl = (scale), _scl1 = pstep * (scale), _scl2 = pstep2 * (scale), _scl3 = pstep3 * (scale);                                            \
        name = l->weightParam[(idx) + 3] * _scl,                                                                                                    \
        name##B = l->weightParam[(idx)] * _scl3 + l->weightParam[(idx) + 1] * _scl2 + l->weightParam[(idx) + 2] * _scl1,                            \
        name##C = 6.0f * l->weightParam[(idx)] * _scl3 + 2.0f * l->weightParam[(idx) + 1] * _scl2,                                                  \
        name##D = 6.0f * l->weightParam[(idx)] * _scl3,                                                                                             \
        name##End = _scl * (l->weightParam[(idx)] + l->weightParam[(idx) + 1] + l->weightParam[(idx) + 2] + l->weightParam[(idx) + 3]);             \
    }

// GUESSED NAME
#define LIGHTNING_FDIFF_STEP(name)              \
    name += name##B;                            \
    name##B += name##C;                         \
    name##C += name##D

struct zLightningFuncPiece
{
    xVec3 coef0;
    F32 param;
    xVec3 coef1;
    U32 pad;
} ALIGN(16);

struct CollisionInfo
{
    xVec3 hitDir;
    S32 damage;
    F32 knockBackSpeed;
    zLightning* l;
    xSndGroupHandle soundHit1;
    xSndGroupHandle soundHit2;
};

#if IN_JUL19 || IN_AUG05 || IN_AUG10
static zLightning* sLightning[MAX_LIGHTNING];
#else
static zLightning* sLightning;
#endif
static zParEmitter* sSparkEmitter;
static RwRaster* sLightningRaster;
static RwRaster* sLightningRasterBranch;
static RwTexture* sLightningParticleRaster;
xTWEAKABLE F32 LIGHTNING_FADE_DIST = 20.0f;
xTWEAKABLE F32 LIGHTNING_CULL_DIST = 200.0f;
F32 LIGHTNING_FADE_DIST_SQR;
F32 LIGHTNING_CULL_DIST_SQR;
static xFuncPiece sLFuncX[LFUNC_PERIOD];
static xFuncPiece sLFuncY[LFUNC_PERIOD];
static xFuncPiece sLFuncZ[LFUNC_PERIOD];
static xVec3 sLFuncVal[LFUNC_PERIOD];
static xVec3 sLFuncSlope[LFUNC_PERIOD][2];
static F32 sLFuncEnd[LFUNC_PERIOD];
static F32 sLFuncJerkFreq = 20.0f;
static F32 sLFuncJerkTime;
static F32 sLFuncShift = 6.0f;
static F32 sLFuncMaxPStep = 0.0625f;
static F32 sLFuncMinPStep = 0.0625f;
static F32 sLFuncMinScale = 0.1f;
static F32 sLFuncMaxScale = 0.4f;
static F32 sLFuncScalePerLength = 0.1f;
static F32 sLFuncMinSpan = 1.3f;
static F32 sLFuncSpanPerLength = 9.5f;
static F32 sLFuncSlopeRange = 2.0f;
static F32 sLFuncUVSpeed = 1.0f;
static F32 sLFuncUVOffset;
static xTWEAKABLE S32 sNumStrips = 2;
zLightningFuncPiece sLFuncNew[LFUNC_PERIOD + 1];
LightningAdd gLightningTweakAddInfo;
static xVec3 sTweakStart;
static xVec3 sTweakEnd;
static tweak_callback sLightningStartCB;
static tweak_callback sLightningChangeCB;
CollisionInfo collisionInfo;

#if IN_JUL19
static void LightningIm3DRenderStrip(RwIm3DVertex* verts, U32 numVerts);
#endif

void zLightningWidget::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zLightningWidget&)data).Init((zLightningAsset*)&asset);
}

void zLightningWidget::Init(zLightningAsset* a)
{
    xBaseInit(this, a);

    asset = a;

    if (linkCount)
        link = (xLinkAsset*)(a + 1);
    else
        link = NULL;

    eventFunc = EventCB;
}

void zLightningWidget::EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zLightningWidget& lightningWidget = *(zLightningWidget*)to;

    switch (toEvent) {
    case eEventOn:
    case eEventLightningStart:
        if (lightningWidget.l) {
            zLightningKill(lightningWidget.l);
            lightningWidget.l = NULL;
        }
        lightningWidget.l = lightningStart(lightningWidget.asset);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (lightningWidget.l)
            lightningWidget.l->widget = &lightningWidget;
#endif
        break;

    case eEventOff:
    case eEventLightningStop:
        if (lightningWidget.l) {
            zLightningKill(lightningWidget.l);
            lightningWidget.l = NULL;
        }
        break;
    }
}

static void lightningTweakStart(const tweak_info&)
{
    xVec3 s, e;
    xVec3Add(&s, (xVec3*)&ZPLAYER->model->Mat->pos, &sTweakStart);
    xVec3Add(&e, (xVec3*)&ZPLAYER->model->Mat->pos, &sTweakEnd);
    gLightningTweakAddInfo.start = &s;
    gLightningTweakAddInfo.end = &e;

    zLightningAdd(&gLightningTweakAddInfo);
}

zLightning* lightningStart(zLightningAsset* asset)
{
    gLightningTweakAddInfo.color = asset->color;
    gLightningTweakAddInfo.start = &asset->start;
    gLightningTweakAddInfo.followStart = NULL;
    if (asset->followStart)
        gLightningTweakAddInfo.followStart = (xEnt*)zSceneFindObject(asset->followStart);
    gLightningTweakAddInfo.end = &asset->end;
    gLightningTweakAddInfo.followEnd = NULL;
    if (asset->followEnd)
        gLightningTweakAddInfo.followEnd = (xEnt*)zSceneFindObject(asset->followEnd);
    gLightningTweakAddInfo.thickness = asset->thickness;
    gLightningTweakAddInfo.segmentsPerMeter = 3.0f;
    gLightningTweakAddInfo.branchSpeed = asset->branchSpeed;
    gLightningTweakAddInfo.mainTexture = asset->mainTexture;
    gLightningTweakAddInfo.branchTexture = asset->branchTexture;
    gLightningTweakAddInfo.damage = asset->damage;
    gLightningTweakAddInfo.knockBackSpeed = asset->knockBackSpeed;
    if (asset->collisionEnabled == 1)
        gLightningTweakAddInfo.collisionEnabled = true;
    else
        gLightningTweakAddInfo.collisionEnabled = false;

    xSndGroupHandle handle = xSndMgrGetSoundGroup(asset->sound);
    xVec3 pos = (asset->end - asset->start) / 2.0f + asset->start;
    gLightningTweakAddInfo.sndHandle = xSndMgrPlay(handle, 0, &pos);

    collisionInfo.soundHit1 = xSndMgrGetSoundGroup(asset->soundHit1);
    collisionInfo.soundHit2 = xSndMgrGetSoundGroup(asset->soundHit2);

    return zLightningAdd(&gLightningTweakAddInfo);
}

void lightningAddTweaks(zLightning* l)
{
    xTWEAK("FX|Lightning|Num Strips", &sNumStrips, 1, 2, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Color|R", &l->color.r, 0, 255, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Color|G", &l->color.g, 0, 255, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Color|B", &l->color.b, 0, 255, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Color|A", &l->color.a, 0, 255, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Start|x", &l->func.endPoint[0].x, -1000.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Start|y", &l->func.endPoint[0].y, -1000.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Start|z", &l->func.endPoint[0].z, -1000.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|End|x", &l->func.endPoint[1].x, -1000.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|End|y", &l->func.endPoint[1].y, -1000.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|End|z", &l->func.endPoint[1].z, -1000.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Thickness", &l->func.width, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|SegmentsPerMeter", &l->segmentsPerMeter, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Branch Speed", &l->branchSpeed, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Jerk Frequency", &sLFuncJerkFreq, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|Shift", &sLFuncShift, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|MinScale", &sLFuncMinScale, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|MaxScale", &sLFuncMaxScale, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|ScalePerLength", &sLFuncScalePerLength, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|MinSpan", &sLFuncMinSpan, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("FX|Lightning|SpanPerLength", &sLFuncSpanPerLength, 0.0f, 1000.0f, NULL, NULL, 0);
}

xVec3* posArray;

void zLightningInit()
{
    S32 i;

    LIGHTNING_FADE_DIST_SQR = xsqr(LIGHTNING_FADE_DIST);
    LIGHTNING_CULL_DIST_SQR = xsqr(LIGHTNING_CULL_DIST);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    sLightning = new (eMemStaticType_0, 0) zLightning[MAX_LIGHTNING];
#endif

    for (i = 0; i < MAX_LIGHTNING; i++) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        sLightning[i] = NULL;
#else
        sLightning[i].sndHandle = XSNDMGR_INVALID_SND_HANDLE;
#endif
    }

    sLightningParticleRaster = (RwTexture*)xSTFindAsset(HASH_lightning);

    posArray = (xVec3*)xMEMALLOC(MAX_LIGHTNING_POINTS * sizeof(xVec3), 0);

    for (i = 0; i < LFUNC_PERIOD - 1; i++) {
        sLFuncX[i].next = &sLFuncX[i + 1];
        sLFuncY[i].next = &sLFuncY[i + 1];
        sLFuncZ[i].next = &sLFuncZ[i + 1];
    }

    sLFuncX[LFUNC_PERIOD - 1].next = NULL;
    sLFuncY[LFUNC_PERIOD - 1].next = NULL;
    sLFuncZ[LFUNC_PERIOD - 1].next = NULL;

    for (i = 0; i < LFUNC_PERIOD; i++) {
        xVec3Init(&sLFuncVal[i], 2.0f * (xurand() - 0.5f), 2.0f * (xurand() - 0.5f), 2.0f * (xurand() - 0.5f));
        xVec3Init(&sLFuncSlope[i][0], sLFuncSlopeRange * (2.0f * (xurand() - 0.5f)), sLFuncSlopeRange * (2.0f * (xurand() - 0.5f)), sLFuncSlopeRange * (2.0f * (xurand() - 0.5f)));
        xVec3Init(&sLFuncSlope[i][1], sLFuncSlopeRange * (2.0f * (xurand() - 0.5f)), sLFuncSlopeRange * (2.0f * (xurand() - 0.5f)), sLFuncSlopeRange * (2.0f * (xurand() - 0.5f)));
        sLFuncEnd[i] = (i + 1) + 0.25f * (xurand() - 0.5f);
    }
    sLFuncEnd[LFUNC_PERIOD - 1] = LFUNC_PERIOD;

    for (i = 0; i < LFUNC_PERIOD; i++) {
        S32 j;
        F32 prevEnd;

        if (i == 0) {
            j = LFUNC_PERIOD - 1;
            prevEnd = 0.0f;
        } else {
            j = i - 1;
            prevEnd = sLFuncEnd[j];
        }
        xFuncPiece_EndPoints(&sLFuncX[i], prevEnd, sLFuncEnd[i], sLFuncVal[j].x, sLFuncVal[i].x);
        xFuncPiece_EndPoints(&sLFuncY[i], prevEnd, sLFuncEnd[i], sLFuncVal[j].y, sLFuncVal[i].y);
        xFuncPiece_EndPoints(&sLFuncZ[i], prevEnd, sLFuncEnd[i], sLFuncVal[j].z, sLFuncVal[i].z);
    }

    sLFuncJerkTime = 0.0f;

    gLightningTweakAddInfo.type = eLT_Func;
    gLightningTweakAddInfo.flags = f_LIGHTNING_NODECAY;
    gLightningTweakAddInfo.time = 1000000.0f;
    xVec3Init(&sTweakStart, 0.0f, 0.0f, 0.0f);
    xVec3Init(&sTweakEnd, 3.0f, 3.0f, 3.0f);
    gLightningTweakAddInfo.color.r = 200;
    gLightningTweakAddInfo.color.g = 200;
    gLightningTweakAddInfo.color.b = 255;
    gLightningTweakAddInfo.color.a = 200;
    gLightningTweakAddInfo.arc_height = 0.5f;
    gLightningTweakAddInfo.rot_radius = 0.15f;
    gLightningTweakAddInfo.thickness = 0.25f;
    gLightningTweakAddInfo.rand_radius = 8.0f;
    gLightningTweakAddInfo.move_degrees = -2500.0f;
    gLightningTweakAddInfo.setup_degrees = 66.0f;
    gLightningTweakAddInfo.total_points = 16;
    gLightningTweakAddInfo.zeus_normal_offset = 0.75f;
    gLightningTweakAddInfo.zeus_back_offset = 0.2f;
    gLightningTweakAddInfo.zeus_side_offset = 0.0f;
    sLightningStartCB.on_change = lightningTweakStart;
}

void zLightningReset()
{
    for (S32 i = 0; i < MAX_LIGHTNING; i++) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (sLightning[i]) {
            sLightning[i]->flags &= ~f_LIGHTNING_ACTIVE;
            xSndMgrStop(sLightning[i]->sndHandle);
            sLightning[i]->sndHandle = XSNDMGR_INVALID_SND_HANDLE;
        }
#else
        sLightning[i].flags &= ~f_LIGHTNING_ACTIVE;
        xSndMgrStop(sLightning[i].sndHandle);
        sLightning[i].sndHandle = XSNDMGR_INVALID_SND_HANDLE;
        if (sLightning[i].widget) {
            sLightning[i].widget->l = NULL;
        }
#endif
    }
}

static zLightning* FindFreeLightning(U32 flags)
{
    S32 start, end;

    if (flags & f_LIGHTNING_BRANCH) {
        start = MAX_LIGHTNING;
        end = MAX_LIGHTNING;
    } else {
        start = 0;
        end = MAX_LIGHTNING;
    }

    for (S32 i = start; i < end; i++) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (sLightning[i]) {
            if (!(sLightning[i]->flags & f_LIGHTNING_ACTIVE)) {
                return sLightning[i];
            }
        } else {
            sLightning[i] = (zLightning*)xMEMALLOC(sizeof(zLightning), 0);
            sLightning[i]->particle = (zLightningParticle*)xMEMALLOC(MAX_LIGHTNING_PARTICLES * sizeof(zLightningParticle), 16);
            return sLightning[i];
        }
#else
        if (!(sLightning[i].flags & f_LIGHTNING_ACTIVE)) {
            return &sLightning[i];
        }
#endif
    }

    return NULL;
}

#if IN_JUL19
DECOMP_FORCEFLOAT(4.0f)
#endif

zLightning* zLightningAdd(LightningAdd* add)
{
    add->isMain = true;
    return _zLightningAdd(add);
}

zLightning* _zLightningAdd(LightningAdd* add)
{
    zLightning* l = FindFreeLightning(add->flags);
    if (!l) {
        return NULL;
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    l->widget = NULL;
#endif

    if (add->isMain) {
        RwTexture* tex = (RwTexture*)xSTFindAsset(add->mainTexture);
        if (tex) {
            l->mainTexture = RwTextureGetRaster(tex);
        }

        tex = (RwTexture*)xSTFindAsset(add->branchTexture);
        if (tex) {
            l->branchTexture = RwTextureGetRaster(tex);
        }
    }

    l->type = add->type;
    l->flags = add->flags | (f_LIGHTNING_ACTIVE | f_LIGHTNING_VISIBLE);
    l->color = add->color;

    l->sparkTimer = 0.0f;
    l->collisionPoint = *add->end;

    l->prevBranch = NULL;
    l->nextBranch = NULL;

    zLightningModifyEndpoints(l, add->start, add->end);

    l->func.endParam[0] = LFUNC_PERIOD * xurand();
    l->func.endParam[1] = LFUNC_PERIOD * xurand();
    l->func.endVel[0] = -1.0f;
    l->func.endVel[1] = 1.0f;
    l->func.width = add->thickness;
    l->segmentsPerMeter = add->segmentsPerMeter;
    l->genTime = 0.0f;
    l->branchSpeed = add->branchSpeed;
    l->damage = add->damage;
    l->knockBackSpeed = add->knockBackSpeed;
    l->collisionEnabled = add->collisionEnabled;
    l->sndHandle = add->sndHandle;
    l->alphaRamp = 0.0f;
    l->followStart = add->followStart;
    if (l->followStart && l->followStart->model)
        l->followStartOffset = *add->start;
    else
        l->followStart = NULL;
    l->followEnd = add->followEnd;
    if (l->followEnd && l->followEnd->model)
        l->followEndOffset = *add->end;
    else
        l->followEnd = NULL;

    l->renderCB = NULL;
    l->context = NULL;

    if (!(l->flags & f_LIGHTNING_TAPER_SET)) {
        l->flags |= f_LIGHTNING_TAPER_SET | (3u<<f_LIGHTNING_TAPER_SHIFT);
    }

    static F32 defaultWeightParam[4][12] = {
        { 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f },
        { 1.0f, -2.5f, 2.0f, 0.0f, -1.0f, 1.5f, 0.0f, 0.0f, 0.0f, -1.0f, 2.0f, 0.0f },
        { 1.0f, -1.5f, 0.0f, 0.5f, -1.0f, 0.5f, 0.0f, 0.5f, 0.0f, -1.0f, 0.0f, 1.0f },
        { 4.0f, -8.0f, 4.0f, 0.0f, -4.0f, 4.0f, 0.0f, 0.0f, 0.0f, -4.0f, 4.0f, 0.0f },
    };

    U32 taperIdx = (l->flags >> f_LIGHTNING_TAPER_SHIFT) & f_LIGHTNING_TAPER_MASK;
    memcpy(l->weightParam, defaultWeightParam[taperIdx], sizeof(l->weightParam));

    if (l->flags & f_LIGHTNING_NODECAY) {
        l->time_left = l->time_total = 0.1f;
    } else {
        l->time_left = l->time_total = add->time;
    }

    if (!(l->flags & f_LIGHTNING_BRANCH)) {
        lightningAddTweaks(l);
    }

    return l;
}

static void UpdateLightning(zLightning* l, F32 dt)
{
    if (l->followStart != NULL || l->followEnd != NULL) {
        xVec3 start = l->func.endPoint[0];
        if (l->followStart && l->followStart->model)
            xVec3Add(&start, (xVec3*)&l->followStart->model->Mat->pos, &l->followStartOffset);
        xVec3 end = l->func.endPoint[1];
        if (l->followEnd && l->followEnd->model)
            xVec3Add(&end, (xVec3*)&l->followEnd->model->Mat->pos, &l->followEndOffset);
        zLightningModifyEndpoints(l, &start, &end);
    }

    if (l->flags & f_LIGHTNING_BRANCH) {
        if (0.0f != l->branchSpeed) {
            l->parentSegment += l->branchSpeed;

            if (l->parentSegment >= l->lastParentSegment) {
                l->time_left = 0.0f;
            }
            else if (l->parentSegment < 0.0f) {
                l->time_left = 0.0f;
            }
        }
    } else {
        if (!(l->flags & f_LIGHTNING_NODECAY)) {
            l->time_left -= dt;
        }
    }

    if (l->time_left <= 0.0f) {
        if (l->flags & f_LIGHTNING_PERSIST) {
            l->time_left = 0.0f;
            l->flags &= ~f_LIGHTNING_VISIBLE;
        } else {
            l->flags &= ~f_LIGHTNING_ACTIVE;
            if (l->prevBranch) {
                l->prevBranch->nextBranch = l->nextBranch;
            }
            if (l->nextBranch) {
                l->nextBranch->prevBranch = l->prevBranch;
            }
        }
    }

    for (S32 i = 0; i < 2; i++) {
        l->func.endParam[i] += dt * (l->func.endVel[i] * sLFuncShift);

        while (l->func.endParam[i] > sLFuncEnd[LFUNC_PERIOD - 1]) {
            l->func.endParam[i] -= LFUNC_PERIOD;
        }

        while (l->func.endParam[i] < 0.0f) {
            l->func.endParam[i] += LFUNC_PERIOD;
        }
    }

    if (!(l->flags & f_LIGHTNING_BRANCH)) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        zLightningUpdateParticles(l, dt);
#endif
        zLightningCollision(l, l->func.endPoint[0], l->func.endPoint[1]);
    }
}

void zLightningUpdate(F32 dt)
{
    S32 i;

    for (i = 0; i < MAX_LIGHTNING; i++) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (sLightning[i] && (sLightning[i]->flags & f_LIGHTNING_ACTIVE)) {
            UpdateLightning(sLightning[i], dt);
        }
#else
        if (sLightning[i].flags & f_LIGHTNING_ACTIVE) {
            UpdateLightning(&sLightning[i], dt);
        }
#endif
    }

    sLFuncUVOffset += sLFuncUVSpeed * dt;
    if (sLFuncUVOffset > 1.0f) {
        sLFuncUVOffset -= 1.0f;
    }
    sLFuncJerkTime += sLFuncJerkFreq * dt;
    if (sLFuncJerkTime > 1.0f) {
        S32 picker = 9.0f * xurand();
        if (picker >= LFUNC_PERIOD - 1) {
            picker = LFUNC_PERIOD - 2;
        }
        if (picker < 0) {
            picker = 0;
        }

        xVec3Init(&sLFuncVal[picker], 2.0f * (xurand() - 0.5f), 2.0f * (xurand() - 0.5f), 2.0f * (xurand() - 0.5f));
        sLFuncEnd[picker] = (picker + 1) + 0.25f * (xurand() - 0.5f);

        for (i = picker; i <= picker + 1; i++) {
            S32 j;
            F32 prevEnd;

            if (i == 0) {
                j = LFUNC_PERIOD - 1;
                prevEnd = 0.0f;
            } else {
                j = i - 1;
                prevEnd = sLFuncEnd[j];
            }

            xFuncPiece_EndPoints(&sLFuncX[i], prevEnd, sLFuncEnd[i], sLFuncVal[j].x, sLFuncVal[i].x);
            xFuncPiece_EndPoints(&sLFuncY[i], prevEnd, sLFuncEnd[i], sLFuncVal[j].y, sLFuncVal[i].y);
            xFuncPiece_EndPoints(&sLFuncZ[i], prevEnd, sLFuncEnd[i], sLFuncVal[j].z, sLFuncVal[i].z);
        }

        sLFuncJerkTime = 0.0f;
    }

    for (i = 0; i < LFUNC_PERIOD; i++) {
        sLFuncNew[i + 1].coef0.x = sLFuncX[i].coef[0];
        sLFuncNew[i + 1].coef0.y = sLFuncY[i].coef[0];
        sLFuncNew[i + 1].coef0.z = sLFuncZ[i].coef[0];
        sLFuncNew[i + 1].coef1.x = sLFuncX[i].coef[1];
        sLFuncNew[i + 1].coef1.y = sLFuncY[i].coef[1];
        sLFuncNew[i + 1].coef1.z = sLFuncZ[i].coef[1];
        sLFuncNew[i + 1].param = sLFuncX[i].end;
    }

    sLFuncNew[0] = sLFuncNew[1];
}

DECOMP_FORCEACTIVE("X to test lightning\n", "               ", "1", "0")
#if IN_JUL19
DECOMP_FORCEACTIVE("-")
DECOMP_FORCEFLOAT(5.0f)
#endif
DECOMP_FORCEACTIVE("\n")

static xVec3 sPoint[5];
static F32 sSize[5];

static void zLightningFunc_Render(zLightning* l)
{
    F32 percent, pstep;
    xVec3 val[2], lastPos, currPos;
    S32 i;
    F32 distanceFade;
    xVec3 drawPos, drawAxis[2];
    RwIm3DVertex* verts0;
    U32 numVerts;
    S32 u;
    U8 aVal;

    if (zLightningCull(l, distanceFade)) {
        return;
    }

    percent = 0.0f;
    pstep = 1.0f;
    if (l->func.length > EPSILON) {
        pstep = 1.0f / (l->func.length * l->segmentsPerMeter);
    }

    verts0 = gRenderArr.m_vertex;
    numVerts = 0;

    if (l->func.length > EPSILON) {
        drawAxis[0].x = l->func.direction.y - l->func.direction.z;
        drawAxis[0].y = l->func.direction.z - l->func.direction.x;
        drawAxis[0].z = l->func.direction.x - l->func.direction.y;
        xVec3Normalize(&drawAxis[0], &drawAxis[0]);
        xVec3Cross(&drawAxis[1], &drawAxis[0], &l->func.direction);
    } else {
        xVec3Init(&drawAxis[0], 1.0f, 0.0f, 0.0f);
        xVec3Init(&drawAxis[1], 0.0f, 0.0f, 1.0f);
    }

    xVec3Copy(&lastPos, &l->func.endPoint[0]);

    S32 lastSeg = l->func.length * l->segmentsPerMeter;
    S32 seg = 0; u = 1;

    if (l->flags & f_LIGHTNING_FADEOUT) {
        l->alphaRamp -= 0.1f;
        if (l->alphaRamp <= 0.0f) {
            _zLightningKill(l);
        }
    } else {
        l->alphaRamp += 0.1f;
    }

    F32 pstep2 = xsqr(pstep);
    F32 pstep3 = pstep * pstep2;
    LIGHTNING_FDIFF_INIT(w1func, 0, l->func.scale);
    LIGHTNING_FDIFF_INIT(w2func, 4, l->func.scale);
    LIGHTNING_FDIFF_INIT(wsumfunc, 8, l->func.scale * l->func.width);

    bool isFinishLoop = false;

    do {
        if (numVerts >= IRENDER_NUM_VERTEX) {
            return;
        }

        if (percent >= 1.0f) {
            w1func = w1funcEnd;
            w2func = w2funcEnd;
            wsumfunc = wsumfuncEnd;
            percent = 1.0f;
            isFinishLoop = true;
        }
        xVec3SMul(&currPos, &l->func.endPoint[0], 1.0f - percent);
        xVec3AddScaled(&currPos, &l->func.endPoint[1], percent);

        for (i = 0; i < sNumStrips; i++) {
            F32 fParam = l->func.endParam[i] + percent * l->func.paramSpan[i];
            fParam -= LFUNC_PERIOD * (S32)(0.1f * fParam);
            S32 iParam = fParam + 0.49f;
            if (fParam > sLFuncNew[iParam].param) {
                iParam++;
            }
            zLightningFuncPiece* piece = &sLFuncNew[iParam];
            val[i].x = piece->coef1.x * fParam + piece->coef0.x;
            val[i].y = piece->coef1.y * fParam + piece->coef0.y;
            val[i].z = piece->coef1.z * fParam + piece->coef0.z;
        }

        currPos.x += w1func * val[0].x + w2func * val[1].x;
        currPos.y += w1func * val[0].y + w2func * val[1].y;
        currPos.z += w1func * val[0].z + w2func * val[1].z;

        if (l->alphaRamp < 2.0f) {
            F32 alpha;
            if (percent < 0.5f) {
                alpha = -(2.0f * percent) + l->alphaRamp;
            } else {
                alpha = l->alphaRamp + 2.0f * (percent - 1.0f);
            }

            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
            else if (alpha > 1.0f) {
                alpha = 1.0f;
            }

            aVal = alpha * (255.99f * xurand());
        } else {
            aVal = xrand_RandomInt32() & 0xFF;
        }

        if (1.0f != distanceFade) {
            aVal = aVal * distanceFade;
        }

        if (sNumStrips == 1) {
            xVec3 dir;
            xVec3Sub(&dir, &currPos, &lastPos);
            xVec3Cross(&drawAxis[0], &globals.cam->mat.at, &dir);
            xVec3Normalize(&drawAxis[0], &drawAxis[0]);
        }

        F32 scale = wsumfunc;
        xVec3 dir;
        xVec3SMul(&dir, &drawAxis[0], scale);
        xVec3Add(&drawPos, &currPos, &dir);
        RwIm3DVertexSetPos(&verts0[numVerts], drawPos.x, drawPos.y, drawPos.z); RwIm3DVertexSetRGBA(&verts0[numVerts], l->color.r, l->color.g, l->color.b, aVal); RwIm3DVertexSetU(&verts0[numVerts], u + sLFuncUVOffset); RwIm3DVertexSetV(&verts0[numVerts], 0.0f);
        xVec3Sub(&drawPos, &currPos, &dir);
        RwIm3DVertexSetPos(&verts0[numVerts + 1], drawPos.x, drawPos.y, drawPos.z); RwIm3DVertexSetRGBA(&verts0[numVerts + 1], l->color.r, l->color.g, l->color.b, aVal); RwIm3DVertexSetU(&verts0[numVerts + 1], u + sLFuncUVOffset); RwIm3DVertexSetV(&verts0[numVerts + 1], 1.0f);

        xVec3SMul(&dir, &drawAxis[1], scale);
        xVec3Add(&drawPos, &currPos, &dir);
        RwIm3DVertexSetNormal(&verts0[numVerts], drawPos.x, drawPos.y, drawPos.z);
        xVec3Sub(&drawPos, &currPos, &dir);
        RwIm3DVertexSetNormal(&verts0[numVerts + 1], drawPos.x, drawPos.y, drawPos.z);

        numVerts += 2;
        u = 1 - u;
        if (sNumStrips == 1) {
            xVec3Copy(&lastPos, &currPos);
        }

        LIGHTNING_FDIFF_STEP(w1func);
        LIGHTNING_FDIFF_STEP(w2func);
        LIGHTNING_FDIFF_STEP(wsumfunc);
        percent += pstep;
    } while (!isFinishLoop);

    if (l->renderCB) {
        l->renderCB(l, verts0, NULL, numVerts);
    } else {
#if IN_JUL19
        LightningIm3DRenderStrip(verts0, numVerts);
#else
        xIMRenderLegacy(verts0, numVerts, NULL, rwPRIMTYPETRISTRIP);
#endif
    }

    for (U32 vidx = 0; vidx < numVerts; vidx++) {
        *(RwV3d*)&verts0[vidx].x = *(RwV3d*)&verts0[vidx].nx;
    }

    if (l->renderCB) {
        l->renderCB(l, NULL, verts0, numVerts);
    } else {
#if IN_JUL19
        LightningIm3DRenderStrip(verts0, numVerts);
#else
        xIMRenderLegacy(verts0, numVerts, NULL, rwPRIMTYPETRISTRIP);
#endif
    }
}

#if IN_JUL19
static void LightningIm3DRenderStrip(RwIm3DVertex* verts, U32 numVerts)
{
    RwIm3DTransform(verts, numVerts, (RwMatrix*)&g_I3, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
    RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
    RwIm3DEnd();
}
#endif

bool zLightningCull(zLightning* l, F32& distanceFade)
{
    xMat4x3 mat = zCamGetMatrix();
    xVec3 pos = l->func.endPoint[0] + (l->func.endPoint[1] - l->func.endPoint[0]) / 2.0f;
    F32 dist2 = xVec3Dist2(&pos, &mat.pos);

    if (dist2 > LIGHTNING_CULL_DIST_SQR) {
        return true;
    }

    if (dist2 > LIGHTNING_FADE_DIST_SQR) {
        distanceFade = 1.0f - (dist2 - LIGHTNING_FADE_DIST_SQR) / (LIGHTNING_CULL_DIST_SQR - LIGHTNING_FADE_DIST_SQR);
    } else {
        distanceFade = 1.0f;
    }

    xVec3 step = (l->func.endPoint[1] - l->func.endPoint[0]) / 10.0f;
    pos = l->func.endPoint[0];
    S32 i = 11;
    bool doDraw = false;
    while (i != 0) {
        i--;
        xIF_SPHERE_VISIBLE(pos.m_RwV3d, 0.5f) {
            doDraw = true;
            break;
        }
        pos += step;
    }

    return !doDraw;
}

void zLightningRender()
{
    xFXHighDynamicRangeBrighten(true);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);

    for (S32 i = 0; i < MAX_LIGHTNING; i++) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (sLightning[i] && (sLightning[i]->flags & (f_LIGHTNING_ACTIVE | f_LIGHTNING_VISIBLE)) == (f_LIGHTNING_ACTIVE | f_LIGHTNING_VISIBLE)) {
            sLightningRaster = sLightning[i]->mainTexture;
#else
        if ((sLightning[i].flags & (f_LIGHTNING_ACTIVE | f_LIGHTNING_VISIBLE)) == (f_LIGHTNING_ACTIVE | f_LIGHTNING_VISIBLE)) {
            sLightningRaster = sLightning[i].mainTexture;
#endif
            if (sLightningRaster) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sLightningRaster);
            }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            zLightningFunc_Render(sLightning[i]);
#else
            zLightningFunc_Render(&sLightning[i]);
#endif

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            sLightningRasterBranch = sLightning[i]->branchTexture;
#else
            sLightningRasterBranch = sLightning[i].branchTexture;
#endif
            if (sLightningRasterBranch) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sLightningRasterBranch);
            }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            zLightning* l = sLightning[i]->nextBranch;
#else
            zLightning* l = sLightning[i].nextBranch;
#endif
            while (l) {
                if (0.0f != l->branchSpeed) {
                    S32 start = l->parentSegment;
                    S32 end = start + 1;
                    F32 frac = l->parentSegment - start;
                    xVec3 oldEndPoint = l->func.endPoint[0];
                    l->func.endPoint[0] = posArray[end] * frac + posArray[start] * (1.0f - frac);
                    l->func.endPointB += l->func.endPoint[0] - oldEndPoint;
                } else {
                    l->func.endPoint[0] = posArray[(S32)l->parentSegment];
                }
                if (l->randomizeBranchEndPoint) {
                    l->func.endPoint[1].x = l->func.endPointB.x + 0.3f * (xurand() - 0.5f);
                    l->func.endPoint[1].y = l->func.endPointB.y + 0.3f * (xurand() - 0.5f);
                    l->func.endPoint[1].z = l->func.endPointB.z + 0.3f * (xurand() - 0.5f);
                }

                zLightningFunc_Render(l);

                l = l->nextBranch;
            }
        }
    }

    xFXHighDynamicRangeBrighten(false);
}

void zLightningKill(zLightning* l)
{
    _zLightningKill(l);
}

void _zLightningKill(zLightning* l)
{
    if (l) {
        l->flags &= ~(f_LIGHTNING_PERSIST | f_LIGHTNING_ACTIVE);
        if (l->sndHandle != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(l->sndHandle);
            l->sndHandle = XSNDMGR_INVALID_SND_HANDLE;
        }
    }
}

void zLightningModifyEndpoints(zLightning* l, const xVec3* start, const xVec3* end)
{
    zLightningModifyEndpoints(l, start, end, sLFuncScalePerLength);
}

void zLightningModifyEndpoints(zLightning* l, const xVec3* start, const xVec3* end, F32 scalePerLength)
{
    if (!l) {
        return;
    }

    xVec3Copy(&l->func.endPoint[0], start);
    xVec3Copy(&l->func.endPoint[1], end);
    xVec3Copy(&l->func.endPointB, end);
    xVec3Sub(&l->func.direction, &l->func.endPoint[1], &l->func.endPoint[0]);
    l->func.length = xVec3Length(&l->func.direction);
    if (l->func.length > EPSILON) {
        xVec3SMulBy(&l->func.direction, 1.0f / l->func.length);
    } else {
        xVec3Init(&l->func.direction, 0.0f, 0.0f, 0.0f);
    }
    l->func.scale = l->func.length * scalePerLength;
    if (l->func.scale < sLFuncMinScale) {
        l->func.scale = sLFuncMinScale;
    }
    if (l->func.scale > sLFuncMaxScale) {
        l->func.scale = sLFuncMaxScale;
    }
    l->func.paramSpan[0] = l->func.length * sLFuncSpanPerLength;
    if (l->func.paramSpan[0] < sLFuncMinSpan) {
        l->func.paramSpan[0] = sLFuncMinSpan;
    }
    l->func.paramSpan[1] = l->func.paramSpan[0];
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zLightningUpdateParticles(zLightning* l, F32 dt)
{
    static F32 speed = 4.0f;
    static F32 life = 0.35f;
    static F32 genTime = 0.01f;
    static F32 gravity = 9.8f;

    for (S32 p = 0; p < MAX_LIGHTNING_PARTICLES; p++) {
        if (l->particle[p].isActive) {
            l->particle[p].pos += l->particle[p].vel * dt;
            l->particle[p].vel.y -= gravity * dt;
            if (l->particle[p].life <= 0.0f) {
                l->particle[p].isActive = false;
            } else {
                l->particle[p].life -= dt;
            }
            l->particle[p].w = l->particle[p].h = 0.1f;
            l->particle[p].col.a = 255;
        }
    }

    if (l->sparkTimer > 0.0f) {
        l->sparkTimer -= dt;
        l->genTime -= dt;
        if (l->genTime < 0.0f) {
            S32 next = l->nextParticle;
            if (!l->particle[next].isActive) {
                l->particle[next].vel.x = xurand() - 0.5f;
                l->particle[next].vel.y = 1.0f + xurand();
                l->particle[next].vel.z = xurand() - 0.5f;
                xVec3Normalize(&l->particle[next].vel, &l->particle[next].vel);
                l->particle[next].vel *= speed * (1.0f + xurand() / 5.0f);
                l->particle[next].pos = l->collisionPoint;
                l->particle[next].col.r = 180;
                l->particle[next].col.g = 180;
                l->particle[next].col.b = 255;
                l->particle[next].life = life;
                l->particle[next].isActive = true;
            }

            l->genTime = genTime;
            l->nextParticle++;
            if (l->nextParticle == MAX_LIGHTNING_PARTICLES) {
                l->nextParticle = 0;
            }
        }
    }

    zLightningUpdatePTankPool(l);
}

void zLightningUpdatePTankPool(zLightning* l)
{
    ptank_pool__pos_color_size_uv2 pool;
    pool.rs.texture = sLightningParticleRaster;
    pool.rs.src_blend = rwBLENDSRCALPHA;
    pool.rs.dst_blend = rwBLENDINVSRCALPHA;
    pool.rs.flags = 0;
    pool.reset();

    for (S32 p = 0; p < MAX_LIGHTNING_PARTICLES; p++) {
        if (l->particle[p].isActive) {
            xIF_SPHERE_VISIBLE(l->particle[p].pos.m_RwV3d, 1.0f) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = l->particle[p].pos;
                *pool.color = l->particle[p].col;
                pool.size->assign(l->particle[p].w, l->particle[p].h);
                pool.uv[0].assign(0.0f, 0.0f);
                pool.uv[1].assign(1.0f, 1.0f);
            }
        }
    }

    pool.flush();
}
#endif

void zLightningCollision(zLightning* l, xVec3& start, xVec3& end)
{
    if (l->collisionEnabled) {
        xBound bound;
        xMat4x3 mat;

        bound.type = k_XBOUNDTYPE_OBB;

        collisionInfo.hitDir = end - start;
        collisionInfo.l = l;
        xMat3x3LookVec3(mat, collisionInfo.hitDir);
        bound.mat = &mat;
        bound.mat->pos = start;

        bound.box.box.lower.x = -0.25f;
        bound.box.box.lower.y = -0.75f;
        bound.box.box.lower.z = 0.0f;
        bound.box.box.upper.x = 0.25f;
        bound.box.box.upper.y = 0.25f;
        bound.box.box.upper.z = collisionInfo.hitDir.length();

        collisionInfo.damage = l->damage;
        collisionInfo.knockBackSpeed = l->knockBackSpeed;

        zLightningCollide(bound);
    }
}

void zLightningCollide(const xBound& bound)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    if (xSphereHitsBound(ZPLAYER->bound.sph, bound)) {
#else
    bool hitIt = xSphereHitsBound(ZPLAYER->bound.sph, bound);

    bool onLedge = xEntGetAnimFlags(ZPLAYER) & 0x400;
    if (onLedge) {
        xSphere sphere = ZPLAYER->bound.sph;
        sphere.center = ZPLAYER->get_bone_world_position(5);
        hitIt = hitIt || xSphereHitsBound(sphere, bound);
    }

    if (hitIt) {
#endif
        zLightningCollisionCB(*ZPLAYER);
    }
}

bool zLightningCollisionCB(xEnt& ent)
{
    xVec3 dir = collisionInfo.hitDir;
    dir = *(xVec3*)&ZPLAYER->model->Mat->at;
    dir.x = -dir.x;
    dir.y = 0.0f;
    dir.z = -dir.z;
    dir.normalize();
    dir *= collisionInfo.knockBackSpeed;
    zCombatDamage(&ent, zCombatDamageInfo(NULL, collisionInfo.damage, zHS_MELEE_MID, zHT_GENERAL, dir, xVec3::m_Null, xVec3::m_Null));

    if ((xrand_RandomInt32() & 0xFF) < 0x80) {
        xSndMgrPlay(collisionInfo.soundHit1, 0, NULL);
    } else {
        xSndMgrPlay(collisionInfo.soundHit2, 0, NULL);
    }

    return true;
}
