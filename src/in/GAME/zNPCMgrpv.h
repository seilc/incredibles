#ifndef ZNPCMGRPV_H
#define ZNPCMGRPV_H

#include "xBase.h"
#include "xordarray.h"
#include "xRMemData.h"
#include "zNPCMgr.h"
#include "zNPCTypes.h"

struct xFactory;

namespace zNPC {
struct base;
}

struct zNPCMgr : RyzMemData
{
    st_XORDEREDARRAY npclist;
    xFactory* npcFactory;
    xBase selfbase;
    S32 flg_createForAnim;
    zNPC::base* firstAllocList[NPC_TYPE_NOMORE];

    zNPCMgr() {}
    ~zNPCMgr() {}

    void Startup();
    void Shutdown();
    void SceneInit();
    void ScenePrepare(S32 cnt);
    void SceneFinish();
    void SceneReset();
    void ScenePostInit();
    void ScenePostRender();
    void PreCreate();
    void PostCreate(zNPC::base* npc);
    void FirstAllocWipe();
    void FirstAllocValid();
    void FirstAllocClear(en_npctyp ntyp);
    void FirstAllocStore(en_npctyp ntyp, zNPC::base* npc);
    zNPC::base* FirstAllocFetch(en_npctyp ntyp);
    xEnt* EarlyNPCInst(en_npctyp ntyp);
    xEnt* CreateNPC(xEntAsset* asset);

    // GUESSED NAMES: args
    xEnt* EarlyNPCInst(U32 ntyp) { return EarlyNPCInst((en_npctyp)ntyp); }
    void FirstAllocMode(S32 mode) { flg_createForAnim = mode; }
};

#endif
