#ifndef XCOLLIDESPHEREPOLYGON_H
#define XCOLLIDESPHEREPOLYGON_H

#include "xMath3.h"
#include "xCollideSweptSphere.h"

struct xCollideSphereToPointResults
{
    F32 dist;
};

struct xCollideSphereToLineSegmentResults
{
    F32 dist;
    xVec3 contact;
};

struct xCollideSphereToPolygonResults
{
    F32 dist;
    xVec3 contact;
    xCollideSphereHitType type;
};

bool xSweptSphereToPoint(const xSweptSphere& sphere, const xVec3& pt, xCollideSphereToPointResults& results);
bool xSweptSphereToLineSement(const xSweptSphere& sphere, const xVec3& segment_start, const xVec3& segment_dir, F32 segment_length, xCollideSphereToLineSegmentResults& results);
bool xSweptSphereToPolygon(const xSweptSphere& sphere, const xPlane& surface, const xCollideProcessedTri::xEdge* edges, S32 num_edges, xCollideSphereToPolygonResults& results);
#if IN_JUL19
bool xSweptSphereToTriangleDoubleSided(const xSweptSphere& sphere, const xCollideProcessedTri& tri, xCollideSphereToPolygonResults& results);
bool TriangleTestSphereToThreePoints(const xSweptSphere& sphere, xCollideSphereToPolygonResults& results, const xVec3& pt0, const xVec3& pt1, const xVec3& pt2);
bool TriangleTestSphereToTwoPoints(const xSweptSphere& sphere, xCollideSphereToPolygonResults& results, const xVec3& pt0, const xVec3& pt1);
#endif

inline bool xSweptSphereToLineSement(const xSweptSphere& sphere, const xCollideLineSegment& segment, xCollideSphereToLineSegmentResults& results)
{
    return xSweptSphereToLineSement(sphere, segment.start, segment.dir, segment.length, results);
}

#endif
