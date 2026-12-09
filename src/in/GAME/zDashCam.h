#ifndef ZDASHCAM_H
#define ZDASHCAM_H

#include "xBase.h"

struct xDynAsset;

namespace x
{
    struct NURBS;
}

namespace zDash
{
    struct camera_spline : xBase
    {
        x::NURBS* nurbs;

        static void init(xBase& data, xDynAsset& asset, size_t);
    };
} // namespace zDash

#endif
