#include "xCommon.h"
#include "xSoundFX.h"

#include "xGlobals.h"
#include "zMain.h"
#include "xSndMgr.h"
#include "zEvent.h"
#include "xRand.h"
#include "zScene.h"

static void xSoundFXPlay(xSoundFX* sfx);
static void xSoundFXStop(xSoundFX* sfx);
static void xSoundFXUpdate(xSoundFX* pSoundFX);

static xSoundFX* s_managedEnvSoundFX[1] = { NULL };

void xSoundFXEnvironmentalStreamSceneExit()
{
    memset(s_managedEnvSoundFX, 0, sizeof(s_managedEnvSoundFX));
}

#if IN_JUL19
void xSoundFXUpdateEnvironmentalStreamSounds(xSoundFX* pSoundFXList, U32 numSounds)
{
    static xSoundFX* bestSoundFX[1];
    static F32 bestDist2[1];
    U32 i;

    for (i = 0; i < numSounds; i++) {
        xSoundFXUpdate(&pSoundFXList[i]);
    }

    memset(bestSoundFX, 0, sizeof(bestSoundFX));

    for (i = 0; i < numSounds; i++) {
        xSoundFX* sfx = &pSoundFXList[i]; // FAKEMATCH: fake temp

        if (xSndMgrIsEnvironmentalStream(sfx->asset->soundAsset) &&
            xSoundFXIsSoundFXPlaying(sfx->asset)) {
            xVec3 playPos;
            xSndMgrProcessSoundPosition(&sfx->asset->pos, &playPos);

            xVec3 delta = gSnd.pos - playPos;
            F32 dist2 = xVec3Length2(&delta); // FAKEMATCH: fake temp

            if (dist2 > sfx->cachedOuterDistSquared) continue;

            for (S32 j = 0; j < 1; j++) {
                if (!bestSoundFX[j]) {
                    bestSoundFX[j] = sfx;
                    bestDist2[j] = dist2;
                    goto next;
                }

                if (xSndMgrGetPriority(bestSoundFX[j]->asset->soundAsset, false, false) <
                    xSndMgrGetPriority(sfx->asset->soundAsset, false, false)) {
                    bestSoundFX[j] = sfx;
                    bestDist2[j] = dist2;
                    goto next;
                }
            }

            for (S32 j = 0; j < 1; j++) {
                if (xSndMgrGetPriority(bestSoundFX[j]->asset->soundAsset, false, false) ==
                        xSndMgrGetPriority(sfx->asset->soundAsset, false, false) &&
                    bestDist2[j] > dist2) {
                    bestSoundFX[j] = sfx;
                    bestDist2[j] = dist2;
                    break;
                }
            }
        }
    next:;
    }

    for (S32 j = 0; j < 1; j++) {
        bool found = false;

        for (i = 0; i < 1; i++) {
            if (s_managedEnvSoundFX[j] == bestSoundFX[i]) {
                bestSoundFX[i] = NULL;
                found = true;
                break;
            }
        }

        if (!found && s_managedEnvSoundFX[j]) {
            xSoundFXStop(s_managedEnvSoundFX[j]);
            s_managedEnvSoundFX[j] = NULL;
        }
    }

    for (S32 j = 0; j < 1; j++) {
        if (bestSoundFX[j]) {
            for (i = 0; i < 1; i++) {
                if (!s_managedEnvSoundFX[i]) {
                    s_managedEnvSoundFX[i] = bestSoundFX[j];
                    break;
                }
            }

            xSoundFXPlay(bestSoundFX[j]);
        }
    }
}
#endif

static bool xSoundFXWillSendDone(xSoundFX* sfx)
{
    if (sfx->linkCount > 0) {
        xLinkAsset* l = sfx->link;

        for (S32 i = 0; i < sfx->linkCount; i++, l++) {
            if (l->srcEvent == eEventDone)
                return true;
        }
    }
    return false;
}

void xSoundFXInit(void* t, void* asset)
{
    xSoundFXInit((xSoundFX*)t, (xSoundFXAsset*)asset);
}

