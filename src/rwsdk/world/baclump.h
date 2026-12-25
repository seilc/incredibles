#ifndef BACLUMP_H
#define BACLUMP_H

#include "rpworld.h"

typedef struct rpClumpGlobals rpClumpGlobals;

// GUESSED NAME
struct rpClumpGlobals
{
    RwFreeList* atomicFreeList;
    RwFreeList* clumpFreeList;
};

#ifdef __cplusplus
extern "C" {
#endif

void* _rpClumpClose(void* instance, RwInt32 offset, RwInt32 size);
void* _rpClumpOpen(void* instance, RwInt32 offset, RwInt32 size);
RwBool _rpClumpRegisterExtensions(void);
RwStream* _rpReadAtomicRights(RwStream* s, RwInt32 len, void* obj, RwInt32 offset, RwInt32 size);
RwInt32 _rpSizeAtomicRights(const void* obj, RwInt32 offset, RwInt32 size);
RwStream* _rpWriteAtomicRights(RwStream* s, RwInt32 len, const void* obj, RwInt32 offset, RwInt32 size);

#ifdef __cplusplus
}
#endif

#endif
