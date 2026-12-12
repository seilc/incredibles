#include "xCommon.h"
#include "xCollideSphereBox.h"

#include "xCollideSpherePolygon.h"

#if IN_JUL19
namespace {
    inline void xSweptSphereBoxFillFromCollision(xSweptSphere* sws, const xCollis* coll)
    {
        sws->init_collide = true;
        sws->worldPos = sws->start;
        sws->worldNormal = coll->norm;
        sws->worldContact = coll->tohit + sws->start;
        sws->optr = coll->optr;
        sws->mptr = coll->mptr;
        sws->oid = coll->oid;
    }
}

S32 xSweptSphereToBox(xSweptSphere* sws, const xBox* box)
{
    return xSweptSphereToOBB(sws, box, NULL);
}
#else
namespace {
    struct xBoxFace
    {
        xPlane surface;
        xCollideProcessedTri::xEdge edges[4];
    };

    inline S32 xSweptSphereToBoxInside(xSweptSphere& sphere, const xBox& box)
    {
        xVec3 box_center;
        xVec3Init(box_center, 0.5f * (box.upper.x + box.lower.x), 0.5f * (box.upper.y + box.lower.y), 0.5f * (box.upper.z + box.lower.z));

        F32 box_radius = xabs(sphere.start.x - box_center.x) + xabs(sphere.start.y - box_center.y) + xabs(sphere.start.z - box_center.z);
        if (box_radius < 0.1f) box_radius = 0.1f;

        return xSweptSphereToSphere(sphere, box_center, box_radius);
    }

