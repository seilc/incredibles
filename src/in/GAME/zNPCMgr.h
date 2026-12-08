#ifndef ZNPCMGR_H
#define ZNPCMGR_H

#include "types.h"

struct xEnt;
struct xEntAsset;
struct zNPCMgr;

zNPCMgr* zNPCMgrSelf();
void zNPCMgr_Startup();
void zNPCMgr_Shutdown();
void zNPCMgr_scenePrepare(S32 npccnt);
void zNPCMgr_sceneInit();
void zNPCMgr_sceneFinish();
void zNPCMgr_sceneReset();
void zNPCMgr_scenePostInit();
void zNPCMgr_scenePostRender();
xEnt* zNPCMgr_createNPCInst(S32, xEntAsset* assdat);
S32 zNPCMgr_OrdTest_npcid(const void* vkey, void* vitem); // UNUSED
S32 zNPCMgr_OrdComp_npcid(void* vkey, void* vitem);

#endif
