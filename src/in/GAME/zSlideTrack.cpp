#include "xCommon.h"
#include "zSlideTrack.h"

#include "xBound.h"
#include "xCollide.h"
#include "xQuickCull.h"
#include "xSimpleObjAsset.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zTrackPhysicsAsset.h"

#include "decomp.h"

#include <rpcollis.h>

struct TrackPolyData
{
    xVec3 center;
    xMat4x3* mat;
    xEnt* testEnt;
    S32 triIndex;
    xVec3 vert[3];
    F32 neardist;
    xVec3 nearpt;
    S32 nearvert;
    S32 nearedge;
    xEnt* foundEnt;
};

struct zSlideTrackMgr // GUESSED NAME
{
    xEnt* SlideTrackEnt[32];
    U32 SlideTrackCount;
};

zSlideTrack slidetrack;
zSlideTrackMgr tracksmgr;
bool SLIDE_JUMP_ON_TRACK = true;
bool SLIDE_TRACK;

namespace
{
    S32 zSLIDE_TRACK_POSE;

    inline F32 det3x3top1(F32 m21, F32 m22, F32 m23, F32 m31, F32 m32, F32 m33)
    {
        return m22 * m33 - m32 * m23 - m21 * m33 + m31 * m23 + m21 * m32 - m31 * m22;
    }
} // namespace

U32 zSlideCallbacks::zSlideDownCheck(xAnimTransition*, xAnimSingle*, void*)
{
    if (zSLIDE_TRACK_POSE == 8) {
        return globals.player.SlideTrackSliding & 0x2;
    }
    return 0;
}

U32 zSlideCallbacks::zSlideCheck(xAnimTransition*, xAnimSingle*, void*)
{
    if (zSLIDE_TRACK_POSE == 4) {
        return globals.player.SlideTrackSliding & 0x2;
    }
    return 0;
}

U32 zSlideCallbacks::zSlideCB(xAnimTransition*, xAnimSingle*, void*)
{
    return globals.player.SlideTrackSliding & 0x2;
}

