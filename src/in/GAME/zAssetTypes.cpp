#include "xCommon.h"
#include "zAssetTypes.h"

#if !IN_JUL19
#include "iAsync.h"
#endif
#include "iModel.h"
#include "xAnim.h"
#include "xAnimAsset.h"
#include "xCurveAsset.h"
#include "xFX.h"
#include "xGlobals.h"
#include "xHud.h"
#include "xJSP.h"
#include "xLightKit.h"
#include "xMorph.h"
#include "xMovePoint.h"
#include "xNavigationMeshAsset.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xSplineAsset.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSubTitles.h"
#include "zBase.h"
#include "zBehavior.h"
#include "zCutsceneMgr.h"
#include "zDashPlayer.h"
#include "zDashTrack.h"
#include "zElastiGirlPlayer.h"
#include "zEnv.h"
#include "zGlobals.h"
#include "zIncrediBallPlayer.h"
#include "zInteraction.h"
#include "zMain.h"
#include "zMrIncrediblePlayer.h"
#include "zNPC.h"
#include "zNPCCommon.h"
#include "zNPCMgr.h"
#include "zNPCMgrpv.h"
#include "zNPCNavigationMesh.h"
#include "zNPCTypes.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zTurret.h"
#include "zVioletPlayer.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

struct BrainTableEntry
{
    const char* name;
    en_npctyp type;
    U32 id;
};

typedef xAnimTable*(*AnimTableConstructor)(); // GUESSED NAME

struct AnimTableList
{
    const char* name;
    AnimTableConstructor constructor;
    U32 id;
};

static void* Model_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void* Curve_Read(void*, U32, void* indata, U32 insize, U32* outsize);
static void* Navigation_Mesh_Read(void*, U32, void* indata, U32 insize, U32* outsize);
static void* Dash_Track_Read(void*, U32, void* indata, U32 insize, U32* outsize);
static void Model_Unload(void* userdata, U32);
static void* BSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void BSP_Unload(void* userdata, U32);
static void* JSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void JSP_Unload(void* userdata, U32);
static void ATBL_Init();
static void* ATBL_Read(void*, U32 assetid, void* indata, U32, U32* outsize);
static void Anim_Unload(void* userdata, U32);
static void LightKit_Unload(void* userdata, U32);
static xAnimTable* Anim_ATBL_getTable(AnimTableConstructor func);
static void MovePoint_Unload(void* userdata, U32);

