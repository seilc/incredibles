#ifndef XPARSYS_H
#define XPARSYS_H

#include "xBase.h"

struct RwTexture;
struct xParCmd;
struct xParGroup;
struct xParSysAsset;

struct xParSys : xBase
{
    xParSysAsset* tasset;
    U32 cmdCount;
    xParCmd* cmd;
    xParSys* parent;
    xParGroup* group;
    U8 visible;
    RwTexture* txtr_particle;
};

void xParSysInit(void* b, void* tasset);

#endif
