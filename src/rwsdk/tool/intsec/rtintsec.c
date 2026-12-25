#include "rtintsec.h"
#include "rpdbgerr.h"

// GUESSED NAMES
enum RtIntsecBBoxSide
{
    rtINTSECXSUP = 0x01,
    rtINTSECXINF = 0x02,
    rtINTSECYSUP = 0x04,
    rtINTSECYINF = 0x08,
    rtINTSECZSUP = 0x10,
    rtINTSECZINF = 0x20,
};

#define rtREALASINT(_real) (*(const RwInt32*)&(_real)) // GUESSED NAME

// GUESSED NAME
#define rtINTSECSPHEREAXISTEST(_a, _b, _c, _radius)                                       \
    {                                                                                     \
        RwInt32 n;                                                                        \
                                                                                          \
        n = (rtREALASINT(_a) >> 31) + (rtREALASINT(_b) >> 31) + (rtREALASINT(_c) >> 31);  \
        if (n == 0)                                                                       \
        {                                                                                 \
            RwReal r1, r2, r3;                                                            \
                                                                                          \
            r1 = (_a) - (_radius);                                                        \
            r2 = (_b) - (_radius);                                                        \
            r3 = (_c) - (_radius);                                                        \
            if ((rtREALASINT(r1) | rtREALASINT(r2) | rtREALASINT(r3)) >= 0)               \
            {                                                                             \
                RWRETURN(FALSE);                                                          \
            }                                                                             \
        }                                                                                 \
        else if (n == -3)                                                                 \
        {                                                                                 \
            RwReal r1, r2, r3;                                                            \
                                                                                          \
            r1 = (_a) + (_radius);                                                        \
            r2 = (_b) + (_radius);                                                        \
            r3 = (_c) + (_radius);                                                        \
            if ((rtREALASINT(r1) & rtREALASINT(r2) & rtREALASINT(r3)) < 0)                \
            {                                                                             \
                RWRETURN(FALSE);                                                          \
            }                                                                             \
        }                                                                                 \
    }

// GUESSED NAME
#define rtINTSECBBOXCLASSIFY(_bbox, _v)                                                           \
    (((_v)->x > (_bbox)->sup.x ? rtINTSECXSUP : ((_v)->x < (_bbox)->inf.x ? rtINTSECXINF : 0)) |  \
     ((_v)->y > (_bbox)->sup.y ? rtINTSECYSUP : ((_v)->y < (_bbox)->inf.y ? rtINTSECYINF : 0)) |  \
     ((_v)->z > (_bbox)->sup.z ? rtINTSECZSUP : ((_v)->z < (_bbox)->inf.z ? rtINTSECZINF : 0)))

// GUESSED NAME
#define rtINTSECBBOXFACETEST(_plane, _del, _hi, _lo, _x, _y, _z)               \
    {                                                                          \
        RwReal tmp;                                                            \
                                                                               \
        tmp = (_plane)._x * (_del)._y;                                         \
        if ((_del)._x < 0.0f)                                                  \
        {                                                                      \
            if (tmp < (_lo)._y * (_del)._x && tmp > (_hi)._y * (_del)._x)      \
            {                                                                  \
                tmp = (_plane)._x * (_del)._z;                                 \
                if (tmp < (_lo)._z * (_del)._x && tmp > (_hi)._z * (_del)._x)  \
                {                                                              \
                    RWRETURN(TRUE);                                            \
                }                                                              \
            }                                                                  \
        }                                                                      \
        else                                                                   \
        {                                                                      \
            if (tmp > (_lo)._y * (_del)._x && tmp < (_hi)._y * (_del)._x)      \
            {                                                                  \
                tmp = (_plane)._x * (_del)._z;                                 \
                if (tmp > (_lo)._z * (_del)._x && tmp < (_hi)._z * (_del)._x)  \
                {                                                              \
                    RWRETURN(TRUE);                                            \
                }                                                              \
            }                                                                  \
        }                                                                      \
    }

// GUESSED NAME
#define rtINTSECBBOXEDGETEST(_bbox, _start, _end, _test)     \
    {                                                        \
        RwV3d del, hi, lo;                                   \
                                                             \
        RwV3dSub(&del, _end, _start);                        \
        RwV3dSub(&hi, _start, &(_bbox)->inf);                \
        RwV3dSub(&lo, _start, &(_bbox)->sup);                \
                                                             \
        if ((_test) & rtINTSECXSUP)                          \
            rtINTSECBBOXFACETEST(lo, del, hi, lo, x, y, z);  \
        if ((_test) & rtINTSECXINF)                          \
            rtINTSECBBOXFACETEST(hi, del, hi, lo, x, y, z);  \
        if ((_test) & rtINTSECYSUP)                          \
            rtINTSECBBOXFACETEST(lo, del, hi, lo, y, z, x);  \
        if ((_test) & rtINTSECYINF)                          \
            rtINTSECBBOXFACETEST(hi, del, hi, lo, y, z, x);  \
        if ((_test) & rtINTSECZSUP)                          \
            rtINTSECBBOXFACETEST(lo, del, hi, lo, z, x, y);  \
        if ((_test) & rtINTSECZINF)                          \
            rtINTSECBBOXFACETEST(hi, del, hi, lo, z, x, y);  \
    }