static PKRAssetType assetTypeHandlers[] = {
    { 'BSP ', 0, 0, BSP_Read, NULL, NULL, NULL, NULL, BSP_Unload, NULL },
    { 'JSP ', 0, 0, JSP_Read, NULL, NULL, NULL, NULL, JSP_Unload, NULL },
    { 'TXD ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MODL', 0, 0, Model_Read, NULL, NULL, NULL, NULL, Model_Unload, NULL },
    { 'ANIM', 0, 0, NULL, NULL, NULL, NULL, NULL, Anim_Unload, NULL },
    { 'RWTX', 0, 0, RWTX_Read, NULL, NULL, NULL, NULL, TextureRW3_Unload, NULL },
    { 'LKIT', 0, 0, NULL, NULL, NULL, NULL, NULL, LightKit_Unload, NULL },
    { 'CAM ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PLYR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NPC ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ITEM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PKUP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRIG', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SDF ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEX ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TXT ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ENV ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ATBL', 0, 0, ATBL_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MINF', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PICK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PLAT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PEND', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MRKR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MVPT', 0, 0, NULL, NULL, NULL, NULL, NULL, MovePoint_Unload, NULL },
    { 'TIMR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CNTR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PORT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SND ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SNDS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'GRUP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MPHT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SFX ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SNDI', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'HANG', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SIMP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BUTN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SURF', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DSTR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BOUL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MAPR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'GUST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VOLU', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UI  ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UIFT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEXT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'COND', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DPAT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PRJT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LOBM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'FOG ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LITE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSN ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CTOC', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSNM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'EGEN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ALST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'RAW ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LODT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SHDW', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DYNA', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VIL ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VILP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'COLL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PIPT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DSCO', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'JAW ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SHRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'FLY ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRCK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CRV ', 0, 0, Curve_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ZLIN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DUPC', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SLID', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NGMS', 0, 0, Navigation_Mesh_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DTRK', 0, 0, Dash_Track_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ARNA', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CRDT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ATKT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ONEL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SGRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SPLN', 0, 0, x::Spline_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NPCS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SDFX', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UIM ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DEST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SSET', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SCRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PGRS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEXS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSSS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SPLP', 0, 0, zAsset::spline_path::init, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SUBT', 0, 0, xSubTitlesRead, NULL, NULL, NULL, NULL, xSubTitlesUnloaded, NULL },
    { 'GRSM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRWT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'RANM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TPIK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'WIRE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BINK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 0 }
};

BrainTableEntry g_brainTable[] = {
    { "NPC_TYPE_UNKNOWN", NPC_TYPE_UNKNOWN, 0 },
    { "NPC_TYPE_BASIC", NPC_TYPE_BASIC, 0 },
    { "NPC_TYPE_COMMON", NPC_TYPE_COMMON, 0 },
    { "NPC_TYPE_MELEE", NPC_TYPE_MELEE, 0 },
    { "NPC_TYPE_MELEE_BOT", NPC_TYPE_MELEE_BOT, 0 },
    { "NPC_TYPE_MINE", NPC_TYPE_MINE, 0 },
    { "NPC_TYPE_ORACLE", NPC_TYPE_ORACLE, 0 },
    { "NPC_TYPE_TURRET", NPC_TYPE_TURRET, 0 },
    { "NPC_TYPE_SPIN_TURRET", NPC_TYPE_SPIN_TURRET, 0 },
    { "NPC_TYPE_FLY_ROCKET", NPC_TYPE_FLY_ROCKET, 0 },
    { "NPC_TYPE_FLY_SHOOTER", NPC_TYPE_FLY_SHOOTER, 0 },
    { "NPC_TYPE_FLY_LOBBER", NPC_TYPE_FLY_LOBBER, 0 },
    { "NPC_TYPE_SHOOTER", NPC_TYPE_SHOOTER, 0 },
    { "NPC_TYPE_VIOLET_GUN", NPC_TYPE_VIOLET_GUN, 0 },
    { "NPC_TYPE_SECURITY_BIRD", NPC_TYPE_SECURITY_BIRD, 0 },
    { "NPC_TYPE_STREAMER", NPC_TYPE_FIRE_STREAMER, 0 },
    { "NPC_TYPE_WATER_STREAMER", NPC_TYPE_WATER_STREAMER, 0 },
    { "NPC_TYPE_CAR", NPC_TYPE_CAR, 0 },
    { "NPC_TYPE_FRIENDLY", NPC_TYPE_FRIENDLY, 0 },
    { "NPC_TYPE_TANK", NPC_TYPE_TANK, 0 },
    { "NPC_TYPE_MELEE_SHIELDED", NPC_TYPE_MELEE_SHIELDED, 0 },
    { "NPC_TYPE_LOBBER", NPC_TYPE_LOBBER, 0 },
    { "NPC_TYPE_VELOCIPOD", NPC_TYPE_VELOCIPOD, 0 },
    { "NPC_TYPE_VELOCIPOD_DASH", NPC_TYPE_VELOCIPOD_DASH, 0 },
    { "NPC_TYPE_VIPER", NPC_TYPE_VIPER, 0 },
    { "NPC_TYPE_MISSLE", NPC_TYPE_MISSILE, 0 },
    { "NPC_TYPE_HELIBOT", NPC_TYPE_HELIBOT, 0 },
    { "NPC_TYPE_BOT_LOB_WATER", NPC_TYPE_BOT_LOB_WATER, 0 },
    { "NPC_TYPE_BOT_LEAP", NPC_TYPE_BOT_LEAP, 0 },
    { "NPC_TYPE_BOSS_OMNIDROID", NPC_TYPE_BOSS_OMNIDROID, 0 },
    { "NPC_TYPE_BOSS_OMNIDROID10", NPC_TYPE_BOSS_OMNIDROID10, 0 },
    { "NPC_TYPE_BOSS_BOMB_CHOPPER", NPC_TYPE_BOSS_BOMB_CHOPPER, 0 },
    { "NPC_TYPE_MONOPOD", NPC_TYPE_MONOPOD, 0 },
    { "NPC_TYPE_INCREDIBALL", NPC_TYPE_INCREDIBALL, 0 },
#if IN_JUL19
    { "NPC_TYPE_ELASTIGIRL", NPC_TYPE_ELASTIGIRL, 0 },
#endif
    { "NPC_TYPE_FROZONE", NPC_TYPE_FROZONE, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_DISGUISED", PLAYER_TYPE_MR_INCREDIBLE_DISGUISED, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE", PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_YOUNG", PLAYER_TYPE_MR_INCREDIBLE_YOUNG, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED", PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT", PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT, 0 },
    { "PLAYER_TYPE_ELASTI_GIRL_YOUNG", PLAYER_TYPE_ELASTI_GIRL_YOUNG, 0 },
    { "PLAYER_TYPE_ELASTI_GIRL_OLD", PLAYER_TYPE_ELASTI_GIRL_OLD, 0 },
    { "PLAYER_TYPE_DASH_REGULAR", PLAYER_TYPE_DASH_REGULAR, 0 },
    { "PLAYER_TYPE_DASH_COSTUMED", PLAYER_TYPE_DASH_COSTUMED, 0 },
    { "PLAYER_TYPE_INCREDI_BALL", PLAYER_TYPE_INCREDI_BALL, 0 },
    { "PLAYER_TYPE_VIOLET", PLAYER_TYPE_VIOLET, 0 }
};

en_npctyp GetBrainID(U32 brainNameHash, U32 assetid)
{
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++)
            g_brainTable[i].id = xStrHash(g_brainTable[i].name);
    }

    for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++) {
        if (brainNameHash == g_brainTable[i].id) {
            return g_brainTable[i].type;
        }
    }

    return NPC_TYPE_COMMON;
}