    xBoxFace box_faces[6] =
    {
        {
            { { 0.0f, 1.0f, 0.0f }, 0.0f },
            {
                { { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, -1.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, 0.0f }, { { 1.0f, 0.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, 1.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, 0.0f }, { { -1.0f, 0.0f, 0.0f }, 0.0f } },
            },
        },
        {
            { { 0.0f, 0.0f, 1.0f }, 0.0f },
            {
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 0.0f }, { { -1.0f, 0.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, 1.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 0.0f }, { { 1.0f, 0.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, -1.0f, 0.0f }, 0.0f } },
            },
        },
        {
            { { 1.0f, 0.0f, 0.0f }, 0.0f },
            {
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, 0.0f }, { { 0.0f, -1.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, 1.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, 0.0f }, { { 0.0f, 1.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, -1.0f }, 0.0f } },
            },
        },
        {
            { { 0.0f, -1.0f, 0.0f }, 0.0f },
            {
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, 0.0f }, { { -1.0f, 0.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, 1.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, 0.0f }, { { 1.0f, 0.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, -1.0f }, 0.0f } },
            },
        },
        {
            { { 0.0f, 0.0f, -1.0f }, 0.0f },
            {
                { { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, -1.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 0.0f }, { { 1.0f, 0.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 0.0f }, { { 0.0f, 1.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 0.0f }, { { -1.0f, 0.0f, 0.0f }, 0.0f } },
            },
        },
        {
            { { -1.0f, 0.0f, 0.0f }, 0.0f },
            {
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, -1.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, 0.0f }, { { 0.0f, 1.0f, 0.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 0.0f }, { { 0.0f, 0.0f, 1.0f }, 0.0f } },
                { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, 0.0f }, { { 0.0f, -1.0f, 0.0f }, 0.0f } },
            },
        },
    };

    xCollideProcessedTri::xEdge* box_edges[6][6] =
    {
        { NULL, &box_faces[0].edges[2], &box_faces[0].edges[1], NULL, &box_faces[0].edges[0], &box_faces[0].edges[3] },
        { &box_faces[1].edges[1], NULL, &box_faces[1].edges[2], &box_faces[1].edges[3], NULL, &box_faces[1].edges[0] },
        { &box_faces[2].edges[2], &box_faces[2].edges[1], NULL, &box_faces[2].edges[0], &box_faces[2].edges[3], NULL },
        { NULL, &box_faces[3].edges[1], &box_faces[3].edges[2], NULL, &box_faces[3].edges[3], &box_faces[3].edges[0] },
        { &box_faces[4].edges[2], NULL, &box_faces[4].edges[1], &box_faces[4].edges[0], NULL, &box_faces[4].edges[3] },
        { &box_faces[5].edges[1], &box_faces[5].edges[2], NULL, &box_faces[5].edges[3], &box_faces[5].edges[0], NULL },
    };

    template <S32 A>
    inline void fill(xBoxFace& face, const xBox& box)
    {
    }

    template <>
    inline void fill<0>(xBoxFace& face, const xBox& box)
    {
        face.surface.d = box.upper.y;
        face.edges[0].segment.start.assign(box.lower.x, box.upper.y, box.lower.z);
        face.edges[1].segment.start.assign(box.upper.x, box.upper.y, box.lower.z);
        face.edges[2].segment.start.assign(box.upper.x, box.upper.y, box.upper.z);
        face.edges[3].segment.start.assign(box.lower.x, box.upper.y, box.upper.z);

        face.edges[0].segment.length = face.edges[2].segment.length = box.upper.x - box.lower.x;
        face.edges[1].segment.length = face.edges[3].segment.length = box.upper.z - box.lower.z;

        face.edges[0].edge.d = -box.lower.z;
        face.edges[1].edge.d = box.upper.x;
        face.edges[2].edge.d = box.upper.z;
        face.edges[3].edge.d = -box.lower.x;
    }

    template <>
    inline void fill<1>(xBoxFace& face, const xBox& box)
    {
        face.surface.d = box.upper.z;
        face.edges[0].segment.start.assign(box.lower.x, box.lower.y, box.upper.z);
        face.edges[1].segment.start.assign(box.lower.x, box.upper.y, box.upper.z);
        face.edges[2].segment.start.assign(box.upper.x, box.upper.y, box.upper.z);
        face.edges[3].segment.start.assign(box.upper.x, box.lower.y, box.upper.z);

        face.edges[0].segment.length = face.edges[2].segment.length = box.upper.y - box.lower.y;
        face.edges[1].segment.length = face.edges[3].segment.length = box.upper.y - box.lower.y;

        face.edges[0].edge.d = -box.lower.x;
        face.edges[1].edge.d = box.upper.y;
        face.edges[2].edge.d = box.upper.x;
        face.edges[3].edge.d = -box.lower.y;
    }

    template <>
    inline void fill<2>(xBoxFace& face, const xBox& box)
    {
        face.surface.d = box.upper.x;
        face.edges[0].segment.start.assign(box.upper.x, box.lower.y, box.lower.z);
        face.edges[1].segment.start.assign(box.upper.x, box.lower.y, box.upper.z);
        face.edges[2].segment.start.assign(box.upper.x, box.upper.y, box.upper.z);
        face.edges[3].segment.start.assign(box.upper.x, box.upper.y, box.lower.z);

        face.edges[0].segment.length = face.edges[2].segment.length = box.upper.z - box.lower.z;
        face.edges[1].segment.length = face.edges[3].segment.length = box.upper.y - box.lower.y;

        face.edges[0].edge.d = -box.lower.y;
        face.edges[1].edge.d = box.upper.z;
        face.edges[2].edge.d = box.upper.y;
        face.edges[3].edge.d = -box.lower.z;
    }

    template <>
    inline void fill<3>(xBoxFace& face, const xBox& box)
    {
        face.surface.d = -box.lower.y;
        face.edges[0].segment.start.assign(box.lower.x, box.lower.y, box.lower.z);
        face.edges[1].segment.start.assign(box.lower.x, box.lower.y, box.upper.z);
        face.edges[2].segment.start.assign(box.upper.x, box.lower.y, box.upper.z);
        face.edges[3].segment.start.assign(box.upper.x, box.lower.y, box.lower.z);

        face.edges[0].segment.length = face.edges[2].segment.length = box.upper.z - box.lower.z;
        face.edges[1].segment.length = face.edges[3].segment.length = box.upper.x - box.lower.x;

        face.edges[0].edge.d = -box.lower.x;
        face.edges[1].edge.d = box.upper.z;
        face.edges[2].edge.d = box.upper.x;
        face.edges[3].edge.d = -box.lower.z;
    }

    template <>
    inline void fill<4>(xBoxFace& face, const xBox& box)
    {
        face.surface.d = -box.lower.z;
        face.edges[0].segment.start.assign(box.lower.x, box.lower.y, box.lower.z);
        face.edges[1].segment.start.assign(box.upper.x, box.lower.y, box.lower.z);
        face.edges[2].segment.start.assign(box.upper.x, box.upper.y, box.lower.z);
        face.edges[3].segment.start.assign(box.lower.x, box.upper.y, box.lower.z);

        face.edges[0].segment.length = face.edges[2].segment.length = box.upper.x - box.lower.x;
        face.edges[1].segment.length = face.edges[3].segment.length = box.upper.y - box.lower.y;

        face.edges[0].edge.d = -box.lower.y;
        face.edges[1].edge.d = box.upper.x;
        face.edges[2].edge.d = box.upper.y;
        face.edges[3].edge.d = -box.lower.x;
    }

    template <>
    inline void fill<5>(xBoxFace& face, const xBox& box)
    {
        face.surface.d = -box.lower.x;
        face.edges[0].segment.start.assign(box.lower.x, box.lower.y, box.lower.z);
        face.edges[1].segment.start.assign(box.lower.x, box.upper.y, box.lower.z);
        face.edges[2].segment.start.assign(box.lower.x, box.upper.y, box.upper.z);
        face.edges[3].segment.start.assign(box.lower.x, box.lower.y, box.upper.z);

        face.edges[0].segment.length = face.edges[2].segment.length = box.upper.y - box.lower.y;
        face.edges[1].segment.length = face.edges[3].segment.length = box.upper.z - box.lower.z;

        face.edges[0].edge.d = -box.lower.z;
        face.edges[1].edge.d = box.upper.y;
        face.edges[2].edge.d = box.upper.z;
        face.edges[3].edge.d = -box.lower.y;
    }

    template <S32 A>
    bool check_moving_away(const xVec3& dir);

    template <> inline bool check_moving_away<0>(const xVec3& dir) { return dir.y >= -0.0001f; }

    template <> inline bool check_moving_away<3>(const xVec3& dir) { return dir.y <= 0.0001f; }

    template <> inline bool check_moving_away<2>(const xVec3& dir) { return dir.x >= -0.0001f; }

    template <> inline bool check_moving_away<5>(const xVec3& dir) { return dir.x <= 0.0001f; }

    template <> inline bool check_moving_away<1>(const xVec3& dir) { return dir.z >= -0.0001f; }

    template <> inline bool check_moving_away<4>(const xVec3& dir) { return dir.z <= 0.0001f; }

    template <S32 A>
    S32 xSweptSphereToBoxFaces(xSweptSphere& sphere, const xBox& box)
    {
        fill<A>(box_faces[A], box);

        xCollideSphereToPolygonResults results;
        if (xSweptSphereToPolygon(sphere, box_faces[A].surface, box_faces[A].edges, 4, results) == true) {
            sphere.worldContact = results.contact;
            sphere.curdist = results.dist;
            return TRUE;
        }

        return FALSE;
    }

    template <S32 A, S32 B>
    inline bool check_against_first_side(xSweptSphere& sphere, const xBox& box)
    {
        fill<A>(box_faces[A], box);

        xCollideProcessedTri::xEdge* edge = box_edges[A][B];

        xVec3 to_sphere;
        xVec3Sub(to_sphere, sphere.start, edge->segment.start);

        xVec3 path_perp;
        path_perp.cross(to_sphere, edge->segment.dir);

        return path_perp.dot(sphere.dir) <= 0.0f;
    }

    template <S32 A, S32 B>
    inline S32 xSweptSphereToBoxFaces(xSweptSphere& sphere, const xBox& box)
    {
        if (check_moving_away<A>(sphere.dir) == true) {
            return xSweptSphereToBoxFaces<B>(sphere, box);
        }

        if (check_moving_away<B>(sphere.dir) == true) {
            return xSweptSphereToBoxFaces<A>(sphere, box);
        }

        if (check_against_first_side<A, B>(sphere, box) == true) {
            return xSweptSphereToBoxFaces<A>(sphere, box);
        } else {
            return xSweptSphereToBoxFaces<B>(sphere, box);
        }
    }

    template <S32 A, S32 B, S32 C>
    inline S32 xSweptSphereToBoxFaces(xSweptSphere& sphere, const xBox& box)
    {
        if (check_moving_away<A>(sphere.dir) == true) {
            return xSweptSphereToBoxFaces<B, C>(sphere, box);
        }

        if (check_moving_away<B>(sphere.dir) == true) {
            return xSweptSphereToBoxFaces<A, C>(sphere, box);
        }

        if (check_against_first_side<A, B>(sphere, box) == true) {
            return xSweptSphereToBoxFaces<A, C>(sphere, box);
        } else {
            return xSweptSphereToBoxFaces<B, C>(sphere, box);
        }
    }
}