static RpCollisionTriangle* nearestTrackCB(RpIntersection*, RpCollisionTriangle* collTriangle, F32, void* data)
{
    TrackPolyData* tpoly = (TrackPolyData*)data;
    F32 currnear = tpoly->neardist;
    xVec3 currpt = { 0 };
    S32 currvert = 0, curredge = 0;
    xVec3 xformVert[4], xformNorm;
    S32 i;

    xMat4x3Toworld(&xformVert[0], tpoly->mat, (xVec3*)collTriangle->vertices[0]);
    xMat4x3Toworld(&xformVert[1], tpoly->mat, (xVec3*)collTriangle->vertices[1]);
    xMat4x3Toworld(&xformVert[2], tpoly->mat, (xVec3*)collTriangle->vertices[2]);
    xMat3x3RMulVec(&xformNorm, tpoly->mat, (xVec3*)&collTriangle->normal);

    F32 pdx[3], pdz[3], pcross[3];
    for (i = 0; i < 3; i++) {
        pdx[i] = tpoly->center.x - xformVert[i].x;
        pdz[i] = tpoly->center.z - xformVert[i].z;
    }
    pcross[0] = pdx[0] * pdz[1] - pdz[0] * pdx[1];
    pcross[1] = pdx[1] * pdz[2] - pdz[1] * pdx[2];
    pcross[2] = pdx[2] * pdz[0] - pdz[2] * pdx[0];
    if ((pcross[0] >= 0.0f && pcross[1] >= 0.0f && pcross[2] >= 0.0f) || (pcross[0] <= 0.0f && pcross[1] <= 0.0f && pcross[2] <= 0.0f)) {
        tpoly->neardist = 0.0f;
        tpoly->vert[0] = xformVert[0];
        tpoly->vert[1] = xformVert[1];
        tpoly->vert[2] = xformVert[2];
        tpoly->triIndex = collTriangle->index;
        tpoly->foundEnt = tpoly->testEnt;
        return NULL;
    }

    F32 numer, denom, t, testdist2;
    xformVert[3] = xformVert[0];

    for (i = 0; i < 3; i++) {
        xVec3 edgevec, centvec;
        edgevec.x = xformVert[i + 1].x - xformVert[i].x;
        edgevec.y = xformVert[i + 1].y - xformVert[i].y;
        edgevec.z = xformVert[i + 1].z - xformVert[i].z;
        centvec.x = tpoly->center.x - xformVert[i].x;
        centvec.y = tpoly->center.y - xformVert[i].y;
        centvec.z = tpoly->center.z - xformVert[i].z;
        numer = centvec.x * edgevec.x + centvec.y * edgevec.y + centvec.z * edgevec.z;
        denom = edgevec.x * edgevec.x + edgevec.y * edgevec.y + edgevec.z * edgevec.z;
        if (denom < 0.000001f) {
            return collTriangle;
        }

        if (numer <= 0.0f) {
            testdist2 = centvec.x * centvec.x + centvec.y * centvec.y + centvec.z * centvec.z;
            if (testdist2 < currnear) {
                currnear = testdist2;
                currpt = xformVert[i];
                currvert = i;
                curredge = -1;
            }
        } else if (numer < denom) {
            xVec3 testpt;
            t = numer / denom;
            testpt.x = xformVert[i].x + t * edgevec.x;
            testpt.y = xformVert[i].y + t * edgevec.y;
            testpt.z = xformVert[i].z + t * edgevec.z;
            testdist2 = (tpoly->center.x - testpt.x) * (tpoly->center.x - testpt.x)
                        + (tpoly->center.y - testpt.y) * (tpoly->center.y - testpt.y)
                        + (tpoly->center.z - testpt.z) * (tpoly->center.z - testpt.z);
            if (testdist2 < currnear) {
                currnear = testdist2;
                currpt = testpt;
                currvert = -1;
                curredge = i;
            }
        }
    }

    if (currnear != tpoly->neardist) {
        tpoly->vert[0] = xformVert[0];
        tpoly->vert[1] = xformVert[1];
        tpoly->vert[2] = xformVert[2];
        tpoly->neardist = currnear;
        tpoly->nearpt = currpt;
        tpoly->nearvert = currvert;
        tpoly->nearedge = curredge;
        tpoly->triIndex = collTriangle->index;
        tpoly->foundEnt = tpoly->testEnt;
    }

    return collTriangle;
}

DECOMP_FORCEFLOAT(5.0f)