DECOMP_FORCEACTIVE("<unknown>")

void zAssetStartup()
{
    xSTStartup(assetTypeHandlers);
    ATBL_Init();
}
void zAssetShutdown()
{
    xSTShutdown();
}

static void* Model_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    if (!indata) {
        return NULL;
    }

    RpAtomic* model = iModelFileNew(indata, insize);
    *outsize = sizeof(RpAtomic);

#if !IN_JUL19
    iAsyncLockRW();
#endif
    RpClump* pClump = RpAtomicGetClump(model);
    RwFrame* pRootFrame = RpClumpGetFrame(pClump);
    RwFrameSetIdentity(pRootFrame);
#if !IN_JUL19
    iAsyncUnlockRW();
#endif

    return model;
}

static void* Curve_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xCurveAsset* curve_asset = (xCurveAsset*)indata;
    *outsize = insize;
    curve_asset->points = (F32*)(curve_asset + 1);
    return curve_asset;
}

void* x::Spline_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    NURBS* nurbs = (NURBS*)indata;
    *outsize = insize;
    nurbs->control = (xVec3*)(nurbs + 1);
    nurbs->knot = (F32*)(nurbs->control + nurbs->n + 1);
    return nurbs;
}

template <int align>
inline void advance_to_type_size(void*& packed_mem_addr)
{
    packed_mem_addr = (void*)(((U32)packed_mem_addr + align - 1) & ~(align - 1));
}

template <class T, int align>
inline T* get_next_packed_mem(void*& packed_mem_addr, S32 array_len)
{
    if (array_len == 0) {
        return NULL;
    }

    advance_to_type_size<align>(packed_mem_addr);
    T* ret = (T*)packed_mem_addr;
    packed_mem_addr = ret + array_len;
    return ret;
}

static void* Navigation_Mesh_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xAsset::navigation_mesh* mesh_asset = get_next_packed_mem<xAsset::navigation_mesh, 4>(indata, 1);

    mesh_asset->sub_meshes = get_next_packed_mem<xAsset::navigation_mesh::sub_mesh, 4>(indata,
                                                                                       mesh_asset->num_sub_meshes);

    for (S32 m = 0; m < mesh_asset->num_sub_meshes; m++) {
        xAsset::navigation_mesh::sub_mesh* sub_mesh = &mesh_asset->sub_meshes[m];
        S32 portal_lookup_size = (xsqr(sub_mesh->num_triangles) + 3) >> 2;
        sub_mesh->portal_lookup = get_next_packed_mem<U8, 1>(indata, portal_lookup_size);
        sub_mesh->portal = get_next_packed_mem<U8, 1>(indata, sub_mesh->num_triangles * 3);
        sub_mesh->edge_shift = get_next_packed_mem<F32, 4>(indata, sub_mesh->num_triangles * 3);
        sub_mesh->exits = get_next_packed_mem<xAsset::navigation_mesh::sub_mesh::exit, 4>(indata,
                                                                                          sub_mesh->num_exits);
        sub_mesh->vertices = get_next_packed_mem<xVec3, 4>(indata, sub_mesh->num_vertices);
        sub_mesh->triangles = get_next_packed_mem<xAsset::navigation_mesh::sub_mesh::triangle, 4>(
            indata, sub_mesh->num_triangles);
        sub_mesh->objects = get_next_packed_mem<U32, 4>(indata, sub_mesh->num_objects);
        sub_mesh->level_two_route_exits = get_next_packed_mem<U8, 1>(indata, mesh_asset->num_sub_meshes);
    }

    zNPC::navigation_mesh* mesh = new (xMEMALLOC(sizeof(zNPC::navigation_mesh), 0)) zNPC::navigation_mesh(mesh_asset);
    *outsize += sizeof(zNPC::navigation_mesh);
    return mesh;
}

