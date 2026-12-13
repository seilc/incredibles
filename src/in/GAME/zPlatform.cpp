#include "xCommon.h"
#include "zPlatform.h"

#include "xAnim.h"
#include "xCam.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xFFX.h"
#include "xFX.h"
#include "xGrid.h"
#include "xHud.h"
#include "xModel.h"
#include "xMovePoint.h"
#include "xNavigationMeshAsset.h"
#include "xPlatformAsset.h"
#include "xRumbleEmitter.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCollGeom.h"
#include "zCommonPlayer.h"
#include "zEnt.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zMain.h"
#include "zScene.h"
#include "zShrapnel.h"

#define ZPLAT_PRINT // GUESSED NAME

static xRumble::effect* sRumbleBreakaway;

static void zPlatform_Tremble(zPlatform* plat, F32 ampl, F32 freq, F32 dur);
static void zPlatform_BreakawayFallFX(zPlatform* plat, F32);
static void zPlatformTranslate(xEnt* xent, xVec3* dpos, xMat4x3* dmat);

static void genericPlatRender(xEnt* ent)
{
    if (!ent->model || !xEntIsVisible(ent)) {
        return;
    }

    xModelRender(ent->model);
}

void zPlatform_ScenePrepare()
{
}

void zPlatform_Init(void* plat, void* asset)
{
    zPlatform_Init((zPlatform*)plat, (xEntAsset*)asset);
}

