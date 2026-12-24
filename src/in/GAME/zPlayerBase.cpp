#include "xCommon.h"
#include "zPlayerBase.h"

#if !IN_JUL19 && !IN_AUG05
#include "zCutsceneMgr.h"
#endif
#include "zPlayer.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zConfiguration.h"
#include "xModelAsset.h"

static S32 sMemDepthJustHIPStartPlayer = -1;

void zPlayerUpdate(xEnt* ent, xScene* sc, F32 dt)
{
    zPlayer* player = (zPlayer*)ent;

#if IN_JUL19 || IN_AUG05
    if (globals.cmgr) {
        return;
    }
#elif IN_AUG10
    if (globals.cmgr && globals.cmgr->csn->Ready) {
        return;
    }
#else
    if (globals.cmgr && globals.cmgr->csn->Ready) {
        if (player->Get_cutsceneReady())
            return;
        player->Set_cutsceneReady();
    } else {
        player->Clear_cutsceneReady();
    }
#endif

    player->sc = sc;
#if IN_JUL19 || IN_AUG05
    player->TranslateMovement();
#endif
    player->BeginUpdate(dt);
    player->Update(dt);
    player->EndUpdate(dt);
}

void zPlayerRender(zEnt* ent)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    ((zPlayer*)ent)->Render();
#else
    if (!((zPlayer*)ent)->Get_cutsceneReady()) {
        ((zPlayer*)ent)->Render();
    }
#endif
}

void zPlayerReset(zEnt* ent)
{
    ((zPlayer*)ent)->Reset();
}

void zPlayerMove(xEnt* ent, xScene* s, F32 dt, xEntFrame* frame)
{
    ((zPlayer*)ent)->Move(s, dt, frame);
}

void zPlayerLoadHIP(U32 sceneID)
{
    U32 tagPlayer = zConfig_getPlayerTag(sceneID, 0);

    if (tagPlayer == globals.playerTag) {
        if (globals.playerLoaded) {
            return;
        }
    } else if (globals.playerLoaded) {
        zPlayerUnloadHIP();
    }

    zConfig_getPlayerEnumIdx(tagPlayer);

    globals.playerTag = tagPlayer;
    globals.player.checkpoint.jsp_active = NULL;

    sMemDepthJustHIPStartPlayer = xMemPushBase();

    zSceneLoadPackFile(tagPlayer, XST_OPTS_HIP, false);

    globals.playerLoaded = true;
}

void zPlayerUnloadHIP()
{
    ZPLAYER->Exit();

    xSTUnLoadSceneMany(globals.playerTag, 0x1 | 0x4);
    iSndSceneExit();
    xUtil_idtag2string(globals.playerTag);
    xMemPopBase(sMemDepthJustHIPStartPlayer);

    sMemDepthJustHIPStartPlayer = -1;
    ZPLAYER = NULL;
    globals.playerLoaded = false;
}

void zPlayer_StoreCheckPoint(const xVec3& pos, F32 rot, U32 initialCameraID)
{
    globals.player.checkpoint.pos = pos;
    globals.player.checkpoint.rot = rot;
    globals.player.checkpoint.initCamID = initialCameraID;

    if (!globals.player.checkpoint.jsp_active) {
        globals.player.checkpoint.jsp_active =
            (bool*)xMEMALLOC(globals.sceneCur->env->geom->jsp_count * sizeof(bool), 0);
    }

    globals.player.checkpoint.currentEffect = xSndMgrGetEffect();
    ZPLAYER->StoreCheckPoint();
}

void zPlayer_LoadCheckPoint()
{
    xEnt& p = *ZPLAYER;
    xModelInstance& m = *p.model;
    xEntFrame& f = *p.frame;
    zCheckPoint& checkpoint = globals.player.checkpoint;

    f.mat.pos = checkpoint.pos;
    f.rot.angle = checkpoint.rot;
    f.rot.axis = xVec3::m_UnitAxisY;

    xMat3x3Euler(&f.mat, f.rot.angle, 0.0f, 0.0f);

    *((xMat4x3*)m.Mat) = f.mat;

    xMat4x3Copy(&f.oldmat, &f.mat);

    if (globals.player.checkpoint.currentEffect != xSndMgrGetEffect())
        xSndMgrSetEffect(globals.player.checkpoint.currentEffect);

    ZPLAYER->LoadCheckPoint();
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    ZPLAYER->SetCamera();
#else
    ZPLAYER->BoundUpdate(&xEntGetFrame(ZPLAYER)->pos);
#endif
}
