#include "xCommon.h"
#include "xCounter.h"

#include "xDebugTweak.h"
#include "xEvent.h"
#include "xRand.h"
#include "xserializer.h"
#include "zBase.h"
#include "zScene.h"

namespace
{
    void add_tweaks(xCounter&)
    {
    }
} // namespace

void xCounterInit()
{
    xTWEAK_REMOVE("Widgets|Counters");
}

void xCounterInit(void* b, void* asset)
{
    xCounterInit((xBase*)b, (xCounterAsset*)asset);
}

void xCounterInit(xBase* b, xCounterAsset* asset)
{
    xCounter* t = (xCounter*)b;

    xBaseInit(b, asset);

    t->eventFunc = xCounterEventCB;
    t->asset = asset;

    if (t->linkCount)
        t->link = (xLinkAsset*)((U8*)t->asset + sizeof(xCounterAsset));
    else
        t->link = NULL;

    t->state = 0;
    t->count = asset->count;

    add_tweaks(*t);
}

void xCounterReset(xBase* b)
{
    xCounter* t = (xCounter*)b;

    xBaseInit(t, t->asset);

    if (t->linkCount) {
        t->link = (xLinkAsset*)((U8*)t->asset + sizeof(xCounterAsset));
    } else {
        t->link = NULL;
    }

    t->count = t->asset->count;
    t->state = 0;
}

void xCounterSave(xCounter* ent, xSerial* s)
{
    xBaseSave(ent, s);

    s->Write(ent->state);
    s->Write(ent->count);
}

void xCounterLoad(xCounter* ent, xSerial* s)
{
    xBaseLoad(ent, s);

    s->Read(&ent->state);
    s->Read(&ent->count);
}

void xCounterEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam,
                     xBase* toParamWidget, U32)
{
    xCounter* t = (xCounter*)to;

    switch (toEvent) {
    case eEventDecrement:
        if (t->state != 1) {
            t->count--;
            if (t->count <= 0) {
                zEntEvent(t, t, eEventExpired);
            }
            else if (t->count > 0 && t->count <= 20) {
                zEntEvent(t, t, eEventCount1 + (U32)(t->count - 1));
            }
        }

        break;
    case eEventIncrement:
        if (t->state != 1) {
            t->count++;
            if (t->count <= 0) {
                zEntEvent(t, t, eEventExpired);
            }
            else if (t->count > 0 && t->count <= 20) {
                zEntEvent(t, t, eEventCount1 + (U32)(t->count - 1));
            }
        }

        break;
    case eEventReset:
        t->state = 0;
        t->count = t->asset->count;
        break;
    case eEventExpired:
        t->count = 0;
        t->state = 1;
        break;
    case eEventSetCount:
        if (t->state != 1) {
            if (toParamWidget && toParamWidget->baseType == eBaseTypeCounter)
                t->count = ((xCounter*)toParamWidget)->count;
            else
                t->count = toParam[0];
        }
        break;
    default:
        if (t->state != 1) {
            if (toEvent >= eEventCount1 && toEvent <= eEventCount20) {
                t->count = toEvent - (eEventCount1 - 1);
            }
            else if (toEvent == eEventCount0) {
                t->count = 0;
            }
        }
        break;
    }
    return;
}

static xtextbox::tag_type xCounterTag = { { "Counter", 7 }, xCounterParseTag, NULL, NULL };

// UNUSED (code from TSSM GC)
void xCounterParseTag(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& splitTag)
{
    j.reset_flags();
    j.flag.invisible = j.flag.ethereal = true;
    if (splitTag.action.size != 1 || splitTag.action.text[0] != ':' || !splitTag.value.size)
        return;

    char buffer[64];
    const char* c = splitTag.value.text;
    while (c <= splitTag.value.text + splitTag.value.size && c) {
        if (*c == '}') break;
        c++;
    }

    U32 size = c - splitTag.value.text;
    U32 id = xStrHash(splitTag.value.text, size);
    if (!id) return;
    xCounter* counter = (xCounter*)zSceneFindObject(id);
    if (!counter) return;

    j.flag.insert = j.flag.dynamic = true;
    sprintf(buffer, "%d", counter->count);
    char* text = (char*)j.context;
    sprintf(text, "%.*s", 31, buffer);
    j.context_size = 32;
}
