#ifndef XRENDERSTATE_H
#define XRENDERSTATE_H

#include "types.h"
#include <rwcore.h>
#include <rpworld.h>

void xRenderSceneEnter();
void xRenderSceneExit();
#if IN_JUL19
inline void xRenderStateSetZBias(RwReal bias)
{
    RwCamera* cam = RwCameraGetCurrentCamera();

    if (cam) {
        RwReal near_plane = RwCameraGetNearClipPlane(cam); // GUESSED NAME
        RwReal far_plane = RwCameraGetFarClipPlane(cam); // GUESSED NAME

        if (bias != near_plane) {
            RwCameraEndUpdate(cam);
            RwCameraSetNearClipPlane(cam, bias);
            RwCameraSetFarClipPlane(cam, bias + far_plane - near_plane);
            RwCameraBeginUpdate(cam);
        }
    }
}

inline F32 xRenderStateGetZBias()
{
    RwCamera* cam = RwCameraGetCurrentCamera();
    return !cam ? 0.0f : RwCameraGetNearClipPlane(cam);
}
#else
void xRenderStateSetZBias(F32 zbias);
#endif
void xRenderStateResetZBias();
void xRenderStateSetAlphaDiscard(S32 value);
void xRenderStateResetAlphaDiscard();
void xRenderFixUntexturedBegin(RpAtomic*);
void xRenderFixUntexturedEnd(RpAtomic*);
void xRenderFixIMBegin();
void xRenderFixIMEnd();
void xRenderTexCacheRestore(); // UNUSED

#endif