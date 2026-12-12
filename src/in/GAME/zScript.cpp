#include "xCommon.h"
#include "zScript.h"

#include "zScene.h"
#include "xEvent.h"
#include "xstransvc.h"
#if IN_JUL19
#include "zGlobals.h"
#endif

#if !IN_JUL19
namespace
{
    bool gSceneReset = false;
}
#endif

static bool zScriptExecuteEvents(zScript* t, F32 start, F32 end);

void zScriptInit(void* b, void* tasset)
{
    zScriptInit((xBase*)b, (xScriptAsset*)tasset);
}

void zScriptInit(xBase* b, xScriptAsset* tasset)
{
    xBaseInit(b, tasset);

    zScript* t = (zScript*)b;

    t->eventFunc = zScriptEventCB;
    t->tasset = tasset;

    if (t->linkCount) {
        t->link = (xLinkAsset*)(t->tasset + 1);
        t->link = (xLinkAsset*)((xScriptEventAsset*)t->link + tasset->eventCount);
    } else {
        t->link = NULL;
    }

    zScriptReset(t);
}

void zScriptReset(zScript* t)
{
    xBaseReset(t, t->tasset);

    t->time = 0.0f;
    t->current = (xScriptEventAsset*)(t->tasset + 1);
    t->state = ZSCRIPT_STOPPED;
    t->scaleFactor = t->tasset->scaleFactor;
}

void zScriptSave(zScript* ent, xSerial* s)
{
    xBaseSave(ent, s);
}

void zScriptLoad(zScript* ent, xSerial* s)
{
    xBaseLoad(ent, s);
}

void zScriptEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    zScript* t = (zScript*)to;

    switch (toEvent) {
    case eEventRun:
        t->state = ZSCRIPT_RUNNING;

#if !IN_JUL19
        if (0.0f == t->time) {
            zScriptExecuteEvents(t, 0.0f, 0.000000001f);

            if (t->state == ZSCRIPT_RUNNING) {
                t->time = 0.000000001f;
            }
        }
#endif

        break;
    case eEventStop:
#if IN_JUL19
        if (t->state == ZSCRIPT_RUNNING || t->state == ZSCRIPT_WAITING) {
#else
        if (t->state == ZSCRIPT_RUNNING) {
#endif
            t->state = ZSCRIPT_STOPPED;
        }

        break;
    case eEventTimerSet:
        if (toParam) {
            t->time = toParam[0];
            t->current = (xScriptEventAsset*)(t->tasset + 1);
        }

        break;
    case eEventExpired:
        zScriptReset(t);

        if (t->tasset->loop) {
            t->state = ZSCRIPT_RUNNING;
        }

        break;
    case eEventScriptReset:
        zScriptReset(t);
        break;
#if IN_JUL19
    case eEventWaitForInput:
        if (t->state == ZSCRIPT_RUNNING) {
            t->state = ZSCRIPT_WAITING;
        }

        break;
#endif
    case eEventReset:
        zScriptReset(t);
        break;
#if !IN_JUL19
    case eEventSceneReset:
        gSceneReset = true;
        break;
#endif
    case eEventSetScaleFactor:
        if (toParam) {
            t->scaleFactor = toParam[0];
        }

        break;
    }
}

static bool zScriptExecuteEvents(zScript* t, F32 start, F32 end)
{
#if !IN_JUL19
    gSceneReset = false;
#endif

    S32 i;
    S32 eventCount = t->tasset->eventCount;
#if IN_JUL19
    xScriptEventAsset* currentScript = t->current;

    for (i = 0; i < eventCount; i++) {
        if (currentScript->time >= start) {
            if (currentScript->time < end) {
                if (currentScript->paramEvent != eEventScriptNoOp) {
                    xBase* b = zSceneFindObject(currentScript->widget);
#else
    xScriptEventAsset* currentScript = (xScriptEventAsset*)(t->tasset + 1);

    currentScript += eventCount;

    while (t->current != currentScript) {
        if (t->current->time >= start) {
            if (t->current->time < end) {
                if (t->current->paramEvent != eEventScriptNoOp) {
                    xBase* b = zSceneFindObject(t->current->widget);
#endif

                    if (b) {
                        xBase* paramWidget = NULL;

#if IN_JUL19
                        if (currentScript->paramWidget) {
                            paramWidget = zSceneFindObject(currentScript->paramWidget);

                            if (!paramWidget) {
                                paramWidget = (xBase*)xSTFindAsset(currentScript->paramWidget);
                            }
                        }

                        if (b != t) {
                            zEntEvent(t, 0, b, currentScript->paramEvent, currentScript->param, paramWidget,
                                      currentScript->paramWidget);
                        } else {
                            zScriptEventCB(t, t, currentScript->paramEvent, currentScript->param, paramWidget,
                                           currentScript->paramWidget);
#else
                        if (t->current->paramWidget) {
                            paramWidget = zSceneFindObject(t->current->paramWidget);

                            if (!paramWidget) {
                                paramWidget = (xBase*)xSTFindAsset(t->current->paramWidget);
                            }
                        }

                        if (b != t) {
                            zEntEvent(t, b, t->current->paramEvent, t->current->param, paramWidget,
                                      t->current->paramWidget);
                        } else {
                            currentScript = t->current++;

                            zEntEvent(t, t, currentScript->paramEvent, currentScript->param,
                                      paramWidget, currentScript->paramWidget);
#endif

                            return true;
                        }
                    }
                }

#if !IN_JUL19
                if (gSceneReset) {
                    return true;
                }
#endif
            } else {
                return false;
            }
        }

#if IN_JUL19
        currentScript++;
#else
        t->current++;
#endif
    }

    zEntEvent(t, eEventExpired);

    return true;
}

void zScriptUpdate(xBase* to, xScene*, F32 dt)
{
    zScript* t = (zScript*)to;

#if IN_JUL19
    if (t->state == ZSCRIPT_RUNNING) {
        if (!zScriptExecuteEvents(t, t->time, t->time + dt)) {
            t->time += dt / t->scaleFactor;
        }
    } else if (t->state == ZSCRIPT_WAITING) {
        if (globals.pad0 && (globals.pad0->on & k_XPAD_L1)) {
            t->state = ZSCRIPT_RUNNING;
        }
    }
#else
    if (t->state == ZSCRIPT_RUNNING && !zScriptExecuteEvents(t, t->time, t->time + dt)) {
        t->time += dt / t->scaleFactor;
    }
#endif
}