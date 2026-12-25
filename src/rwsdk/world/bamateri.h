#ifndef BAMATERI_H
#define BAMATERI_H

#include "rpworld.h"

typedef struct rpMaterialGlobals rpMaterialGlobals;

// GUESSED NAMES
struct rpMaterialGlobals
{
    RwFreeList* materialFreeList;
};

#ifdef __cplusplus
extern "C" {
#endif

void* _rpMaterialClose(void* instance, RwInt32 offset, RwInt32 size);
void* _rpMaterialOpen(void* instance, RwInt32 offset, RwInt32 size);

#ifdef __cplusplus
}
#endif

#endif
