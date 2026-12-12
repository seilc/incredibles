#include "xCommon.h"
#include "iAsync.h"

#include "iSystem.h"
#include "xPad.h"
#include "xutil.h"

#include <rwcore.h>

RwLinkList asyncDirtyFrameList;
#if IN_JUL19
bool asyncThreadDone;
#else
bool asyncThreadDone = true;
#endif
OSThread asyncThread;
static U8 ThreadStack[8192];
#if !IN_JUL19
OSSemaphore asyncSema;
bool needToLock;
#endif

void iAsyncStart(void* (*func)(void*))
{
    rwLinkListInitialize(&asyncDirtyFrameList);
    asyncThreadDone = false;
#if !IN_JUL19
    OSInitSemaphore(&asyncSema, 1);
    needToLock = true;
#endif

    OSCreateThread(&asyncThread, func, NULL, ThreadStack + sizeof(ThreadStack), sizeof(ThreadStack), 10,
                   OS_THREAD_ATTR_DETACH);

#if IN_SEP12 || IN_SEP13
    OSReport("THREAD iAsyncStart: func=0x%x stack=0x%x to 0x%x\n", func, ThreadStack,
             ThreadStack + sizeof(ThreadStack));
#endif

    OSResumeThread(&asyncThread);
#if !IN_JUL19
    OSCheckActiveThreads();
#endif
}

S32 iAsyncIsDone()
{
    return asyncThreadDone;
}

void iAsyncTerminate()
{
#if !IN_JUL19
    OSCancelAlarms(IDTAG('A','S','Y','N'));
#endif
    asyncThreadDone = true;
#if !IN_JUL19
    needToLock = false;

    OSCheckActiveThreads();
#endif
}

void iAsyncBeginUpdate()
{
#if !IN_JUL19
    OSCancelAlarms(IDTAG('A','S','Y','N'));
    xPadUpdate(0, 0.0f);
#endif
}

void iAsyncEndUpdate()
{
#if !IN_JUL19
    iSystemSleep(50, IDTAG('A','S','Y','N'));
#endif
}

void iAsyncSuspend()
{
    OSCancelAlarms(IDTAG('A','S','Y','N'));
    if (!asyncThreadDone && !OSIsThreadSuspended(&asyncThread)) {
        OSSuspendThread(&asyncThread);
    }
}

void iAsyncResume()
{
    if (!asyncThreadDone && OSIsThreadSuspended(&asyncThread)) {
        OSResumeThread(&asyncThread);
    }
}

void iAsyncEnd()
{
    OSCancelAlarms(IDTAG('A','S','Y','N'));

    if (asyncThreadDone && OSIsThreadSuspended(&asyncThread)) {
        OSResumeThread(&asyncThread);
    }
}
