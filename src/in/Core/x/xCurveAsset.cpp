#include "xCommon.h"
#include "xCurveAsset.h"

F32 xCurveAssetEvaluate(const xCurveAsset* curve_asset, F32 t)
{
    F32 max_t = curve_asset->delta * (curve_asset->numPoints - 1);
    const F32 min_t = 0;

    if (curve_asset->clamp == xCC_CONSTANT) {
        t = MIN(t, max_t);
        t = MAX(t, min_t);
    } else {
        F32 curve_length = max_t - min_t;

        S32 curve_shift = (t - min_t) / curve_length;

        if (t < min_t) {
            curve_shift--;
        }

        t -= curve_shift * curve_length;

        if (curve_asset->clamp == xCC_OSCILLATE && abs(curve_shift % 2) == 1) {
            t = min_t + (curve_length - (t - min_t));
        }
    }

    U32 last_point = t / curve_asset->delta;
    F32 u = (t - (last_point * curve_asset->delta)) / curve_asset->delta;

    return (1.0f - u) * curve_asset->points[last_point] + u * curve_asset->points[last_point + 1];
}