bool zSlideTrack::Update(xEnt* p)
{
    xCollis colltmp;
    xSphere collsph;
    xQCData qcd;
    RpIntersection isect;

    collsph.center = *(xVec3*)&p->model->Mat->pos;
    collsph.r = 2.0f * p->bound.sph.r;
    xQuickCullForSphere(&qcd, &collsph);

    xVec3* center;
    TrackPolyData tpoly = { 0 };
    S32 triIndex;

    tpoly.neardist = HUGE;
    tpoly.triIndex = -1;
    triIndex = -1;
    tpoly.center = *(xVec3*)&p->model->Mat->pos;
    isect.type = rpINTERSECTSPHERE;
    isect.t.sphere.center = p->model->Mat->pos;
    isect.t.sphere.radius = 2.0f * p->bound.sph.r;
    center = (xVec3*)&isect.t.sphere.center;

    for (U32 i = 0; i < tracksmgr.SlideTrackCount; i++) {
        xEnt* trackEnt = tracksmgr.SlideTrackEnt[i];
        if (xQuickCullIsects(&qcd, &trackEnt->bound.qcd)) {
            colltmp.flags = 0;
            xSphereHitsBound(&collsph, &trackEnt->bound, &colltmp);
            if (colltmp.flags & k_HIT_IT) {
                zTrackPhysicsAsset* tasset = (zTrackPhysicsAsset*)((xSimpleObjAsset*)(trackEnt->asset + 1) + 1); // GUESSED NAME

                SLIDE_TRACK = (tasset->flags >> 1) & 0x1;
                SLIDE_JUMP_ON_TRACK = (tasset->flags >> 4) & 0x1;
                if (tasset->flags & 0x4) {
                    zSLIDE_TRACK_POSE = 4;
                } else if (tasset->flags & 0x8) {
                    zSLIDE_TRACK_POSE = 8;
                }

                SlideAccelVelMin = tasset->SlideAccelVelMin;
                SlideAccelVelMax = tasset->SlideAccelVelMax;
                SlideAccelStart = tasset->SlideAccelStart;
                SlideAccelEnd = tasset->SlideAccelEnd;
                SlideAccelPlayerFwd = tasset->SlideAccelPlayerFwd;
                SlideAccelPlayerSide = tasset->SlideAccelPlayerSide;
                SlideVelMaxStart = tasset->SlideVelMaxStart;
                SlideVelMaxEnd = tasset->SlideVelMaxEnd;
                SlideVelMaxIncTime = tasset->SlideVelMaxIncTime;
                SlideAirDblHoldTime = tasset->SlideAirHoldTime; // BUG: should be SlideAirHoldTime
                SlideAirSlowTime = tasset->SlideAirSlowTime;
                SlideAirDblHoldTime = tasset->SlideAirDblHoldTime;
                SlideAirDblSlowTime = tasset->SlideAirDblSlowTime;
                SlideVelMaxIncAccel = tasset->SlideVelMaxIncAccel;
                SlideVelMaxIncTime = 5.0f;

                RwFrame* frame = RpAtomicGetFrame(trackEnt->model->Data);
                frame->ltm = *trackEnt->model->Mat;

                tpoly.mat = (xMat4x3*)trackEnt->model->Mat;
                tpoly.testEnt = trackEnt;
                RpAtomicForAllIntersections(trackEnt->model->Data, &isect, nearestTrackCB, &tpoly);
            }
        }
    }

    if (tpoly.neardist < 1.1f * p->bound.sph.r) {
        triIndex = tpoly.triIndex;
    }

    if (triIndex != -1) {
        RpGeometry* geom = RpAtomicGetGeometry(tpoly.foundEnt->model->Data);
        RpTriangle* tri = &RpGeometryGetTriangles(geom)[triIndex];
        RwTexCoords* tex = RpGeometryGetVertexTexCoords(geom, rwTEXTURECOORDINATEINDEX0);
        RwV3d* vert = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0));
        RwUInt16* triidx = tri->vertIndex;

        F32 denom = det3x3top1(vert[triidx[0]].x, vert[triidx[1]].x, vert[triidx[2]].x, vert[triidx[0]].z, vert[triidx[1]].z, vert[triidx[2]].z);
        if (xabs(denom) < 0.00001f) {
            zSLIDE_TRACK_POSE = 0;
            return false;
        }

        F32 vcenter = (-tex[triidx[0]].v * det3x3top1(center->x, vert[triidx[1]].x, vert[triidx[2]].x, center->z, vert[triidx[1]].z, vert[triidx[2]].z)
                       + -tex[triidx[1]].v * det3x3top1(vert[triidx[0]].x, center->x, vert[triidx[2]].x, vert[triidx[0]].z, center->z, vert[triidx[2]].z)
                       + -tex[triidx[2]].v * det3x3top1(vert[triidx[0]].x, vert[triidx[1]].x, center->x, vert[triidx[0]].z, vert[triidx[1]].z, center->z)) / denom;
        F32 dvdx = (-tex[triidx[0]].v * det3x3top1(center->x + 1.0f, vert[triidx[1]].x, vert[triidx[2]].x, center->z, vert[triidx[1]].z, vert[triidx[2]].z)
                    + -tex[triidx[1]].v * det3x3top1(vert[triidx[0]].x, center->x + 1.0f, vert[triidx[2]].x, vert[triidx[0]].z, center->z, vert[triidx[2]].z)
                    + -tex[triidx[2]].v * det3x3top1(vert[triidx[0]].x, vert[triidx[1]].x, center->x + 1.0f, vert[triidx[0]].z, vert[triidx[1]].z, center->z)) / denom;
        F32 dvdz = (-tex[triidx[0]].v * det3x3top1(center->x, vert[triidx[1]].x, vert[triidx[2]].x, center->z + 1.0f, vert[triidx[1]].z, vert[triidx[2]].z)
                    + -tex[triidx[1]].v * det3x3top1(vert[triidx[0]].x, center->x, vert[triidx[2]].x, vert[triidx[0]].z, center->z + 1.0f, vert[triidx[2]].z)
                    + -tex[triidx[2]].v * det3x3top1(vert[triidx[0]].x, vert[triidx[1]].x, center->x, vert[triidx[0]].z, vert[triidx[1]].z, center->z + 1.0f)) / denom;
        dvdx -= vcenter;
        dvdz -= vcenter;
        F32 mag = xsqrt(dvdx * dvdx + dvdz * dvdz);
        if (mag < 0.00001f) {
            zSLIDE_TRACK_POSE = 0;
            return false;
        }

        SlideTrackDir.x = dvdx / mag;
        SlideTrackDir.z = dvdz / mag;
        return true;
    }

    zSLIDE_TRACK_POSE = 0;
    return false;
}