RwBool RtIntersectionLineTriangle(const RwV3d* lineStart, const RwV3d* lineDelta, const RwV3d* v0, const RwV3d* v1, const RwV3d* v2, RwReal* distance)
{
    RwBool result;

    RWFUNCTION("RtIntersectionLineTriangle");
    RWASSERT(lineStart);
    RWASSERT(lineDelta);
    RWASSERT(v0);
    RWASSERT(v1);
    RWASSERT(v2);
    RWASSERT(distance);

    RtIntersectionLineTriangleMacro(result, lineStart, lineDelta, v0, v1, v2, distance);

    RWRETURN(result);
}

RwBool RtIntersectionSphereTriangle(const RwSphere* sphere, const RwV3d* v0, const RwV3d* v1, const RwV3d* v2, RwV3d* normal, RwReal* distance)
{
    RwV3d vc0, vc1, vc2;
    RwV3d vAtoB, vN;
    RwReal nDotN, distToPlane, sphereRadiusSquared;
    RwV3d vTmp, vTmp2;
    RwReal length2, factor = 0.0f;

    RWFUNCTION("RtIntersectionSphereTriangle");
    RWASSERT_L(198, sphere);
    RWASSERT_L(199, normal);
    RWASSERT_L(200, v0);
    RWASSERT_L(201, v1);
    RWASSERT_L(202, v2);
    RWASSERT_L(203, distance);

    RwV3dSub(&vc0, v0, &sphere->center);
    RwV3dSub(&vc1, v1, &sphere->center);
    RwV3dSub(&vc2, v2, &sphere->center);

    rtINTSECSPHEREAXISTEST(vc0.x, vc1.x, vc2.x, sphere->radius);
    rtINTSECSPHEREAXISTEST(vc0.y, vc1.y, vc2.y, sphere->radius);
    rtINTSECSPHEREAXISTEST(vc0.z, vc1.z, vc2.z, sphere->radius);

    RwV3dSub(&vTmp, v1, v0);
    RwV3dSub(&vTmp2, v2, v0);
    RwV3dCrossProduct(normal, &vTmp, &vTmp2);

    length2 = RwV3dDotProduct(normal, normal);
    if (length2 <= 0.0f)
    {
        RWRETURN(FALSE);
    }

    rwInvSqrtMacro(&factor, length2);
    RwV3dScale(normal, normal, factor);

    distToPlane = RwV3dDotProduct(&vc0, normal);

    if (distToPlane < -sphere->radius || distToPlane > sphere->radius)
    {
        RWRETURN(FALSE);
    }

    *distance = -distToPlane;

    sphereRadiusSquared = sphere->radius * sphere->radius;

    vN.x = RwV3dDotProduct(&vc0, &vc0);
    if (vN.x <= sphereRadiusSquared)
    {
        RWRETURN(TRUE);
    }
    vN.y = RwV3dDotProduct(&vc1, &vc1);
    if (vN.y <= sphereRadiusSquared)
    {
        RWRETURN(TRUE);
    }
    vN.z = RwV3dDotProduct(&vc2, &vc2);
    if (vN.z <= sphereRadiusSquared)
    {
        RWRETURN(TRUE);
    }

    if (vN.x < vN.y)
    {
        if (vN.z < vN.x)
        {
            if (RwV3dDotProduct(&vc2, &vc0) > vN.z && RwV3dDotProduct(&vc2, &vc1) > vN.z)
            {
                RWRETURN(FALSE);
            }
        }
        else
        {
            if (RwV3dDotProduct(&vc0, &vc1) > vN.x && RwV3dDotProduct(&vc0, &vc2) > vN.x)
            {
                RWRETURN(FALSE);
            }
        }
    }
    else
    {
        if (vN.z < vN.y)
        {
            if (RwV3dDotProduct(&vc2, &vc0) > vN.z && RwV3dDotProduct(&vc2, &vc1) > vN.z)
            {
                RWRETURN(FALSE);
            }
        }
        else
        {
            if (RwV3dDotProduct(&vc1, &vc0) > vN.y && RwV3dDotProduct(&vc1, &vc2) > vN.y)
            {
                RWRETURN(FALSE);
            }
        }
    }

    RwV3dSub(&vAtoB, &vc1, &vc0);
    factor = RwV3dDotProduct(&vAtoB, &vc0) / RwV3dDotProduct(&vAtoB, &vAtoB);

    RwV3dScale(&vN, &vAtoB, factor);
    RwV3dSub(&vN, &vc0, &vN);

    nDotN = RwV3dDotProduct(&vN, &vN);

    if (nDotN > sphereRadiusSquared && nDotN < RwV3dDotProduct(&vN, &vc2))
    {
        RWRETURN(FALSE);
    }

    RwV3dSub(&vAtoB, &vc2, &vc1);
    factor = RwV3dDotProduct(&vAtoB, &vc1) / RwV3dDotProduct(&vAtoB, &vAtoB);

    RwV3dScale(&vN, &vAtoB, factor);
    RwV3dSub(&vN, &vc1, &vN);

    nDotN = RwV3dDotProduct(&vN, &vN);

    if (nDotN > sphereRadiusSquared && nDotN < RwV3dDotProduct(&vN, &vc0))
    {
        RWRETURN(FALSE);
    }

    RwV3dSub(&vAtoB, &vc0, &vc2);
    factor = RwV3dDotProduct(&vAtoB, &vc2) / RwV3dDotProduct(&vAtoB, &vAtoB);

    RwV3dScale(&vN, &vAtoB, factor);
    RwV3dSub(&vN, &vc2, &vN);

    nDotN = RwV3dDotProduct(&vN, &vN);

    if (nDotN > sphereRadiusSquared && nDotN < RwV3dDotProduct(&vN, &vc1))
    {
        RWRETURN(FALSE);
    }

    RWRETURN(TRUE);
}

