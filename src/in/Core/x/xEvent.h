#ifndef XEVENT_H
#define XEVENT_H

#include "xBase.h"

enum ForceEvent
{
    FE_YES,
    FE_NO
};

#define MAX_EVENT_LOG_LINES 20 // GUESSED NAME

extern char zEventLogBuf[MAX_EVENT_LOG_LINES][256];
extern S32 zEventLogBufInit;

void zEntEvent(char* to, U32 toEvent);
void zEntEvent(U32 toID, U32 toEvent);
void zEntEvent(U32 toID, U32 toEvent, F32 toParam0, F32 toParam1 = 0.0f, F32 toParam2 = 0.0f, F32 toParam3 = 0.0f); // UNUSED
void zEntEvent(xBase* from, U32 fromEvent, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget = NULL, U32 toParamWidgetID = 0, ForceEvent forceEvent = FE_NO);

inline void zEntEvent(xBase* to, U32 toEvent)
{
    zEntEvent(NULL, 0, to, toEvent, NULL);
}

void zEntEvent(xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

inline void zEntEvent(xBase* to, U32 toEvent, F32 toParam0, F32 toParam1 = 0.0f, F32 toParam2 = 0.0f, F32 toParam3 = 0.0f)
{
    F32 toParam[4];
    toParam[0] = toParam0;
    toParam[1] = toParam1;
    toParam[2] = toParam2;
    toParam[3] = toParam3;
    zEntEvent(to, toEvent, toParam, NULL, 0);
}

inline void zEntEvent(xBase* to, U32 toEvent, const F32* toParam)
{
    zEntEvent(NULL, 0, to, toEvent, toParam);
}

inline void zEntEvent(xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zEntEvent(NULL, 0, to, toEvent, toParam, toParamWidget, toParamWidgetID);
}

inline void zEntEvent(xBase* from, xBase* to, U32 toEvent)
{
    zEntEvent(from, 0, to, toEvent, NULL);
}

inline void zEntEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam)
{
    zEntEvent(from, 0, to, toEvent, toParam);
}

inline void zEntEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zEntEvent(from, 0, to, toEvent, toParam, toParamWidget, toParamWidgetID);
}

#endif
