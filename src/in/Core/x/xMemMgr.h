#ifndef XMEMMGR_H
#define XMEMMGR_H

#include "iMemMgr.h"

#include <stddef.h>
#include <new>

struct xMemPool;
typedef void(*xMemPoolInitCallback)(xMemPool*, void*); // GUESSED NAME

struct xMemPool
{
    void* FreeList;
    U16 NextOffset;
    U16 Flags;
    void* UsedList;
    xMemPoolInitCallback InitCB;
    void* Buffer;
    U16 Size;
    U16 NumRealloc;
    U32 Total;
};

enum xMemStaticType
{
    eMemStaticType_0, // unknown
};

struct xMemArea
{
    U32 addr;
    U32 size;
    U32 flags;
};

struct xMemInfo
{
    xMemArea system;
    xMemArea stack;
    xMemArea DRAM;
};

#define XMEMMAXSTACK 12

enum { XMEM_MAX_HEAPS = 3 };

// GUESSED NAMES
typedef void(*xMemFreeFunc)(void*);
typedef void(*xMemBaseNotifyFunc)();

struct xMemFreeLink
{
    xMemFreeLink* next;
    xMemFreeFunc func;
    void* param;
};

#if IN_JUL19
typedef struct xHeapState_tag
#else
struct xHeapState
#endif
{
    U32 curr;
    U16 blk_ct;
    U16 pad;
    U32 used;
    U32 wasted;
#if IN_JUL19
} xHeapState;
#else
    xMemFreeLink* free_funcs;
};
#endif

struct xMemBlock
{
    U32 addr;
    U32 size;
    S32 align;
};

#define XMEM_MAX_OPP_HEAPS 2 // GUESSED NAME

#if IN_JUL19
typedef struct xMemHeap_tag
#else
struct xMemHeap
#endif
{
    U32 flags;
    U32 hard_base;
    U32 size;
    S16 opp_heap[XMEM_MAX_OPP_HEAPS];
    xHeapState state[XMEMMAXSTACK];
    U16 state_idx;
    U16 max_blks;
    xMemBlock* blk;
    xMemBlock* lastblk;
#if IN_JUL19
} xMemHeap;
#else
};
#endif

extern xMemInfo gMemInfo;
extern U32 gActiveHeap;
extern xMemHeap gxHeap[XMEM_MAX_HEAPS];
extern U32 scratch_mem_used;

void xMemDebug_SoakLog(const char*);
void xMemInit();
void xMemExit();
void xMemInitHeap(xMemHeap* heap, U32 base, U32 size, U32 flags);

S32 xMemPushBase(U32 heapID);
S32 xMemPushBase();
void* xMemAllocFreeable(void* alloced_memory, S32 asked_for_size, xMemFreeFunc func, void* param);
void xMemFreeDefault(void* addr_of_ptr); // UNUSED
S32 xMemPopBase(U32 heapID, S32 depth);
S32 xMemPopBase(S32 depth);
S32 xMemGetBase(U32 heapID);
void xMemRegisterBaseNotifyFunc(xMemBaseNotifyFunc func);
S32 xMemGetBase();
void xMemPoolSetup(xMemPool* pool, void* buffer, U32 nextOffset, U32 flags, xMemPoolInitCallback initCB, U32 size, U32 count, U32 numRealloc);
void* xMemPoolAlloc(xMemPool* pool);
void xMemPoolFree(xMemPool* pool, void* data);
void* xMemScratchPush(U32 size, U32 align = 0);
void xMemScratchPop(void* mem);
void* xMemGrowAlloc(U32 heapID, U32 size);
void* xMemAlloc(U32 heapID, U32 size, S32 align);

inline void* xMemPushTemp(U32 amt)
{
    return iMemPushTemp(amt);
}

// GUESSED NAMES
#define xMEMALLOC(size, align) xMemAlloc(gActiveHeap, (size), (align))
#define xMEMGROWALLOC(size) xMemGrowAlloc(gActiveHeap, (size))
#if IN_JUL19
#define xMEMPUSHTEMP(amt) iMemPushTemp((amt)) // GUESSED NAME
#else
#define xMEMPUSHTEMP(amt) xMemPushTemp((amt)) // GUESSED NAME
#endif
#define xMEMPOPTEMP(pointer) iMemPopTemp((pointer)) // GUESSED NAME

inline bool xMemScratchInUse()
{
    return scratch_mem_used != 0;
}

inline void* operator new(size_t size, xMemStaticType, U32)
{
    return xMEMALLOC(size, 0);
}

inline void* operator new[](size_t size, xMemStaticType, U32)
{
    return xMEMALLOC(size, 0);
}

#endif
