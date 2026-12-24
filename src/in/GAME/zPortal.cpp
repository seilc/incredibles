#include "xCommon.h"
#include "zPortal.h"

#include "zEvent.h"
#if IN_JUL19
#include "zGame.h"
#endif
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zUIIncredibles.h"

void zPortalInit(void* portal, void* passet)
{
    zPortalInit((zPortal*)portal, (xPortalAsset*)passet);
}

void zPortalInit(zPortal* portal, xPortalAsset* passet)
{
    xBaseInit(portal, passet);

    portal->passet = passet;
    portal->eventFunc = zPortalEventCB;

    if (portal->linkCount)
        portal->link = (xLinkAsset*)(portal->passet + 1);
}

void zPortalReset(zPortal* ent)
{
    xBaseReset(ent, ent->passet);
}

void zPortalSave(zPortal* ent, xSerial* s)
{
    xBaseSave(ent, s);
}

void zPortalLoad(zPortal* ent, xSerial* s)
{
    xBaseLoad(ent, s);
}

void zPortalEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
#if IN_JUL19
    case eEventLevelEnd:
        zUIIncrediblesSetPauseType(PAUSE_NORMAL);
        zGamePause();
        break;
#endif
    case eEventReset:
        zPortalReset((zPortal*)to);
        break;
    case eEventTeleportPlayer:
#if IN_AUG05
        if ((!ZPLAYER->IsDead() && globals.demoType != zDT_PUBLICITY) ||
            ((zPortal*)to)->passet->sceneID == globals.sceneCur->sceneID) {
            zSceneSwitch((zPortal*)to, 0);
        }
#elif IN_AUG10
        // BUG: always true, a demo type can't be both
        if (!ZPLAYER->IsDead() &&
            (globals.demoType != zDT_PUBLICITY || globals.demoType != zDT_E3 ||
             ((zPortal*)to)->passet->sceneID == globals.sceneCur->sceneID)) {
            zSceneSwitch((zPortal*)to, 0);
        }
#elif IN_JUL19
        if (!ZPLAYER->IsDead()) {
            zSceneSwitch((zPortal*)to, 0);
        }
#else
        if (!ZPLAYER->IsDead() &&
            ((globals.demoType != zDT_PUBLICITY && globals.demoType != zDT_E3) ||
             ((zPortal*)to)->passet->sceneID == globals.sceneCur->sceneID)) {
            zSceneSwitch((zPortal*)to, toParam[0] != 0.0f);
        }
#endif

        break;
    }
    return;
}