static void* Dash_Track_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    zDash::track_asset* asset = (zDash::track_asset*)indata;
    *outsize = insize;

    asset->vertex = (xVec3*)(asset + 1);
    asset->vertex = (xVec3*)(((U32)asset->vertex + 3) & ~3);
    asset->triangle_list = (zDash::track_asset::triangle*)(asset->vertex + asset->num_vertices);
    asset->triangle_list = (zDash::track_asset::triangle*)(((U32)asset->triangle_list + 3) & ~3);
    asset->portal = (U16*)(asset->triangle_list + asset->num_triangles);
    asset->portal = (U16*)(((U32)asset->portal + 3) & ~3);

    zDash::track* new_track = new (xMEMALLOC(sizeof(zDash::track), 0)) zDash::track(asset);
    xBaseInit(new_track, asset);
    *outsize += sizeof(zDash::track);
    zDash::track_system::add_track(new_track);
    return asset;
}

void* zAsset::spline_path::init(void*, U32, void* indata, U32 insize, U32* outsize)
{
    *outsize = insize;
    spline_path* path = (spline_path*)indata;
    path->spline = (x::NURBS*)xSTFindAsset(path->spline_id);
    path->used = 0;

    U32* forward_ids = (U32*)(path + 1);
    U32* backward_ids = forward_ids + path->forwards_count;
    path->forward_paths = (spline_path**)(path + 1);
    path->backward_paths = path->forward_paths + path->forwards_count;

    for (S32 i = 0; i < path->forwards_count; i++) {
        path->forward_paths[i] = (spline_path*)xSTFindAsset(forward_ids[i]);
    }

    for (S32 i = 0; i < path->backwards_count; i++) {
        path->backward_paths[i] = (spline_path*)xSTFindAsset(backward_ids[i]);
    }

    return path;
}

static void Model_Unload(void* userdata, U32)
{
    if (userdata)
        iModelUnload((RpAtomic*)userdata);
}

static void* BSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    printf("BSP_Read BEGIN\n");

    RwStream* stream;
    RwMemory rwmem = { 0 };

    rwmem.start = (RwUInt8*)indata;
    rwmem.length = insize;

    stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &rwmem);
    if (!stream) {
        printf("BSP_Read RwStreamOpen failed\n");
    }

    if (!RwStreamFindChunk(stream, rwID_WORLD, NULL, NULL)) {
        printf("BSP_Read RwStreamFindChunk failed\n");
        RwChunkHeaderInfo chunkHeaderInfo;
        RwStreamReadChunkHeaderInfo(stream, &chunkHeaderInfo);
        *outsize = 0;
        return NULL;
    }

    RpWorld* bsp = RpWorldStreamRead(stream);
    if (!bsp) {
        printf("BSP_Read RpWorldStreamRead failed\n");
    }

    RwStreamClose(stream, NULL);
    *outsize = sizeof(RpWorld*);

    printf("BSP_Read END %d\n", *outsize);
    return bsp;
}

static void BSP_Unload(void* userdata, U32)
{
    xEnvFree(globals.sceneCur->env);
}

static xJSPHeader sDummyEmptyJSP;
static xJSPHeader* sTempJSP;

static void* JSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    xJSPHeader* retjsp = &sDummyEmptyJSP;
    *outsize = sizeof(xJSPHeader);

    xJSP_MultiStreamRead(indata, insize, &sTempJSP, assetid);
    if (sTempJSP->jspNodeList) {
        retjsp = sTempJSP;
        sTempJSP = NULL;
        *outsize = sizeof(xJSPHeader*);
    }

    return retjsp;
}