RwBool RtIntersectionBBoxTriangle(const RwBBox* bbox, const RwV3d* v0, const RwV3d* v1, const RwV3d* v2)
{
    RwInt32 v0Test, v1Test, v2Test;
    RWFUNCTION("RtIntersectionBBoxTriangle");

    if ((v0Test = rtINTSECBBOXCLASSIFY(bbox, v0)) == 0)
        RWRETURN(TRUE);
    if ((v1Test = rtINTSECBBOXCLASSIFY(bbox, v1)) == 0)
        RWRETURN(TRUE);
    if ((v2Test = rtINTSECBBOXCLASSIFY(bbox, v2)) == 0)
        RWRETURN(TRUE);

    if (v0Test & v1Test & v2Test)
        RWRETURN(FALSE);

    if ((v0Test & v1Test) == 0)
        rtINTSECBBOXEDGETEST(bbox, v0, v1, v0Test ^ v1Test);
    if ((v0Test & v2Test) == 0)
        rtINTSECBBOXEDGETEST(bbox, v0, v2, v0Test ^ v2Test);
    if ((v1Test & v2Test) == 0)
        rtINTSECBBOXEDGETEST(bbox, v1, v2, v1Test ^ v2Test);

    {
        RwV3d v01, v02, norm, diag, tVec;
        RwReal det, dist;

        RwV3dSub(&v01, v1, v0);
        RwV3dSub(&v02, v2, v0);
        RwV3dCrossProduct(&norm, &v01, &v02);

        diag.x = bbox->sup.x - bbox->inf.x;
        tVec.x = bbox->inf.x - v0->x;

        if ((rtREALASINT(norm.x) ^ rtREALASINT(norm.y)) < 0)
        {
            diag.y = bbox->inf.y - bbox->sup.y;
            tVec.y = bbox->sup.y - v0->y;
        }
        else
        {
            diag.y = bbox->sup.y - bbox->inf.y;
            tVec.y = bbox->inf.y - v0->y;
        }

        if ((rtREALASINT(norm.x) ^ rtREALASINT(norm.z)) < 0)
        {
            diag.z = bbox->inf.z - bbox->sup.z;
            tVec.z = bbox->sup.z - v0->z;
        }
        else
        {
            diag.z = bbox->sup.z - bbox->inf.z;
            tVec.z = bbox->inf.z - v0->z;
        }

        det = -RwV3dDotProduct(&diag, &norm);
        dist = RwV3dDotProduct(&tVec, &norm);

        if (det < 0.0f)
        {
            if (0.0f > dist && dist > det)
            {
                RwReal u, v;
                RwV3d wVec;

                RwV3dCrossProduct(&wVec, &tVec, &diag);
                u = RwV3dDotProduct(&v02, &wVec);
                if (0.0f > u && u > det)
                {
                    v = -RwV3dDotProduct(&v01, &wVec);
                    if (0.0f > v && (u + v) > det)
                        RWRETURN(TRUE);
                }
            }
        }
        else
        {
            if (0.0f < dist && dist < det)
            {
                RwReal u, v;
                RwV3d wVec;

                RwV3dCrossProduct(&wVec, &tVec, &diag);
                u = RwV3dDotProduct(&v02, &wVec);
                if (0.0f < u && u < det)
                {
                    v = -RwV3dDotProduct(&v01, &wVec);
                    if (0.0f < v && (u + v) < det)
                        RWRETURN(TRUE);
                }
            }
        }
    }

    RWRETURN(FALSE);
}
