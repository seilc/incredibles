#ifndef PTANKGCN_H
#define PTANKGCN_H

#include "rpptank.h"

#ifdef __cplusplus
extern "C" {
#endif

void* PTankClose(void* object, RwInt32 offset, RwInt32 size);
void* PTankOpen(void* object, RwInt32 offset, RwInt32 size);

#ifdef __cplusplus
}
#endif

#endif