static void JSP_Unload(void* userdata, U32)
{
    if (userdata != &sDummyEmptyJSP)
        xJSP_Destroy((xJSPHeader*)userdata);
}

static RwTexture* TexCB(RwTexture* texture, void* data)
{
    RwTexture** texFound = (RwTexture**)data;
    if (!*texFound) {
        *texFound = texture;
    }
    return texture;
}

void* RWTX_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    RwTexDictionary* txd;
    RwMemory rwmem;
    RwStream* stream;
    RwTexture* tex = NULL;

#if !IN_JUL19
    iAsyncLockRWSentry rw_sentry;
#endif

    if (insize) {
        rwmem.start = (RwUInt8*)indata;
        rwmem.length = insize;
        stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &rwmem);
        if (!stream) {
            goto failed;
        }

        if (!RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
            RwError error;
            RwErrorGet(&error);
            RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL);
            RwStreamClose(stream, NULL);
            goto failed;
        }

        txd = RwTexDictionaryStreamRead(stream);
        RwStreamClose(stream, NULL);
        if (!txd) {
            goto failed;
        }

        RwTexDictionaryForAllTextures(txd, TexCB, &tex);
        if (!tex) {
            RwTexDictionaryDestroy(txd);
            goto failed;
        }

        RwTexDictionaryRemoveTexture(tex);
        RwTexDictionaryDestroy(txd);
        RwTextureAddRef(tex);
        RwTextureSetFilterMode(tex, rwFILTERLINEARMIPLINEAR);
        *outsize = sizeof(RwTexture);
        return tex;
    }
failed:
    *outsize = insize;
    return NULL;
}

void TextureRW3_Unload(void* userdata, U32)
{
    RwTexture* tex = (RwTexture*)userdata;
    if (tex) {
        tex->refCount = 1;
        RwTextureDestroy(tex);
    }
}

AnimTableList animTable[] = {
    { "zTurret_AnimTable", zTurret::create_anim_table, 0 },
    { "zLaunch_AnimTable", zLaunch_CreateAnimTable, 0 }
};

static AnimTableConstructor tableFuncList[] = { NULL };

static void ATBL_Init()
{
    for (S32 i = 0; i < (S32)ARRAY_LENGTH(animTable); i++) {
        animTable[i].id = xStrHash(animTable[i].name);
    }
}

static U32 dummyEffectCB(U32, xAnimActiveEffect*, xAnimSingle*, void*)
{
    return 0;
}
static U32 soundEffectCB(U32 cbenum, xAnimActiveEffect* acteffect, xAnimSingle*, void* object)
{
    U32 sndhandle = 0;
    xEnt* ent_tmp = NULL;

    if (cbenum == AnimEffectCB_Start) {
        if (xrand_RandomChoice(100) < acteffect->Effect->Probability) {
            zAnimFxSoundGroup* snd = (zAnimFxSoundGroup*)(acteffect->Effect + 1);
            ent_tmp = (xEnt*)object;
            if (ent_tmp && ent_tmp->baseType == eBaseTypeNPC) {
                zNPC::base* npc = (zNPC::base*)ent_tmp;
                sndhandle = npc->play_sound(snd);
            } else {
                xEnt* EntObject = (xEnt*)object;
                sndhandle = xSndMgrPlay(xSndMgrGetSoundGroup(snd->ID), 0, NULL, NULL, EntObject);
            }
        }
    }
    if (cbenum == AnimEffectCB_End) {
        xSndMgrStop(acteffect->SndHandle);
    }

    return sndhandle;
}

static xAnimEffectCallback effectFuncList[] = { dummyEffectCB, soundEffectCB, soundEffectCB };