void zPlatform_Init(zPlatform* plat, xEntAsset* asset)
{
    xPlatformAsset* plat_asset = (xPlatformAsset*)(asset + 1);
    xEntMotionAsset* ent_motion_asset = (xEntMotionAsset*)(plat_asset + 1);

    zEntInit(plat, asset, 'PLAT');

    plat->plat_asset = plat_asset;
    plat->subType = plat_asset->type;

    if (plat->linkCount)
        plat->link = (xLinkAsset*)(ent_motion_asset + 1);
    else
        plat->link = NULL;

    plat->update = zPlatform_Update;

    plat->move = zPlatform_Move;
    plat->eventFunc = zPlatformEventCB;
    plat->transl = zPlatformTranslate;
    plat->render = genericPlatRender;

    plat->am = NULL;
    plat->bm = NULL;

    plat->state = 0;
    plat->plat_flags = 0;
    plat->fmrt = NULL;

    plat->elapsedTime = 0.0f;
    if (plat->subType == ePlatformTypeBreakaway) {
        plat->collis = (xEntCollis*)xMEMALLOC(sizeof(xEntCollis), 0);

        plat->collis->chk = 0;
        plat->collis->pen = 0;
        plat->collis->post = NULL;

        void* buf = NULL;
        U32 size = 0;
        plat->am = plat->model;
        plat->bm = NULL;
        plat->model = plat->am;
        plat->collModel = NULL;
    } else if (plat->subType == ePlatformTypeSpringboard) {
        void* spring_anim, *idle_anim;
        xAnimFile* spring_file = NULL, *idle_file = NULL;

        spring_anim = plat_asset->sb.animID[0] ? xSTFindAsset(plat_asset->sb.animID[0]) : NULL;
        idle_anim = plat_asset->sb.animID[1] ? xSTFindAsset(plat_asset->sb.animID[1]) : NULL;

        if (spring_anim || idle_anim) {
            gxAnimUseGrowAlloc = 1;
            plat->atbl = xAnimTableNew("");
            xAnimTableNewState(
                plat->atbl, "Idle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                xAnimDefaultBeforeEnter);

            if (spring_anim) {
                xAnimTableNewState(
                    plat->atbl, "Spring", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                    xAnimDefaultBeforeEnter);
                xAnimTableNewTransition(
                    plat->atbl, "Spring", "Idle", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.1f);
                spring_file = xAnimFileNew(spring_anim, "");
                xAnimTableAddFile(plat->atbl, spring_file, "Spring");
            }

            if (idle_anim) {
                idle_file = xAnimFileNew(idle_anim, "");
                xAnimTableAddFile(plat->atbl, idle_file, "Idle");
            } else {
                xAnimTableAddFile(plat->atbl, spring_file, "Idle");
                plat->atbl->StateList->Speed = 0.0f;
            }

            gxAnimUseGrowAlloc = 0;

            xAnimPoolAlloc(&globals.sceneCur->mempool, plat, plat->atbl, plat->model);
        }
    } else if (plat->subType == ePlatformTypeFM) {
        plat->fmrt = (zPlatFMRunTime*)xMEMALLOC(sizeof(zPlatFMRunTime), 0);
    }

    xEntMotionInit(&plat->motion, plat, ent_motion_asset);

    xEntDriveInit(&plat->drv, plat);
    plat->drv.flags = 1;
    xEntOpacityInit(&plat->opacity, plat);

    plat->destructible = NULL;

    U32 size = 0;
    U32 newid = xStrHashCat(plat->model->modelID, "_destruct");
    xDestructibleAsset* destruct = (xDestructibleAsset*)xSTFindAsset(newid, &size);
    if (destruct) {
        zDestructibleAsset_Init(newid, plat->destructible, plat, plat->asset->modelInfoID);
    }

    if (plat->destructible) {
        plat->destructible->base_model = plat->model;
        plat->destructible->base_collision = plat->collModel;
        plat->destructible->has_animation = false;
    }

#if !IN_JUL19
    xEntReset(plat);
#endif
}

void zPlatform_Setup(zPlatform* plat, xScene* sc)
{
    zEntSetup(plat);

#if !IN_JUL19
    if (plat->destructible) {
        plat->destructible->base_collision = plat->collModel;
    }
#endif

    xEntMotionSetup(&plat->motion, sc);

    sRumbleBreakaway = (xRumble::effect*)zSceneFindObject(xStrHash("RUMBLE_COLLAPSE_PLATFORM_WARN"));

    if (plat->subType == ePlatformTypePaddle) {
        plat->tmr = 1e-9f;
        plat->state = 2;
        plat->ctr = plat->plat_asset->paddle.startOrient;
    }

    if (!(plat->motion.asset->ent_motion_flags & k_XENTMOTION_STOPPED)) {
        zEntEvent(plat, plat, eEventRun);
    }
}

void zPlatform_Save(zPlatform* ent, xSerial* s)
{
    zEntSave(ent, s);
}

void zPlatform_Load(zPlatform* ent, xSerial* s)
{
    zEntLoad(ent, s);
}

void zPlatform_ReReset(zPlatform* plat, xScene*)
{
    U32 size = 0;
    if (plat->destructible) {
        zDestructibleAsset_ReReset(plat->destructible, plat);
    }
}

void zPlatform_Reset(zPlatform* plat, xScene* sc)
{
    U32 size = 0;

    if (plat->destructible) {
        RpAtomic* imodel = (RpAtomic*)xSTFindAsset(plat->destructible->base_modelID);
        if (imodel) {
#if !IN_JUL19
            xSurface* surf = NULL;
            if (plat && plat->model) {
                surf = plat->model->Surf;
            }
#endif

            if (plat->model) {
                xModelInstanceFree(plat->model);
                plat->model = NULL;
            }

            plat->model = xEntLoadModel(NULL, imodel, plat->destructible->base_model);

#if !IN_JUL19
            if (surf && plat && plat->model) {
                plat->model->Surf = surf;
            }
#endif

            plat->model->Flags &= (U16)~ModelInstance_NoRender;
            plat->model->Pipe.Flags |= ePIPEFORCEOPAQUE_BLEND;
            plat->model->modelID = plat->destructible->base_modelID;

#if IN_JUL19
            xBoxForModelLocal(plat->bound.box.box, plat->model, false);
#else
            xBoxForModelLocal(plat->bound.box.box, plat->model, true);
#endif
            plat->bound.mat = (xMat4x3*)plat->model->Mat;
            xQuickCullForBound(&plat->bound.qcd, &plat->bound);
            xBoundUpdate(&plat->bound);
            zGridUpdateEnt(plat);
        }

        if (plat->destructible) {
            zDestructibleAsset_Reset(plat->destructible, plat);
            plat->destructible->base_model = plat->model;
            plat->destructible->base_collision = plat->collModel;
            plat->destructible->has_animation = false;
        }
    }

    if (plat->subType == ePlatformTypeBreakaway) {
        plat->model = plat->am;
        plat->collModel = NULL;
    }

    zEntReset(plat);

    xEntMotionReset(&plat->motion, sc);

    plat->plat_flags = 1;

    switch (plat->subType) {
    case ePlatformTypeER:
        plat->state = 3;
        break;
    case ePlatformTypeBreakaway:
        plat->tmr = plat->plat_asset->ba.warningTime;
        plat->state = 0;
        plat->pflags = plat->pflags & (U8)~(k_XENT_HAS_VELOCITY | k_XENT_HAS_GRAVITY);
        plat->collis->chk = 0;
        xVec3Copy(&plat->frame->vel, &g_O3);
        plat->bound.mat = (xMat4x3*)plat->model->Mat;
        break;
    case ePlatformTypeMech:
        plat->state = plat->motion.mech.state;
        break;
    case ePlatformTypeSpringboard:
        plat->tmr = -1.0f;
        plat->ctr = 0;
        plat->state = 0;
        break;
    case ePlatformTypePaddle:
        plat->tmr = 1e-9f;
        plat->state = 2;
        plat->ctr = plat->plat_asset->paddle.startOrient;
        break;
    case ePlatformTypeFM:
        for (S32 i = 0; i < ZPLATFM_NUMEVENTS; i++) {
            plat->fmrt->flags = 0;
            plat->fmrt->tmrs[i] = 0.0f;
            plat->fmrt->ttms[i] = 0.0f;
            plat->fmrt->atms[i] = 0.0f;
            plat->fmrt->dtms[i] = 0.0f;
            plat->fmrt->vms[i] = 0.0f;
            plat->fmrt->dss[i] = 0.0f;
        }
        break;
    }

    if (plat->motion.type == k_XENTMOTIONTYPE_MP) {
        plat->src = plat->motion.mp.src;
    }

    if (!(plat->plat_asset->flags & 0x4)) {
        plat->chkby = k_XENT_COLLTYPE_NONE;
    } else {
        plat->chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    }

    xGridRemove(&plat->gridb);
    plat->bupdate(plat, (xVec3*)&plat->model->Mat->pos);

    plat->moving = FALSE;

    if (plat->asset->modelInfoID == HASH_teeter_totter_pat || plat->asset->modelInfoID == HASH_teeter_totter_pat_bind) {
        plat->plat_flags |= 0x2;
    }

    xEntOpacityInit(&plat->opacity, plat);
}

static F32 SolvePaddleMotion(zPlatform* plat, F32* time, F32 tmr)
{
    xPlatformPaddleData* paddle = &plat->plat_asset->paddle;
    F32 destOrient = paddle->orient[plat->ctr];
    F32 srcOrient;
    if (plat->state == 1 || plat->state == 3) {
        if (plat->ctr + 1 == paddle->countOrient) {
            srcOrient = paddle->orientLoop;
        } else {
            srcOrient = paddle->orient[plat->ctr + 1];
        }
    } else if (plat->state == 2 || plat->state == 4) {
        if (plat->ctr == 0) {
            destOrient = paddle->orientLoop;
            srcOrient = paddle->orient[paddle->countOrient - 1];
        } else {
            srcOrient = paddle->orient[plat->ctr - 1];
        }
    } else {
        return destOrient;
    }

    F32 absDelta = xabs(destOrient - srcOrient);

    if (plat->state == 3 || plat->state == 4) {
        time[0] = 0.0f;
        time[1] = 0.2f;
        time[2] = 0.0f;

        if (tmr >= 0.0f) {
            if (tmr > 0.1f) {
                tmr = 0.2f - tmr;
            }

            F32 stutterAmount = 100.0f * tmr;
            if (destOrient < srcOrient) {
                stutterAmount = -stutterAmount;
            }

            return destOrient + stutterAmount;
        }

        return destOrient;
    }

    F32 A = 0.0f, D = 0.0f;
    F32 distA, distC, distD;

    if (paddle->accelTime && paddle->decelTime) {
        A = paddle->rotateSpeed / paddle->accelTime;
        D = paddle->rotateSpeed / paddle->decelTime;
        time[0] = xsqrt(2.0f * D * absDelta / (A * D + xsqr(A)));
        if (time[0] < paddle->accelTime) {
            time[1] = 0.0f;
            time[2] = A * time[0] / D;
        } else {
            distA = 0.5f * paddle->rotateSpeed * paddle->accelTime;
            distD = 0.5f * paddle->rotateSpeed * paddle->decelTime;
            distC = absDelta - distA - distD;
            time[0] = paddle->accelTime;
            time[1] = distC / paddle->rotateSpeed;
            time[2] = paddle->decelTime;
        }
    } else if (paddle->accelTime) {
        A = paddle->rotateSpeed / paddle->accelTime;
        time[0] = xsqrt(2.0f * absDelta / A);
        time[2] = 0.0f;
        if (time[0] < paddle->accelTime) {
            time[1] = 0.0f;
        } else {
            distA = 0.5f * paddle->rotateSpeed * paddle->accelTime;
            distC = absDelta - distA;
            time[0] = paddle->accelTime;
            time[1] = distC / paddle->rotateSpeed;
        }
    } else if (paddle->decelTime) {
        D = paddle->rotateSpeed / paddle->decelTime;
        time[0] = 0.0f;
        time[2] = xsqrt(2.0f * absDelta / D);
        if (time[2] < paddle->decelTime) {
            time[1] = 0.0f;
        } else {
            distD = 0.5f * paddle->rotateSpeed * paddle->decelTime;
            distC = absDelta - distD;
            time[1] = distC / paddle->rotateSpeed;
            time[2] = paddle->decelTime;
        }
    } else {
        time[0] = 0.0f;
        time[1] = absDelta / paddle->rotateSpeed;
        time[2] = 0.0f;
    }

    if (tmr >= 0.0f) {
        F32 lerp;

        if (time[2] && tmr <= time[2]) {
            lerp = 1.0f - 0.5f * D * tmr * tmr / absDelta;
        } else {
            F32 ttot = time[0] + time[1] + time[2];
            tmr = ttot - tmr;
            if (tmr > ttot) tmr = ttot;

            if (time[0] && (!time[1] || tmr <= time[0])) {
                lerp = 0.5f * A * tmr * tmr / absDelta;
            } else {
                tmr -= time[0];
                lerp = (0.5f * paddle->rotateSpeed * paddle->accelTime + tmr * paddle->rotateSpeed) / absDelta;
            }
        }

        return srcOrient + lerp * (destOrient - srcOrient);
    }

    return 0.0f;
}

void zPlatform_PaddleStartRotate(xEnt* entplat, S32 direction, S32 stutter)
{
    zPlatform* plat = (zPlatform*)entplat;

    if (stutter) {
        if (direction > 0) {
            plat->state = 4;
        } else if (direction < 0) {
            plat->state = 3;
        }
    } else {
        if (direction > 0) {
            plat->state = 2;
            plat->ctr++;
            if (plat->ctr >= plat->plat_asset->paddle.countOrient) {
                plat->ctr = 0;
            }
        } else if (direction < 0) {
            plat->state = 1;
            plat->ctr--;
            if (plat->ctr < 0)
                plat->ctr = plat->plat_asset->paddle.countOrient - 1;
        }
    }

    F32 time[3];
    SolvePaddleMotion(plat, time, -1.0f);
    plat->tmr = time[0] + time[1] + time[2];
}

static void zPlatFM_Update(zPlatform* plat, xScene*, F32 dt)
{
    S32 i;
    for (i = 0; i < ZPLATFM_NUMEVENTS; i++) {
        zPlatFMRunTime* fmrt = plat->fmrt;
        F32 tm = fmrt->tmrs[i];
        if (tm > 0.0f) {
            F32 ttm = fmrt->ttms[i];
            F32 atm = fmrt->atms[i];
            F32 dtm = fmrt->dtms[i];
            F32 vm = fmrt->vms[i];
            F32 ds = 0.0f;
            F32 etm = ttm - tm;

            if (tm > atm) {
                if (atm > 0.0f) {
                    if (tm - dt < atm) {
                        if (dtm > 0.0f) {
                            if (tm - dt < dtm) {
                                if (tm - dt < 0.0f) {
                                    F32 p = ttm - atm;
                                    F32 cfacc = 0.5f * (p + etm) * (p - etm) / p;
                                    F32 cfcs = atm - dtm;
                                    F32 cfdec = 0.5f * dtm;
                                    ds = cfacc + cfcs + cfdec;
                                } else {
                                    F32 p = ttm - atm;
                                    F32 cfacc = 0.5f * (p + etm) * (p - etm) / p;
                                    F32 cfcs = atm - dtm;
                                    F32 cfdec = 0.5f * (dtm + (tm - dt)) * (dtm - (tm - dt)) / dtm;
                                    ds = cfacc + cfcs + cfdec;
                                }
                            } else {
                                F32 p = ttm - atm;
                                F32 cfacc = 0.5f * (p + etm) * (p - etm) / p;
                                F32 cfcs = atm - (tm - dt);
                                ds = cfacc + cfcs;
                            }
                        } else {
                            if (tm - dt < 0.0f) {
                                F32 p = ttm - atm;
                                F32 cfacc = 0.5f * (p + etm) * (p - etm) / p;
                                F32 cfcs = atm;
                                ds = cfacc + cfcs;
                            } else {
                                F32 p = ttm - atm;
                                F32 cfacc = 0.5f * (p + etm) * (p - etm) / p;
                                F32 cfcs = atm - (tm - dt);
                                ds = cfacc + cfcs;
                            }
                        }
                    } else {
                        F32 p = ttm - atm;
                        ds = dt * (etm + 0.5f * dt) / p;
                    }
                } else {
                    if (tm - dt < 0.0f) {
                        ds = tm * (0.5f * tm + etm) / ttm;
                    } else {
                        ds = dt * (etm + 0.5f * dt) / ttm;
                    }
                }
            } else if (tm < dtm) {
                if (tm - dt < 0.0f) {
                    ds = 0.5f * tm * tm / dtm;
                } else {
                    ds = dt * (tm - 0.5f * dt) / dtm;
                }
            } else {
                if (dtm > 0.0f) {
                    if (tm - dt < dtm) {
                        if (tm - dt < 0.0f) {
                            F32 cfcs = tm - dtm;
                            F32 cfdec = 0.5f * dtm;
                            ds = cfcs + cfdec;
                        } else {
                            F32 cfcs = tm - dtm;
                            F32 cfdec = 0.5f * (dtm + (tm - dt)) * (dtm - (tm - dt)) / dtm;
                            ds = cfcs + cfdec;
                        }
                    } else {
                        ds = dt;
                    }
                } else {
                    if (tm - dt < 0.0f) {
                        ds = tm;
                    } else {
                        ds = dt;
                    }
                }
            }
            ds *= vm;
            fmrt->dss[i] -= ds;

            xMat4x3* pmat = (xMat4x3*)plat->model->Mat;
            xVec3 undoScale;

            if (i == 0) {
                undoScale = pmat->right / pmat->right.length();
                pmat->pos += undoScale * ds;
            } else if (i == 1) {
                undoScale = pmat->up / pmat->up.length();
                pmat->pos += undoScale * ds;
            } else if (i == 2) {
                undoScale = pmat->at / pmat->at.length();
                pmat->pos += undoScale * ds;
            } else if (i == 3) {
                pmat->pos.x += ds;
            } else if (i == 4) {
                pmat->pos.y += ds;
            } else if (i == 5) {
                pmat->pos.z += ds;
            } else if (i == 6) {
                xMat3x3 preR;
                xMat3x3RotX(&preR, ds);
                xMat3x3Mul(pmat, &preR, pmat);
            } else if (i == 7) {
                xMat3x3 preR;
                xMat3x3RotY(&preR, ds);
                xMat3x3Mul(pmat, &preR, pmat);
            } else if (i == 8) {
                xMat3x3 preR;
                xMat3x3RotZ(&preR, ds);
                xMat3x3Mul(pmat, &preR, pmat);
            } else if (i == 9) {
                xMat3x3 postR;
                xMat3x3RotX(&postR, ds);
                xMat3x3Mul(pmat, pmat, &postR);
            } else if (i == 10) {
                xMat3x3 postR;
                xMat3x3RotY(&postR, ds);
                xMat3x3Mul(pmat, pmat, &postR);
            } else if (i == 11) {
                xMat3x3 postR;
                xMat3x3RotZ(&postR, ds);
                xMat3x3Mul(pmat, pmat, &postR);
            } else if (i == 12) {
                F32 scale_adjust = (1.0f + fmrt->total_change[i] - fmrt->dss[i]) /
                                   (1.0f + fmrt->total_change[i] - fmrt->dss[i] - ds);
                xVec3SMul((xVec3*)&plat->model->Mat->right, (xVec3*)&plat->model->Mat->right, scale_adjust);
                xVec3SMul((xVec3*)&plat->model->Mat->up, (xVec3*)&plat->model->Mat->up, scale_adjust);
                xVec3SMul((xVec3*)&plat->model->Mat->at, (xVec3*)&plat->model->Mat->at, scale_adjust);
                xVec3SMul(&plat->frame->mat.right, &plat->frame->mat.right, scale_adjust);
                xVec3SMul(&plat->frame->mat.up, &plat->frame->mat.up, scale_adjust);
                xVec3SMul(&plat->frame->mat.at, &plat->frame->mat.at, scale_adjust);
            }

            fmrt->tmrs[i] -= dt;
            if (fmrt->tmrs[i] < 0.0f) {
                F32 rts = xsqrt(v3dot(pmat->right., pmat->right.));
                F32 ups = xsqrt(v3dot(pmat->up., pmat->up.));
                F32 ats = xsqrt(v3dot(pmat->at., pmat->at.));

                v3quantize(pmat->pos., pmat->pos., 0.01f);
                v3quantize(pmat->right., pmat->right., 0.01f);

                F32 len;
                xVec3NormalizeMacro(&pmat->right, &pmat->right, &len);

                v3quantize(pmat->up., pmat->up., 0.01f);

                xVec3NormalizeMacro(&pmat->up, &pmat->up, &len);

                F32 rdotu = -v3dot(pmat->right., pmat->up.);
                v3maddto(pmat->up., pmat->right., rdotu);
                xVec3NormalizeMacro(&pmat->up, &pmat->up, &len);

                v3cross(pmat->at., pmat->right., pmat->up.);

                xVec3SMulByMacro(&pmat->right, rts);
                xVec3SMulByMacro(&pmat->up, ups);
                xVec3SMulByMacro(&pmat->at, ats);

                fmrt->tmrs[i] = 0.0f;
                fmrt->flags &= ~(1 << i);

                fmrt->ttms[i] = 0.0f;
                fmrt->atms[i] = 0.0f;
                fmrt->dtms[i] = 0.0f;
                fmrt->vms[i] = 0.0f;
                fmrt->dss[i] = 0.0f;

                zEntEvent(plat, plat, eEventTranslLocalXDone + i);
            }
        }
    }
}

void zPlatformBreakaway_Update(zPlatform* plat, xScene* sc, F32 dt)
{
    if (plat->subType != ePlatformTypeBreakaway) {
        return;
    }

    switch (plat->state) {
    case 1:
        if (!((zCommonPlayer*)ZPLAYER)->IsSneaking()) {
            plat->state = 2;
            if (plat->plat_asset->ba.warningTime) {
                zPlatform_Tremble(plat, 0.06f, 8.0f * M_PI, 1.0f + plat->plat_asset->ba.warningTime);
            }
        }
        break;
    case 2:
        plat->tmr -= dt;
        if (plat->tmr <= 0.0f) {
#if !IN_JUL19
            xSndMgrPlay(xSndMgrGetSoundGroup("Collapse"), 0, &((xMat4x3*)plat->model->Mat)->pos);
#endif
            zPlatform_BreakawayFallFX(plat, dt);
            plat->state = 3;

            if (plat->bm) {
                plat->model = plat->bm;
                plat->collModel = plat->model;
                xMat4x3Copy((xMat4x3*)plat->bm->Mat, (xMat4x3*)plat->am->Mat);
                plat->bound.mat = (xMat4x3*)plat->model->Mat;
            }

            if (!plat->atbl) {
                plat->tmr = 0.0f;
                zEntEvent(plat, eEventBreak);
                break;
            }

            xAnimState* ast = xAnimTableGetState(plat->atbl, "loop2");
            if (ast) {
                xAnimSingle* single = plat->model->Anim->Single;
                xAnimPlaySetState(single, ast);
                single->CurrentSpeed = 1.0f;
                xModelEval(plat->model);
                plat->tmr = single->State->Data->Duration;
            } else {
                plat->tmr = 0.0f;
            }

            zEntEvent(plat, eEventBreak);
        }
        break;
    case 3:
        plat->tmr -= dt;

        plat->elapsedTime += dt;
        if (plat->elapsedTime > plat->plat_asset->ba.collisionOffTime) {
            plat->chkby = k_XENT_COLLTYPE_NONE;
        }

        if (plat->collis->colls[0].flags & k_HIT_IT) {
            plat->state = 4;
            plat->pflags = plat->pflags & (U8)~(k_XENT_HAS_VELOCITY | k_XENT_HAS_GRAVITY);
            plat->collis->chk = 0;
            xVec3Copy(&plat->frame->vel, &g_O3);
            break;
        }

        if (plat->tmr <= 0.0f) {
            if (xBaseIsEnabled(plat)) {
                plat->tmr = plat->plat_asset->ba.collapseIdleTime;
                plat->state = 4;

                if (plat->atbl) {
                    xAnimState* ast = xAnimTableGetState(plat->atbl, "loop3");
                    if (!ast)
                        break;

                    xAnimSingle* single = plat->model->Anim->Single;
                    xAnimPlaySetState(single, ast);
                    single->CurrentSpeed = 1.0f;
                    xModelEval(plat->model);
                }
            } else {
                zPlatform_Reset(plat, sc);
            }
        }
        else if (plat->plat_asset->ba.collapseIdleTime - plat->tmr >= 25.0f) {
            plat->state = 5;
            plat->pflags = plat->pflags & (U8)~(k_XENT_HAS_VELOCITY | k_XENT_HAS_GRAVITY);
            plat->collis->chk = 0;
            xVec3Copy(&plat->frame->vel, &g_O3);
        }
        break;
    case 4:
        plat->tmr -= dt;

        plat->elapsedTime += dt;
        if (plat->elapsedTime > plat->plat_asset->ba.collisionOffTime) {
            plat->chkby = k_XENT_COLLTYPE_NONE;
        }

        if (plat->tmr <= 0.0f) {
            if (!plat->atbl) {
                plat->tmr = 0.0f;
                plat->state = 5;
                break;
            }

            xAnimState* ast = xAnimTableGetState(plat->atbl, "loop4");
            if (ast) {
                xAnimSingle* single = plat->model->Anim->Single;
                xAnimPlaySetState(single, ast);
                single->CurrentSpeed = 1.0f;
                xModelEval(plat->model);
                plat->tmr = single->State->Data->Duration;
            } else {
                plat->tmr = 0.0f;
            }

            plat->state = 5;
        }
        break;
    case 5:
        plat->tmr -= dt;
        if (plat->tmr <= 0.0f) {
            if (!plat->atbl) {
                plat->tmr = 0.0f;
                plat->state = 0;
                plat->elapsedTime = 0.0f;
                plat->pflags = plat->pflags & (U8)~(k_XENT_HAS_VELOCITY | k_XENT_HAS_GRAVITY);
                plat->collis->chk = 0;
                plat->chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
                break;
            }

            xAnimState* ast = xAnimTableGetState(plat->atbl, "idle");
            if (ast) {
                xAnimSingle* single = plat->model->Anim->Single;
                xAnimPlaySetState(single, ast);
                single->CurrentSpeed = 1.0f;
                xModelEval(plat->model);
            }

            plat->state = 0;
            plat->tmr = 0.0f;
            plat->elapsedTime = 0.0f;
            plat->pflags = plat->pflags & (U8)~(k_XENT_HAS_VELOCITY | k_XENT_HAS_GRAVITY);
            plat->collis->chk = 0;
            plat->chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
        }
        break;
    }
}

void zPlatform_Update(xEnt* entplat, xScene* sc, F32 dt)
{
    zPlatform* plat = (zPlatform*)entplat;

    xEntOpacityUpdate(&plat->opacity, plat, dt);

    xEntUpdate(plat, sc, dt);

    if (plat->destructible) {
        zDestructibleAsset_Update(plat, plat->destructible, sc, dt);
    }

    U16 state;
    xEntDrive* drv = ZPLAYER->GetDrive();

    switch (plat->subType) {
    case ePlatformTypeER:
        state = plat->motion.er.state;
        plat->state = state;
        break;
    case ePlatformTypeBreakaway:
        zPlatformBreakaway_Update(plat, sc, dt);
        break;
    case ePlatformTypeMech:
        state = plat->motion.mech.state;

        if (state != plat->state) {
            xEntMotionMechData* mkasst = &plat->motion.asset->mech;

            if (plat->state == k_XENTMECHSTATE_WAIT_RETURN) {
                zEntEvent(plat, eEventArriveHalfway);
            }
            else if (state == k_XENTMECHSTATE_DONE || state == k_XENTMECHSTATE_UNDONE ||
                     (!(mkasst->flags & k_XENTMOTIONMECH_ONCE) &&
                      (state == k_XENTMECHSTATE_SLIDE_FORTH || state == k_XENTMECHSTATE_ROT_FORTH))) {
                zEntEvent(plat, eEventArrive);
            }

            plat->state = state;
        }
        break;
    case ePlatformTypeSpringboard:
        plat->tmr -= dt;
        break;
    case ePlatformTypeConvBelt:
        if (plat == drv->old_driver || plat == drv->driver) {
            F32 s = plat == drv->driver ? drv->s : drv->os;
            xEnt* p = drv->driven;
            xVec3SMul(
                p->frame->setDpos(), xModelGetFrame(plat->model)->right, dt * (s * plat->plat_asset->cb.speed));
            ZPLAT_PRINT(p->frame->getDpos().x, p->frame->getDpos().y, p->frame->getDpos().z);
            xVec3AddTo(*(xVec3*)&p->model->Mat->pos, p->frame->getDpos());
        }
        break;
    case ePlatformTypeTeeter:
        if (plat != drv->old_driver && plat != drv->driver) {
            F32 ctilt = plat->frame->rot.axis.z;
            F32 itilt = plat->asset->ang.z;
            F32 dtilt = xabs(DEG2RAD(plat->plat_asset->teet.invmass) * dt);

            if (ctilt != itilt) {
                if (ctilt < itilt) {
                    dtilt = MIN(dtilt, itilt - ctilt);
                }
                else if (ctilt > itilt) {
                    dtilt = MAX(-dtilt, itilt - ctilt);
                }

                plat->frame->rot.axis.z += dtilt;
                xMat3x3Euler(
                    (xMat3x3*)plat->model->Mat, plat->frame->rot.axis.x, plat->frame->rot.axis.y,
                    plat->frame->rot.axis.z);

                xVec3* scale = &plat->asset->scale;
                xVec3SMulBy((xVec3*)&plat->model->Mat->right, scale->x);
                xVec3SMulBy((xVec3*)&plat->model->Mat->up, scale->y);
                xVec3SMulBy((xVec3*)&plat->model->Mat->at, scale->z);
            }
        } else {
            F32 s = plat == drv->driver ? drv->s : drv->os;
            xEnt* p = drv->driven;

            xVec3 lpos;
            xMat4x3Tolocal(&lpos, xModelGetFrame(plat->model), &p->frame->mat.pos);

            F32 cangle = plat->frame->rot.axis.z;
            F32 dangle = dt * (lpos.x * (-s * DEG2RAD(plat->plat_asset->teet.invmass)));
            F32 mangle = xabs(plat->plat_asset->teet.maxtilt);
            F32 eangle = dangle + cangle;
            F32 tangle = xabs(eangle) - mangle;

            if (tangle > 0.0f) {
                if (dangle < 0.0f) {
                    dangle += tangle;
                }
                else if (dangle > 0.0f) {
                    dangle -= tangle;
                }
            }

            plat->frame->rot.axis.z += dangle;
            xMat3x3Euler(
                (xMat3x3*)plat->model->Mat, plat->frame->rot.axis.x, plat->frame->rot.axis.y,
                plat->frame->rot.axis.z);

            xVec3* scale = &plat->asset->scale;
            xVec3SMulBy((xVec3*)&plat->model->Mat->right, scale->x);
            xVec3SMulBy((xVec3*)&plat->model->Mat->up, scale->y);
            xVec3SMulBy((xVec3*)&plat->model->Mat->at, scale->z);
        }
        break;
    case ePlatformTypePaddle:
        if (plat->tmr) {
            F32 time[3], orient;
            xMat3x3 orientrot, origrot;

            plat->tmr -= dt;
            if (plat->tmr < 0.0f) {
                plat->tmr = 0.0f;
                plat->state = 0;
            }

            orient = DEG2RAD(SolvePaddleMotion(plat, time, plat->tmr));
            xMat3x3RotC(&orientrot, 0.0f, 1.0f, 0.0f, orient);
            xMat3x3Euler(&origrot, plat->asset->ang.x, plat->asset->ang.y, plat->asset->ang.z);
            xMat3x3Mul((xMat3x3*)plat->model->Mat, &orientrot, &origrot);

            xVec3* scale = &plat->asset->scale;
            xVec3SMulBy((xVec3*)&plat->model->Mat->right, scale->x);
            xVec3SMulBy((xVec3*)&plat->model->Mat->up, scale->y);
            xVec3SMulBy((xVec3*)&plat->model->Mat->at, scale->z);
        }
        break;
    case ePlatformTypeFM:
        if (!(plat->plat_flags & 0x4)) {
            zPlatFM_Update(plat, sc, dt);
        }
        break;
    }

    if (plat->motion.type == k_XENTMOTIONTYPE_MP) {
        xMovePoint* src = plat->motion.mp.src;
        if (src != plat->src) {
            zEntEvent(plat, src, eEventArrive);
            plat->src = src;
        }
    }

    if (plat->motion.type == k_XENTMOTIONTYPE_SPLINE) {
        if (plat->motion.spl.arrived) {
            zEntEvent(plat, eEventArrive);
        }
    }

#if !IN_JUL19
    if (plat->driveInfo && (plat->driveInfo->flags & 0x8)) {
        F32 vecLen = xVec3Length((xVec3*)&plat->model->Mat->right);
        if (vecLen > EPSILON) {
            xVec3SMulBy((xVec3*)&plat->model->Mat->right, 1.0f / vecLen);
        }
        vecLen = xVec3Length((xVec3*)&plat->model->Mat->at);
        if (vecLen > EPSILON) {
            xVec3SMulBy((xVec3*)&plat->model->Mat->at, 1.0f / vecLen);
        }
    }

    if (plat->model && plat->frame) {
        xMat4x3Copy(&plat->frame->mat, (xMat4x3*)plat->model->Mat);
    }
#endif

    S32 moving;
    xVec3* opos = &plat->frame->oldmat.pos;
    xVec3* pos = &plat->frame->mat.pos;
    xVec3* orot = &plat->frame->oldrot.axis;
    xVec3* rot = &plat->frame->rot.axis;

    if (plat->subType == ePlatformTypeTeeter) {
        if (orot->x != rot->x || orot->y != rot->y || orot->z != rot->z) {
            moving = TRUE;
        } else {
            moving = FALSE;
        }
    }
    else if (plat->subType == ePlatformTypePaddle) {
        if (plat->tmr != 0.0f) {
            moving = TRUE;
        } else {
            moving = FALSE;
        }
    }
    else if (opos->x != pos->x || opos->y != pos->y || opos->z != pos->z || orot->x != rot->x ||
               orot->y != rot->y || orot->z != rot->z) {
        moving = TRUE;
    } else {
        moving = FALSE;
    }

    if (moving != plat->moving) {
        if (moving) {
            zEntEvent(plat, eEventStartMoving);
        } else {
            zEntEvent(plat, eEventStopMoving);
        }
    }

    plat->moving = moving;
}

void zPlatform_Move(xEnt* entplat, xScene* s, F32 dt, xEntFrame* frame)
{
    zPlatform* plat = (zPlatform*)entplat;

    xEntMotionMove(&plat->motion, s, dt, frame);
    xEntDriveUpdate(&plat->drv, s, dt);
}

void zPlatform_Shake(zPlatform* plat, F32, F32 ampl, F32 freq)
{
    xFFXShakeState* ss = xFFXShakeAlloc();
    if (ss) {
        xFFX* sfkt = xFFXAlloc();
        if (!sfkt) {
            xFFXShakeFree(ss);
            return;
        }

        ss->disp.x = 0.0f;
        ss->disp.y = -ampl;
        ss->disp.z = 0.0f;
        ss->dur = 1.0f;
        ss->alpha = -7.0f / ss->dur;
        ss->freq = freq;
        ss->tmr = 0.0f;
        sfkt->doEffect = xFFXShakeUpdateEnt;
        sfkt->fdata = ss;

        xFFXAddEffect(plat, sfkt);
    }
}

static void zPlatform_Tremble(zPlatform* plat, F32 ampl, F32 freq, F32 dur)
{
    xFFXShakeState* ss = xFFXShakeAlloc();
    if (ss) {
        xFFX* sfkt = xFFXAlloc();
        if (!sfkt) {
            xFFXShakeFree(ss);
            return;
        }

        xVec3SMul(&ss->disp, &globals.cam->mat.right, ampl);

        ss->dur = dur;
        ss->alpha = 1.0f / dur;
        ss->freq = freq;
        ss->tmr = 0.0f;
        sfkt->doEffect = xFFXShakeUpdateEnt;
        sfkt->fdata = ss;

        xFFXAddEffect(plat, sfkt);
    }
}

static void zPlatform_BreakawayFallFX(zPlatform* plat, F32)
{
}

void zPlatform_Mount(zPlatform* plat)
{
    if (plat->subType == ePlatformTypeBreakaway) {
        if (plat->state == 0) {
            if ((plat->plat_asset->ba.breakflags & 0x1) && ((zCommonPlayer*)ZPLAYER)->IsSneaking()) {
                plat->state = 1;
            } else {
                plat->state = 2;
                if (plat->plat_asset->ba.warningTime) {
                    zPlatform_Tremble(plat, 0.06f, 8.0f * M_PI, 1.0f + plat->plat_asset->ba.warningTime);
                }
            }
        }
    }
}

void zPlatform_Dismount(zPlatform* plat)
{
    if (plat->subType == ePlatformTypeBreakaway || plat->subType == ePlatformTypeSpringboard) {
        if (plat->state == 1 || (plat->subType == ePlatformTypeSpringboard && plat->state == 2)) {
            plat->state = 0;
        }

        if (sRumbleBreakaway) {
            zEntEvent(sRumbleBreakaway, eEventStopRumbleEffect, globals.currentActivePad);
        }
    }
}

static void zPlatformTranslate(xEnt* xent, xVec3* dpos, xMat4x3* dmat)
{
    zPlatform* plat = (zPlatform*)xent;

    xEntDefaultTranslate(plat, dpos, dmat);
    xEntMotionTranslate(&plat->motion, dpos, dmat);
}

static void zPlatFM_EventSetup(zPlatform* plat, const F32* toParam, S32 idx, U32 mask)
{
    zPlatFMRunTime* fmrt = plat->fmrt;
    F32 ds = toParam[0];
    F32 ttm = toParam[1];
    F32 atm = toParam[2];
    F32 dtm = toParam[3];

    if (ttm <= 0.0f) {
        return;
    }

    if (atm < 0.0f) atm = 0.0f; else if (atm > ttm) atm = ttm;
    atm = ttm - atm;
    if (dtm < 0.0f) dtm = 0.0f; else if (dtm > atm) dtm = atm;

    fmrt->tmrs[idx] = ttm;
    fmrt->ttms[idx] = ttm;
    fmrt->atms[idx] = atm;
    fmrt->dtms[idx] = dtm;
    fmrt->vms[idx] = 2.0f * ds / (ttm - dtm + atm);
    fmrt->dss[idx] = ds;
    fmrt->total_change[idx] = ds;
    fmrt->flags |= mask;
}

void zPlatformEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID)
{
    zPlatform* plat = (zPlatform*)to;

    if (plat->destructible && from != to) {
        zDestructibleAsset_EventCB(to, from, plat->destructible, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    switch (toEvent) {
    case eEventOn:
        if (!(plat->plat_flags & 0x1)) {
            plat->plat_flags |= 0x1;
        }
        break;

    case eEventOff:
        if (plat->plat_flags & 0x1) {
            plat->plat_flags &= (U16)~0x1;
        }
        break;

    case eEventToggle:
        if (plat->plat_flags & 0x1) {
            plat->plat_flags &= (U16)~0x1;
        } else {
            plat->plat_flags |= 0x1;
        }
        break;

    case eEventBreak:
        break;

    case eEventRun:
        if (plat->subType == ePlatformTypeFM) {
            plat->plat_flags &= (U16)~0x4;
            break;
        }
        if (plat->subType == ePlatformTypePaddle) {
            if (toParam) {
                S32 iParam0 = (S32)toParam[0];
                if (iParam0) {
                    if (plat->state == 0)
                        if ((plat->plat_asset->paddle.paddleFlags & 0x4) ||
                            !(iParam0 < 0 ? plat->ctr == 0 : plat->ctr + 1 == plat->plat_asset->paddle.countOrient))
                            zPlatform_PaddleStartRotate(plat, iParam0, (S32)toParam[1]);
                } else {
                    S32 destctr = (S32)toParam[1];
                    if (destctr >= 0 && destctr < plat->plat_asset->paddle.countOrient) {
                        plat->tmr = 1e-9f;
                        plat->state = 2;
                        plat->ctr = destctr;
                    }
                }
            }
            break;
        }
        if (plat->subType == ePlatformTypeMech &&
            (plat->motion.mech.state == k_XENTMECHSTATE_DONE || plat->motion.mech.state == k_XENTMECHSTATE_UNDONE)) {
            xEntMotionReset(&plat->motion, globals.sceneCur);
        }
        xEntMotionRun(&plat->motion);
        break;

    case eEventStop:
        if (plat->subType == ePlatformTypeFM) {
            plat->plat_flags |= 0x4;
            break;
        }
        xEntMotionStop(&plat->motion);
        break;

    case eEventTranslLocalX:
        if (plat->subType == ePlatformTypeFM) {
            zPlatFM_EventSetup(plat, toParam, 0, 0x1);
        }
        break;

    case eEventTranslLocalY:
        if (plat->subType == ePlatformTypeFM) {
            zPlatFM_EventSetup(plat, toParam, 1, 0x2);
        }
        break;

    case eEventTranslLocalZ:
        if (plat->subType == ePlatformTypeFM) {
            zPlatFM_EventSetup(plat, toParam, 2, 0x4);
        }
        break;

    case eEventTranslWorldX:
        if (plat->subType == ePlatformTypeFM) {
            zPlatFM_EventSetup(plat, toParam, 3, 0x8);
        }
        break;

    case eEventTranslWorldY:
        if (plat->subType == ePlatformTypeFM) {
            zPlatFM_EventSetup(plat, toParam, 4, 0x10);
        }
        break;

    case eEventTranslWorldZ:
        if (plat->subType == ePlatformTypeFM) {
            zPlatFM_EventSetup(plat, toParam, 5, 0x20);
        }
        break;

    case eEventTranslateToAbsoluteX:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = toParam[0] - plat->model->Mat->pos.x;
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 3, 0x8);
        }
        break;

    case eEventTranslateToAbsoluteY:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = toParam[0] - plat->model->Mat->pos.y;
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 4, 0x10);
        }
        break;

    case eEventTranslateToAbsoluteZ:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = toParam[0] - plat->model->Mat->pos.z;
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 5, 0x20);
        }
        break;

    case eEventRotLocalX:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = DEG2RAD(toParam[0]);
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 6, 0x40);
        }
        break;

    case eEventRotLocalY:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = DEG2RAD(toParam[0]);
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 7, 0x80);
        }
        break;

    case eEventRotLocalZ:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = DEG2RAD(toParam[0]);
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 8, 0x100);
        }
        break;

    case eEventRotWorldX:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = DEG2RAD(toParam[0]);
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 9, 0x200);
        }
        break;

    case eEventRotWorldY:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = DEG2RAD(toParam[0]);
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 10, 0x400);
        }
        break;

    case eEventRotWorldZ:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = DEG2RAD(toParam[0]);
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 11, 0x800);
        }
        break;

    case eEventRotateToAbsoluteX:
        if (plat->subType == ePlatformTypeFM) {
            F32 desired_angle = xAngleClampFast(DEG2RAD(toParam[0]));
            // BUG: the Y axis's angle, not X's
            F32 current_angle = xatan2(plat->model->Mat->at.x, plat->model->Mat->at.z);
            F32 delta_angle = xAngleClampFast(desired_angle - current_angle);
            if (delta_angle > M_PI) {
                delta_angle -= 2.0f * M_PI;
            }
            F32 tp[4];
            tp[0] = delta_angle;
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 9, 0x200);
        }
        break;

    case eEventRotateToAbsoluteY:
        if (plat->subType == ePlatformTypeFM) {
            F32 desired_angle = xAngleClampFast(DEG2RAD(toParam[0]));
            F32 current_angle = xatan2(plat->model->Mat->at.x, plat->model->Mat->at.z);
            F32 delta_angle = xAngleClampFast(desired_angle - current_angle);
            if (delta_angle > M_PI) {
                delta_angle -= 2.0f * M_PI;
            }
            F32 tp[4];
            tp[0] = delta_angle;
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 10, 0x400);
        }
        break;

    case eEventRotateToAbsoluteZ:
        if (plat->subType == ePlatformTypeFM) {
            F32 desired_angle = xAngleClampFast(DEG2RAD(toParam[0]));
            F32 current_angle = xatan2(plat->model->Mat->right.y, plat->model->Mat->right.x);
            F32 delta_angle = xAngleClampFast(desired_angle - current_angle);
            if (delta_angle > M_PI) {
                delta_angle -= 2.0f * M_PI;
            }
            F32 tp[4];
            tp[0] = delta_angle;
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 11, 0x800);
        }
        break;

    case eEventScale:
        if (plat->subType == ePlatformTypeFM) {
            F32 tp[4];
            tp[0] = toParam[0] - 1.0f;
            tp[1] = toParam[1];
            tp[2] = toParam[2];
            tp[3] = toParam[3];
            zPlatFM_EventSetup(plat, tp, 12, 0x1000);
        }
        break;

    case eEventForward:
        if (plat->subType == ePlatformTypeMech) {
            xEntMechForward(&plat->motion);
        }
        break;

    case eEventReverse:
        xEntMotionReverse(&plat->motion);
        break;

    case eEventReset:
        zPlatform_Reset(plat, globals.sceneCur);
        break;

    case eEventVisible:
    case eEventFastVisible:
        xEntShow(plat);
        break;

    case eEventInvisible:
    case eEventFastInvisible:
        xEntHide(plat);
        break;

    case eEventCollision_Visible_On:
        xEntShow(plat);
    case eEventCollisionOn:
        plat->chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
        plat->bupdate(plat, (xVec3*)&plat->model->Mat->pos);
        break;

    case eEventCollision_Visible_Off:
        xEntHide(plat);
    case eEventCollisionOff:
        plat->chkby = k_XENT_COLLTYPE_NONE;
        break;

    case eEventCollisionReset:
        if (!(plat->plat_asset->flags & 0x4)) {
            plat->chkby = k_XENT_COLLTYPE_NONE;
        } else {
            plat->chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
        }
        plat->bupdate(plat, (xVec3*)&plat->model->Mat->pos);
        break;

    case eEventCameraCollideOn:
        zCollGeom_CamEnable(plat);
        break;

    case eEventCameraCollideOff:
        zCollGeom_CamDisable(plat);
        break;

    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    case eEventAnimStop:
    case eEventAnimPause:
    case eEventAnimResume:
    case eEventAnimTogglePause:
    case eEventAnimPlayRandom:
    case eEventAnimPlayMaybe:
        zEntAnimEvent(plat, toEvent, toParam);
        break;

    case eEventSetSpeed:
        xEntMotionSetSpeed(&plat->motion, toParam[0]);
        break;

    case eEventIncreaseSpeed:
        xEntMotionSetSpeed(&plat->motion, toParam[0] + xEntMotionGetSpeed(&plat->motion));
        break;

    case eEventDecreaseSpeed:
        xEntMotionSetSpeed(&plat->motion, xEntMotionGetSpeed(&plat->motion) - toParam[0]);
        break;

    case eEventAccelerate:
        xEntMPAccelerate(&plat->motion, toParam[0], toParam[1]);
        break;

    case eEventSetSkyDome:
        xSkyDome_AddEntity(plat, toParam[0], toParam[1], toParam[2] == 0.0f);
        break;

    case eEventMount:
        if (toParamWidget) {
            F32 mt = EPSILON;
            if (toParam[0]) {
                mt = toParam[0];
            }

            xEntDriveMount(&plat->drv, (xEnt*)toParamWidget, mt, NULL);
        }

        if (plat->subType == ePlatformTypeBreakaway) {
            if (plat->state == 0 || plat->state == 1) {
                plat->state = 1;
            }
        }
        break;

    case eEventDismount:
        if (toParamWidget) {
            F32 mt = EPSILON;
            if (toParam[0]) {
                mt = toParam[0];
            }

            xEntDriveDismount(&plat->drv, mt);
        }
        break;

    case eEventSetUpdateDistance:
        if (globals.updateMgr) {
            if (toParam[0] <= 0.0f) {
                xUpdateCull_SetCB(globals.updateMgr, plat, xUpdateCull_AlwaysTrueCB, NULL);
            } else {
                FloatAndVoid dist;
                dist.f = xsqr(toParam[0]);
                xUpdateCull_SetCB(globals.updateMgr, plat, xUpdateCull_DistanceSquaredCB, dist.v);
            }
        }
        break;

    case eEventLaunchShrapnel: {
        zShrapnelAsset* shrap = (zShrapnelAsset*)toParamWidget;
        if (shrap && shrap->initCB) {
            xVec3 currVel;
            xVec3Sub(&currVel, &plat->frame->mat.pos, &plat->frame->oldmat.pos);
            xVec3SMulBy(&currVel, 1.0f / globals.update_dt);
            shrap->initCB(shrap, plat->model, &currVel, NULL);
        }
        break;
    }

    case eEventSetLightKit:
        xModelSetLightKit(plat->model, (xLightKit*)toParamWidget);
        break;

    case eEventSetOpacity:
#if IN_JUL19
        if (toParam[0] > 0.0f && plat->model) {
#else
        if (toParam[0] >= 0.0f && plat->model) {
#endif
            plat->model->Alpha = toParam[0];
        }

        plat->opacity.delta_opacity = toParam[1];
        plat->opacity.delta_opacity_2 = toParam[2];
        break;

#if !IN_JUL19
    case eEventDrivenbyOn:
        if (plat->driveInfo) {
            plat->driveInfo->flags |= 0x1;
        }
        break;

    case eEventDrivenbyOff:
        if (plat->driveInfo) {
            plat->driveInfo->flags &= ~0x1;
        }
        break;
#endif
    }
}