S32 xSweptSphereToBox(xSweptSphere& sws, const xBox& box)
{
    if (sws.dist <= 0.0f || sws.curdist <= 0.0f) {
        return FALSE;
    }

    if (sws.start.y >= box.upper.y + 0.001f) {
        if (sws.start.x >= box.upper.x + 0.001f) {
            if (sws.start.z >= box.upper.z + 0.001f) {
                return xSweptSphereToBoxFaces<2, 0, 1>(sws, box);
            }

            if (sws.start.z <= box.lower.z - 0.001f) {
                return xSweptSphereToBoxFaces<2, 0, 4>(sws, box);
            }

            return xSweptSphereToBoxFaces<2, 0>(sws, box);
        }

        if (sws.start.x <= box.lower.x - 0.001f) {
            if (sws.start.z >= box.upper.z + 0.001f) {
                return xSweptSphereToBoxFaces<5, 0, 1>(sws, box);
            }

            if (sws.start.z <= box.lower.z - 0.001f) {
                return xSweptSphereToBoxFaces<5, 0, 4>(sws, box);
            }

            return xSweptSphereToBoxFaces<5, 0>(sws, box);
        }

        if (sws.start.z >= box.upper.z + 0.001f) {
            return xSweptSphereToBoxFaces<0, 1>(sws, box);
        }

        if (sws.start.z <= box.lower.z - 0.001f) {
            return xSweptSphereToBoxFaces<0, 4>(sws, box);
        }

        if (check_moving_away<0>(sws.dir) == true) {
            return FALSE;
        }

        return xSweptSphereToBoxFaces<0>(sws, box);
    }

    if (sws.start.y <= box.lower.y - 0.001f) {
        if (sws.start.x >= box.upper.x + 0.001f) {
            if (sws.start.z >= box.upper.z + 0.001f) {
                return xSweptSphereToBoxFaces<2, 3, 1>(sws, box);
            }

            if (sws.start.z <= box.lower.z - 0.001f) {
                return xSweptSphereToBoxFaces<2, 3, 4>(sws, box);
            }

            return xSweptSphereToBoxFaces<2, 3>(sws, box);
        }

        if (sws.start.x <= box.lower.x - 0.001f) {
            if (sws.start.z >= box.upper.z + 0.001f) {
                return xSweptSphereToBoxFaces<5, 3, 1>(sws, box);
            }

            if (sws.start.z <= box.lower.z - 0.001f) {
                return xSweptSphereToBoxFaces<5, 3, 4>(sws, box);
            }

            return xSweptSphereToBoxFaces<5, 3>(sws, box);
        }

        if (sws.start.z >= box.upper.z + 0.001f) {
            return xSweptSphereToBoxFaces<3, 1>(sws, box);
        }

        if (sws.start.z <= box.lower.z - 0.001f) {
            return xSweptSphereToBoxFaces<3, 4>(sws, box);
        }

        if (check_moving_away<3>(sws.dir) == true) {
            return FALSE;
        }

        return xSweptSphereToBoxFaces<3>(sws, box);
    }

    if (sws.start.x >= box.upper.x + 0.001f) {
        if (sws.start.z >= box.upper.z + 0.001f) {
            return xSweptSphereToBoxFaces<2, 1>(sws, box);
        }

        if (sws.start.z <= box.lower.z - 0.001f) {
            return xSweptSphereToBoxFaces<2, 4>(sws, box);
        }

        if (check_moving_away<2>(sws.dir) == true) {
            return FALSE;
        }

        return xSweptSphereToBoxFaces<2>(sws, box);
    }

    if (sws.start.x <= box.lower.x - 0.001f) {
        if (sws.start.z >= box.upper.z + 0.001f) {
            return xSweptSphereToBoxFaces<5, 1>(sws, box);
        }

        if (sws.start.z <= box.lower.z - 0.001f) {
            return xSweptSphereToBoxFaces<5, 4>(sws, box);
        }

        if (check_moving_away<5>(sws.dir) == true) {
            return FALSE;
        }

        return xSweptSphereToBoxFaces<5>(sws, box);
    }

    if (sws.start.z >= box.upper.z + 0.001f) {
        if (check_moving_away<1>(sws.dir) == true) {
            return FALSE;
        }

        return xSweptSphereToBoxFaces<1>(sws, box);
    }

    if (sws.start.z <= box.lower.z - 0.001f) {
        if (check_moving_away<4>(sws.dir) == true) {
            return FALSE;
        }

        return xSweptSphereToBoxFaces<4>(sws, box);
    }

    return xSweptSphereToBoxInside(sws, box);
}
#endif

