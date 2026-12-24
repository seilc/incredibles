#ifndef XLIGHTKIT_H
#define XLIGHTKIT_H

#include "types.h"

#include <rpworld.h>

struct xLightKitLight
{
    U32 type;
    RwRGBAReal color;
    F32 matrix[16];
    F32 radius;
    F32 angle;
    RpLight* platLight;
};


struct xLightKit
{
    U32 tagID;
    U32 groupID;
    U32 lightCount;
    xLightKitLight* lightList;
};

extern xLightKit* gLastLightKit;

xLightKit* xLightKit_Prepare(void* data);
#if PS2
extern "C" void xLightKit_ClonePS2AllDoApply();
#endif
void xLightKit_Enable(xLightKit* lkit, RpWorld* world);
xLightKit* xLightKit_GetCurrent(RpWorld*);
void xLightKit_Destroy(xLightKit* lkit);

#endif
