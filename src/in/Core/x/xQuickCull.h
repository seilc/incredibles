#ifndef XQUICKCULL_H
#define XQUICKCULL_H

#include "xMath3.h"

struct xQCControl
{
    F32 world_xmin;
    F32 world_ymin;
    F32 world_zmin;
    F32 world_xmax;
    F32 world_ymax;
    F32 world_zmax;
    F32 world_xsz;
    F32 world_ysz;
    F32 world_zsz;
    F32 scale_x;
    F32 scale_y;
    F32 scale_z;
    F32 center_x;
    F32 center_y;
    F32 center_z;
};

struct xQCData
{
    S8 xmin;
    S8 ymin;
    S8 zmin;
    S8 zmin_dup;
    S8 xmax;
    S8 ymax;
    S8 zmax;
    S8 zmax_dup;
    xVec3 min;
    xVec3 max;
};

extern xQCControl xqc_def_ctrl;

struct xBound;

void xQuickCullInit(xQCControl* ctrl, F32 xmin, F32 ymin, F32 zmin, F32 xmax, F32 ymax, F32 zmax);
void xQuickCullInit(xQCControl* ctrl, const xBox* box);
S32 xQuickCullIsects(const xQCData* a, const xQCData* b);
void xQuickCullForBound(xQCControl* ctrl, xQCData* q, const xBound* b);
void xQuickCullForLine(xQCControl* ctrl, xQCData* q, const xLine3* ln);
void xQuickCullForRay(xQCControl* ctrl, xQCData* q, const xRay3* r);
void xQuickCullForSphere(xQCControl* ctrl, xQCData* q, const xSphere* s);
void xQuickCullForBox(xQCControl* ctrl, xQCData* q, const xBox* box);
void xQuickCullForOBB(xQCControl* ctrl, xQCData* q, const xBox* b, const xMat4x3* m);
void xQuickCullForEverything(xQCData* q);

inline void xQuickCullInit(const xBox* box)
{
    xQuickCullInit(&xqc_def_ctrl, box);
}

inline void xQuickCullForBox(xQCData* q, const xBox* b)
{
    xQuickCullForBox(&xqc_def_ctrl, q, b);
}

inline void xQuickCullForLine(xQCData* q, const xLine3* r)
{
    xQuickCullForLine(&xqc_def_ctrl, q, r);
}

inline void xQuickCullForRay(xQCData* q, const xRay3* r)
{
    xQuickCullForRay(&xqc_def_ctrl, q, r);
}

inline void xQuickCullForBound(xQCData* q, const xBound* b)
{
    xQuickCullForBound(&xqc_def_ctrl, q, b);
}

inline void xQuickCullForSphere(xQCData* q, const xSphere* s)
{
    xQuickCullForSphere(&xqc_def_ctrl, q, s);
}

inline void xQuickCullMerge(xQCData* merged, xQCData* a, xQCData* b)
{
    merged->xmin = MIN(a->xmin, b->xmin);
    merged->ymin = MIN(a->ymin, b->ymin);
    merged->zmin = MIN(a->zmin, b->zmin);
    merged->zmin_dup = merged->zmin;
    merged->xmax = MAX(a->xmax, b->xmax);
    merged->ymax = MAX(a->ymax, b->ymax);
    merged->zmax = MAX(a->zmax, b->zmax);
    merged->zmax_dup = merged->zmax;
}

#endif
