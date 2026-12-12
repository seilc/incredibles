#ifndef XSOUNDFX_H
#define XSOUNDFX_H

#include "xBase.h"
#include "xSoundFXAsset.h"
#include "xMath3.h"
#include "xSnd.h"

struct xSoundFX : xBase
{
    xSoundFXAsset* asset;
    iSndHandle sndHandle;
#if IN_JUL19
    F32 cachedOuterDistSquared;
#endif
};

void xSoundFXEnvironmentalStreamSceneExit();
void xSoundFXUpdateEnvironmentalStreamSounds(xSoundFX* pSoundFXList, U32 numSounds);
void xSoundFXInit(void* t, void* asset);
void xSoundFXInit(xSoundFX* t, xSoundFXAsset* asset);
void xSoundFXReset(xSoundFX* sfx);
void xSoundFXEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam = NULL, xBase* = NULL, U32 = 0);
xSoundFX* xSoundFXGet(U32 soundfxID);

inline void xSoundFXSetSoundFXPlaying(xSoundFXAsset* asset, bool playing)
{
    if (playing) {
        asset->uFlags |= 0x2;
    } else {
        asset->uFlags &= ~0x2;
    }
}

inline void xSoundFXSetSendsDone(xSoundFXAsset* asset, bool sendsDone)
{
    if (sendsDone) {
        asset->uFlags |= 0x1;
    } else {
        asset->uFlags &= ~0x1;
    }
}

inline void xSoundFXSetHandleSet(xSoundFXAsset* asset, bool handleSet)
{
    if (handleSet) {
        asset->uFlags |= 0x8;
    } else {
        asset->uFlags &= ~0x8;
    }
}

inline bool xSoundFXIsHandleSet(xSoundFXAsset* asset)
{
    return asset->uFlags & 0x8;
}

inline bool xSoundFXIsAttached(xSoundFXAsset* asset)
{
    return asset->uFlags & 0x4;
}

#if IN_JUL19
inline bool xSoundFXSendsDone(xSoundFXAsset* asset)
{
    return asset->uFlags & 0x1;
}

inline bool xSoundFXIsSoundFXPlaying(xSoundFXAsset* asset)
{
    return asset->uFlags & 0x2;
}
#endif

#endif