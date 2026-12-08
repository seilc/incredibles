#ifndef ZSCENE_H
#define ZSCENE_H

#include "zBase.h"
#include "zPortal.h"
#include "zEnv.h"
#include "xScene.h"
#include "xDynAsset.h"

struct zSceneParameters : xDynAsset
{
    U32 idle03ExtraCount;
    xAnimFile** idle03Extras;
    U32 idle04ExtraCount;
    xAnimFile** idle04Extras;
    U8 bombCount;
    U8 extraIdleDelay;
    U8 hdrGlow;
    U8 hdrDarken;
    U32 uDefaultMusicHash;
    U32 flags;
    F32 waterTileWidth;
    F32 lodFadeDistance;
    F32 waterTileOffsetX;
    F32 waterTileOffsetZ;
    U8 numCheckpoints;
    U8 pad1[3];
    F32 grassDistFade;
    F32 grassDistCull;
    U32 piggybank;
    U32 maxAnimationMem;
    U32 maxArtMem;
    U32 maxDesignMem;
    U32 maxProgrammingMem;
    U32 pad[3];
};

struct zScene : xScene
{
    zPortal* pendingPortal;
    S32 num_base;
    xBase** base;
    U32 num_update_base;
    xBase** update_base;
    S32 baseCount[eBaseTypeCount];
    xBase* baseList[eBaseTypeCount];
    zEnv* zen;
    zSceneParameters* parameters;
    bool enableDrawing;
};

typedef xBase* (*zSceneForAllBaseCallback)(xBase*, zScene*, void*);
typedef void (*zSceneSpecialRenderCallback)();

#define ZSCENE_LOAD_HIP 0x1
#define ZSCENE_LOAD_HOP 0x2

extern bool gInSceneResetOrInit;
extern zEnv* gCurEnv;

bool zSceneIsLoadingPackFile();
void zSceneSet(xBase* b, S32 idx);
void zSceneInit(U32 theSceneID, S32 reloadInProgress);
void zSceneExit(S32 beginReload);
void zSceneSwitch(zPortal* p, S32 forceSameScene);
void zSceneSetup();
void zSceneUpdate(F32 elapsedSec);
void zSceneObjHashtableAdd(U32 id, xBase* base);
xBase* zSceneFindObject(U32 gameID);
void zSceneForAllBase(zSceneForAllBaseCallback func, S32 baseType, void* data);
U32 zScene_ScreenAdjustMode();
void zSceneRender();
bool zSceneLoadPackFile(U32 id, S32 options, bool noLocalized,
                        const char* filename);
const char* zSceneGetLevelName(U32 sceneID);
const char* zSceneGetAreaName(U32 sceneID);
void zSceneSpecialRenderSet(zSceneSpecialRenderCallback callback);
void zSceneReset();
void zSceneStoreCheckPoint(const xVec3& pos, F32 rot, U32 initialCameraID);
void zSceneDiskSpin(F32 fSeconds);
void zSceneEnableScreenAdj(U32 enable);
void zSceneSetOldScreenAdj();

inline void zSceneEnableDrawing(zScene* s, bool enabled)
{
    s->enableDrawing = enabled;
}

#endif