static void* FindAssetCB(U32 ID, char*)
{
    U32 size;
    return xSTFindAsset(ID, &size);
}
static void* ATBL_Read(void*, U32 assetid, void* indata, U32, U32* outsize)
{
    U32 i, j, debugNum = 0;
    U32 tmpsize;
    xAnimTable* table;
    xAnimState* astate;

    U8* zaBytes = (U8*)indata;
    xAnimAssetTable* zaTbl = (xAnimAssetTable*)indata;
    void** zaRaw = (void**)(zaTbl + 1);
    xAnimAssetFile* zaFile = (xAnimAssetFile*)(zaRaw + zaTbl->NumRaw);
    xAnimAssetState* zaState = (xAnimAssetState*)(zaFile + zaTbl->NumFiles);

    for (i = 0; i < zaTbl->NumRaw; i++) {
        zaRaw[i] = xSTFindAsset((U32)zaRaw[i], &tmpsize);
    }

    for (i = 0; i < zaTbl->NumRaw; i++) {
        if (!zaRaw[i]) {
            for (j = 0; j < zaTbl->NumRaw; j++) {
                if (zaRaw[j]) {
                    zaRaw[i] = zaRaw[j];
                    break;
                }
            }
        }
    }

    for (i = 0; i < zaTbl->NumRaw; i++) {
        if (*(U32*)zaRaw[i] == IDTAG('Q','S','P','M')) {
            xMorphSeqSetup(zaRaw[i], FindAssetCB);
        }
    }

    for (i = 0; i < zaTbl->NumFiles; i++) {
        zaFile[i].RawData = (void**)(zaBytes + (U32)zaFile[i].RawData);
        S32 k;
        S32 num_raw_data = zaFile[i].NumAnims[0] * zaFile[i].NumAnims[1];
        for (k = 0; k < num_raw_data; k++) {
            zaFile[i].RawData[k] = zaRaw[(U32)zaFile[i].RawData[k]];
        }
    }

    xAnimFile** fList = (xAnimFile**)zaFile;
    for (i = 0; i < zaTbl->NumFiles; i++) {
        const char* animation_name = "";

        fList[i] = xAnimFileNewBilinear(zaFile[i].RawData, animation_name, 0,
                                        zaFile[i].FileFlags, NULL, zaFile[i].NumAnims[0], zaFile[i].NumAnims[1]);
        if (zaFile[i].TimeOffset >= 0.0f) {
            xAnimFileSetTime(fList[i], zaFile[i].Duration, zaFile[i].TimeOffset);
        }
    }

    AnimTableConstructor constructor = NULL;
    if (zaTbl->ConstructFunc < ARRAY_LENGTH(tableFuncList)) {
        constructor = tableFuncList[zaTbl->ConstructFunc];
    } else {
        for (S32 i = 0; i < (S32)ARRAY_LENGTH(animTable); i++) {
            if (zaTbl->ConstructFunc == animTable[i].id) {
                constructor = animTable[i].constructor;
                break;
            }
        }
    }

    gxAnimUseGrowAlloc = 1;
    if (!constructor) {
        S32 brain_id = GetBrainID(zaTbl->ConstructFunc, assetid);

        static zPlayer* player = NULL;

        switch (brain_id) {
        case PLAYER_TYPE_MR_INCREDIBLE_YOUNG:
        case PLAYER_TYPE_MR_INCREDIBLE_DISGUISED:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
            ZPLAYER = new (eMemStaticType_0, 0) zMrIncrediblePlayer;
            table = ZPLAYER->CreateAnimTable();
            ZPLAYER->brain_id = brain_id;
            break;
        case PLAYER_TYPE_ELASTI_GIRL_YOUNG:
        case PLAYER_TYPE_ELASTI_GIRL_OLD:
            ZPLAYER = new (eMemStaticType_0, 0) zElastiGirlPlayer;
            table = ZPLAYER->CreateAnimTable();
            ZPLAYER->brain_id = brain_id;
            break;
        case PLAYER_TYPE_DASH_REGULAR:
        case PLAYER_TYPE_DASH_COSTUMED:
            ZPLAYER = new (eMemStaticType_0, 0) zDash::dash;
            table = create_anim_table((zDash::player*)ZPLAYER, eBaseTypePlayer);
            ZPLAYER->brain_id = brain_id;
            break;
        case PLAYER_TYPE_INCREDI_BALL:
            if (!ZPLAYER) {
                ZPLAYER = new (eMemStaticType_0, 0) zIncrediBall::incrediball;
            }
            table = create_anim_table((zIncrediBall::player*)ZPLAYER, eBaseTypePlayer);
            ZPLAYER->brain_id = brain_id;
            break;
        case PLAYER_TYPE_VIOLET:
            ZPLAYER = new (eMemStaticType_0, 0) zVioletPlayer;
            table = ZPLAYER->CreateAnimTable();
            ZPLAYER->brain_id = brain_id;
            break;
        default:
        {
            zNPCMgr* npcmgr = zNPCMgrSelf();
            npcmgr->FirstAllocMode(TRUE);
            zNPC::common* npc = (zNPC::common*)npcmgr->EarlyNPCInst(brain_id);
            npcmgr->FirstAllocMode(FALSE);
            if (npc) {
                table = create_anim_table(npc, eBaseTypeNPC);
            } else {
                return NULL;
            }
        }
        }
    } else {
        table = Anim_ATBL_getTable(constructor);
    }

    for (i = 0; i < zaTbl->NumStates; i++) {
        astate = xAnimTableAddFileID(table, fList[zaState[i].FileIndex], zaState[i].StateID, zaState[i].SubStateID,
                                     zaState[i].SubStateCount);
        if (!astate) {
            xAnimTransition* atran;
            char* tmpstr = (char*)xMEMALLOC(8, 0);
            sprintf(tmpstr, "Debug%02d", debugNum++);
            astate = xAnimTableNewState(table, tmpstr, AnimState_EndTransition, 0x80000000, 1.0f, NULL, NULL, 0.0f, NULL,
                                        NULL, xAnimDefaultBeforeEnter);
            atran = xAnimTableNewTransition(table, tmpstr, NULL, NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.2f);
            atran->Dest = table->StateList;
            xAnimTableAddFileID(table, fList[zaState[i].FileIndex], astate->ID, 0, 0);
        }

        astate->Speed = zaState[i].Speed;
    }

    xAnimFile* foundFile = NULL;
    astate = table->StateList;
    while (astate) {
        if (!foundFile && astate->Data)
            foundFile = astate->Data;
        astate = astate->Next;
    }

    astate = table->StateList;
    while (astate) {
        if (!astate->Data) {
            astate->Data = foundFile;
            astate->UserFlags |= 0x40000000;
        }
        astate = astate->Next;
    }

    astate = table->StateList;
    while (astate) {
        if (astate->MultiFile) {
            xAnimState* endState = NULL;
            xAnimFile* endPose = NULL;
            if (astate->Default) {
                endState = astate->Default->T->Dest;
            }
            for (U32 i = 0; i < astate->MultiFile->Count; i++) {
                endPose = NULL;
                xAnimFile* file = astate->MultiFile->Files[i].File;
                if (endState) {
                    if (endState->MultiFile) {
                        for (U32 j = 0; j < endState->MultiFile->Count; j++) {
                            if (astate->MultiFile->Files[i].ID == endState->MultiFile->Files[j].ID) {
                                endPose = endState->MultiFile->Files[j].File;
                                break;
                            }
                        }
                    } else {
                        endPose = endState->Data;
                    }
                }
                if (file->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
                    xAnimCalcPhysicsData(file, endPose);
                }
            }
        } else if (astate->Data->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
            xAnimFile* endPose = NULL;
            if (astate->Default) {
                endPose = astate->Default->T->Dest->Data;
            }
            xAnimCalcPhysicsData(astate->Data, endPose);
        }

        astate = astate->Next;
    }

    for (i = 0; i < zaTbl->NumStates; i++) {
        if (!zaState[i].EffectCount)
            continue;
        xAnimState* state = xAnimTableGetStateID(table, zaState[i].StateID);
        xAnimAssetEffect* zaEffect = (xAnimAssetEffect*)(zaBytes + zaState[i].EffectOffset);

        if (state)
            for (j = 0; j < zaState[i].EffectCount; j++) {
                xAnimEffect* effect = xAnimStateNewEffect(state, zaEffect->Flags, zaEffect->Probability,
                                                          zaEffect->StartTime, zaEffect->EndTime,
                                                          effectFuncList[zaEffect->EffectType],
                                                          zaEffect->UserDataSize);
                memcpy(effect + 1, zaEffect + 1, zaEffect->UserDataSize);
                zaEffect = (xAnimAssetEffect*)((U8*)zaEffect + zaEffect->UserDataSize + sizeof(xAnimAssetEffect));
            }
    }

    gxAnimUseGrowAlloc = 0;
    *outsize = sizeof(xAnimTable);
    return table;
}

static void Anim_Unload(void* userdata, U32)
{
}

static void LightKit_Unload(void* userdata, U32)
{
    xLightKit* lkit = (xLightKit*)userdata;
    xLightKit_Destroy(lkit);
}

static xAnimTable* Anim_ATBL_getTable(AnimTableConstructor func)
{
    xAnimTable* table = NULL;
    table = func();
    return table;
}

static void MovePoint_Unload(void* userdata, U32)
{
    xMovePointSplineDestroy((xMovePoint*)userdata);
}
