#include "xCommon.h"
#include "zCutsceneMgr.h"

#include "xCam.h"
#include "xCutscene.h"
#include "xEvent.h"
#include "xFX.h"
#include "xScrFx.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xutil.h"
#include "iCamera.h"
#include "iCutscene.h"
#include "iFile.h"
#include "iSystem.h"
#include "iTime.h"
#include "iTRC.h"
#include "zCineFX.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zMusic.h"
#include "zPlayer.h"
#include "zScene.h"

U32 demoDisableHackTable[] = {
    HASH_ni01_opening,
    HASH_ni01_velocipodin,
    HASH_ni01_velocipodout,
    HASH_ft02_mount_monopod,
    HASH_ft02_dismount_monopod,
#if !IN_JUL19
    HASH_ft02_dash_takeoff,
#endif
    HASH_ft04_tower_fall,
#if !IN_JUL19
    HASH_ft02_dash_vine,
#endif
};

#if IN_JUL19
static zCutsceneHack cutsceneHackTable[] = {
    { "Hello", "World", FALSE, 0, NULL },
};
#else
zCutsceneHack cutsceneHackTable[] = {
    { "nj01_opening", "mr_i_fatold_blend_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "nj02_opening", "mr_i_fatold_blend_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "nj02_turret_dropoff", "mr_i_fatold_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "nj02_turret_pickup", "mr_i_fatold_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "ft02_dash_vine", "dash_super_blend_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "om04_ending_bv", "choppergroup.dff", FALSE, 6, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 6, {}, {}, { 4, 3, 5, 1, 0, 2, 6, 7 } },
    { "om04_opening_bv", "om04_exported_bv_helicopter_helicopter_bv_undamaged_bind04_choppergroup.dff", FALSE, 2, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT) | eBRIGHT, 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE, 20, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om04_opening_bv", "mr_i_young_blend_skel.dff", FALSE, 0, NULL, {}, NULL, 3, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "om04_ending_bv", "mr_i_young_blend_skel.dff", FALSE, 0, NULL, {}, NULL, 3, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "om03_opening", "helicopter_bv_undamaged_bind04_choppergroup.dff", FALSE, 2, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om03_copter_ride_01", "choppergroup.dff", FALSE, 2, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om03_copter_ride_02", "helicopter_bv_undamaged_bind04_choppergroup.dff", FALSE, 2, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om01_opening", "choppergroup.dff", FALSE, 2, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT) | eBRIGHT, 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om01_tower", "mr_i_young_blend_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om01_opening", "mr_i_young_blend_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om01_heli_escape", "choppergroup.dff", FALSE, 2, NULL,
      { { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT) | eBRIGHT, 19, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om01_frozone_chase", "choppergroup.dff", FALSE, 2, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT) | eBRIGHT, 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "om01_tower", "choppergroup.dff", FALSE, 2, NULL,
      { { ePIPELINE_CLIP | (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT) | eBRIGHT, 19, 0, 0 },
        { eFOGDISABLE | ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 2, {}, {}, { 1, 0, 2, 3, 4, 5, 6, 7 } },
    { "nj03_opening", "mr_i_fatold_blend_skel.dff", FALSE, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 3, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "rs01_opening_mr_i", "violet_super_bind_blend_violet_super_skel.dff", FALSE, 3, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 0, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "rs01_opening_elastigirl", "violet_super_bind_blend_violet_super_skel.dff", FALSE, 3, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 },
        { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 19, 0, 0 } },
      NULL, 0, {}, {}, { 0, 2, 1, 3, 4, 5, 6, 7 } },
    { "ld02_opening_dash", "text.dff", TRUE, 1, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 28, 60, 0 } },
      NULL, 0, {}, {}, {} },
    { "hs01_incrediball_intro", "ball_skel.dff", TRUE, 1, NULL,
      { { ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE, 28, 0, 0 } },
      NULL, 0, {}, {}, {} },
    { "hs01_incrediball_ending", "ball_skel.dff", TRUE, 1, NULL,
      { { ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE, 28, 0, 0 } },
      NULL, 0, {}, {}, {} },
    { "ft04_ending_launch", "IncBall_skel.dff", TRUE, 1, NULL,
      { { ePIPECULL_BACKTHENFRONT | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE, 28, 0, 0 } },
      NULL, 0, {}, {}, {} },
};
#endif

static S32 gCutsceneSkipOK;
static bool ents_hidden;
#if IN_JUL19
static S32 s_atomicNumber;
#endif

static void zCutsceneMgrKillFX(zCutsceneMgr* t);
static void zCutsceneMgrUpdateFX(zCutsceneMgr* t, F32);
static void check_hide_entities();

S32 zCutsceneMgrGetHackTableSize()
{
    return ARRAY_LENGTH(cutsceneHackTable);
}

