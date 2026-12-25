#ifndef BASECTOR_H
#define BASECTOR_H

#include "rpworld.h"

#ifdef __cplusplus
extern "C" {
#endif

void* _rpSectorClose(void* instance, RwInt32 offset, RwInt32 size);
void* _rpSectorOpen(void* instance, RwInt32 offset, RwInt32 size);

#ifdef __cplusplus
}
#endif

#endif