void xSoundFXInit(xSoundFX* t, xSoundFXAsset* asset)
{
    xBaseInit(t, asset);

    t->eventFunc = xSoundFXEventCB;
    t->asset = asset;

    if (!xSoundFXIsHandleSet(asset)) {
        t->asset->soundAsset = xSndMgrGetSoundGroup(t->asset->soundAssetID);

        if (asset->soundAsset != ISND_INVALID_SND_GROUP_HANDLE)
            xSoundFXSetHandleSet(asset, true);
    }
    if (t->linkCount)
        t->link = (xLinkAsset*)(t->asset + 1);
    else
        t->link = NULL;

    if (xSoundFXWillSendDone(t))
        xSoundFXSetSendsDone(asset, true);

    t->sndHandle = ISNDHANDLE_INVALID;

    xSoundFXSetSoundFXPlaying(t->asset, false);

#if IN_JUL19
    t->cachedOuterDistSquared = xSndMgrGetOuterRadius(t->asset->soundAsset);
    t->cachedOuterDistSquared *= t->cachedOuterDistSquared;
#endif
}

void xSoundFXReset(xSoundFX* sfx)
{
    xBaseReset(sfx, sfx->asset);
}

static void xSoundFXUpdate(xSoundFX* pSoundFX)
{
    if (xSoundFXSendsDone(pSoundFX->asset) && pSoundFX->sndHandle != ISNDHANDLE_INVALID &&
        !xSndMgrIsPlaying(pSoundFX->sndHandle)) {
        pSoundFX->sndHandle = ISNDHANDLE_INVALID;
        xSoundFXSetSoundFXPlaying(pSoundFX->asset, false);
        zEntEvent(pSoundFX, pSoundFX, eEventDone);
    }
}

void xSoundFXEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    xSoundFX* t = (xSoundFX*)to;

    switch (toEvent) {
    case eEventReset:
        xSoundFXReset(t);
        break;
    case eEventPlay:
        xSoundFXSetSoundFXPlaying(t->asset, true);

        if (!xSndMgrIsEnvironmentalStream(t->asset->soundAsset)) {
            xSoundFXPlay(t);
        }

        break;
    case eEventPlayMaybe:
        if (xrand_RandomChoice(100) >= toParam[0]) {
            xSoundFXSetSoundFXPlaying(t->asset, true);

            if (!xSndMgrIsEnvironmentalStream(t->asset->soundAsset)) {
                xSoundFXPlay(t);
            }
        }

        break;
    case eEventStop:
        if (t->sndHandle != ISNDHANDLE_INVALID) {
            xSoundFXSetSoundFXPlaying(t->asset, false);

            if (!xSndMgrIsEnvironmentalStream(t->asset->soundAsset)) {
                xSoundFXStop(t);
            }
        }

        break;
    case eEventPause:
        while (true) {
        }

        break;
    }
    return;
}

static void xSoundFXPlay(xSoundFX* sfx)
{
    if (sfx->sndHandle != ISNDHANDLE_INVALID) {
        xSndMgrStop(sfx->sndHandle);
    }

    if (xSoundFXIsAttached(sfx->asset)) {
        xEnt* attachEnt = (xEnt*)zSceneFindObject(sfx->asset->attachID);

        if (attachEnt) {
            sfx->sndHandle = xSndMgrPlay(sfx->asset->soundAsset, xSnd_FOLLOW, xEntGetPos(attachEnt), NULL, attachEnt);
        }
    } else {
        sfx->sndHandle = xSndMgrPlay(sfx->asset->soundAsset, 0, &sfx->asset->pos);
    }
}

static void xSoundFXStop(xSoundFX* sfx)
{
    xSndMgrStop(sfx->sndHandle);
}

xSoundFX* xSoundFXGet(U32 soundfxID)
{
    zScene* s = xglobals->sceneCur;
    S32 count = s->baseCount[eBaseTypeSoundFX];
    xSoundFX* sfx = NULL;

    for (S32 i = 0; i < count; i++) {
        sfx = &((xSoundFX*)s->baseList[eBaseTypeSoundFX])[i];

        if (sfx->id == soundfxID)
            break;
    }

    return sfx;
}
