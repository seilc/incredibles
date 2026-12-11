#ifndef ISCRFX_H
#define ISCRFX_H

#include "xVec3.h"

#include <rwcore.h>

struct iScrFxLensFlare
{
    xVec3 pos;
    F32 dist2;
    xVec3 at;
    void* source;
    F32 intensity;
    F32 attenuatedIntensity;
    U32 flags;
    U32 padding;
};

void iScrFxInit();
void iScrFxBegin();
void iScrFxEnd();
#if IN_JUL19
void iScrFxDrawBox(F32 x1, F32 y1, F32 x2, F32 y2, U8 red, U8 green, U8 blue, U8 alpha, bool clear_z_to_far);
#endif
void iCameraSetBlurriness(F32 amount);
void iScrFxCameraCreated(RwCamera* pCamera);
void iScrFxCameraEndScene(RwCamera* pCamera);
S32 iScrFxMotionBlurOpen(RwCamera* camera);
S32 iScrFxCameraDestroyed(RwCamera*);
void iScrFxMotionBlurRender(RwCamera* camera, U32 alpha);
void iScrFxLensFlare_Reset();
void iScrFxLensFlare_Render(RwCamera* camera, iScrFxLensFlare* flare, void (*renderCB)(RwRaster*, RwFrame*, U8, void*));

#endif
