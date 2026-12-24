#ifndef IMEMMGR_H
#define IMEMMGR_H

#include "types.h"

void iMemInit();
void iMemMgrEnableRenderWareMemoryHack(bool hackEnabled);
void* iMemMgrMalloc(U32 size, U32);
void* iMemMgrRealloc(void* mem, U32 newSize, U32);
void iMemMgrFree(void* mem);
void* iMemMgrCalloc(U32 numObj, U32 sizeObj, U32);
bool iMemMgrCheckCollisionWithMallocHeap(void* mem, U32 size);
void* iMemPushTemp(U32 size);
void iMemPopTemp(void* pointer);
void* iMemGetDMABuffer();

#endif
