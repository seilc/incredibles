#ifndef XCOLLIDESWEPTSPHERE_H
#define XCOLLIDESWEPTSPHERE_H

#include "xCollide.h"
#include "xQuickCull.h"

struct xJSPHeader;
struct xClumpCollBSPTriangle;
struct RpCollTree;
struct xBound;
struct xEnv;
struct xScene;
struct xSweptSphere;

typedef RwBool (*RpCollTreeLeafCB)(RwInt32 numTriangles, RwInt32 triOffset, void* data); // GUESSED NAME

void xSweptSpherePrepare(xSweptSphere& sws, const xVec3& start, const xVec3& dir, F32 dist, F32 radius);
#if IN_JUL19
void xSweptSpherePrepare(xSweptSphere* sws, const xVec3* start, const xVec3* end, F32 radius, bool detect_initial_penetration = false);
#else
void xSweptSpherePrepare(xSweptSphere* sws, const xVec3* start, const xVec3* end, F32 radius);
#endif

#if IN_JUL19
union xiMat4x3Union
{
    xMat4x3 xm;
    RwMatrix im;
};
#endif

struct xSweptSphere
{
    bool detect_initial_penetration;
    bool init_collide;
    xVec3 start;
    xVec3 end;
    F32 radius;
    F32 dist;
#if !IN_JUL19
    xVec3 dir;
#else
    xiMat4x3Union basis;
    xiMat4x3Union invbasis;
#endif
    xBox box;
    xQCData qcd;
#if IN_JUL19
    F32 boxsize;
#endif
    F32 curdist;
#if IN_JUL19
    xVec3 contact;
    // GUESSED NAMES
    bool contactInSphereSpace;
    xVec3 worldSpaceContact;
    bool contactInWorldSpace;
#endif
    U32 oid;
    void* optr;
    xModelInstance* mptr;
#if !IN_JUL19
    xVec3 worldContact;
#endif
    S32 hitIt;
    xVec3 worldPos;
#if IN_JUL19
    xVec3 worldContact;
#endif
    xVec3 worldNormal;
    xVec3 worldTangent;
    xJSPHeader* jsp;
    xClumpCollBSPTriangle* bspTriangle;
    xCollideSphereHitType type;
    xPlane tri_plane;

    xSweptSphere() {}

#if IN_JUL19
    xSweptSphere(const xVec3& start, const xVec3& end, F32 radius, bool detect_initial_penetration = false);
#else
    xSweptSphere(const xVec3& start, const xVec3& end, F32 radius)
    {
        xSweptSpherePrepare(this, &start, &end, radius);
    }
#endif

#if IN_JUL19
    void SetContactWorldSpace(const xVec3& c)
    {
        worldSpaceContact = c;
        contactInSphereSpace = false;
        contactInWorldSpace = true;
    }

    void SetContactWorldSpace()
    {
        contactInSphereSpace = false;
        contactInWorldSpace = true;
    }

    void SetContactSphereSpace()
    {
        contactInSphereSpace = true;
        contactInWorldSpace = false;
    }

    void SetContactSphereSpace(const xVec3& c)
    {
        contact = c;
        contactInSphereSpace = true;
        contactInWorldSpace = false;
    }
#endif
};

struct SphereCollisionResults
{
    xVec3 tested_dir;
    F32 dist;
    S32 collisionFlags;
    xVec3 contact;
    xVec3 normal;
    F32 colliding_sphere_raidus;
    U32 oid;
    void* optr;
    xModelInstance* mptr;
    xJSPHeader* jsp;
    xClumpCollBSPTriangle* bspTriangle;
    xCollideSphereHitType hit_triangle_type;
    xPlane tri_plane;
    S32 sphere_index;
};

struct xCollideLineSegment
{
    xVec3 start;
    xVec3 dir;
    F32 length;
};

struct xCollideProcessedTri
{
    struct xEdge
    {
        xCollideLineSegment segment;
        xPlane edge;
    };

    xPlane surface;
    xEdge edges[3];
};

void xSweptSphereDetectInitialPenetration(xSweptSphere& sws);
void xSweptSphereResetCollision(xSweptSphere* sws);
void xSweptSphereGetResults(xSweptSphere* sws);
S32 xSweptSphereToEnv(xSweptSphere* sws, xEnv* env);
void RpCollTreeForAllCapsuleIntsec(RpCollTree* tree, RwLine* line, RwReal radius, RpCollTreeLeafCB callBack, void* data);
S32 xSweptSphereToModel(xSweptSphere* sws, RpAtomic* model, const RwMatrix* mat);
S32 xSweptSphereToSphere(xSweptSphere& sws, const xVec3& center, F32 radius);
S32 xSweptSphereToBound(xSweptSphere* sws, const xBound* bound);
S32 xSweptSphereToEnt(xSweptSphere* sws, xEnt* ent);
S32 xSweptSphereToEnt(xSweptSphere* sws, xEnt* ent, xRay3* ray);
S32 xSweptSphereToScene(xSweptSphere* sws, xScene* sc, xEnt* mover, U8 collType, S32 penby);
S32 xSweptSphereToNonMoving(xSweptSphere* sws, xScene* sc, xEnt* mover, U8 collType, S32 penby);
S32 xSweptSphereToStatDyn(xSweptSphere* sws, xScene* sc, xEnt* mover, U8 collType, S32 penby);
S32 xSweptSphereToNPC(xSweptSphere* sws, xScene* sc, xEnt* mover, U8 collType, S32 penby = 0);

#if IN_JUL19
S32 xSweptSphereToSphere(xSweptSphere* sws, const xSphere* sph);
#else
inline S32 xSweptSphereToSphere(xSweptSphere* sws, const xSphere* sph)
{
    return xSweptSphereToSphere(*sws, sph->center, sph->r);
}
#endif

#endif
