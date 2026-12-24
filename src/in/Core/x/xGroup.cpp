#include "xCommon.h"
#include "xGroup.h"

#include "xEnt.h"
#include "zEvent.h"
#include "zScene.h"

void xGroupInit(void* b, void* asset)
{
    xGroupInit((xBase*)b, (xGroupAsset*)asset);
}

void xGroupInit(xBase* b, xGroupAsset* asset)
{
    xGroup* t = (xGroup*)b;

    xBaseInit(b, asset);

    t->eventFunc = xGroupEventCB;
    t->asset = asset;

    if (t->linkCount)
        t->link = (xLinkAsset*)((U8*)t->asset + sizeof(xGroupAsset) + sizeof(U32) * asset->itemCount);
    else
        t->link = NULL;

    U32 count = xGroupGetCount(t);
    t->item = (count > 0) ? (xBase**)xMEMALLOC(sizeof(xBase*) * count, 0) : NULL;
    t->last_index = 0;
    t->flg_group = 0;
}

void xGroupSetup(xGroup* g)
{
    if (!(g->flg_group & 0x1)) {
        U32 count = xGroupGetCount(g);
        for (U32 i = 0; i < count; i++) {
#if IN_JUL19
            g->item[i] = xGroupFindItemPtr(g, i);
#else
            U32 itemID = xGroupGetItem(g, i);
            g->item[i] = zSceneFindObject(itemID);
            if (g->item[i]) {
                g->flg_group |= XGRP_FLG_HASWIDGET;
            } else {
                g->item[i] = (xBase*)xSTFindAsset(itemID);
                if (g->item[i])
                    g->flg_group |= XGRP_FLG_HASASSET;
            }
#endif
        }

        g->flg_group |= 0x1;
    }
    return;
}

void xGroupSave(xGroup* ent, xSerial* s)
{
    xBaseSave(ent, s);
}

void xGroupLoad(xGroup* ent, xSerial* s)
{
    xBaseLoad(ent, s);
}

void xGroupReset(xGroup* ent)
{
    xBaseReset(ent, ent->asset);
}

void xGroupEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xGroup* g = (xGroup*)to;

    switch (toEvent) {
    case eEventReset:
        xGroupReset(g);
        break;
    case eEventDisableGroupContents:
        toEvent = eEventDisable;
        break;
    }

    S32 rand = -1;
    if (g->asset->groupFlags & 0x1)
        rand = xrand_RandomChoice(g->asset->itemCount);

    switch (toEvent) {
    case eEventFastVisible:
    case eEventFastInvisible:
    case eEventVisibilityCullOn:
    case eEventVisibilityCullOff:
    {
        void(*entVisEventHandler)(xEnt*);
        switch (toEvent) {
        case eEventFastVisible:
            entVisEventHandler = xEntShow;
            break;
        case eEventFastInvisible:
            entVisEventHandler = xEntHide;
            break;
        case eEventVisibilityCullOn:
            entVisEventHandler = xEntVisibilityCullOn;
            break;
        case eEventVisibilityCullOff:
            entVisEventHandler = xEntVisibilityCullOff;
            break;
        }
        for (S32 i = 0; i < g->asset->itemCount; i++) {
            if (rand == -1 || rand == i) {
                xBase* b = g->item[i];
                if (b) {
                    if (b->baseFlags & k_XBASE_IS_ENTITY) {
                        if (xBaseIsEnabled(b))
                            entVisEventHandler((xEnt*)b);
                    } else {
                        zEntEvent(b, toEvent, toParam, toParamWidget, toParamWidgetID);
                    }
                }
            }
        }
        return;
    }
    default:
        for (S32 i = 0; i < g->asset->itemCount; i++) {
            if (rand == -1 || rand == i) {
                xBase* b = g->item[i];
                if (b) {
                    zEntEvent(b, toEvent, toParam, toParamWidget, toParamWidgetID);
                }
            }
        }
    }
    return;
}

U32 xGroupGetCount(xGroup* g)
{
    return g->asset->itemCount;
}

xBase* xGroupGetItemPtr(xGroup* g, U32 index)
{
    if (!(g->flg_group & 0x1)) {
        xGroupSetup(g);
    }

    return g->item ? g->item[index] : NULL;
}

xBase* xGroupFindItemPtr(xGroup* g, U32 index)
{
    return zSceneFindObject(((U32*)(g->asset + 1))[index]);
}

U32 xGroupGetItem(xGroup* g, U32 index)
{
    U32* idx = (U32*)((U8*)g->asset + sizeof(xGroupAsset));
    return idx[index];
}

U32 xGroup::get_any()
{
    if (asset->itemCount <= 0) return 0;

    U32* ids = (U32*)((U8*)asset + sizeof(xGroupAsset));
    U32 id = ids[last_index];

    last_index = (last_index+1) % asset->itemCount;

    return id;
}