zCutsceneHack& zCutsceneMgrGetHackTableDataByIdx(S32 idx)
{
    return cutsceneHackTable[idx];
}

void zCutsceneMgrInit(void* b, void* tasset)
{
    zCutsceneMgrInit((xBase*)b, (xCutsceneMgrAsset*)tasset);
}

void zCutsceneMgrInit(xBase* b, xCutsceneMgrAsset* tasset)
{
    xBaseInit(b, tasset);

    zCutsceneMgr* t = (zCutsceneMgr*)b;
    t->eventFunc = zCutsceneMgrEventCB;

    t->tasset = tasset;
    t->csn = NULL;
    t->sendDoneForDisabledCutscene = false;
    t->pausedMusic = false;

    if (t->linkCount)
        t->link = (xLinkAsset*)(t->tasset + 1);
    else
        t->link = NULL;

    ents_hidden = false;
}

void zCutsceneMgrReset(zCutsceneMgr* t)
{
    xBaseReset(t, t->tasset);

    if (t->csn) {
        xCutscene_Destroy(t->csn);
    }

    t->csn = NULL;

    ents_hidden = false;
}

void zCutsceneMgrSave(zCutsceneMgr*, xSerial* s)
{
}

void zCutsceneMgrLoad(zCutsceneMgr*, xSerial* s)
{
}

#if IN_JUL19
static RpMaterial* HackAlphaSetMaterialAlphaCB(RpMaterial* material, void* data)
{
    RwRGBA new_col = *RpMaterialGetColor(material);
    new_col.alpha = (U8)(U32)data;
    RpMaterialSetColor(material, &new_col);

    return material;
}

static RpAtomic* HackAlphaCB(RpAtomic* atomic, void* data)
{
    RpGeometry* pGeom = RpAtomicGetGeometry(atomic);

    if ((U32)data & (1 << s_atomicNumber)) {
        RpGeometryForAllMaterials(pGeom, HackAlphaSetMaterialAlphaCB, (void*)0xFE);
    }

    s_atomicNumber++;

    return atomic;
}
#endif

static RpAtomic* NextAtomicCallback(RpAtomic* atomic, void* data)
{
    RpAtomic** nextModel = (RpAtomic**)data;

    if (*nextModel == atomic)
        *nextModel = NULL;
    else if (*nextModel == NULL)
        *nextModel = atomic;

    return atomic;
}

static void zCutsceneMgrPlayStart(zCutsceneMgr* t)
{
    U32 i, j, hackTableElements, cinid, hackid;
    bool hacked;
    U32 counter;
    RpAtomic* tmpModel;
    xCutsceneData* mphdata;
    U32 mphIndex;
    RpClump* clump;
    RpAtomic* nextModel;

    gCutsceneSkipOK = TRUE;

#if !IN_JUL19
    xScrFxStopFade();
#endif

    hackTableElements = ARRAY_LENGTH(cutsceneHackTable);
    for (i = 0; i < hackTableElements; i++) {
        cinid = xStrHash(cutsceneHackTable[i].cinname);
        if (t->tasset->cutsceneAssetID != cinid) {
            continue;
        }

        hackid = xStrHash(cutsceneHackTable[i].modelname);
#if !IN_JUL19
        hacked = false;
#endif
        for (j = 0; j < t->csn->Info->NumData; j++) {
#if !IN_JUL19
            if (hackid == t->csn->Data[j].AssetID) {
                if (cutsceneHackTable[i].numAtomics && t->csn->Data[j].DataPtr && !hacked) {
                    cutsceneHackTable[i].dataPtr = t->csn->Data[j].DataPtr;

                    counter = 0;
                    tmpModel = (RpAtomic*)t->csn->Data[j].DataPtr;
                    while (tmpModel) {
                        cutsceneHackTable[i].atomic_dataPtr[counter++] = tmpModel;

                        mphIndex = 0;
                        mphdata = (xCutsceneData*)(t->csn->Play + 1);
                        if (mphIndex < t->csn->Play->NumData)
                            cutsceneHackTable[i].morph_dataPtr[counter - 1] = mphdata;
                        else
                            cutsceneHackTable[i].morph_dataPtr[counter - 1] = NULL;

                        while (mphIndex < t->csn->Play->NumData) {
                            mphdata = (xCutsceneData*)((U8*)mphdata + sizeof(xCutsceneData) + ((mphdata->ChunkSize + 15) & ~15));
                            mphIndex++;
                        }

                        clump = RpAtomicGetClump(tmpModel);

                        nextModel = tmpModel;
                        RpClumpForAllAtomics(clump, NextAtomicCallback, &nextModel);
                        tmpModel = nextModel;
                    }

                    hacked = true;
                }
            }
#endif

            if (hackid == t->csn->Data[j].AssetID && (t->csn->Data[j].DataType & k_XCUTSCENEDATA_TYPE_MASK) == 1) {
                if (t->csn->Data[j].DataPtr) {
                    if (cutsceneHackTable[i].noshadow) {
                        t->csn->Data[j].DataType |= k_XCUTSCENEDATA_NOSHADOW;
                    }

#if IN_JUL19
                    if (cutsceneHackTable[i].alphaBits) {
                        s_atomicNumber = 0;
                        RpClumpForAllAtomics(RpAtomicGetClump((RpAtomic*)t->csn->Data[j].DataPtr), HackAlphaCB,
                                             (void*)cutsceneHackTable[i].alphaBits);
                    }
#endif

                    if (cutsceneHackTable[i].renderCB) {
                        RpAtomicSetRenderCallBack((RpAtomic*)t->csn->Data[j].DataPtr, cutsceneHackTable[i].renderCB);
                    }

#if !IN_JUL19
                    if (cutsceneHackTable[i].numPipes) {
                        t->csn->ModelHack[j].pipe = cutsceneHackTable[i].pipe;
                    }
#endif
                }
            }
        }
    }
}

void zCutsceneMgrEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    zCutsceneMgr* t = (zCutsceneMgr*)to;
    bool disableCutscene = globals.NoCutscenes;

    if (globals.demoType == zDT_PUBLICITY || (globals.demoType == zDT_E3 && !disableCutscene)) {
        disableCutscene = true;
        for (U32 i = 0; i < ARRAY_LENGTH(demoDisableHackTable); i++)
            if (t->tasset->cutsceneAssetID == demoDisableHackTable[i]) {
                disableCutscene = false;
                break;
            }
    }

    if (disableCutscene) {
        if (toEvent == eEventPreload) {
            globals.DisabledCutsceneDoneMgr = t;
#if !IN_JUL19
            zEntEvent(to, to, eEventPlay);
            zEntEvent(to, to, eEventDone);
#endif
        }
        return;
    }

    switch (toEvent) {
    case eEventPlay:
    case eEventDone:
        break;

    case eEventStop:
        t->stop = TRUE;
        break;
    case eEventPreload:
#if IN_JUL19
        if (toParam && toParam[0] == 0.0f) {
#else
        if (ZPLAYER->Get_started_death_screen_fade()) {
            break;
        }
#endif

        t->pausedMusic = true;
        zMusicPause();

#if IN_JUL19
        }
#else
        xSndMgrCutscenePause(xSndCat_MUSIC, true, true);
#endif

        if (globals.cmgr == 0) {
            t->stop = FALSE;
            t->csn = xCutscene_Create(t->tasset->cutsceneAssetID, t->tasset->uSubtitlesID);
            if (t->csn) {
                xCutscene_LoadStart(t->csn);
                globals.cmgr = t;

                t->oldfov = globals.screen->fov;

#if IN_JUL19
                if (!toParam || toParam[1] != 0.0f) {
                    zCutsceneMgrFinishLoad(t);
                }
#else
                if ((!toParam || toParam[1] != 0.0f) && zGameStateGet() == eGameState_Play) {
                    for (; !t->csn->started;) {
                        iFileAsyncService();
                        xSndMgrUpdate();
                        zCutsceneMgrUpdate(t, globals.sceneCur, sTimeElapsed);

                        sTimeCurrent = iTimeGet();
                        sTimeElapsed = iTimeDiffSec(sTimeLast, sTimeCurrent);
                        sTimeLast = sTimeCurrent;
                    }
                }
#endif
            }
        }
        break;
    case eEventReset:
        zCutsceneMgrReset(t);
        break;
    }
}

#if !IN_JUL19
bool thisShouldAlwaysBeFalseItsJustToFoolTheStupidCompiler;
#endif

#pragma optimization_level 0

