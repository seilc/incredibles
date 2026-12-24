#ifndef IASYNC_H
#define IASYNC_H

#include "types.h"

inline void iAsyncLockRW() {}
inline void iAsyncUnlockRW() {}

void iAsyncStart(void (*func)(void*));
S32 iAsyncIsDone();
void iAsyncTerminate();
void iAsyncEnd();
void iAsyncAdjustPriority();
void iAsyncBeginUpdate();
void iAsyncEndUpdate();

struct iAsyncLockRWSentry
{
    iAsyncLockRWSentry() { iAsyncLockRW(); }
    ~iAsyncLockRWSentry() { iAsyncUnlockRW(); }
};

#endif
