#ifndef ZLOD_H
#define ZLOD_H

#include "types.h"

struct xEnt;
struct xModelBucket;

#define MAX_LOD_LEVELS 3 // GUESSED NAME

struct zLODTable
{
    xModelBucket** baseBucket;
    F32 noRenderDist;
    U32 flags;
    xModelBucket** lodBucket[MAX_LOD_LEVELS];
    F32 lodDist[MAX_LOD_LEVELS];
};

// zLODTable::flags
#define k_ZLODTABLE_IGNORE_SCALE 0x1 // GUESSED NAME

#if IN_JUL19
void zLOD_Setup();
#else
void zLOD_Setup(F32 fadeDistance);
#endif
void zLOD_Update(U32 percent_update);
zLODTable* zLOD_Get(xEnt* ent);

#endif
