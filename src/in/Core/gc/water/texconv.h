#ifndef TEXCONV_H
#define TEXCONV_H

#include "types.h"

#include <rwcore.h>

#if IN_SEP12 || IN_SEP13
RwTexture* TextureDiffBumpRGBA8(RwTexture* tex);
#else
RwTexture* TextureDiffBumpRGBA8(RwTexture* tex, F32 range_scale);
RwTexture* TextureDiffBumpRGBA8(RwTexture* tex, RwTexture* bump);
#endif

#endif
