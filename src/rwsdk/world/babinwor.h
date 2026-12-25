#ifndef BABINWOR_H
#define BABINWOR_H

#include "rpworld.h"

#ifdef __cplusplus
extern "C" {
#endif

void* _rpBinaryWorldClose(void* instance, RwInt32 offset, RwInt32 size);
void* _rpBinaryWorldOpen(void* instance, RwInt32 offset, RwInt32 size);

#ifdef __cplusplus
}
#endif

#endif