void zCutsceneMgrFinishLoad(xBase* to)
{
    zCutsceneMgr* t = (zCutsceneMgr*)to;
#if IN_JUL19
    if (gFrameCount == 0) {
#else
    if (thisShouldAlwaysBeFalseItsJustToFoolTheStupidCompiler) {
#endif
        zCutsceneMgrFinishLoad(to);
    }

    for (;;) {
        iFileAsyncService();
        xSndMgrUpdate();
        iCSLoadStep(t->csn);
        if (t->csn->Ready) {
            zCutsceneMgrPlayStart(t);
#if IN_JUL19
            zEntEvent(to, to, eEventPlay);
            zEntEvent(ZPLAYER, eEventControlOff);
            zEntEvent(ZPLAYER, eEventInvisible);
#endif
            return;
        }

#if !IN_JUL19
        iTRC_CHECK();
#endif
    }
}

void zCutsceneMgrFinishExit(xBase* to)
{
    zCutsceneMgr* t = (zCutsceneMgr*)to;

    while (true) {
        iprintf("FINISH EXIT...\n");

        iFileAsyncService();
        xSndMgrUpdate();
        if (!t->csn->Waiting) {
            if (xCutscene_Destroy(t->csn)) {
                zEntEvent(ZPLAYER, eEventControlOn);
                zEntEvent(ZPLAYER, eEventVisible);

                zCutsceneMgrKillFX(t);
                t->csn = NULL;
                globals.cmgr = NULL;
            }
            return;
        }

        iVSync();
    }
}

#pragma optimization_level 4

static void zCutsceneMgrKillFX(zCutsceneMgr* t)
{
}

static void zCutsceneMgrUpdateFX(zCutsceneMgr* t, F32)
{
}

void zCutsceneMgrUpdate(xBase* to, xScene* sc, F32 dt)
{
    static S32 doCineFX = FALSE;
    zCutsceneMgr* t = (zCutsceneMgr*)to;

    if (zGameIsPaused()) {
        return;
    }

    if (t->sendDoneForDisabledCutscene) {
        zEntEvent(to, to, eEventDone);
        t->sendDoneForDisabledCutscene = false;
        globals.cmgr = NULL;
        return;
    }

    if (t->csn->ShutDownWait) {
        if (xCutscene_Destroy(t->csn)) {
            if (doCineFX)
                zCineFXCutsceneDone(sc, dt, t);
            doCineFX = FALSE;

            zCutsceneMgrKillFX(t);

            t->csn = NULL;
            globals.cmgr = NULL;

            globals.screen->set_fov(t->oldfov);
        }
    } else if (t->csn->Ready) {
        if (!doCineFX)
            doCineFX = zCineFXCutscenePrep(sc, dt, t);
        if (doCineFX) {
            zCineFXCutscene(sc, dt, t);
        }

        zCutsceneMgrUpdateFX(t, dt);

        if (t->stop || !xCutscene_Update(t->csn, dt)) {
            if (doCineFX)
                zCineFXCutsceneDone(sc, dt, t);
            doCineFX = FALSE;

            if (xCutscene_Destroy(t->csn)) {
                zCutsceneMgrKillFX(t);

                t->csn = NULL;
                globals.cmgr = NULL;

                globals.screen->set_fov(t->oldfov);
            }

            if (t->pausedMusic) {
                zMusicUnpause();
            }

            zEntEvent(ZPLAYER, eEventControlOn);
            zEntEvent(ZPLAYER, eEventVisible);

            zEntEvent(to, to, eEventDone);

            iCameraSetNearFarClip(0.0f, 0.0f);
        } else {
#if IN_JUL19
            U32 skipButtons = k_XPAD_A | k_XPAD_C;
            if (t->csn->Time > 0.5f && (globals.pad0->pressed & skipButtons)) {
#else
            U32 skipButtons = 0;
            if (t->csn->Time > 0.0f && (globals.pad0->pressed & skipButtons)) {
#endif
                t->stop = TRUE;
            }
        }
    } else {
        iCSLoadStep(t->csn);
        if (t->csn->Ready) {
            zCutsceneMgrPlayStart(t);
#if IN_JUL19
            zEntEvent(to, to, eEventPlay);
            zEntEvent(ZPLAYER, eEventControlOff);
            zEntEvent(ZPLAYER, eEventInvisible);
#endif

            doCineFX = zCineFXCutscenePrep(sc, dt, t);
        }
    }

    check_hide_entities();
}

void zCutsceneMgr_Started()
{
    xSndMgrCutscenePause(xSndCat_ALL, true, true);

    zEntEvent(globals.cmgr, globals.cmgr, eEventPlay);

    zEntEvent(ZPLAYER, eEventControlOff);

    xColor color = { 0 };
    xScrFxFade(&color, &color, 0.0f, 0);
}

static void check_hide_entities()
{
    bool hide = globals.cmgr != NULL;
    if (hide == ents_hidden) return;

    ents_hidden = hide;

    zScene& scene = *globals.sceneCur;
    zEnt** it = (zEnt**)scene.base;
    zEnt** end = it + scene.num_base;
    if (hide) {
        for (; it != end; it++) {
            zEnt* ent = *it;
            if (!(ent->baseFlags & k_XBASE_IS_VISIBLE_IN_CUTSCENES) && (ent->baseFlags & k_XBASE_IS_ENTITY)) {
                ent->flags |= k_XENT_IS_HIDDEN;
                if (ent->visUpdate)
                    ent->visUpdate(ent);
            }
        }
    } else {
        for (; it != end; it++) {
            zEnt* ent = *it;
            if (ent->baseFlags & k_XBASE_IS_ENTITY) {
                ent->flags &= ~k_XENT_IS_HIDDEN;
                if (ent->visUpdate)
                    ent->visUpdate(ent);
            }
        }
    }
}
