#include "xCommon.h"
#include "xEvent.h"

#include "xEnt.h"
#include "xstransvc.h"
#include "xString.h"
#include "zEvent.h"
#include "zScene.h"

char zEventLogBuf[MAX_EVENT_LOG_LINES][256];
S32 zEventLogBufInit;

void zEntEvent(char* to, U32 toEvent)
{
    U32 id = xStrHash(to);
    xBase* sendTo = zSceneFindObject(id);
    if (sendTo)
        zEntEvent(sendTo, toEvent);
}

void zEntEvent(U32 toID, U32 toEvent)
{
    xBase* sendTo = zSceneFindObject(toID);
    if (sendTo)
        zEntEvent(sendTo, toEvent);
}

// UNUSED (code from Rat GC, RotU GC, BFBB GC)
void zEntEvent(U32 toID, U32 toEvent, F32 toParam0, F32 toParam1, F32 toParam2, F32 toParam3)
{
    xBase* sendTo;
    F32 toParam[4];
    toParam[0] = toParam0;
    toParam[1] = toParam1;
    toParam[2] = toParam2;
    toParam[3] = toParam3;

    sendTo = zSceneFindObject(toID);
    if (sendTo)
        zEntEvent(sendTo, toEvent, toParam);
}

void zEntEvent(xBase* from, U32 fromEvent, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID, ForceEvent forceEvent)
{
    if (toEvent == eEventDisable)
        xBaseDisable(to);
    else if (toEvent == eEventEnable)
        xBaseEnable(to);

    if (to->eventFunc) {
        if (xBaseIsEnabled(to) || forceEvent == FE_YES) {
            to->eventFunc(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);

            if (to->baseFlags & k_XBASE_IS_ENTITY) {
                if (toEvent == eEventCollisionOn || toEvent == eEventCollision_Visible_On) {
                    ((xEnt*)to)->collisionEventReceived = 1;
                }
                else if (toEvent == eEventCollisionOff || toEvent == eEventCollision_Visible_Off) {
                    ((xEnt*)to)->collisionEventReceived = 2;
                }
            }
        }
    }

    if (xBaseIsEnabled(to)) {
        if (to->linkCount > 0) {
            xLinkAsset* idx = to->link;

            for (S32 i = 0; i < to->linkCount; i++, idx++) {
                if (toEvent == idx->srcEvent) {
                    if (idx->chkAssetID) {
                        if (!from)
                            continue;
                        if (idx->chkAssetID != from->id)
                            continue;
                    }

                    xBase* sendTo = zSceneFindObject(idx->dstAssetID);

                    if (sendTo) {
                        xBase* b = NULL;
                        if (idx->paramWidgetAssetID) {
                            b = zSceneFindObject(idx->paramWidgetAssetID);
                            if (!b)
                                b = (xBase*)xSTFindAsset(idx->paramWidgetAssetID);
                        }
                        zEntEvent(to, toEvent, sendTo, idx->dstEvent, idx->param, b, idx->paramWidgetAssetID);
                    }
                }
            }
        }
    }
}
