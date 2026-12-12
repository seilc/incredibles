#include "xCommon.h"
#include "zConditional.h"

#include "zVar.h"
#include "zScene.h"
#include "xEvent.h"

void zConditionalInit(void* b, void* asset)
{
    zConditionalInit((xBase*)b, (zCondAsset*)asset);
#if IN_JUL19
    zVarInit(zVarEntryTable);
#endif
}

void zConditionalInit(xBase* b, zCondAsset* asset)
{
    zConditional* c = (zConditional*)b;

    xBaseInit(c, asset);

    c->eventFunc = zConditionalEventCB;
    c->asset = asset;

    if (c->linkCount) {
        c->link = (xLinkAsset*)(c->asset + 1);
    } else {
        c->link = NULL;
    }

#if !IN_JUL19
    for (S32 i = 0; i < eVarEntryCount; i++) {
        if (c->asset->expr1 == zVarEntryTable[i].varNameID) {
            c->varEntry = &zVarEntryTable[i];
            break;
        }
    }
#endif
}

void zConditionalReset(zConditional* c)
{
    xBaseReset(c, c->asset);
}

void zConditionalSave(zConditional* ent, xSerial* s)
{
    xBaseSave(ent, s);
}

void zConditionalLoad(zConditional* ent, xSerial* s)
{
    xBaseLoad(ent, s);
}

U32 zConditional_GetCount(zConditional* c)
{
    zVarEntry* v = NULL;
    void* context = NULL;

    for (S32 i = 0; i < eVarEntryCount; i++) {
        if (c->asset->expr1 == zVarEntryTable[i].varNameID) {
            v = &zVarEntryTable[i];

            if (i == eVarEntryCounterValue || i == eVarEntryIsEnabled || i == eVarEntryIsVisible ||
                i == eVarEntryIsReferenceNULL) {
                U32 id = c->asset->value_asset;

                if (id) {
                    context = zSceneFindObject(id);
                }
            }
        }
    }

    if (!v) {
        return eEventUnknown;
    }

    U32 temp = v->varCB(context);

    if (temp >= 1 && temp <= 20) {
        return eEventCount1 + (temp - 1);
    }

    if (temp == 0) {
        return eEventCount0;
    }

    return eEventUnknown;
}

U32 zConditional_Evaluate(zConditional* c)
{
    U32 temp;
    void* context = NULL;

#if IN_JUL19
    zVarEntry* v = NULL;
    for (S32 i = 0; i < eVarEntryCount; i++) {
        if (c->asset->expr1 == zVarEntryTable[i].varNameID) {
            v = &zVarEntryTable[i];
            if (i == eVarEntryCounterValue || i == eVarEntryIsEnabled || i == eVarEntryIsVisible ||
                i == eVarEntryIsReferenceNULL) {
                U32 id = c->asset->value_asset;

                if (id) {
                    context = zSceneFindObject(id);
                }
            }
        }
    }

    if (!v) {
        return FALSE;
    }

    temp = v->varCB(context);
#else
    if (!c->varEntry) {
        return FALSE;
    }

    if (c->varEntry->entry == eVarEntryCounterValue || c->varEntry->entry == eVarEntryIsEnabled ||
        c->varEntry->entry == eVarEntryIsVisible || c->varEntry->entry == eVarEntryIsReferenceNULL) {
        U32 id = c->asset->value_asset;

        if (id) {
            context = zSceneFindObject(id);
        }
    }

    temp = c->varEntry->varCB(context);
#endif

    switch (c->asset->op) {
    case ZCOND_EQ:
        return (temp == c->asset->constNum) ? TRUE : FALSE;
    case ZCOND_GT:
        return (temp > c->asset->constNum) ? TRUE : FALSE;
    case ZCOND_LT:
        return (temp < c->asset->constNum) ? TRUE : FALSE;
    case ZCOND_GE:
        return (temp >= c->asset->constNum) ? TRUE : FALSE;
    case ZCOND_LE:
        return (temp <= c->asset->constNum) ? TRUE : FALSE;
    case ZCOND_NE:
        return (temp != c->asset->constNum) ? TRUE : FALSE;
    default:
        return FALSE;
    }
}

void zConditionalEventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zConditional* t = (zConditional*)to;

    switch (toEvent) {
    case eEventEvaluate:
    {
        if (zConditional_Evaluate(t)) {
            zEntEvent(t, t, eEventTrue);
        } else {
            zEntEvent(t, t, eEventFalse);
        }

        break;
    }
    case eEventEvaluateCounterValue:
    {
        U32 event = zConditional_GetCount(t);

        if (event != eEventUnknown) {
            zEntEvent(t, t, event);
        }

        break;
    }
    case eEventReset:
    {
        zConditionalReset(t);
        break;
    }
    case eEventMusicTempSong: // ???
    {
        break;
    }
    }
}