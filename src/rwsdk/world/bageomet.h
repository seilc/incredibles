#ifndef BAGEOMET_H
#define BAGEOMET_H

#include "rpworld.h"

#ifdef __cplusplus
extern "C" {
#endif

void* _rpGeometryClose(void* instance, RwInt32 offset, RwInt32 size);
void* _rpGeometryOpen(void* instance, RwInt32 offset, RwInt32 size);

#ifdef __cplusplus
}
#endif

#endif