// GUESSED NAMES: locals
void zSlideTrack::ResetSlideTracks()
{
    tracksmgr.SlideTrackCount = 0;
    for (S32 i = 0; i < globals.sceneCur->num_base; i++) {
        if (globals.sceneCur->base[i] && globals.sceneCur->base[i]->baseType == eBaseTypeTrackPhysics) {
            tracksmgr.SlideTrackEnt[tracksmgr.SlideTrackCount++] = (xEnt*)globals.sceneCur->base[i];
        }
    }
}

// GUESSED NAMES: args, locals
void zSlideTrack::Move(xEnt* ent, F32 dt, F32 angle, F32 mag, U32 flags, F32&, F32&, F32* velx, F32* velz)
{
    if (SlideAccelVelMax) {
        F32 accel;
        F32 t = (SlideTrackVel.x * SlideTrackDir.x + SlideTrackVel.z * SlideTrackDir.z - SlideAccelVelMin) / (SlideAccelVelMax - SlideAccelVelMin);
        if (t < 0.0f) {
            accel = SlideAccelStart;
        } else if (t > 1.0f) {
            accel = SlideAccelEnd;
        } else {
            accel = SlideAccelStart + t * (SlideAccelEnd - SlideAccelStart);
        }

        SlideTrackVel.x += accel * (dt * SlideTrackDir.x);
        SlideTrackVel.z += accel * (dt * SlideTrackDir.z);

        F32 stickx = dt * (mag * isin(angle));
        F32 stickz = dt * (mag * icos(angle));
        F32 fwd = stickx * SlideTrackDir.x + stickz * SlideTrackDir.z;
        F32 side = stickz * SlideTrackDir.x - stickx * SlideTrackDir.z;
        F32 dot = SlideTrackVel.x * SlideTrackDir.x + SlideTrackVel.z * SlideTrackDir.z;
        if (dot < 1.0f) {
            if (fwd < 0.0f) {
                fwd = 0.0f;
            }
        } else if (dot < 6.0f && fwd < 0.0f) {
            fwd *= (dot - 1.0f) / 5.0f;
        }

        if (fwd > 0.0f) {
            SlideTrackVel.x += SlideTrackDir.x * (SlideAccelPlayerFwd * fwd);
            SlideTrackVel.z += SlideTrackDir.z * (SlideAccelPlayerFwd * fwd);
        }

        SlideTrackVel.x -= SlideTrackDir.z * (SlideAccelPlayerSide * side);
        SlideTrackVel.z += SlideTrackDir.x * (SlideAccelPlayerSide * side);

        F32 speed = xsqrt(SlideTrackVel.x * SlideTrackVel.x + SlideTrackVel.z * SlideTrackVel.z);
        if (speed >= tslide_maxspd) {
            if (tslide_inair_tmr == SlideAirHoldTime) {
                tslide_maxspd_tmr += dt;
                if (fwd > 0.0f) {
                    tslide_maxspd_tmr += fwd * dt;
                }
            } else {
                tslide_maxspd_tmr -= dt;
                if (tslide_maxspd_tmr < 0.0f) {
                    tslide_maxspd_tmr = 0.0f;
                }
            }

            if (tslide_maxspd_tmr <= SlideVelMaxIncTime) {
                tslide_maxspd = SlideVelMaxStart + (tslide_maxspd_tmr / SlideVelMaxIncTime) * (SlideVelMaxEnd - SlideVelMaxStart);
            }
        } else if (speed > SlideVelMaxStart) {
            tslide_maxspd_tmr = SlideVelMaxIncTime * (speed - SlideVelMaxStart) / (SlideVelMaxEnd - SlideVelMaxStart);
            tslide_maxspd = speed;
        } else {
            tslide_maxspd_tmr = 0.0f;
            tslide_maxspd = SlideVelMaxStart;
        }

        if (speed > tslide_maxspd) {
            SlideTrackVel.x *= tslide_maxspd / speed;
            SlideTrackVel.z *= tslide_maxspd / speed;
        }

        F32 heading = 0.0f;
        if (SlideTrackVel.x || SlideTrackVel.z) {
            heading = xatan2(SlideTrackVel.x, SlideTrackVel.z);
        }

        F32 dang = heading - ent->frame->rot.angle;
        if (dang > M_PI) {
            dang = dang - 2.0f * M_PI;
        } else if (dang < -M_PI) {
            dang = dang + 2.0f * M_PI;
        }

        if (xabs(ent->frame->drot.angle) < 0.006f) {
            if (xabs(dang) > 0.006f) {
                if (dang > 0.0f) {
                    dang = 0.006f;
                } else {
                    dang = -0.006f;
                }
            }
            ent->frame->drot.angle = dang;
        }

        if (flags & 0x20) {
            F32 lean = 0.0f;
            if (mag) {
                lean = angle - ent->frame->rot.angle;
                if (lean > M_PI) {
                    lean = lean - 2.0f * M_PI;
                } else if (lean < -M_PI) {
                    lean = lean + 2.0f * M_PI;
                }
            }

            lean = -lean / DEG2RAD(25.0f);
            if (lean < -1.0f) {
                lean = -1.0f;
            } else if (lean > 1.0f) {
                lean = 1.0f;
            }

            SlideTrackLean += 0.04f * (lean - SlideTrackLean);
            ent->model->Anim->Single->BilinearLerp[0] = 1.0f + SlideTrackLean;
        } else {
            SlideTrackLean = 0.0f;
        }

        *velx = SlideTrackVel.x;
        *velz = SlideTrackVel.z;
        ent->frame->vel.x = 0.0f;
        ent->frame->vel.z = 0.0f;
        if (!(globals.player.SlideTrackSliding & 0x2)) {
            tslide_inair_tmr -= dt;
            if (tslide_inair_tmr < 0.0f) {
                tslide_inair_tmr = 0.0f;
                ent->frame->vel.x = SlideTrackVel.x;
                ent->frame->vel.z = SlideTrackVel.z;
            }
        } else {
            tslide_inair_tmr = SlideAirHoldTime;
        }
    }
}
