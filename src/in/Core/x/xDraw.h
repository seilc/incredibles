#ifndef XDRAW_H
#define XDRAW_H

#include "xColor.h"
#include "xMath2.h"
#include "xMath3.h"
#include "iDraw.h"

inline void xDrawBegin() { iDrawBegin(); }
inline void xDrawEnd() { iDrawEnd(); }
inline void xDrawCard(RwRaster* raster, const xFRect& src_rect, const xFRect& dst_rect, bool zwrite) {}
inline void xDrawSetColor(xColor color) {}
inline void xDrawLine(const xVec3* a, const xVec3* b) {}
inline void xDrawArrow(const xVec3* a, const xVec3* b, const xVec3* n, bool asRay, F32 length) {}
inline void xDrawArrow(const xVec3* from, const xVec3* dir, bool asRay, F32 length) {}
#if IN_JUL19
inline void xDrawCapsule(const xVec3* start, const xVec3* end, F32 r, U32 lod) {}
#endif
inline void xDrawSphere(const xSphere* sph, U32 flags = 0xC0006) {}
inline void xDrawSphere(const xVec3* center, F32 r, U32 flags = 0xC0006) {}
inline void xDrawBox(const xBox* b, const xMat4x3* mat) {}

#endif
