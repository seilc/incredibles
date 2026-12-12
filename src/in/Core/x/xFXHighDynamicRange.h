#ifndef XFXHIGHDYNAMICRANGE_H
#define XFXHIGHDYNAMICRANGE_H

#include "iDraw.h"

#include <rwcore.h>
#include <rpworld.h>

struct xFXHighDynamicRangeConfiguration
{
    S32 glow;
    S32 darken;
    S32 downsamples;
    F32 overbrighten;
    F32 overbrighten_decay;
    bool blur_faster;
};

extern bool HDR_brightening;

void xFXHighDynamicRangeSetColorize(F32 r, F32 g, F32 b, F32 alpha = 1.0f);
void xFXHighDynamicRangeInit();
void xFXHighDynamicRangeSceneEnter();
void xFXHighDynamicRangeSceneExit();
void xFXHighDynamicRangeReset();
void xFXHighDynamicRangeStartRender();
void xFXHighDynamicRangeRender(RwCamera*);
#if IN_JUL19
U32 xFXHighDynamicRangeBrightenPtank(RpAtomic* ptank, bool bright);
#else
U32 xFXHighDynamicRangeBrightenPtank(RpAtomic* ptank, bool bright, S32);
#endif
void xFXHighDynamicRangeRestorePtank(RpAtomic* ptank, U32 oldtest);
void xFXHighDynamicRangeTunePalette(RwRaster* raster, F32 base_alpha, bool additive = true);
void xFXHighDynamicRangeUpdate(F32 dt);
S32 xFXHighDynamicRangeGetBackgroundGlow();
void xFXHighDynamicRangeSetConfiguration(const xFXHighDynamicRangeConfiguration& configuration);
void xFXHighDynamicRangeGetConfiguration(xFXHighDynamicRangeConfiguration& configuration);
void xFXHighDynamicRangeSetGlowClamp(S32 glow_min, bool dest_test = false);
void xFXHighDynamicRangeResetGlowClamp();
void xFXHighDynamicRangeSetBackground(S32 glow, S32 darken, F32 time);
void xFXHighDynamicRangeSetBackgroundDefault(S32 glow, S32 darken, bool apply);

inline bool xFXHighDynamicRangeIsBright() { return HDR_brightening; }

inline void xFXHighDynamicRangeBrighten(bool bright, bool force_change = false)
{
    if (HDR_brightening != bright || force_change) {
        HDR_brightening = bright;
        iDrawSetFBMSK(bright ? 0 : 0xFF000000);
    }
}

#endif