S32 xSweptSphereToOBB(xSweptSphere* sws, const xBox* box, const xMat4x3* mat)
{
#if IN_JUL19
    S32 i;

    if (!sws->dist) {
        return FALSE;
    }

    if (sws->detect_initial_penetration) {
        xCollis coll; // GUESSED NAME
        coll.optr = NULL;
        coll.mptr = NULL;
        coll.flags = k_HIT_CALC_NORM | k_HIT_CALC_TOHIT;

        xSphere sph; // GUESSED NAME
        sph.center = sws->start;
        sph.r = sws->radius;

        if (xSphereHitsOBB(&sph, box, mat, &coll)) {
            xSweptSphereBoxFillFromCollision(sws, &coll);
            return TRUE;
        }
    }

    F32 dx = box->upper.x - box->lower.x;
    F32 dy = box->upper.y - box->lower.y;
    F32 dz = box->upper.z - box->lower.z;

    xMat4x3 tmpmat;
    const xMat4x3* boxinvbasis;
    if (mat) {
        xMat4x3Mul(&tmpmat, mat, &sws->invbasis.xm);
        boxinvbasis = &tmpmat;
    } else {
        boxinvbasis = &sws->invbasis.xm;
    }

    xVec3 boxPos, boxaX, boxaY, boxaZ;
    boxaX.x = dx * boxinvbasis->right.x;
    boxaX.y = dx * boxinvbasis->right.y;
    boxaX.z = dx * boxinvbasis->right.z;
    boxaY.x = dy * boxinvbasis->up.x;
    boxaY.y = dy * boxinvbasis->up.y;
    boxaY.z = dy * boxinvbasis->up.z;
    boxaZ.x = dz * boxinvbasis->at.x;
    boxaZ.y = dz * boxinvbasis->at.y;
    boxaZ.z = dz * boxinvbasis->at.z;
    xMat4x3Toworld(&boxPos, boxinvbasis, &box->lower);

    if (boxaX.z < 0.0f) {
        xVec3AddToMacro(&boxPos, &boxaX);
        boxaX.x = -boxaX.x;
        boxaX.y = -boxaX.y;
        boxaX.z = -boxaX.z;
    }

    if (boxaY.z < 0.0f) {
        xVec3AddToMacro(&boxPos, &boxaY);
        boxaY.x = -boxaY.x;
        boxaY.y = -boxaY.y;
        boxaY.z = -boxaY.z;
    }

    if (boxaZ.z < 0.0f) {
        xVec3AddToMacro(&boxPos, &boxaZ);
        boxaZ.x = -boxaZ.x;
        boxaZ.y = -boxaZ.y;
        boxaZ.z = -boxaZ.z;
    }

    F32 rad = sws->radius;
    F32 radsqr = xsqr(rad);
    F32 daX = v3dot(boxaX., boxPos.);
    F32 daY = v3dot(boxaY., boxPos.);
    F32 daZ = v3dot(boxaZ., boxPos.);
    xVec3 boxNorm, boxA1, boxA2;
    S32 quadfound = 0;
    F32 boxPlaneDepth, d1, d2;

    if (boxaX.z > 0.00001f) {
        boxPlaneDepth = daX / boxaX.z;
        d1 = boxPlaneDepth * boxaY.z - daY;
        d2 = boxPlaneDepth * boxaZ.z - daZ;
        if (d1 >= 0.0f && d2 >= 0.0f) {
            quadfound = 1;
        }
    } else if (daX > 0.0f) {
        quadfound = 1;
    }

    if (quadfound) {
        boxNorm.x = -boxaX.x;
        boxNorm.y = -boxaX.y;
        boxNorm.z = -boxaX.z;
        boxA1 = boxaY;
        boxA2 = boxaZ;
    } else {
        if (boxaY.z > 0.00001f) {
            boxPlaneDepth = daY / boxaY.z;
            d1 = boxPlaneDepth * boxaX.z - daX;
            d2 = boxPlaneDepth * boxaZ.z - daZ;
            if (d1 >= 0.0f && d2 >= 0.0f) {
                quadfound = 1;
            }
        } else if (daY > 0.0f) {
            quadfound = 1;
        }

        if (quadfound) {
            boxNorm.x = -boxaY.x;
            boxNorm.y = -boxaY.y;
            boxNorm.z = -boxaY.z;
            boxA1 = boxaX;
            boxA2 = boxaZ;
        } else {
            if (boxaZ.z > 0.00001f) {
                boxPlaneDepth = daZ / boxaZ.z;
                d1 = boxPlaneDepth * boxaX.z - daX;
                d2 = boxPlaneDepth * boxaY.z - daY;
                if (d1 >= 0.0f && d2 >= 0.0f) {
                    quadfound = 1;
                }
            } else if (daZ > 0.0f) {
                quadfound = 1;
            }

            if (quadfound) {
                boxNorm.x = -boxaZ.x;
                boxNorm.y = -boxaZ.y;
                boxNorm.z = -boxaZ.z;
                boxA1 = boxaX;
                boxA2 = boxaY;
            } else {
                F32 distzsqr = radsqr - xsqr(boxPos.x) - xsqr(boxPos.y);
                if (distzsqr <= 0.0f) {
                    return FALSE;
                }

                F32 testdist = boxPos.z - xsqrt(distzsqr);
                if (testdist >= sws->curdist) {
                    return FALSE;
                }

                if (testdist <= -rad) {
                    return FALSE;
                }

                sws->curdist = testdist;
                sws->SetContactSphereSpace(boxPos);
                return TRUE;
            }
        }
    }

    xVec3Normalize(&boxNorm, &boxNorm);

    if (xabs(boxNorm.z) > 0.001f) {
        F32 invZ = 1.0f / boxNorm.z;
        F32 testdist = invZ * v3dot(boxNorm., boxPos.) - xabs(rad * invZ);
        if (testdist >= sws->curdist) {
            return FALSE;
        }

        if (testdist <= -rad) {
            return FALSE;
        }

        d1 = testdist * boxA1.z - v3dot(boxA1., boxPos.);
        d2 = testdist * boxA2.z - v3dot(boxA2., boxPos.);
        if (d1 >= 0.0f && d2 >= 0.0f && d1 <= v3dot(boxA1., boxA1.) && d2 <= v3dot(boxA2., boxA2.)) {
            sws->curdist = testdist;
            sws->contact.x = -rad * boxNorm.x;
            sws->contact.y = -rad * boxNorm.y;
            sws->contact.z = testdist - rad * boxNorm.z;
            sws->SetContactSphereSpace();
            return TRUE;
        }
    }

    S32 edge_contact_found = -1;
    S32 vert_contact_found = -1;
    F32 edge_contact_lerp = 0.0f;

    xVec3 xform[5];
    xform[0].x = boxPos.x;
    xform[0].y = boxPos.y;
    xform[0].z = boxPos.z;
    xVec3AddMacro(&xform[1], &boxPos, &boxA1);
    xform[2].x = boxA2.x + (boxPos.x + boxA1.x);
    xform[2].y = boxA2.y + (boxPos.y + boxA1.y);
    xform[2].z = boxA2.z + (boxPos.z + boxA1.z);
    xVec3AddMacro(&xform[3], &boxPos, &boxA2);
    xform[4] = xform[0];

    xVec3 pt;
    for (i = 0; i < 4; i++) {
        pt = xform[i];

        {
            xVec3 uu;
            xVec3SubMacro(&uu, &xform[i + 1], &xform[i]);

            F32 magNsqr = xsqr(uu.x) + xsqr(uu.y);
            if (magNsqr < 0.001f) goto vertex;

            F32 dsqr = xsqr(pt.y * uu.x - pt.x * uu.y) / magNsqr;
            if (dsqr >= radsqr) continue;

            xVec3 cyl;
            cyl.x = -uu.x * uu.z;
            cyl.y = -uu.y * uu.z;
            cyl.z = magNsqr;

            F32 ulen;
            xsqrtfast(ulen, v3dot(cyl., cyl.));
            if (ulen < 0.000001f) goto vertex;

            ulen = 1.0f / ulen;
            xVec3SMulByMacro(&cyl, ulen);
            if (cyl.z < 0.000001f) goto vertex;

            F32 testdist = (1.0f / cyl.z) * (v3dot(cyl., pt.) - xsqrt(radsqr - dsqr));
            if (testdist >= sws->curdist) continue;
            if (testdist <= -rad) goto vertex;

            F32 magCsqr = magNsqr + xsqr(uu.z);
            F32 edgedot = -pt.x * uu.x - pt.y * uu.y + uu.z * (testdist - pt.z);
            if (edgedot <= 0.0f) goto vertex;
            if (edgedot >= magCsqr) goto vertex;

            edge_contact_lerp = edgedot / magCsqr;
            sws->curdist = testdist;
            edge_contact_found = i;
            vert_contact_found = -1;
        }

    vertex:
        F32 distzsqr = radsqr - xsqr(xform[i].x) - xsqr(xform[i].y);
        if (distzsqr <= 0.0f) continue;

        F32 testdist = pt.z - xsqrt(distzsqr);
        if (testdist >= sws->curdist) continue;
        if (testdist <= -rad) continue;

        sws->curdist = testdist;
        vert_contact_found = i;
        edge_contact_found = -1;
    }

    if (vert_contact_found >= 0) {
        sws->contact = xform[vert_contact_found];
        sws->SetContactSphereSpace();
        return TRUE;
    }

    if (edge_contact_found >= 0) {
        F32 invlerp = 1.0f - edge_contact_lerp;
        sws->contact.x = invlerp * xform[edge_contact_found].x + edge_contact_lerp * xform[edge_contact_found + 1].x;
        sws->contact.y = invlerp * xform[edge_contact_found].y + edge_contact_lerp * xform[edge_contact_found + 1].y;
        sws->contact.z = invlerp * xform[edge_contact_found].z + edge_contact_lerp * xform[edge_contact_found + 1].z;
        sws->SetContactSphereSpace();
        return TRUE;
    }

    return FALSE;
#else
    if (sws->dist <= 0.0f || sws->curdist <= 0.0f) {
        return FALSE;
    }

    xVec3 old_start = sws->start;
    xVec3 old_end = sws->end;
    xVec3 old_dir = sws->dir;
    F32 old_dist = sws->dist;
    F32 box_scale = mat->at.length();
    xMat4x3Tolocal(&sws->start, mat, &old_start);
    xMat4x3Tolocal(&sws->end, mat, &old_end);

    xVec3Sub(sws->dir, sws->end, sws->start);
    sws->dist = xVec3NormalizeSafe(sws->dir);

    if (sws->dist == 0.0f) {
        sws->start = old_start;
        sws->end = old_end;
        sws->dir = old_dir;
        sws->dist = old_dist;
        return FALSE;
    }

    F32 old_radius = sws->radius;
    F32 old_curdist = sws->curdist;
    sws->radius /= box_scale;
    sws->curdist /= box_scale;

    F32 initial_scaled_curdist = sws->curdist;

    S32 got_collision = xSweptSphereToBox(sws, box);
    if (got_collision) {
        xVec3 collide_point = sws->worldContact;
        xMat4x3Toworld(&sws->worldContact, mat, &collide_point);
    }

    sws->start = old_start;
    sws->end = old_end;
    sws->dir = old_dir;
    sws->radius = old_radius;
    sws->dist = old_dist;

    if (sws->curdist < initial_scaled_curdist) {
        sws->curdist *= box_scale;
    } else {
        sws->curdist = old_curdist;
    }

    return got_collision;
#endif
}
