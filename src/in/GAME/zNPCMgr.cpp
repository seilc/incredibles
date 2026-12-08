#include "xCommon.h"
#include "zNPCMgr.h"

#include "xEnt.h"
#include "xModelAsset.h"
#include "zAssetTypes.h"
#include "zNPC.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zNPCMgrpv.h"
#include "zNPCTypes.h"

#include <cstring>

using namespace zNPC;

static S32 g_modinit;
static zNPCMgr* g_npcmgr;

zNPCMgr* zNPCMgrSelf()
{
    return g_npcmgr;
}

void zNPCMgr_Startup()
{
    if (g_modinit++ != 0) {
        return;
    }

    g_npcmgr = new (IDTAG('N','P','C','M'), NULL) zNPCMgr;

    g_npcmgr->Startup();
}

void zNPCMgr_Shutdown()
{
    zNPCMgr* mgr = NULL;
    if (--g_modinit == 0) {
        mgr = zNPCMgrSelf();
        if (mgr) {
            mgr->Shutdown();
            delete mgr;
            g_npcmgr = NULL;
        }

        // BUG: calls itself
        zNPCMgr_Shutdown();
    }
}

void zNPCMgr_scenePrepare(S32 npccnt)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePrepare(npccnt);
}

void zNPCMgr_sceneInit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneInit();
}

void zNPCMgr_sceneFinish()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneFinish();
}

void zNPCMgr_sceneReset()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneReset();
}

void zNPCMgr_scenePostInit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostInit();
}

void zNPCMgr_scenePostRender()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostRender();
}

xEnt* zNPCMgr_createNPCInst(S32, xEntAsset* assdat)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    return mgr->CreateNPC(assdat);
}

void zNPCMgr::Startup()
{
    selfbase.id = IDTAG('N','P','C','M');
    selfbase.baseType = 171;

    npcFactory = new (IDTAG('N','P','C','M'), NULL) xFactory(64);

    zNPCTypes_StartupTypes();
    zNPCTypes_RegisterTypes(npcFactory);
}

void zNPCMgr::Shutdown()
{
    if (npcFactory) {
        delete npcFactory;
    }
    npcFactory = NULL;

    zNPCTypes_ShutdownTypes();
}

void zNPCMgr::SceneInit()
{
    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_init)
            npctype->scene_init();
    }
}

void zNPCMgr::ScenePrepare(S32 cnt)
{
    XOrdInit(&npclist, cnt);

    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_enter)
            npctype->scene_enter();
    }
}

void zNPCMgr::SceneFinish()
{
    S32 i = 0;
    base* npc = NULL;

    FirstAllocValid();
    FirstAllocWipe();

    for (i = 0; i < npclist.cnt; i++) {
        npc = (base*)npclist.list[i];
        npc->destroy();
    }

    XOrdDone(&npclist);

    npcFactory->DestroyAll();
}

void zNPCMgr::SceneReset()
{
    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->reset)
            npctype->reset();
    }
}

void zNPCMgr::ScenePostInit()
{
    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->setup)
            npctype->setup();
    }

    FirstAllocValid();
}

void zNPCMgr::ScenePostRender()
{
    base* npc = NULL;
    for (S32 i = 0; i < npclist.cnt; i++) {
        npc = (base*)npclist.list[i];

        if ((npc->baseFlags & k_XBASE_IS_ENABLED) && !(npc->baseFlags & k_XBASE_IS_UPDATE_CULLED) && (!npc->model || !(npc->model->Flags & ModelInstance_NoRender))) {
            npc->render_extra();
        }
    }
}

void zNPCMgr::PreCreate()
{
}

void zNPCMgr::PostCreate(base* npc)
{
    XOrdAppend(&npclist, npc);

    if (npclist.cnt == npclist.max) {
        XOrdSort(&npclist, zNPCMgr_OrdComp_npcid);
    }
}

void zNPCMgr::FirstAllocWipe()
{
    memset(firstAllocList, 0, sizeof(firstAllocList));
}

void zNPCMgr::FirstAllocValid()
{
}

void zNPCMgr::FirstAllocClear(en_npctyp ntyp)
{
    firstAllocList[ntyp] = NULL;
}

void zNPCMgr::FirstAllocStore(en_npctyp ntyp, base* npc)
{
    if (!firstAllocList[ntyp]) {
        firstAllocList[ntyp] = npc;
    }
}

base* zNPCMgr::FirstAllocFetch(en_npctyp ntyp)
{
    return firstAllocList[ntyp];
}

xEnt* zNPCMgr::EarlyNPCInst(en_npctyp ntyp)
{
    base* npc_inst = FirstAllocFetch(ntyp);
    if (npc_inst) {
        return npc_inst;
    }

    xFactoryInst* fac_inst = npcFactory->CreateItem(ntyp, NULL, NULL);
    npc_inst = (base*)fac_inst;
    FirstAllocStore(ntyp, npc_inst);

    return npc_inst;
}

xEnt* zNPCMgr::CreateNPC(xEntAsset* asset)
{
    PreCreate();

    xEntNPCAssetIN* npcass = (xEntNPCAssetIN*)(asset + 1);
    U32 size;
    xModelAssetInfo* modelAsset = (xModelAssetInfo*)xSTFindAsset(npcass->npcModel, &size);

    en_npctyp nt = NPC_TYPE_UNKNOWN;
    if (modelAsset) {
        nt = GetBrainID(modelAsset->BrainID, asset->id);
    }

    xFactoryInst* npc_inst;
    if (!flg_createForAnim) {
        npc_inst = FirstAllocFetch(nt);
        if (!npc_inst) {
            npc_inst = npcFactory->CreateItem(nt, NULL, NULL);
        } else {
            FirstAllocClear(nt);
        }
    } else {
        npc_inst = npcFactory->CreateItem(nt, NULL, NULL);
    }

    base* npc = (base*)npc_inst;
    if (!npc) {
        return NULL;
    }

    if (flg_createForAnim) {
        FirstAllocStore(nt, npc);
    }

    npc->set_type(nt);
    npc->movepoint_asset_id = npcass->movepoint;
    npc->model_asset = modelAsset;
    npc->init_npc(asset);

    PostCreate(npc);

    return npc;
}

S32 zNPCMgr_OrdComp_npcid(void* vkey, void* vitem)
{
    S32 rc = 0;
    base* key = (base*)vkey;
    base* item = (base*)vitem;

    if (key->id < item->id) rc = -1;
    else if (key->id > item->id) rc = 1;
    else rc = 0;

    return rc;
}
