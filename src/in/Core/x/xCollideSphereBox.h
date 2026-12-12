#ifndef XCOLLIDESPHEREBOX_H
#define XCOLLIDESPHEREBOX_H

#include "xCollideSweptSphere.h"

#if IN_JUL19
S32 xSweptSphereToBox(xSweptSphere* sws, const xBox* box);
#else
S32 xSweptSphereToBox(xSweptSphere& sws, const xBox& box);
#endif
S32 xSweptSphereToOBB(xSweptSphere* sws, const xBox* box, const xMat4x3* mat);

#if !IN_JUL19
inline S32 xSweptSphereToBox(xSweptSphere* sws, const xBox* box)
{
    return xSweptSphereToBox(*sws, *box);
}
#endif

#endif
