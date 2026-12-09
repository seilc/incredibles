#ifndef ZDASHPLAYER_H
#define ZDASHPLAYER_H

#include "xBase.h"
#include "xSnd.h"

struct xDynAsset;
struct zTimedSplashAsset;

class zTimedSplash : private xBase
{
public:
    S32 splash;
    xSndGroupHandle soundgroup;
    zTimedSplashAsset* asset;

    static void Init(xBase& data, xDynAsset& asset, size_t);
};

extern U8 DASH_LEVEL;

#endif
