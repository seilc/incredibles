#include "xCommon.h"
#include "zElastiGirlPlayer.h"

#include "xCollideSweptSphere.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zIncrediSlam.h"
#include "zGrapple.h"
#include "zReticle.h"
#include "zCam.h"
#include "zQuaternion.h"
#include "zCombatEffects.h"
#include "zCombatSystem.h"
#include "zThrowableSystem.h"
#include "zCombo.h"
#include "zBomb.h"
#include "zEnt.h"
#include "zEntButton.h"
#include "zEntSimpleObj.h"
#include "zCameraRBand.h"
#include "zSlideCamera.h"
#include "zDestructible.h"
#include "zNPCCommon.h"
#include "zNPCNavigation.h"
#include "zNPCMeleeShielded.h"
#include "zMain.h"
#include "zGrid.h"
#include "zNPCTypes.h"
#include "zEvent.h"
#include "xModelAsset.h"
#include "xstransvc.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xDraw.h"
#include "xRenderBuffer.h"
#include "xIM.h"

#include <stdio.h>

static S32 eEA_Head = 0;
static S32 eEA_Torso = 1;
static S32 eEA_LeftArm = 2;
static S32 eEA_LeftHand = 3;
static S32 eEA_RightArm = 4;
static S32 eEA_RightHand = 5;
static S32 eEA_Hair = 6;
static S32 eEA_Count = 7;

namespace {

const xVec3 BOUND_OFFSET = { 0.0f, 0.53f, 0.0f };

} // namespace

static S32 atomicIndex;
static S32 vertexIndex = -1;
static xModelTag vertTag;
static F32 sDrawRadius = -0.98f;
static F32 sBaseAtOffset = -0.05f;
static F32 sStepLengthFactor = 0.65f;
static F32 sMinStepLength = 0.01f;
static F32 sMaxStepLength = 0.65f;
static F32 sMinParamDist = 0.01f;
static F32 sMaxParamDist = 3.5f;
static F32 sLimbSpeed = 70.0f;
static F32 sMinFactorSpeed = 6.67f;
static F32 sSectionRadius = 0.0345f;
static F32 sMinU = 0.4f;
static F32 sRangeU = 0.2f;
static F32 sMinV = 0.76f;
static F32 sRangeV = 0.23f;
static F32 sAmbientRed = 0.25f;
static F32 sAmbientGreen;
static F32 sAmbientBlue;
static F32 sSwingRadius = 3.5f;
static F32 sSwingTargetRadius = 10.5f;
static F32 sSwingReelTargetRadius = 15.0f;
static F32 sPreSwingVelocity = 18.0f;
static F32 sSwingSpringK = 150.0f;
static F32 sSwingGravity = -23.0f;
static F32 sSwingInputMult = 4.0f;
static F32 sForcedLerp = 1.0f;
static F32 sRetractVel = 17.5f;
static F32 sMinHoldMag = 0.5f;
static F32 sKickOutVel = 6.0f;
static F32 sKickUpVel = 9.0f;
#if !IN_JUL19
static U8 sGrappleReticleRed = 125;
static U8 sGrappleReticleGreen = 225;
static U8 sGrappleReticleBlue = 100;
#endif
static xVec3 sRetractPos = { -0.15f, 2.5f, 1.0f };
static F32 sNPCRotSpeed = 2.0f * M_PI;
static F32 sNPCPrefAng = M_PI_2;
static F32 sNPCTossBackAng = 2.6012f;
static F32 sNPCTossForwardAng = 0.5404f;
static F32 sGrabRotSpeed = M_PI;
static F32 sMaxTargetDist = 20.0f;
static F32 sMinTargetDist = 3.0f;
static F32 sMinTargetDot = 0.70711f;
static F32 sStretchFactorAccel = 0.05f;
static F32 sStretchFactorMaxVel = 0.4f;
static F32 sStretchFactorSubtract = 0.2f;
static F32 sSpinMaxLag;
static F32 sSpinPosSpringD = 5.0f;
static F32 sSpinPosSpringK = 15.0f;
static F32 sSpinMinRadius = 0.7f;
static F32 sSpinMinSpeed = 3.5f;
static F32 sSpinMaxSpeed = 6.5f;
static F32 sSpinRampTime = 0.3f;
static F32 sSpinYDrop = 0.25f;

struct SpinPowerLevel
{
    F32 maxRadius;
    S32 maxSpins;
};

static SpinPowerLevel sSpinLevel[5] = {
    { 1.3f, 1 },
    { 2.0f, 1 },
    { 2.0f, 2 },
    { 2.6f, 2 },
    { 2.9f, 3 },
};

void zElastiGirlPlayer::ParseIni()
{
    zCommonPlayer::ParseIni();

    GetParameter("eEA_Head", &eEA_Head, 0);
    GetParameter("eEA_Torso", &eEA_Torso, 1);
    GetParameter("eEA_LeftArm", &eEA_LeftArm, 2);
    GetParameter("eEA_LeftHand", &eEA_LeftHand, 3);
    GetParameter("eEA_RightArm", &eEA_RightArm, 4);
    GetParameter("eEA_RightHand", &eEA_RightHand, 5);
    GetParameter("eEA_Hair", &eEA_Hair, 6);
    GetParameter("eEA_Count", &eEA_Count, 7);

    GetParameter("leftArmBegin.verts0", &leftArm.begin.verts[0], g_O3);
    GetParameter("leftArmBegin.verts1", &leftArm.begin.verts[1], g_O3);
    GetParameter("leftArmBegin.verts2", &leftArm.begin.verts[2], g_O3);
    GetParameter("leftArmBegin.verts3", &leftArm.begin.verts[3], g_O3);
    GetParameter("leftArmBegin.verts4", &leftArm.begin.verts[4], g_O3);
    GetParameter("leftArmBegin.verts5", &leftArm.begin.verts[5], g_O3);
    GetParameter("leftArmBegin.boneIndex", &leftArm.begin.boneIndex, 23);
    GetParameter("leftArmBegin.toBoneIndex", &leftArm.begin.toBoneIndex, 24);
    GetParameter("leftArmBegin.boneDir", &leftArm.begin.boneDir, g_O3);
    GetParameter("leftArmEnd.verts0", &leftArm.end.verts[0], g_O3);
    GetParameter("leftArmEnd.verts1", &leftArm.end.verts[1], g_O3);
    GetParameter("leftArmEnd.verts2", &leftArm.end.verts[2], g_O3);
    GetParameter("leftArmEnd.verts3", &leftArm.end.verts[3], g_O3);
    GetParameter("leftArmEnd.verts4", &leftArm.end.verts[4], g_O3);
    GetParameter("leftArmEnd.verts5", &leftArm.end.verts[5], g_O3);
    GetParameter("leftArmEnd.boneIndex", &leftArm.end.boneIndex, 25);
    GetParameter("leftArmEnd.toBoneIndex", &leftArm.end.toBoneIndex, 26);
    GetParameter("leftArmEnd.boneDir", &leftArm.end.boneDir, g_O3);
    GetParameter("leftArmAnchor.boneIndex", &leftArm.anchor.boneIndex, 27);
    GetParameter("leftArmAnchor.offset", &leftArm.anchor.offset, g_O3);
    GetParameter("leftArmAnchor.dir", &leftArm.anchor.dir, g_O3);

    GetParameter("rightArmBegin.verts0", &rightArm.begin.verts[0], g_O3);
    GetParameter("rightArmBegin.verts1", &rightArm.begin.verts[1], g_O3);
    GetParameter("rightArmBegin.verts2", &rightArm.begin.verts[2], g_O3);
    GetParameter("rightArmBegin.verts3", &rightArm.begin.verts[3], g_O3);
    GetParameter("rightArmBegin.verts4", &rightArm.begin.verts[4], g_O3);
    GetParameter("rightArmBegin.verts5", &rightArm.begin.verts[5], g_O3);
    GetParameter("rightArmBegin.boneIndex", &rightArm.begin.boneIndex, 23);
    GetParameter("rightArmBegin.toBoneIndex", &rightArm.begin.toBoneIndex, 24);
    GetParameter("rightArmBegin.boneDir", &rightArm.begin.boneDir, g_O3);
    GetParameter("rightArmEnd.verts0", &rightArm.end.verts[0], g_O3);
    GetParameter("rightArmEnd.verts1", &rightArm.end.verts[1], g_O3);
    GetParameter("rightArmEnd.verts2", &rightArm.end.verts[2], g_O3);
    GetParameter("rightArmEnd.verts3", &rightArm.end.verts[3], g_O3);
    GetParameter("rightArmEnd.verts4", &rightArm.end.verts[4], g_O3);
    GetParameter("rightArmEnd.verts5", &rightArm.end.verts[5], g_O3);
    GetParameter("rightArmEnd.boneIndex", &rightArm.end.boneIndex, 25);
    GetParameter("rightArmEnd.toBoneIndex", &rightArm.end.toBoneIndex, 26);
    GetParameter("rightArmEnd.boneDir", &rightArm.end.boneDir, g_O3);
    GetParameter("rightArmAnchor.boneIndex", &rightArm.anchor.boneIndex, 27);
    GetParameter("rightArmAnchor.offset", &rightArm.anchor.offset, g_O3);
    GetParameter("rightArmAnchor.dir", &rightArm.anchor.dir, g_O3);

    GetParameter("sectionRadius", &sSectionRadius, 0.0345f);
    GetParameter("texUMin", &sMinU, 1.0f / 256.0f);
    GetParameter("texURange", &sRangeU, 0.3671875f);
    GetParameter("texVMin", &sMinV, 1.0f / 256.0f);
    GetParameter("texVRange", &sRangeV, 0.6796875f);
    GetParameter("ambientRed", &sAmbientRed, 0.25f);
    GetParameter("ambientGreen", &sAmbientGreen, 0.0f);
    GetParameter("ambientBlue", &sAmbientBlue, 0.0f);

    GetParameter("ThrowDamage", &throwDamage, 0);
}

void zElastiGirlPlayer::Init(xEntAsset* asset)
{
    zCommonPlayer::Init(asset);

#if !IN_JUL19
    if (globals.sceneCur->sceneID == IDTAG('B','M','0','1')) {
        new zIncrediSlam;
        new zIncrediSlam;
    }

    InitAtomicRenderOrder();
#endif

    collisionMasterRadius = 0.53f;

    for (S32 i = 0; i < 3; i++) {
        for (S32 j = 0; j < 4; j++) {
            leftArm.func[i][j].next = &leftArm.func[i][j + 1];
            rightArm.func[i][j].next = &rightArm.func[i][j + 1];
        }
        leftArm.func[i][4].next = NULL;
        rightArm.func[i][4].next = NULL;
    }

    leftArm.interpFunc[0].next = &leftArm.interpFunc[1];
    leftArm.interpFunc[1].next = NULL;
    leftArm.flags = 0;
    leftArm.id = HASH_LEFT;
    leftArm.factor = 0.0f;
    leftArm.factorSpeed = 0.0f;
    SeedLimbPattern(&leftArm);

    leftArm.limbAtomic = GetAtomic(eEA_LeftArm);

    RwTexture* tex;
    if (brain_id == PLAYER_TYPE_ELASTI_GIRL_OLD) {
        tex = (RwTexture*)xSTFindAsset(xStrHash("elastigirl_super.RW3"));
    } else {
        tex = (RwTexture*)xSTFindAsset(xStrHash("elastigirl_young.RW3"));
    }

    if (tex) {
        leftArm.rast = tex->raster;
    } else {
        leftArm.rast = NULL;
    }

    leftArm.begin.atomic = GetAtomic(eEA_Torso);
    leftArm.end.atomic = GetAtomic(eEA_LeftHand);

    rightArm.interpFunc[0].next = &rightArm.interpFunc[1];
    rightArm.interpFunc[1].next = NULL;
    rightArm.flags = 0;
    rightArm.id = HASH_RIGHT;
    rightArm.factor = 0.0f;
    rightArm.factorSpeed = 0.0f;
    SeedLimbPattern(&rightArm);

    rightArm.limbAtomic = GetAtomic(eEA_RightArm);

    if (tex) {
        rightArm.rast = tex->raster;
    } else {
        rightArm.rast = NULL;
    }

    rightArm.begin.atomic = GetAtomic(eEA_Torso);
    rightArm.end.atomic = GetAtomic(eEA_RightHand);

    activeLimbID = leftArm.id;

    for (S32 i = 0; i < 6; i++) {
        iModelTagSetup(&leftArm.begin.tags[i], leftArm.begin.atomic->Data, leftArm.begin.verts[i].x,
                       leftArm.begin.verts[i].y, leftArm.begin.verts[i].z);
        iModelTagSetup(&leftArm.end.tags[i], leftArm.end.atomic->Data, leftArm.end.verts[i].x,
                       leftArm.end.verts[i].y, leftArm.end.verts[i].z);
        iModelTagSetup(&rightArm.begin.tags[i], rightArm.begin.atomic->Data, rightArm.begin.verts[i].x,
                       rightArm.begin.verts[i].y, rightArm.begin.verts[i].z);
        iModelTagSetup(&rightArm.end.tags[i], rightArm.end.atomic->Data, rightArm.end.verts[i].x,
                       rightArm.end.verts[i].y, rightArm.end.verts[i].z);
    }

    fpCam.create();
    fpCam.yawSpeed = 2.0f;
    fpCam.pitchSpeed = 2.0f;
    fpCam.minPitch = -1.1f;
    fpCam.maxPitch = 1.1f;
    fpCam.boneIndex = 8;
    xVec3Init(&fpCam.boneOffset, 0.0f, 0.13f, 0.15f);
    fpCam.fpFlags = 0;
    fpCam.cfg_common.blend_time = 1.0f;

    swingCam.create();
    swingCam.yawSpeed = 2.0f;
    swingCam.unlockedLag = 1.0f;
#if IN_JUL19
    swingCam.orient.euler.pitch = 0.075f;
    swingCam.coord.cylinder.dist = 5.0f;
    swingCam.coord.cylinder.height = 2.0f;
#else
    swingCam.pref[0].dist = 5.0f;
    swingCam.pref[0].height = 3.0f;
    swingCam.pref[0].pitchCorrect = 0.2f;
    swingCam.pref[0].targetHeight = 1.0f;
    swingCam.pref[1].dist = 4.25f;
    swingCam.pref[1].height = 1.25f;
    swingCam.pref[1].pitchCorrect = 0.1f;
    swingCam.pref[1].targetHeight = 0.5f;
    swingCam.pref[2].dist = 3.5f;
    swingCam.pref[2].height = -0.5f;
    swingCam.pref[2].pitchCorrect = 0.0f;
    swingCam.pref[2].targetHeight = 0.0f;
    swingCam.distSpeed = 1.0f;
    swingCam.heightSpeed = 1.0f;
    swingCam.lockFactorSpeed = 3.0f;
    swingCam.unlockFactorSpeed = 1.0f;
#endif
    swingCam.cfg_common.blend_time = 0.5f;
    swingCam.camSwingFlags = k_ZCAMSWING_UNLOCKED;

    xVec3Init(&leftFoot.offset, 0.0f, -0.005f, 0.0f);
    leftFoot.bone = 57;
    xVec3Init(&leftFoot.lockPos, 0.0f, 0.0f, 0.0f);
    xVec3Init(&rightFoot.offset, 0.0f, -0.005f, 0.0f);
    rightFoot.bone = 61;
    xVec3Init(&rightFoot.lockPos, 0.0f, 0.0f, 0.0f);

#if IN_JUL19
    hAttackSpinLoopGroup = xSndMgrGetSoundGroup(xStrHash("Spin_Loop"));
    hAttackWheelLoopGroup = xSndMgrGetSoundGroup(xStrHash("Wheel_Loop"));
    hAttackSpinLoop = ISNDHANDLE_INVALID;
    hAttackWheelLoop = ISNDHANDLE_INVALID;
#else
    hSwingGrabReleaseGroup = xSndMgrGetSoundGroup(xStrHash("EG_Swing_Grab_Release_SGRP"));
    hSwingForwardGroup = xSndMgrGetSoundGroup(xStrHash("EG_Swing_Forward_sgrp"));
    hSwingBackGroup = xSndMgrGetSoundGroup(xStrHash("EG_Swing_Back_sgrp"));
#endif

    spinInfo.numSpins = 0;
    spinInfo.maxSpins = 1;
}

#if !IN_JUL19
void zElastiGirlPlayer::InitAtomicRenderOrder()
{
    atomics_count = 0;
    atomics_order = NULL;

    U32 assetID = asset->modelInfoID;

    atomics_order = (U32*)xMEMALLOC(12 * sizeof(U32), 0);
    for (U32 i = 0; i < 12; i++) {
        atomics_order[i] = i;
    }

    U16 size;
    xModelAssetParam* param = zEntGetModelParams(assetID, &size);
    while (param) {
        char buffer[256];
        sprintf(buffer, "Atomic%d", atomics_count);
        if (param->HashID == xStrHash(buffer)) {
            buffer[0] = '\0';
            sprintf(buffer, "%s", param->String);
            U32 idx = buffer[0] - '0';
            atomics_order[atomics_count++] = idx;
        }
        param = zParamGetNext(param, &size);
    }
}
#endif

void zElastiGirlPlayer::SceneSetup()
{
    zThrowableSystemUseStrongVel(false);
    zCombatEffects::PunchEffect::SetPunchEffectColor(g_RED);
    zCommonPlayer::SceneSetup();
}

void zElastiGirlPlayer::Reset()
{
    zCommonPlayer::Reset();

    egirlFlags.swinging = 0;
    egirlFlags.grabbing = 0;
    egirlFlags.stillHolding = 0;
    grabTarget = NULL;
    lastTarget = NULL;
    spinInfo.numSpins = 0;
    spinInfo.maxSpins = 1;
#if !IN_JUL19
    currGrapple = NULL;
#endif

    xModelInstance* hair = GetAtomic(eEA_Hair);
    hair->sortBias = -2;
}

void zElastiGirlPlayer::BoundUpdate(xVec3*)
{
    bound.sph.center = frame->mat.pos + BOUND_OFFSET;
    xVec3Add(&bound.sph.center, (xVec3*)&model->Mat->pos, &BOUND_OFFSET);
    bound.sph.r = 0.53f;

    GetBonePos(&extraSpheres[0].center, 8, &g_O3, (xMat4x3*)model->Mat);
    extraSpheres[0].r = 0.4f;
#if IN_JUL19
    if (extraSpheres[0].center.y < bound.sph.center.y) {
        extraSpheres[0].center.y = bound.sph.center.y;
    }
#else
    if (extraSpheres[0].center.y - extraSpheres[0].r < bound.sph.center.y - bound.sph.r) {
        extraSpheres[0].center.y = extraSpheres[0].r + (bound.sph.center.y - bound.sph.r);
    }
#endif

    numExtraSpheres = 1;

    if (model->Anim->Single->State->ID == xStrHash("AttackJumpKick01") && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES) {
        numExtraSpheres++;
        xSphere* calves = &extraSpheres[numExtraSpheres - 1];
        xVec3Copy(&calves->center, &g_O3);

        xVec3 center;
        GetBonePos(&center, 56, &g_O3, (xMat4x3*)model->Mat);
        xVec3AddScaled(&calves->center, &center, 0.25f);
        GetBonePos(&center, 55, &g_O3, (xMat4x3*)model->Mat);
        xVec3AddScaled(&calves->center, &center, 0.25f);
        GetBonePos(&center, 60, &g_O3, (xMat4x3*)model->Mat);
        xVec3AddScaled(&calves->center, &center, 0.25f);
        GetBonePos(&center, 59, &g_O3, (xMat4x3*)model->Mat);
        xVec3AddScaled(&calves->center, &center, 0.25f);
        calves->r = 0.35f;
    }

    xBoundUpdate(&bound);
    QuickCullMergeExtraSpheres();
    zGridUpdateEnt(this);
}

#if !IN_JUL19
void zElastiGirlPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                    U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventControlOff:
        StopGrabbing();
        break;
    }

    zCommonPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}
#endif

void zElastiGirlPlayer::Update(F32 dt)
{
    zCommonPlayer::Update(dt);

    stepfx.Update_StepFX(dt, 56, 57, 60, 61, this);

    if (currGrapple) {
        xVec3 grapPos;
        zGrapple_GetPosition(currGrapple, &grapPos);

        if ((leftArm.flags & 0x1) && !(leftArm.flags & 0x2)) {
            if (leftArm.flags & 0x8) {
                xVec3Copy(&leftArm.targTP, &grapPos);
            } else {
                xVec3Copy(&leftArm.touchPoint, &grapPos);
            }
        }

        if ((rightArm.flags & 0x1) && !(rightArm.flags & 0x2)) {
            if (rightArm.flags & 0x8) {
                xVec3Copy(&rightArm.targTP, &grapPos);
            } else {
                xVec3Copy(&rightArm.touchPoint, &grapPos);
            }
        }
    }

    GrabUpdate(dt);

    bool grounded = Get_floor_collision();
    if (grounded) {
        if (!egirlFlags.swinging && swingCam.started()) {
            zCamRemove(swingCam, false);
        }

        if (Get_needStandUpSpeed()) {
            upSpeed = 2.0f * M_PI;
#if IN_JUL19
            Set_needStandUpSpeed(false);
#else
            Clear_needStandUpSpeed();
#endif
        }
    }

    if (egirlFlags.swinging && !swingCam.started()) {
#if IN_JUL19
        zCamAdd(swingCam, false);
#else
        swingCam.cfg_common.priority = 0x82;
        zCamAdd(swingCam, fpCam.started());
#endif
    }

    grappleTarget = FindGrappleTarget();

#if IN_JUL19
    if (grabTarget) {
#else
    bool canTarget = (xEntGetAnimFlags(this) & 0xF) != 4;

    if (grabTarget && canTarget) {
#endif
        if (egirlFlags.grabbing != 3) {
            xVec3 retPos;
            if (grabTarget->baseType == eBaseTypeNPC) {
                GetBonePos(&retPos, npcGrabBone, &npcGrabOffset, (xMat4x3*)grabTarget->model->Mat);
            } else {
                xVec3Copy(&retPos, xBoundCenter(&grabTarget->bound));
            }

            if (grabTarget == lastTarget) {
                zReticle_MoveActive(&retPos, 1.4f);
            } else {
                zReticle_NewActive(&retPos, 1.4f);
                lastTarget = grabTarget;
            }
        } else if (throwTarget) {
            xVec3 retPos;
            xVec3Copy(&retPos, throwTargetPos);

            if (throwTarget == lastTarget) {
                zReticle_MoveActive(&retPos, 1.4f);
            } else {
                zReticle_NewActive(&retPos, 1.4f);
                lastTarget = throwTarget;
            }
        } else {
            zReticle_ActiveOff();
            lastTarget = NULL;
        }
#if IN_JUL19
    } else if (punchTarget) {
#else
    } else if (punchTarget && canTarget) {
#endif
        xVec3 retPos;
        xVec3Copy(&retPos, xBoundCenter(&punchTarget->bound));

        if (punchTarget == lastTarget) {
            zReticle_MoveActive(&retPos, 1.4f);
        } else {
            zReticle_NewActive(&retPos, 1.4f);
            lastTarget = punchTarget;
        }
    } else if (grappleTarget) {
        xVec3 retPos;
        zGrapple_GetPosition(grappleTarget, &retPos);

        if (grappleTarget == lastTarget) {
            zReticle_MoveActive(&retPos, 1.4f);
        } else {
#if IN_JUL19
            zReticle_NewActive(&retPos, 1.4f);
#else
            xColor color;
            color.r = sGrappleReticleRed;
            color.g = sGrappleReticleGreen;
            color.b = sGrappleReticleBlue;
            zReticle_NewActive(&retPos, 1.4f, &color);
#endif
            lastTarget = grappleTarget;
        }
    } else {
        zReticle_ActiveOff();
        lastTarget = NULL;
    }

    StretchRangeUpdate(dt);
    Update_Control();
}

#if !IN_JUL19
void zElastiGirlPlayer::AttackHit(bool hitEnv)
{
    if (!hitEnv || !(xEntGetAnimFlags(this) & 0x800)) {
        RumbleForDamage(GetCombat()->runningAttack->damage);
    }
}
#endif

S32 zElastiGirlPlayer::CalcTangentPoint(xVec3* result, xVec3* p, xVec3* vel, xVec3* center, F32 radius)
{
    xVec3 perp;
    xVec3 dir;
    xVec3Sub(&dir, p, center);

    F32 dist = xVec3Length(&dir);
    if (dist < radius) {
        xVec3Copy(result, center);
        return 0;
    }

    xVec3SMulBy(&dir, 1.0f / dist);

    F32 dot = xVec3Dot(&dir, vel);

    xVec3Copy(&perp, vel);
    xVec3AddScaled(&perp, &dir, -dot);

    F32 len = xVec3Length(&perp);
    if (len < EPSILON) {
        xVec3 axis;
        xVec3Init(&axis, dir.z, 0.0f, -dir.x);

        len = xVec3Length(&axis);
        if (len < EPSILON) {
            xVec3Init(&perp, 1.0f, 0.0f, 0.0f);
        } else {
            xVec3SMulBy(&axis, 1.0f / len);
            xVec3Cross(&perp, &axis, &dir);
        }
    } else {
        xVec3SMulBy(&perp, 1.0f / len);
    }

    F32 dMul = xsqr(radius) / dist;
    dist = xsqrt(xsqr(radius) - xsqr(dMul));

    xVec3Copy(result, center);
    xVec3AddScaled(result, &perp, dist);
    xVec3AddScaled(result, &dir, dMul);
    return 1;
}

static const F32 drivingLerpTable[12] = {
    -0.3f * M_PI, 0.0f, 0.55f * M_PI, 1.0f, 1.35f * M_PI, 2.0f, 1.55f * M_PI, 0.0f, 1.7f * M_PI, 0.0f, 2.55f * M_PI, 1.0f,
};

static const F32 reactionLerpTable[12] = {
    -0.35f * M_PI, 1.75f, 0.35f * M_PI, 1.0f, 0.7f * M_PI, 0.25f, 1.4f * M_PI, 1.0f, 1.65f * M_PI, 1.75f, 2.35f * M_PI, 1.0f,
};

F32 zElastiGirlPlayer::CalcSwingLerp(xVec3* pos, F32 mag)
{
    F32 springDisp2;
    F32 height;
    F32 phase;
    F32 driveMult;
    F32 reactMult;
    xVec3 offset;
    xVec3 grapPos;
    F32 kinetic;
    F32 potential;
    F32 total;
    F32 fade;
    F32 factor;
    F32 lowLim;
    F32 highLim;
    F32 drivingLerp;
    F32 reactionLerp;

    zGrapple_GetPosition(currGrapple, &grapPos);
    xVec3Sub(&offset, pos, &grapPos);

    springDisp2 = xVec3Length(&offset) - sSwingRadius;
    if (springDisp2 < 0.0f) {
        springDisp2 = 0.0f;
    } else {
        springDisp2 *= springDisp2;
    }

    height = sSwingRadius + offset.y;

    xVec3 vel;
    xVec3Sub(&vel, &grapVel, &grapPntVel);
    xVec3AddScaled(&vel, (xVec3*)&model->Mat->right, -xVec3Dot(&vel, (xVec3*)&model->Mat->right));

    F32 vel2 = xVec3Length2(&vel);
    kinetic = 0.5f * vel2;
    F32 gravPotential = -height * sSwingGravity + 450.0f / sSwingSpringK;
    F32 springPotential = 0.5f * sSwingSpringK * springDisp2;
    potential = gravPotential + springPotential;
    if (potential < 0.0f) {
        potential = 0.0f;
    }

    total = kinetic + potential;
    if (total != 0.0f) {
        kinetic /= total;
        potential /= total;
    } else {
        kinetic = 1.0f;
        potential = 0.0f;
    }

    phase = -offset.x * model->Mat->at.x + offset.z * model->Mat->at.z;
    F32 len = xsqrt(xsqr(offset.x) + xsqr(offset.z));
    if (len > EPSILON) {
        phase /= len;
    } else {
        phase = 0.0f;
    }
    if (phase < 0.0f) {
        phase = -phase;
    }

    F32 dot = xVec3Dot((xVec3*)&model->Mat->at, &vel);
    if (vel2 > EPSILON) {
        dot /= xsqrt(vel2);
    } else {
        dot = 0.0f;
    }
    if (dot < 0.0f) {
        dot = -dot;
    }

    reactMult = phase * potential + dot * kinetic;
    driveMult = reactMult;
    if (total < 20.0f) {
        fade = total / 20.0f;
        reactMult *= fade * fade * fade;
    }

    if (xVec3Dot(&vel, (xVec3*)&model->Mat->at) > 0.0f) {
        if (vel.y < 0.0f) {
            factor = kinetic;
            lowLim = 1.5f * M_PI;
            highLim = 2.0f * M_PI;
        } else {
            factor = potential;
            lowLim = 0.0f;
            highLim = M_PI_2;
        }
    } else {
        if (vel.y < 0.0f) {
            factor = kinetic;
            lowLim = M_PI_2;
            highLim = M_PI;
        } else {
            factor = potential;
            lowLim = M_PI;
            highLim = 1.5f * M_PI;
        }
    }

    factor = 1.05f * (factor - 0.05f) / 0.95f;
    if (factor < 0.0f) {
        factor = 0.0f;
    } else if (factor > 1.0f) {
        factor = 1.0f;
    }

#if IN_JUL19
    factor = factor * (highLim - lowLim) + lowLim;

    drivingLerp = LerpTableEval(factor, drivingLerpTable, 12);
    reactionLerp = LerpTableEval(factor, reactionLerpTable, 12);
#else
    lastLerp = currLerp;
    currLerp = factor * (highLim - lowLim) + lowLim;

    drivingLerp = LerpTableEval(currLerp, drivingLerpTable, 12);
    reactionLerp = LerpTableEval(currLerp, reactionLerpTable, 12);
#endif

    drivingLerp = 1.0f + (drivingLerp - 1.0f) * driveMult;
    reactionLerp = 1.0f + (reactionLerp - 1.0f) * reactMult;
    return drivingLerp * mag + reactionLerp * (1.0f - mag);
}

bool zElastiGirlPlayer::CollisionResponse(const xVec3&, const SphereCollisionResults& scene_collide,
                                          xVec3& response_dpos)
{
    F32 velIntoCollision;

    if (egirlFlags.swinging == 1 || egirlFlags.swinging == 2) {
        xprintf("We've got a swinging collision\n");

        velIntoCollision = xVec3Dot(&grapVel, &scene_collide.normal);
        if (velIntoCollision < 0.0f) {
            velIntoCollision *= -1.15f;
            xVec3AddScaled(&grapVel, &scene_collide.normal, velIntoCollision);
        }
    }

    if (scene_collide.optr) {
        xBase* base = (xBase*)scene_collide.optr;
        zNPC::common* npc = (zNPC::common*)base;
        if (base->baseType == eBaseTypeNPC && npc->navigation_behavior && npc->navigation_behavior->on_mesh()) {
            velIntoCollision = response_dpos.dot(scene_collide.normal);
            xVec3 normal_part_response_dpos = scene_collide.normal * velIntoCollision;
            xVec3 npc_dpos = normal_part_response_dpos * 0.5f;

            npc->frame->dpos = npc_dpos;
            npc->navigation_behavior->collide(SECS_PER_VBLANK);
            npc_dpos = npc->frame->dpos;
            npc->navigation_behavior->apply_dpos(0.0f);

            npc->model->Mat->pos = *(RwV3d*)&npc->frame->mat.pos;
            npc->bupdate(npc, &npc->frame->mat.pos);

            response_dpos = response_dpos - normal_part_response_dpos + npc_dpos;
            return true;
        }

        if (base->baseType == eBaseTypeNPCShield) {
            ((zNPC::shield*)base)->player_collide();
        }
    }

    xVec3AddScaled(response_dpos, scene_collide.normal, -response_dpos.dot(scene_collide.normal));
    return true;
}

S32 zElastiGirlPlayer::SwingUpdate(F32 mag, F32 angle, F32 dt)
{
    if (!currGrapple || !egirlFlags.swinging) {
#if !IN_JUL19
        swingCam.smooth_pref_factor(0.0f, dt);
#endif
        return 0;
    }

    xVec3 grapPos;
    zGrapple_GetPosition(currGrapple, &grapPos);

    xVec3Sub(&grapPntVel, &grapPos, &grapLastPos);
    F32 mul = 1.0f / dt;
    xVec3SMulBy(&grapPntVel, mul);

    xVec3 pos;
    xVec3Copy(&pos, (xVec3*)&model->Mat->pos);

    if (egirlFlags.swinging == 1) {
        F32 newDist = grapDist - dt * sPreSwingVelocity;
        if (newDist < 0.0f) {
            newDist = 0.0f;
            egirlFlags.swinging = 2;
        }

        xVec3 tangPnt;
        S32 result = CalcTangentPoint(&tangPnt, &pos, &grapVel, &grapPos, sSwingRadius);
        if (result) {
            xVec3 dir;
            xVec3Sub(&dir, &pos, &grapPos);
            xVec3SMul(&targUp, &dir, -1.0f / xVec3Length(&dir));
            upSpeed = M_PI;

            xVec3Sub(&dir, &pos, &tangPnt);
            F32 currDist = xVec3Length(&dir);
            if (currDist > newDist) {
                xVec3SMulBy(&dir, newDist / currDist);
                xVec3Add(&pos, &tangPnt, &dir);
                currDist = newDist;
            }

            grapDist = currDist;
            if (currDist > EPSILON) {
                xVec3SMul(&grapVel, &dir, -sPreSwingVelocity / currDist);
            }
        } else {
            egirlFlags.swinging = 2;
        }
    }

    if (egirlFlags.swinging == 3) {
        if (mag > sMinHoldMag && (currGrapple->grap->flags & 0x2)) {
            egirlFlags.swinging = 2;

            mul = 1.0f - grapDist / sSwingRadius;
            if (mul < 0.0f) {
                mul = 0.0f;
            }

            xVec3 kick;
            xVec3Init(&kick, isin(angle), 0.0f, icos(angle));
            xVec3SMul(&grapVel, &kick, sKickOutVel * mul);
            xVec3AddTo(&grapVel, &grapPntVel);
            grapVel.y += sKickUpVel * mul;
        } else {
            zElasticLimb* limb = (activeLimbID == leftArm.id) ? &leftArm : &rightArm;

            xVec3 anchorPos;
            GetBonePos(&anchorPos, limb->anchor.boneIndex, &limb->anchor.offset, (xMat4x3*)model->Mat);

            xVec3 holdPos;
            xVec3Sub(&holdPos, &pos, &anchorPos);
            xVec3AddTo(&holdPos, &grapPos);

            if (grapDist <= 0.0f) {
                xVec3Copy(&grapVel, &grapPntVel);
                xVec3Copy(&pos, &holdPos);
                xVec3Init(&targUp, 0.0f, 1.0f, 0.0f);
                upSpeed = M_PI;
            } else {
                F32 newDist = grapDist - dt * sRetractVel;
                if (newDist < 0.0f) {
                    newDist = 0.0f;
                }

                xVec3 oldPos;
                xVec3Copy(&oldPos, &pos);

                grapVel.y += sSwingGravity * dt;
                xVec3SubFrom(&grapVel, &grapPntVel);
                grapVel.x *= 0.9f;
                grapVel.z *= 0.9f;
                xVec3AddTo(&grapVel, &grapPntVel);
                xVec3AddScaled(&pos, &grapVel, dt);

                xVec3 dir;
                xVec3Sub(&dir, &pos, &holdPos);
                F32 currDist = xVec3Length(&dir);
                if (currDist > newDist) {
                    xVec3SMulBy(&dir, newDist / currDist);
                } else {
                    newDist = currDist;
                }

                grapDist = newDist;
                xVec3Add(&pos, &dir, &holdPos);
                xVec3Sub(&grapVel, &pos, &oldPos);
                xVec3SMulBy(&grapVel, mul);

                xVec3Sub(&targUp, &grapPos, &pos);
                xVec3SMulBy(&targUp, 1.0f / xVec3Length(&targUp));
                upSpeed = M_PI;
            }
        }
    }

    if (egirlFlags.swinging == 2) {
        xVec3AddScaled(&pos, &grapVel, dt);

        xVec3 accel;
        xVec3Init(&accel, 0.0f, sSwingGravity, 0.0f);

        xVec3 dir;
        xVec3Sub(&dir, &grapPos, &pos);
        F32 dist = xVec3Length(&dir);
        if (dist > EPSILON) {
            xVec3SMulBy(&dir, 1.0f / dist);
            xVec3Copy(&targUp, &dir);

            if (dist > sSwingRadius) {
                xVec3AddScaled(&accel, &dir, sSwingSpringK * (dist - sSwingRadius));
                upSpeed = 100.0f;
            } else {
                upSpeed = 100.0f;
            }

            xVec3 input;
            xVec3Init(&input, isin(angle), 0.0f, icos(angle));

            xVec3 inputAccel;
            xVec3SMul(&inputAccel, &input, sSwingInputMult * mag);

            F32 inputDot = xVec3Dot(&inputAccel, &dir);
            if (dir.y > 0.0f || inputDot < 0.0f) {
                xVec3AddScaled(&inputAccel, &dir, -inputDot);
            } else {
                xVec3SMulBy(&inputAccel, -dir.y);
            }

            xVec3AddTo(&accel, &inputAccel);
            xVec3AddScaled(&pos, &accel, xsqr(dt));
            xVec3AddScaled(&grapVel, &accel, dt);

            xVec3 relVel;
            xVec3Sub(&relVel, &grapVel, &grapPntVel);
            F32 relSpeed = xVec3Length(&relVel);
            if (relSpeed > EPSILON) {
                xVec3SMulBy(&relVel, 1.0f / relSpeed);
            }

            if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_UP)) {
                egirlFlags.swinging = 3;
                grapDist = dist;
            }

            F32 oldLerp = model->Anim->Single->BilinearLerp[0];
            F32 targLerp = CalcSwingLerp(&pos, mag);
            targLerp = 17.5f * (targLerp - oldLerp) - 5.0f * lerpVel;
            lerpVel += targLerp * dt;
            model->Anim->Single->BilinearLerp[0] += lerpVel * dt;
            model->Anim->Single->Blend->BilinearLerp[0] += lerpVel * dt;
            sForcedLerp = model->Anim->Single->BilinearLerp[0];

#if !IN_JUL19
            if (lastLerp <= 0.575f * M_PI && lastLerp > 0.575f * M_PI - M_PI_2 && currLerp > 0.575f * M_PI &&
                currLerp < 0.575f * M_PI + M_PI_2) {
                xSndMgrPlay(hSwingBackGroup, 0x800, NULL, NULL, this);
            } else if (lastLerp <= 1.575f * M_PI && lastLerp > 1.575f * M_PI - M_PI_2 && currLerp > 1.575f * M_PI &&
                       currLerp < 1.575f * M_PI + M_PI_2) {
                xSndMgrPlay(hSwingForwardGroup, 0x800, NULL, NULL, this);
            }
#endif
        }
    }

    xVec3Copy(&grapLastPos, &grapPos);
    xVec3Sub(&frame->dpos, &pos, &frame->mat.pos);
#if !IN_JUL19
    swingCam.set_pref_factor(&targUp, dt);
#endif
    return 1;
}

#define MAX_TARGET_ENTS 32 // GUESSED NAME

struct zElastigirlTargetCB
{
    U32 numEnts;
    xEnt* ents[MAX_TARGET_ENTS];
    bool grabbable[MAX_TARGET_ENTS];

    zElastigirlTargetCB()
    {
        numEnts = 0;
    }

    bool operator()(xEnt& ent)
    {
        bool valid = false;
        bool grab = false;

        if (!(ent.chkby & k_XENT_COLLTYPE_PC)) {
            return true;
        }

        if (ent.baseType == eBaseTypeNPC) {
            zNPC::common* npc = (zNPC::common*)&ent;
            if (npc->get_combat()->currentHitPoints == 0) {
                return true;
            }
            if (!xEntIsVisible(npc)) {
                return true;
            }
            if (!npc->grabbable(eGrabTypeElastigirl)) {
                return true;
            }
            valid = true;
            grab = true;
        } else if (ent.baseType == eBaseTypeButton) {
            if (((zEntButton*)&ent)->basset->buttonActFlags & 0x2) {
                valid = true;
                grab = false;
            }
        } else {
            grab = false;
#if IN_JUL19
            zDestructible* dest = zDestructibleGetFromEntity(&ent);
            if (dest && (dest->hit_filter & 0x2) && dest->cur_hit_pts < dest->hit_pts) {
                valid = true;
            }
#endif
            if (ent.moreFlags & k_MORE_FLAGS_THROWABLE) {
                valid = true;
                grab = true;
            } else if (ent.moreFlags & k_MORE_FLAGS_HITTABLE) {
                valid = true;
            }

#if !IN_JUL19
            zDestructible* dest = zDestructibleGetFromEntity(&ent);
            if (dest) {
                if ((dest->hit_filter & 0x1002) && dest->cur_hit_pts < dest->hit_pts) {
                    valid = true;
                } else {
                    valid = false;
                }
            }
#endif
        }

        if (!valid) {
            return true;
        }

        if (numEnts < MAX_TARGET_ENTS - 1) {
            ents[numEnts] = &ent;
            grabbable[numEnts] = grab;
            numEnts++;
        } else {
            return false;
        }

        return true;
    }
};

void zElastiGirlPlayer::FindGrabTarget()
{
    if (!Get_floor_collision()) {
        grabTarget = NULL;
        return;
    }

    bool fpStarted = fpCam.started();

    xSphere sphere;
    xVec3Copy(&sphere.center, xBoundCenter(&bound));
    F32 range = GetStretchRange();
    sphere.r = range;

    xBound checkBound;
    xBoundFromSphere(checkBound, sphere);
    xQuickCullForBound(&checkBound.qcd, &checkBound);

    zElastigirlTargetCB cb;
    xGridCheckBound(colls_grid, checkBound, checkBound.qcd, cb);
    xGridCheckBound(colls_oso_grid, checkBound, checkBound.qcd, cb);
    xGridCheckBound(npcs_grid, checkBound, checkBound.qcd, cb);

    xEnt* bestGrabTarget = NULL;
    xEnt* bestPunchTarget = NULL;
    F32 bestGrabMeasure = HUGE;
    F32 bestPunchMeasure = HUGE;

    for (S32 i = 0; i < (S32)cb.numEnts; i++) {
        xEnt* ent = cb.ents[i];

        xVec3 disp;
        if (ent->baseType == eBaseTypeNPC) {
            xVec3 offset;
            S32 bone = ((zNPC::common*)ent)->grabOffset(&offset);
            GetBonePos(&disp, bone, &offset, (xMat4x3*)ent->model->Mat);
        } else {
            xVec3Copy(&disp, xBoundCenter(&ent->bound));
        }
        xVec3SubFrom(&disp, xBoundCenter(&bound));

        F32 dist = xVec3Length(&disp);
        if (dist > range || dist < EPSILON) {
            continue;
        }
        xVec3SMulBy(&disp, 1.0f / dist);

        F32 dot;
        if (fpStarted) {
            dot = xVec3Dot(&disp, (xVec3*)&fpCam.mat.at);
        } else {
            dot = xVec3Dot(&disp, (xVec3*)&model->Mat->at);
        }
        if (dot < sMinTargetDot) {
            continue;
        }

        xRay3 ray;
        xCollis rayCollis;
        rayCollis.flags = 0;
        ray.max_t = dist;
        ray.min_t = 0.5f;
        xVec3Copy(&ray.origin, xBoundCenter(&bound));
        ray.origin.y += 0.5f;
        xVec3Copy(&ray.dir, &disp);
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC,
                           k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV);
        if ((rayCollis.flags & k_HIT_IT) && rayCollis.optr != ent) {
            continue;
        }

        F32 sinRemain = xsqrt(1.0f - xsqr(sMinTargetDot));
        sinRemain = dot * sinRemain - sMinTargetDot * xsqrt(1.0f - xsqr(dot));
        if (sinRemain < EPSILON) {
            continue;
        }

        F32 measure = dist / (2.0f * sinRemain);
        if (cb.grabbable[i]) {
            if (measure < bestGrabMeasure) {
                bestGrabMeasure = measure;
                bestGrabTarget = ent;
            }
        } else if (measure < bestPunchMeasure) {
            bestPunchMeasure = measure;
            bestPunchTarget = ent;
        }
    }

    grabTarget = bestGrabTarget;
    punchTarget = bestPunchTarget;
    xVec3Init(&grabTargetVel, 0.0f, 0.0f, 0.0f);

    if (grabTarget && grabTarget->baseType == eBaseTypeNPC) {
        npcGrabBone = ((zNPC::common*)grabTarget)->grabOffset(&npcGrabOffset);
#if !IN_JUL19
    } else if (punchTarget && punchTarget->baseType == eBaseTypeNPC) {
        npcGrabBone = ((zNPC::common*)punchTarget)->grabOffset(&npcGrabOffset);
#endif
    }
}

void zElastiGirlPlayer::FindThrowTargets()
{
#if IN_JUL19
    xVec3* newTarget = throwTargetPos;
    xEnt* newTargetEnt = throwTarget;
    bool lobAtMe = egirlFlags.throwTargetLob;
#endif
    zThrowableSystemTarget targets[32];

    S32 numTargets = zThrowableSystemFindTargets(grabTarget, (xVec3*)&model->Mat->at, targets, throwTarget, 32);
#if IN_JUL19
    if (newTarget) {
        S32 currentTarget;
        for (currentTarget = 0; currentTarget < numTargets; currentTarget++) {
            if (targets[currentTarget].ent == newTargetEnt) {
                break;
            }
        }

        if (currentTarget >= numTargets) {
            newTarget = NULL;
            newTargetEnt = NULL;
            lobAtMe = false;
        }
    }

    if (!newTarget && numTargets > 0) {
        newTarget = (xVec3*)targets[0].target;
        newTargetEnt = (xEnt*)targets[0].ent;
        lobAtMe = targets[0].lobAtMe;
    }

    throwTargetPos = newTarget;
    throwTarget = newTargetEnt;
    egirlFlags.throwTargetLob = lobAtMe;
#else
    if (numTargets > 0) {
        throwTargetPos = (xVec3*)targets[0].target;
        throwTarget = (xEnt*)targets[0].ent;
        egirlFlags.throwTargetLob = targets[0].lobAtMe;
    } else {
        throwTargetPos = NULL;
        throwTarget = NULL;
        egirlFlags.throwTargetLob = false;
    }
#endif
}

void zElastiGirlPlayer::GrabUpdate(F32 dt)
{
    if (!egirlFlags.grabbing) {
        FindGrabTarget();
        return;
    }

    if (globals.player.ControlOff || !(globals.pad0->on & k_XPAD_B)) {
        egirlFlags.stillHolding = 0;
    }

    xVec3 grabHandle;
    if (grabTarget->baseType == eBaseTypeNPC) {
        GetBonePos(&grabHandle, npcGrabBone, &npcGrabOffset, (xMat4x3*)grabTarget->model->Mat);
    } else {
        xVec3Copy(&grabHandle, xBoundCenter(&grabTarget->bound));
    }

    if (egirlFlags.grabbing == 1) {
        xVec3Copy(&rightArm.targTP, &grabHandle);
    } else if (egirlFlags.grabbing == 2) {
        xVec3Copy(&rightArm.targTP, &grabHandle);
        if (!(rightArm.flags & 0x8)) {
            egirlFlags.grabbing = 3;
        }
    }

    if (egirlFlags.grabbing < 3) {
        xVec3 disp;
        xVec3Sub(&disp, (xVec3*)&grabTarget->model->Mat->pos, (xVec3*)&model->Mat->pos);

        F32 currYaw = xatan2(model->Mat->at.x, model->Mat->at.z);
        F32 targYaw = xatan2(disp.x, disp.z) - currYaw;
        if (targYaw < -M_PI) {
            targYaw += 2.0f * M_PI;
        } else if (targYaw > M_PI) {
            targYaw -= 2.0f * M_PI;
        }

        F32 maxYaw = sGrabRotSpeed * dt;
        if (targYaw > maxYaw) {
            targYaw = maxYaw;
        } else if (targYaw < -maxYaw) {
            targYaw = -maxYaw;
        }
        targYaw += currYaw;

        F32 s = isin(targYaw);
        F32 c = icos(targYaw);
        xVec3Init(&frame->mat.right, c, 0.0f, -s);
        xVec3Init(&frame->mat.at, s, 0.0f, c);
    }

    if (egirlFlags.grabbing <= 3) {
        FindThrowTargets();
    }
}

void zElastiGirlPlayer::GrabEndUpdate(F32 dt)
{
    if (egirlFlags.grabbing && egirlFlags.grabbing == 3) {
        xVec3 anchorPos;
        GetBonePos(&anchorPos, rightArm.anchor.boneIndex, &rightArm.anchor.offset, (xMat4x3*)rightArm.end.atomic->Mat);
        xVec3Inv(&grabTargetVel, (xVec3*)&grabTarget->model->Mat->pos);

        if (IsStaticCarry(grabTarget)) {
            xVec3Copy((xVec3*)&grabTarget->model->Mat->pos, &anchorPos);
            if (grabTarget->frame) {
                xMat4x3Copy(&grabTarget->frame->mat, (xMat4x3*)grabTarget->model->Mat);
            }
            grabTarget->bupdate(grabTarget, &anchorPos);
            xModelEval(grabTarget->model);
            RwMatrixUpdate(grabTarget->model->Mat);
            if (grabTarget->baseType == eBaseTypeStatic) {
                zEntSimpleObj_MoveUpdate((zEntSimpleObj*)grabTarget);
            }
        } else {
            xMat3x3 rot;
            xVec3 disp;
            xVec3Sub(&disp, (xVec3*)&model->Mat->pos, &anchorPos);

            F32 len2 = xVec3Length2(&disp);
            if (len2 > EPSILON) {
                xVec3SMulBy(&disp, 1.0f / xsqrt(len2));

                xVec3 axis;
                xVec3Cross(&axis, (xVec3*)&grabTarget->model->Mat->up, &disp);

                F32 ang;
                len2 = xVec3Length2(&axis);
                if (len2 < EPSILON) {
                    xVec3Copy(&axis, (xVec3*)&grabTarget->model->Mat->right);
                    ang = 0.0f;
                } else {
                    ang = xsqrt(len2);
                    xVec3SMulBy(&axis, 1.0f / ang);
                    ang = xasin(ang);
                    if (xVec3Dot(&disp, (xVec3*)&grabTarget->model->Mat->up) < 0.0f) {
                        ang = M_PI - ang;
                    }
                }

                ang -= sNPCPrefAng;
                F32 maxAng = sNPCRotSpeed * dt;
                if (ang < -maxAng) {
                    ang = -maxAng;
                } else if (ang > maxAng) {
                    ang = maxAng;
                }
                xMat3x3Rot(&rot, &axis, ang);
            } else {
                xMat3x3Copy(&rot, &g_I3);
            }

            xMat3x3Mul((xMat3x3*)grabTarget->model->Mat, (xMat3x3*)grabTarget->model->Mat, &rot);

            xVec3 grabHandle;
            GetBonePos(&grabHandle, npcGrabBone, &npcGrabOffset, (xMat4x3*)grabTarget->model->Mat);
            xVec3SubFrom(&anchorPos, &grabHandle);
            xVec3AddTo((xVec3*)&grabTarget->model->Mat->pos, &anchorPos);
        }

        xVec3AddTo(&grabTargetVel, (xVec3*)&grabTarget->model->Mat->pos);
        xVec3SMulBy(&grabTargetVel, 1.0f / dt);
    }
}

#if !IN_JUL19
void zElastiGirlPlayer::StopGrabbing()
{
    if (grabTarget && egirlFlags.grabbing) {
        if (IsStaticCarry(grabTarget)) {
            zThrowableSystemLaunchWithVelocity(grabTarget, &grabTargetVel);
        } else {
            F32 params[6] = { grabTargetVel.x, grabTargetVel.y, grabTargetVel.z };
            zEntEvent(this, 0, grabTarget, eEventControlOn, params, grabTarget, grabTarget->id);
        }

        egirlFlags.grabbing = 0;
        grabTarget = NULL;
        throwTarget = NULL;
    }
}

bool zElastiGirlPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
    if (grabTarget && damageInfo.from == grabTarget) {
        hitTimer = -1.0f;
    }
    return zCommonPlayer::Damage(damageInfo);
}
#endif

void zElastiGirlPlayer::StretchRangeUpdate(F32 dt)
{
    stretchFactorVel += sStretchFactorAccel * dt;
    if (stretchFactorVel > sStretchFactorMaxVel) {
        stretchFactorVel = sStretchFactorMaxVel;
    }

    stretchFactor += stretchFactorVel * dt;
    if (stretchFactor > 1.0f) {
        stretchFactor = 1.0f;
    }
}

void zElastiGirlPlayer::StretchRangeDecrease()
{
    stretchFactor -= sStretchFactorSubtract;
    if (stretchFactor < 0.0f) {
        stretchFactor = 0.0f;
    }
    stretchFactorVel = 0.0f;
}

F32 zElastiGirlPlayer::GetStretchRange()
{
    return sMinTargetDist + stretchFactor * (sMaxTargetDist - sMinTargetDist);
}

void zElastiGirlPlayer::EndUpdate(F32 dt)
{
    zCommonPlayer::EndUpdate(dt);

    if (leftArm.flags & 0x1) {
        LimbUpdate(&leftArm, dt);
    }
    if (rightArm.flags & 0x1) {
        LimbUpdate(&rightArm, dt);
    }

    xModelInstance* handModel = leftArm.end.atomic;
    iModelAnimBoundWorld(&handModel->animBound, NULL, handModel->Data, handModel->Mat, handModel->Mat + 1);
    handModel = rightArm.end.atomic;
    iModelAnimBoundWorld(&handModel->animBound, NULL, handModel->Data, handModel->Mat, handModel->Mat + 1);

    GrabEndUpdate(dt);
}

#if !IN_JUL19
namespace {

const S32 headBones[] = { 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, -1 };

} // namespace

S32* zElastiGirlPlayer::GetHeadBones()
{
    return (S32*)headBones;
}
#endif

void zElastiGirlPlayer::Render()
{
    zCommonPlayer::Render();

    if (leftArm.flags & 0x1) {
        LimbRender(&leftArm);
    }
    if (rightArm.flags & 0x1) {
        LimbRender(&rightArm);
    }

    if (vertexIndex >= 0 && sDrawRadius > 0.0f) {
        xModelInstance* atomic = GetAtomic(atomicIndex);
        xVec3 loc;
        iModelTagEval(atomic->Data, &vertTag, model->Mat, &loc);
        xDrawSetColor(g_YELLOW);
        xDrawSphere(&loc, sDrawRadius);
    }

    if (sDrawRadius > 0.0f) {
        xDrawSetColor(g_YELLOW);
        xDrawSphere(&leftArm.touchPoint, sDrawRadius);
        xDrawSphere(&rightArm.touchPoint, sDrawRadius);
    }
}

void zElastiGirlPlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    bool isHanging = xEntGetAnimFlags(this) == 0x400;
    frame->mode = 0;

    if (zRBAND_CAMERA_ACTIVE) {
        rbCam->prev_tgt_pos = this->frame->mat.pos;
    }

    if (!isHanging) {
        AbsControl(-globals.pad0->analog1.x, -globals.pad0->analog1.y, dt);
    }

    zCommonPlayer::Move(s, dt, frame);

    if (fpCam.started()) {
        frame->mode |= k_XENT_SET_DROT;
        frame->drot.angle = fpCam.orient.euler.yaw - xatan2(frame->mat.at.x, frame->mat.at.z);
    }
}

xHierarchyBoundInitData* zElastiGirlPlayer::GetHierarchyBoundInitData() const
{
    static xHierarchyBoundInitData bounds[] = {
        { 1, 0.325f, 1 },
        { 7, 0.3f, 1 },
        { 5, 0.3f, 1 },
        { 54, 0.25f, 3 },
        { 58, 0.25f, 4 },
        { 55, 0.15f, 3 },
        { 59, 0.15f, 4 },
        { 24, 0.2f, 3 },
        { 40, 0.2f, 4 },
        { 26, 0.15f, 3 },
        { 42, 0.15f, 4 },
        { 22, 0.2f, 3 },
        { 38, 0.2f, 4 },
        { -2, 0.0f, 0 },
    };

    return bounds;
}

F32 zElastiGirlPlayer::GetHierarchyMasterRadius() const
{
    return 1.15f;
}

void zElastiGirlPlayer::AddStates(xAnimTable* table)
{
    zCommonPlayer::AddStates(table);

    xAnimTableNewStateMany(table, "JumpStart01", 2, AnimState_EndTransition, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "JumpStart04", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "JumpStart06", AnimState_EndTransition, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    xAnimTableNewStateMany(table, "Fall01", 2, AnimState_EndTransition, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "Fall04", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    xAnimTableNewStateMany(table, "FallHigh01", 2, AnimState_EndLoop, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "FallHigh04", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "FallHigh06", AnimState_EndLoop, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideSlide01", AnimState_EndLoop, 0x120, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideStart01", AnimState_EndTransition, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideLand01", AnimState_EndTransition, 0x100, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    xAnimTableNewState(table, "HitFront01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "HitBack01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchFront01", AnimState_EndLoop, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchBack01", AnimState_EndLoop, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchLandFront01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchLandBack01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewStateMany(table, "Death01", 3, AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
#else
    xAnimTableNewStateMany(table, "Death01", 2, AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
    xAnimTableNewState(table, "Death03", AnimState_EndLoop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
#endif
    xAnimTableNewState(table, "DeathLandFront01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "DeathLandBack01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "FirstPerson01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLimbPicker);
    xAnimTableNewState(table, "GrappleExtend01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLeftLimbPicker);
    xAnimTableNewState(table, "GrappleExtend02", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLimbPicker);
    xAnimTableNewState(table, "GrappleGrab01", AnimState_EndLoop, 0x20, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLimbPicker);
    xAnimTableNewState(table, "GrappleHold01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLimbPicker);
    xAnimTableNewState(table, "GrappleTran01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLimbPicker);
    xAnimTableNewState(table, "AttackPunchLeft01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchRight01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackKickLeft01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackKickRight01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackKickRight02", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackKickBoth01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackSuperSpinIntro01", AnimState_EndTransition, 0x4000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackSuperSpinIntro02", AnimState_EndTransition, 0x4000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackSuperSpinLoop01", AnimState_EndTranToSelf, 0x4000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinLoop02", AnimState_EndTranToSelf, 0x4000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinLoop03", AnimState_EndTranToSelf, 0x4000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinLoop04", AnimState_EndTranToSelf, 0x4000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinLoop05", AnimState_EndTranToSelf, 0x4000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinEnd01", AnimState_EndTransition, 0x8000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinEndBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinEnd02", AnimState_EndTransition, 0x8000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinEndBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinEnd03", AnimState_EndTransition, 0x8000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinEndBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinEnd04", AnimState_EndTransition, 0x8000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinEndBefore, anSpinState);
    xAnimTableNewState(table, "AttackSuperSpinEnd05", AnimState_EndTransition, 0x8000048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSpinEndBefore, anSpinState);
    xAnimTableNewState(table, "AttackRun01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackButterfly01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackCartwheel01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackBackThrust01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "AttackWheelIntro01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackWheelLoop01", AnimState_EndLoop, 0x8002008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anWheelBefore);
    xAnimTableNewState(table, "AttackWheelOutro01", AnimState_EndTransition, 0x8002008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anWheelEndBefore);
    xAnimTableNewState(table, "AttackWheelIntro02", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackWheelOutro02", AnimState_EndTransition, 0x8002008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
    xAnimTableNewState(table, "AttackWheelIntro01", AnimState_EndTransition, 0x4000808, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackWheelLoop01", AnimState_EndLoop, 0x8002808, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackWheelOutro01", AnimState_EndTransition, 0x8002808, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackWheelIntro02", AnimState_EndTransition, 0x4000808, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackWheelOutro02", AnimState_EndTransition, 0x8002808, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    xAnimTableNewState(table, "AttackJumpFlip01", AnimState_EndTransition, 0x4000009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackJumpStomp01", AnimState_EndLoop, 0x8002009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackJumpLand01", AnimState_EndTransition, 0x8000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackJumpKick01", AnimState_EndTransition, 0x4000009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackJumpKickLand01", AnimState_EndTransition, 0x800400B, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackJumpKickLandRun01", AnimState_EndTransition, 0x800800C, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLongLeftBegin01", AnimState_EndTransition, 0x4000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLongLeftExtend01", AnimState_EndLoop, 0x4002040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anPunchLeftBefore);
    xAnimTableNewState(table, "AttackPunchLongLeftRetract01", AnimState_EndLoop, 0x4000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anPunchRetractBefore);
    xAnimTableNewState(table, "AttackPunchLongLeftEnd01", AnimState_EndTransition, 0x8000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLongRightBegin01", AnimState_EndTransition, 0x4000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLongRightExtend01", AnimState_EndLoop, 0x4002040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anPunchRightBefore);
    xAnimTableNewState(table, "AttackPunchLongRightRetract01", AnimState_EndLoop, 0x4000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anPunchRetractBefore);
    xAnimTableNewState(table, "AttackPunchLongRightEnd01", AnimState_EndTransition, 0x8000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GrabExtendBegin01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GrabExtendLoop01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GrabRetract01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "GrabTossBack01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    xAnimTableNewState(table, "GrabTossBackRecover01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GrabTossForward01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GrabTossForwardRecover01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zElastiGirlPlayer::AddTransitions(xAnimTable* table)
{
    zCommonPlayer::AddTransitions(table);

    xAnimTableNewTransition(table, "Idle* Walk# Move# Land01 LandHigh02", "JumpStart01", anJumpCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Run# Land02", "JumpStart02", anJumpCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "JumpStart{#}", "Fall~", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Fall{#}", "FallHigh@", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Jump*<#;03> Fall<#;03>", "Land01", anLandWalkCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Jump*<#;03> Fall<#;03>", "Land02", anLandRunCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "FallHigh#", "LandHigh01", anLandCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LandHigh01", "LandHigh02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Idle* Walk# Move# Run#", "JumpStart04", anJumpSpringCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "JumpStart04", "Fall04", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Walk# Move#", "Fall01", anFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Run#", "Fall02", anFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#if IN_JUL19
    xAnimTableNewTransition(table, "LedgeUp01", "Idle01", anIdleNormalCheck, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "LedgeUp01", "Idle03", anIdleEnemyCheck, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "LedgeUp01", "Walk01", anWalkNormalCheck, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "LedgeUp01", "Walk02", anWalkEnemyCheck, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "LedgeUp01", "Run01", anRunNormalCheck, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "LedgeUp01", "Run02", anRunEnemyCheck, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "LedgeUp01", "Move01", anSlipCheck, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
#endif
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Attack* FirstPerson01 Grab* Hit*", "Death01", anDeathCheck, anEGirlDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if !IN_JUL19
    xAnimTableNewTransition(table, "<*;Death#>", "Death03", anInfiniteFallDeathCheck, anEGirlDeathCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "Walk# Run# Hit* Move#", "Death02", anDeathCheck, anEGirlDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Grapple*", "Death01", anDeathCheck, anEGirlDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* FirstPerson01 LaunchLand* Grab*", "HitFront01", anHitFrontCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* FirstPerson01 LaunchLand* Grab*", "HitBack01", anHitBackCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#else
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* FirstPerson01 LaunchLand* Grab* HitBack01", "HitFront01", anHitFrontCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* FirstPerson01 LaunchLand* Grab* HitFront01", "HitBack01", anHitBackCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* Hit* LaunchBack01 FirstPerson01 Grab*", "LaunchFront01", anLaunchFrontCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* Hit* LaunchFront01 FirstPerson01 Grab*", "LaunchBack01", anLaunchBackCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LaunchFront01", "DeathLandFront01", anLandDeadCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchBack01", "DeathLandBack01", anLandDeadCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchFront01", "LaunchLandFront01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchBack01", "LaunchLandBack01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Idle03", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Idle03", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Idle03", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Idle03", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Walk# Run# Move# Land*", "FirstPerson01", anFirstPersonCheck, anFirstPersonCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "FirstPerson01", "Idle01", anFirstPersonCancelCheck, anFirstPersonCancelCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "FirstPerson01", "Turret01", anTurretStartCheck, anFirstPersonCancelCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "<*;Turret01>", "Turret01", anTurretStartCheck, anEGirlEmergencyExitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "FirstPerson01", "AttackPunchLongLeftBegin01", anFPPunchLeftCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "FirstPerson01", "AttackPunchLongRightBegin01", anFPPunchRightCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Run# Move# Land* FirstPerson01", "GrappleExtend01", anGrappleExtendCheck, anGrappleExtendGroundCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Jump* Fall*", "GrappleExtend02", anGrappleExtendCheck, anGrappleExtendAirCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GrappleExtend01", "GrappleGrab01", anGrappleGrabCheck, anGrappleGrabGroundCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GrappleExtend02", "GrappleGrab01", anGrappleGrabCheck, anGrappleGrabAirCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GrappleGrab01", "GrappleTran01", anGrappleTranCheck, anGrappleSwitchCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GrappleGrab01", "GrappleHold01", anGrappleHoldCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GrappleHold01", "GrappleGrab01", anGrappleHoldDoneCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GrappleTran01", "GrappleGrab01", NULL, anGrappleGrabAirCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Grapple*", "LaunchFront01", anHitEitherFrontCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Grapple*", "LaunchBack01", anHitEitherBackCheck, anEGirlTakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Grapple*", "Fall01", anGrappleEndCheck, anGrappleEndCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "LedgeJumpUpCycle01", "FallHigh01", anJumpFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LedgeJumpAway01", "FallHigh01", NULL, anLedgeJumpAwayDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "AttackPunchLeft01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLeft01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLeft01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLeft01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLeft01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLeft01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLeft01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchRight01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchRight01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchRight01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchRight01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchRight01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchRight01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchRight01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickLeft01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickLeft01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickLeft01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickLeft01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickLeft01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickLeft01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickLeft01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight02", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight02", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight02", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight02", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight02", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight02", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickRight02", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickBoth01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickBoth01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickBoth01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickBoth01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickBoth01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickBoth01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackKickBoth01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinEnd#", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinEnd#", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinEnd#", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinEnd#", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinEnd#", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinEnd#", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinEnd#", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRun01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRun01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRun01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRun01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRun01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRun01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRun01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackButterfly01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackButterfly01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackButterfly01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackButterfly01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackButterfly01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackButterfly01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackButterfly01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackCartwheel01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackCartwheel01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackCartwheel01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackCartwheel01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackCartwheel01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackCartwheel01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackCartwheel01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackBackThrust01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackBackThrust01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackBackThrust01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackBackThrust01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackBackThrust01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackBackThrust01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackBackThrust01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLong*End01", "FirstPerson01", anFPReturnCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelOutro#", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelOutro#", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelOutro#", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelOutro#", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelOutro#", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelOutro#", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelOutro#", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLongLeftExtend01", "AttackPunchLongLeftRetract01", anPunchRetractCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "AttackPunchLongLeftRetract01", "AttackPunchLongLeftEnd01", anPunchEndCheck, anPunchEndCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunchLongRightExtend01", "AttackPunchLongRightRetract01", anPunchRetractCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "AttackPunchLongRightRetract01", "AttackPunchLongRightEnd01", anPunchEndCheck, anPunchEndCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSuperSpinLoop{#}", "AttackSuperSpinLoop@", anSpinAgainCheck, anSpinAgainCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "AttackSuperSpinLoop{#}", "AttackSuperSpinEnd@", anSpinEndCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "AttackWheelIntro01", "AttackWheelOutro01", anControlOffCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackWheelLoop01", "AttackWheelOutro01", anControlOffCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpFlip01", "AttackJumpStomp01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackJumpFlip01", "AttackJumpLand01", anLandCheck, anLandCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpStomp01", "AttackJumpLand01", anLandCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKick01", "Fall01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKick01", "AttackJumpKickLand01", anLandCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackJumpKick01", "AttackJumpKickLandRun01", anLandRunCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLandRun01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLandRun01", "Idle03", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLandRun01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLandRun01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLandRun01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLandRun01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLandRun01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand*", "Walk01", anWalkNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand*", "Walk02", anWalkEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand*", "Move01", anSlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Run01", anRunNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpKickLand01", "Run02", anRunEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Walk01", anCombatWalkNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Walk02", anCombatWalkEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Move01", anCombatSlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Run01", anCombatRunNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackJumpLand01", "Run02", anCombatRunEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move# Run# Land# LandHigh02", "GrabExtendBegin01", anGrabBeginCheck, anGrabBeginCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GrabExtendBegin01", "GrabExtendLoop01", NULL, anGrabExtendCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GrabExtendLoop01", "GrabRetract01", anGrabRetractCheck, anGrabRetractCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
#if IN_JUL19
    xAnimTableNewTransition(table, "GrabRetract01", "GrabTossBack01", NULL, anGrabTossBackCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GrabRetract01", "GrabTossForward01", anGrabTossForwardCheck, anGrabTossForwardCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GrabTossBack01", "GrabTossBackRecover01", NULL, anGrabDoneBackCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GrabTossBackRecover01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "GrabRetract01", "GrabTossForward01", NULL, anGrabTossForwardCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "GrabTossForward01", "GrabTossForwardRecover01", NULL, anGrabDoneForwardCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GrabTossForwardRecover01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
#if !IN_JUL19
    xAnimTableNewTransition(table, "Grab*", "Idle01", anGrabIsNullCheck, anGrabIsNullCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.1f);
#endif
    xAnimTableNewTransition(table, "Attack*", "GrabExtendBegin01", anGrabBeginCombatCheck, anGrabBeginCB, AnimTransition_HoldSpeed, 0, 0.0f, 0.15f, 1000, 0, 0.05f);
}

zGrapplePoint* zElastiGirlPlayer::FindGrappleTarget()
{
    S32 i;
    S32 count;
    F32 dist;
    F32 bestdist = sSwingReelTargetRadius;
    F32 bestdot = 0.707f;
    zGrapplePoint* best = NULL;
    bool fpStarted = fpCam.started();

    count = zGrapple_NumGrapplePoints();
    for (i = 0; i < count; i++) {
        zGrapplePoint* grapple = zGrapple_GetGrapplePoint(i);

        xVec3 disp;
        xVec3 pos;
        zGrapple_GetPosition(grapple, &pos);
        xVec3Sub(&disp, &pos, (xVec3*)&model->Mat->pos);

        dist = xVec3Length(&disp);
        if (dist < EPSILON) {
            continue;
        }
        if (!(grapple->grap->flags & 0x1)) {
            continue;
        }

        xScene& scene = *globals.sceneCur;
        xRay3 ray;
        ray.origin = *(xVec3*)&model->Mat->pos;
        xVec3Add(&ray.origin, &ray.origin, (xVec3*)&model->Data->boundingSphere.center);
        ray.origin.y += 0.5f * model->Data->boundingSphere.radius;
        xVec3Sub(&ray.dir, &pos, &ray.origin);
        ray.max_t = xVec3Length(&ray.dir);
        if (ray.max_t < EPSILON) {
            continue;
        }
        ray.min_t = 0.0f;
        xVec3SMulBy(&ray.dir, 1.0f / ray.max_t);
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis coll;
        coll.flags = k_HIT_CALC_DIST;
        xVec3SMulBy(&disp, 1.0f / dist);

        if (fpStarted) {
            F32 dot = xVec3Dot(&disp, (xVec3*)&fpCam.mat.at);
            if (dot > bestdot &&
                (dist < sSwingTargetRadius || (!(grapple->grap->flags & 0x2) && dist < sSwingReelTargetRadius))) {
                xRayHitsSceneFlags(&scene, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
#if IN_JUL19
                if ((coll.flags & k_HIT_IT) && coll.optr != grapple->optr && ray.max_t - coll.dist > 0.5f) {
#else
                if ((coll.flags & k_HIT_IT) && (coll.optr != grapple->optr || (grapple->grap->flags & 0x4)) &&
                    ray.max_t - coll.dist > 0.5f) {
#endif
                    continue;
                }

                bestdot = dot;
                best = grapple;
            }
        } else if (xVec3Dot(&disp, (xVec3*)&model->Mat->at) > 0.707f && dist < bestdist &&
                   (!(grapple->grap->flags & 0x2) || dist < sSwingTargetRadius)) {
            xRayHitsSceneFlags(&scene, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
#if IN_JUL19
            if ((coll.flags & k_HIT_IT) && coll.optr != grapple->optr && ray.max_t - coll.dist > 0.5f) {
#else
            if ((coll.flags & k_HIT_IT) && (coll.optr != grapple->optr || (grapple->grap->flags & 0x4)) &&
                ray.max_t - coll.dist > 0.5f) {
#endif
                continue;
            }

            bestdist = dist;
            best = grapple;
        }
    }

    return best;
}

void zElastiGirlPlayer::BeginLimbExtension(zElasticLimb* limb, xVec3* target, F32* time)
{
    LimbTurnOn(limb);
    limb->flags |= 0xC;
    limb->flags &= ~0x2;

    if (&limb->targTP != target) {
        xVec3Copy(&limb->targTP, target);
    }

    limb->currTime = 0.0f;
    if (time) {
        limb->targTime = *time;
    } else {
        xVec3 disp;
        xVec3Sub(&disp, (xVec3*)&model->Mat->pos, &limb->targTP);
        limb->targTime = xVec3Length(&disp) / sLimbSpeed;
    }

    F32 linearEnd = 0.75f * limb->targTime;
    xFuncPiece_EndPoints(&limb->interpFunc[0], 0.0f, linearEnd, 0.0f, 0.85f);
    xFuncPiece_EndPointsAndSlopes(&limb->interpFunc[1], linearEnd, limb->targTime, 0.85f, 1.0f, 0.85f / linearEnd, 0.0f);

    F32 necessary = (1.0f - limb->factor) / (limb->targTime - limb->currTime);
    if (limb->factorSpeed < necessary) {
        limb->factorSpeed = necessary;
    }
}

void zElastiGirlPlayer::BeginLimbRetract(zElasticLimb* limb, xVec3* target, F32* time)
{
    limb->flags |= 0x8;
    limb->flags &= ~0x12;
    xVec3Copy(&limb->origTP, &limb->touchPoint);

    if (&limb->targTP != target) {
        xVec3Copy(&limb->targTP, target);
    }

    limb->currTime = 0.0f;
    if (time) {
        limb->targTime = *time;
    } else {
        xVec3 disp;
        xVec3Sub(&disp, &limb->origTP, &limb->targTP);
        limb->targTime = xVec3Length(&disp) / sLimbSpeed;
    }

    xFuncPiece_EndPoints(&limb->interpFunc[0], 0.0f, limb->targTime, 0.0f, 1.0f);
    xFuncPiece_EndPoints(&limb->interpFunc[1], limb->targTime, 2.0f * limb->targTime, 1.0f, 2.0f);
}

U32 zElastiGirlPlayer::FirstPersonCheck(xAnimTransition*, xAnimSingle*)
{
    return !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_L1);
}

U32 zElastiGirlPlayer::FirstPersonCB(xAnimTransition*, xAnimSingle*)
{
#if !IN_JUL19
    fpCam.cfg_common.priority = 0x82;
#endif
    zCamAdd(fpCam, true);
    egirlFlags.firstPerson = 1;
    GetAtomic(eEA_Head)->Flags &= (U16)~ModelInstance_Render;
    GetAtomic(eEA_Hair)->Flags &= (U16)~ModelInstance_Render;
    return 0;
}

U32 zElastiGirlPlayer::FPReturnCheck(xAnimTransition*, xAnimSingle*)
{
    return egirlFlags.firstPerson == 1;
}

U32 zElastiGirlPlayer::FPPunchLeftCheck(xAnimTransition*, xAnimSingle*)
{
    return activeLimbID == leftArm.id && !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_R1) &&
           (!grappleTarget || lastTarget == grabTarget);
}

U32 zElastiGirlPlayer::FPPunchRightCheck(xAnimTransition*, xAnimSingle*)
{
    return activeLimbID == rightArm.id && !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_R1) &&
           (!grappleTarget || lastTarget == grabTarget);
}

U32 zElastiGirlPlayer::FirstPersonCancelCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19
    return !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_L1);
#else
    return (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_L1)) || globals.player.ControlOff;
#endif
}

U32 zElastiGirlPlayer::FirstPersonCancelCB(xAnimTransition*, xAnimSingle*)
{
    zCamRemove(fpCam, true);
    egirlFlags.firstPerson = 0;
    GetAtomic(eEA_Head)->Flags |= ModelInstance_Render;
    GetAtomic(eEA_Hair)->Flags |= ModelInstance_Render;
    return 0;
}

U32 zElastiGirlPlayer::GrappleExtendCheck(xAnimTransition*, xAnimSingle*)
{
    if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_R1) && grappleTarget &&
        grappleTarget == lastTarget) {
        currGrapple = grappleTarget;
#if !IN_JUL19
        xSndMgrPlay(hSwingGrabReleaseGroup, 0x800, NULL, NULL, this);
        lastLerp = 0.0f;
        currLerp = 0.0f;
#endif
        return TRUE;
    }
    return FALSE;
}

U32 zElastiGirlPlayer::GrappleExtendGroundCB(xAnimTransition* tran, xAnimSingle*)
{
    zEntEvent(currGrapple->grap, eEventMount);
    xVec3Init(&grapVel, 0.0f, 0.0f, 0.0f);

    xVec3 grapPos;
    zGrapple_GetPosition(currGrapple, &grapPos);

    if (activeLimbID == leftArm.id) {
        SeedLimbPattern(&leftArm);
        leftArm.factorSpeed = tran->BlendRecip;
        if (leftArm.factorSpeed < sMinFactorSpeed) {
            leftArm.factorSpeed = sMinFactorSpeed;
        }
        BeginLimbExtension(&leftArm, &grapPos, NULL);
    } else {
        SeedLimbPattern(&rightArm);
        rightArm.factorSpeed = tran->BlendRecip;
        if (rightArm.factorSpeed < sMinFactorSpeed) {
            rightArm.factorSpeed = sMinFactorSpeed;
        }
        BeginLimbExtension(&rightArm, &grapPos, NULL);
    }
    return 0;
}

U32 zElastiGirlPlayer::GrappleExtendAirCB(xAnimTransition* tran, xAnimSingle*)
{
    zEntEvent(currGrapple->grap, eEventMount);

    if (currGrapple->grap->flags & 0x2) {
        egirlFlags.swinging = 1;
    } else {
        egirlFlags.swinging = 3;
    }

    xVec3 grapPos;
    zGrapple_GetPosition(currGrapple, &grapPos);
    xVec3Copy(&grapVel, &frame->vel);
    xVec3Init(&frame->vel, 0.0f, 0.0f, 0.0f);
    xVec3Copy(&grapLastPos, &grapPos);

    xVec3 disp;
    xVec3Sub(&disp, &grapLastPos, (xVec3*)&model->Mat->pos);
    grapDist = xVec3Length(&disp);

    if (activeLimbID == leftArm.id) {
        SeedLimbPattern(&leftArm);
        leftArm.factorSpeed = tran->BlendRecip;
        if (leftArm.factorSpeed < sMinFactorSpeed) {
            leftArm.factorSpeed = sMinFactorSpeed;
        }
        BeginLimbExtension(&leftArm, &grapPos, NULL);
    } else {
        SeedLimbPattern(&rightArm);
        rightArm.factorSpeed = tran->BlendRecip;
        if (rightArm.factorSpeed < sMinFactorSpeed) {
            rightArm.factorSpeed = sMinFactorSpeed;
        }
        BeginLimbExtension(&rightArm, &grapPos, NULL);
    }

    SetJump(NULL);
    return 0;
}

U32 zElastiGirlPlayer::GrappleGrabCheck(xAnimTransition*, xAnimSingle*)
{
    if (activeLimbID == leftArm.id) {
        if (!(leftArm.flags & 0x8)) {
            return TRUE;
        }
    } else if (!(rightArm.flags & 0x8)) {
        return TRUE;
    }
    return FALSE;
}

U32 zElastiGirlPlayer::GrappleGrabGroundCB(xAnimTransition*, xAnimSingle*)
{
    if (currGrapple->grap->flags & 0x2) {
        egirlFlags.swinging = 1;
    } else {
        egirlFlags.swinging = 3;
    }

    xVec3 grapPos;
    zGrapple_GetPosition(currGrapple, &grapPos);
    xVec3Copy(&grapVel, &frame->vel);
    xVec3Init(&frame->vel, 0.0f, 0.0f, 0.0f);
    xVec3Copy(&grapLastPos, &grapPos);

    xVec3 disp;
    xVec3Sub(&disp, &grapLastPos, (xVec3*)&model->Mat->pos);
    grapDist = xVec3Length(&disp);

    if (!swingCam.started()) {
#if IN_JUL19
        zCamAdd(swingCam, false);
#else
        swingCam.cfg_common.priority = 0x82;
        zCamAdd(swingCam, fpCam.started());
#endif
    }
    swingCam.camSwingFlags &= ~k_ZCAMSWING_UNLOCKED;

    xModelInstance* m = GetAtomic(eEA_Head);
    m->Flags |= ModelInstance_Render;
    m = GetAtomic(eEA_Hair);
    m->Flags |= ModelInstance_Render;
    return 0;
}

U32 zElastiGirlPlayer::GrappleGrabAirCB(xAnimTransition*, xAnimSingle*)
{
    if (!swingCam.started()) {
#if IN_JUL19
        zCamAdd(swingCam, false);
#else
        swingCam.cfg_common.priority = 0x82;
        zCamAdd(swingCam, fpCam.started());
#endif
    }
    swingCam.camSwingFlags &= ~k_ZCAMSWING_UNLOCKED;
    return 0;
}

U32 zElastiGirlPlayer::GrappleTranCheck(xAnimTransition*, xAnimSingle*)
{
    return FALSE;
}

U32 zElastiGirlPlayer::GrappleSwitchCB(xAnimTransition* tran, xAnimSingle*)
{
    if (currGrapple->grap->flags & 0x2) {
        egirlFlags.swinging = 1;
    } else {
        egirlFlags.swinging = 3;
    }

    xVec3 grapPos;
    zGrapple_GetPosition(currGrapple, &grapPos);
    xVec3Copy(&grapLastPos, &grapPos);

    xVec3 disp;
    xVec3Sub(&disp, &grapLastPos, (xVec3*)&model->Mat->pos);
    grapDist = xVec3Length(&disp);

    if (activeLimbID == leftArm.id) {
        leftArm.factorSpeed = -4.0f;
        leftArm.flags |= 0x2;
        leftArm.flags &= ~0x10;
        activeLimbID = rightArm.id;
        SeedLimbPattern(&rightArm);
        rightArm.factorSpeed = tran->BlendRecip;
        if (rightArm.factorSpeed < sMinFactorSpeed) {
            rightArm.factorSpeed = sMinFactorSpeed;
        }
        BeginLimbExtension(&rightArm, &grapPos, NULL);
    } else {
        rightArm.factorSpeed = -4.0f;
        rightArm.flags |= 0x2;
        rightArm.flags &= ~0x10;
        activeLimbID = leftArm.id;
        SeedLimbPattern(&leftArm);
        leftArm.factorSpeed = tran->BlendRecip;
        if (leftArm.factorSpeed < sMinFactorSpeed) {
            leftArm.factorSpeed = sMinFactorSpeed;
        }
        BeginLimbExtension(&leftArm, &grapPos, NULL);
    }
    return 0;
}

U32 zElastiGirlPlayer::GrappleHoldCheck(xAnimTransition*, xAnimSingle*)
{
    return egirlFlags.swinging == 3;
}

U32 zElastiGirlPlayer::GrappleHoldDoneCheck(xAnimTransition*, xAnimSingle*)
{
    return egirlFlags.swinging == 2;
}

U32 zElastiGirlPlayer::GrappleEndCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19
    return !currGrapple || !(!globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1)) ||
           !(currGrapple->grap->flags & 0x1);
#else
    return !currGrapple ||
           (!(!globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1)) && !globals.player.ControlOff) ||
           !(currGrapple->grap->flags & 0x1);
#endif
}

U32 zElastiGirlPlayer::EGirlDeathCB(xAnimTransition* tran, xAnimSingle* anim)
{
    EGirlTakeDamageCB(tran, anim);
    DeathCB(tran, anim);
    return 0;
}

U32 zElastiGirlPlayer::GrappleEndCB(xAnimTransition* tran, xAnimSingle*)
{
    leftArm.factorSpeed = -tran->BlendRecip;
    leftArm.flags |= 0x2;
    rightArm.factorSpeed = -tran->BlendRecip;
    rightArm.flags |= 0x2;

    if (activeLimbID == leftArm.id) {
        activeLimbID = rightArm.id;
    } else {
        activeLimbID = leftArm.id;
    }

    zEntEvent(currGrapple->grap, eEventDismount);
#if !IN_JUL19
    if (currGrapple->grap->flags & 0x2) {
        SetJump(&swing_jump);
    }
#endif

    currGrapple = NULL;
    egirlFlags.swinging = 0;
    xVec3Init(&frame->vel, 0.0f, 0.0f, 0.0f);
#if IN_JUL19
    SetJump(&swing_jump);
#else
    xSndMgrPlay(hSwingGrabReleaseGroup, 0x800, NULL, NULL, this);
#endif

    if (fpCam.group == globals.cam) {
        zCamRemove(fpCam, true);
        egirlFlags.firstPerson = 0;
    }
    if (swingCam.started()) {
        swingCam.camSwingFlags |= k_ZCAMSWING_UNLOCKED;
    }

    xVec3Init(&targUp, 0.0f, 1.0f, 0.0f);
    upSpeed = M_PI_2;
#if IN_JUL19
    Set_needStandUpSpeed(true);
#else
    Set_needStandUpSpeed();
#endif

    xModelInstance* m = GetAtomic(eEA_Head);
    m->Flags |= ModelInstance_Render;
    m = GetAtomic(eEA_Hair);
    m->Flags |= ModelInstance_Render;
    return 0;
}

void zElastiGirlPlayer::PunchLeftBefore(xAnimPlay* play, xAnimState*)
{
    xAnimTransition* tran = play->Single->Tran;

    activeLimbID = leftArm.id;
    SeedLimbPattern(&leftArm);
    leftArm.factorSpeed = tran->BlendRecip;
    // BUG: clamps rightArm, not leftArm
    if (rightArm.factorSpeed < sMinFactorSpeed) {
        rightArm.factorSpeed = sMinFactorSpeed;
    }

    if (grabTarget) {
        punchTarget = grabTarget;
    }

    xVec3 punchPoint;
    if (punchTarget) {
#if !IN_JUL19
        if (punchTarget->baseType == eBaseTypeNPC && npcGrabBone >= 0) {
            GetBonePos(&punchPoint, npcGrabBone, &npcGrabOffset, (xMat4x3*)punchTarget->model->Mat);
        } else {
#endif
            xVec3Copy(&punchPoint, xBoundCenter(&punchTarget->bound));
#if !IN_JUL19
        }
        targetToPunch = punchTarget;
#endif
    } else {
        F32 range = GetStretchRange();
        xVec3Copy(&punchPoint, (xVec3*)&model->Mat->pos);
        xVec3AddScaled(&punchPoint, (xVec3*)&model->Mat->up, 1.0f);
        xVec3AddScaled(&punchPoint, (xVec3*)&model->Mat->at, range);
    }

    xRay3 ray;
    xVec3Copy(&ray.origin, (xVec3*)&model->Mat->pos);
    xVec3AddScaled(&ray.origin, (xVec3*)&model->Mat->up, 1.0f);

    xVec3 disp;
    xVec3Sub(&disp, &punchPoint, &ray.origin);
    ray.min_t = 0.0f;
    ray.max_t = xVec3Length(&disp);
    if (ray.max_t > EPSILON) {
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        xCollis rayCollis;
        rayCollis.flags = k_HIT_CALC_DIST;
        xVec3SMul(&ray.dir, &disp, 1.0f / ray.max_t);
        xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);

        xVec3Copy(&punchPoint, &ray.origin);
        if (rayCollis.flags & k_HIT_IT) {
            xVec3AddScaled(&punchPoint, &ray.dir, rayCollis.dist);
        } else {
            xVec3AddScaled(&punchPoint, &ray.dir, ray.max_t);
        }
    }

    BeginLimbExtension(&leftArm, &punchPoint, NULL);
}

void zElastiGirlPlayer::PunchRightBefore(xAnimPlay* play, xAnimState*)
{
    xAnimTransition* tran = play->Single->Tran;

    activeLimbID = rightArm.id;
    SeedLimbPattern(&rightArm);
    rightArm.factorSpeed = tran->BlendRecip;
    if (rightArm.factorSpeed < sMinFactorSpeed) {
        rightArm.factorSpeed = sMinFactorSpeed;
    }

    if (grabTarget) {
        punchTarget = grabTarget;
    }

    xVec3 punchPoint;
    if (punchTarget) {
#if !IN_JUL19
        if (punchTarget->baseType == eBaseTypeNPC && npcGrabBone >= 0) {
            GetBonePos(&punchPoint, npcGrabBone, &npcGrabOffset, (xMat4x3*)punchTarget->model->Mat);
        } else {
#endif
            xVec3Copy(&punchPoint, xBoundCenter(&punchTarget->bound));
#if !IN_JUL19
        }
        targetToPunch = punchTarget;
#endif
    } else {
        F32 range = GetStretchRange();
        xVec3Copy(&punchPoint, (xVec3*)&model->Mat->pos);
        xVec3AddScaled(&punchPoint, (xVec3*)&model->Mat->up, 1.0f);
        xVec3AddScaled(&punchPoint, (xVec3*)&model->Mat->at, range);
    }

    xRay3 ray;
    xVec3Copy(&ray.origin, (xVec3*)&model->Mat->pos);
    xVec3AddScaled(&ray.origin, (xVec3*)&model->Mat->up, 1.0f);

    xVec3 disp;
    xVec3Sub(&disp, &punchPoint, &ray.origin);
    ray.min_t = 0.0f;
    ray.max_t = xVec3Length(&disp);
    if (ray.max_t > EPSILON) {
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        xCollis rayCollis;
        rayCollis.flags = k_HIT_CALC_DIST;
        xVec3SMul(&ray.dir, &disp, 1.0f / ray.max_t);
        xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);

        xVec3Copy(&punchPoint, &ray.origin);
        if (rayCollis.flags & k_HIT_IT) {
            xVec3AddScaled(&punchPoint, &ray.dir, rayCollis.dist);
        } else {
            xVec3AddScaled(&punchPoint, &ray.dir, ray.max_t);
        }
    }

    BeginLimbExtension(&rightArm, &punchPoint, NULL);
}

U32 zElastiGirlPlayer::PunchEndCheck(xAnimTransition*, xAnimSingle*)
{
    zElasticLimb* limb = activeLimbID == leftArm.id ? &leftArm : &rightArm;
    if (limb->flags & 0x1) {
        return FALSE;
    }
    return TRUE;
}

U32 zElastiGirlPlayer::PunchEndCB(xAnimTransition*, xAnimSingle*)
{
    if (activeLimbID == leftArm.id) {
        activeLimbID = rightArm.id;
    } else {
        activeLimbID = leftArm.id;
    }
    return 0;
}

U32 zElastiGirlPlayer::PunchRetractCheck(xAnimTransition*, xAnimSingle*)
{
    zElasticLimb* limb = activeLimbID == leftArm.id ? &leftArm : &rightArm;
    if (!(limb->flags & 0x8)) {
        return TRUE;
    }
    return FALSE;
}

void zElastiGirlPlayer::PunchRetractBefore(xAnimPlay*, xAnimState*)
{
    zElasticLimb* limb = activeLimbID == leftArm.id ? &leftArm : &rightArm;
    limb->factorSpeed = -1.0f / limb->targTime;
    limb->flags |= 0x2;

#if !IN_JUL19
    const zAttackTableState* attack = GetCombat()->runningAttack;
    if (targetToPunch && attack) {
        xVec3 hitVel;
        xVec3Sub(&hitVel, (xVec3*)&targetToPunch->model->Mat->pos, (xVec3*)&model->Mat->pos);
        hitVel.y = 0.0f;

        F32 len = xVec3Length(&hitVel);
        if (len < EPSILON) {
            xVec3Copy(&hitVel, (xVec3*)&model->Mat->at);
        } else {
            xVec3SMulBy(&hitVel, 1.0f / len);
        }
        xVec3SMulBy(&hitVel, attack->velocityAway);
        hitVel.y = attack->velocityUp;

        zCombatDamage(targetToPunch, zCombatDamageInfo(this, attack->damage, (zHitSource)attack->source, zHT_GENERAL,
                                                       hitVel, xVec3::m_Null, xVec3::m_Null));
        targetToPunch = NULL;
    }
#endif

    StretchRangeDecrease();
}

U32 zElastiGirlPlayer::GrabBeginCheck(xAnimTransition*, xAnimSingle*)
{
    return !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_B) && grabTarget;
}

U32 zElastiGirlPlayer::GrabBeginCombatCheck(xAnimTransition*, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_B) && grabTarget &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->crouchBreakTime);
}

U32 zElastiGirlPlayer::GrabBeginCB(xAnimTransition*, xAnimSingle*)
{
    egirlFlags.grabbing = 1;
    egirlFlags.stillHolding = 1;
    return 0;
}

U32 zElastiGirlPlayer::GrabExtendCB(xAnimTransition* tran, xAnimSingle*)
{
    egirlFlags.grabbing = 2;
    activeLimbID = rightArm.id;
    SeedLimbPattern(&rightArm);
    rightArm.factorSpeed = tran->BlendRecip;
    if (rightArm.factorSpeed < sMinFactorSpeed) {
        rightArm.factorSpeed = sMinFactorSpeed;
    }
    BeginLimbExtension(&rightArm, &rightArm.targTP, NULL);
    return 0;
}

U32 zElastiGirlPlayer::GrabRetractCheck(xAnimTransition*, xAnimSingle*)
{
    return egirlFlags.grabbing == 3;
}

U32 zElastiGirlPlayer::GrabRetractCB(xAnimTransition*, xAnimSingle* anim)
{
    StretchRangeDecrease();
    zCombo_Add(0.0f, eComboType_NonDecreasing);

    xVec3 retractTo;
    xMat3x3RMulVec(&retractTo, (xMat3x3*)model->Mat, &sRetractPos);
    xVec3AddTo(&retractTo, (xVec3*)&model->Mat->pos);
    F32 time = anim->State->Data->Duration;
    BeginLimbRetract(&rightArm, &retractTo, &time);

    if (IsStaticCarry(grabTarget)) {
        if (grabTarget->baseType == eBaseTypeProjBomb) {
            z::bomb* bomb = (z::bomb*)grabTarget;
            zEntEvent(bomb, eEventPickup);
            bomb->defuse();
        }
    } else {
        xVec3 hitVel;
        xVec3Init(&hitVel, 0.0f, 10.0f, 0.0f);
        zCombatDamage(grabTarget, zCombatDamageInfo(this, throwDamage, zHS_THROW, zHT_GENERAL, hitVel, xVec3::m_Null,
                                                    xVec3::m_Null));
#if IN_JUL19
        zEntEvent(grabTarget, eEventControlOff);
#else
        zEntEvent(this, 0, grabTarget, eEventControlOff, NULL, grabTarget, grabTarget->id);
#endif
    }
    return 0;
}

#if IN_JUL19
U32 zElastiGirlPlayer::GrabTossBackCB(xAnimTransition*, xAnimSingle*)
{
    rightArm.factorSpeed = -20.0f;
    rightArm.flags |= 0x2;
    return 0;
}

U32 zElastiGirlPlayer::GrabTossForwardCheck(xAnimTransition*, xAnimSingle*)
{
    return egirlFlags.stillHolding;
}
#endif

U32 zElastiGirlPlayer::GrabTossForwardCB(xAnimTransition*, xAnimSingle*)
{
    rightArm.factorSpeed = -20.0f;
    rightArm.flags |= 0x2;
    return 0;
}

#if IN_JUL19
U32 zElastiGirlPlayer::GrabDoneBackCB(xAnimTransition*, xAnimSingle*)
{
    egirlFlags.grabbing = 0;

    F32 angle = sNPCTossBackAng;
    xVec3 hitVel;
    xVec3Copy(&hitVel, (xVec3*)&model->Mat->at);

    F32 throwVelMag = zThrowableSystemGetLaunchVelocity(grabTarget);
    F32 atVel = throwVelMag * icos(angle);
    F32 upVel = throwVelMag * isin(angle);
    xVec3SMulBy(&hitVel, atVel);
    hitVel.y += upVel;

    if (IsStaticCarry(grabTarget)) {
        zThrowableSystemLaunchWithVelocity(grabTarget, &hitVel);
    } else {
        F32 params[6] = { hitVel.x, hitVel.y, hitVel.z };
        zEntEvent(this, grabTarget, eEventControlOn, params);
    }

    grabTarget = NULL;
    throwTarget = NULL;
    return 0;
}
#endif

U32 zElastiGirlPlayer::GrabDoneForwardCB(xAnimTransition*, xAnimSingle*)
{
    egirlFlags.grabbing = 0;
#if !IN_JUL19
    if (!grabTarget) {
        throwTarget = NULL;
        return 0;
    }
#endif

    F32 angle;
    xVec3 hitVel;
    if (throwTarget) {
        angle = zThrowableSystemGetLaunchPointAngle(this, grabTarget, throwTarget,
                                                    xBoundCenter((const xBound*)&throwTarget->bound), &g_O3);
        xVec3Sub(&hitVel, xBoundCenter((const xBound*)&throwTarget->bound), xBoundCenter(&grabTarget->bound));
        hitVel.y = 0.0f;
        xVec3Normalize(&hitVel, &hitVel);
        throwTarget = NULL;
    } else {
        angle = sNPCTossForwardAng;
        xVec3Copy(&hitVel, (xVec3*)&model->Mat->at);
    }

    F32 throwVelMag = zThrowableSystemGetLaunchVelocity(grabTarget);
    F32 atVel = throwVelMag * icos(angle);
    F32 upVel = throwVelMag * isin(angle);
    xVec3SMulBy(&hitVel, atVel);
    hitVel.y += upVel;

    if (IsStaticCarry(grabTarget)) {
        zThrowableSystemLaunchWithVelocity(grabTarget, &hitVel);
    } else {
        F32 params[6] = { hitVel.x, hitVel.y, hitVel.z };
#if IN_JUL19
        zEntEvent(this, grabTarget, eEventControlOn, params);
#else
        zEntEvent(this, 0, grabTarget, eEventControlOn, params, grabTarget, grabTarget->id);
#endif
    }

    grabTarget = NULL;
    throwTarget = NULL;
    return 0;
}

#if !IN_JUL19
U32 zElastiGirlPlayer::GrabIsNullCheck(xAnimTransition*, xAnimSingle*)
{
    return !grabTarget;
}

U32 zElastiGirlPlayer::GrabIsNullCB(xAnimTransition*, xAnimSingle*)
{
    if (rightArm.flags & 0x1) {
        rightArm.factorSpeed = -20.0f;
        rightArm.flags |= 0x2;
    }
    throwTarget = NULL;
    egirlFlags.grabbing = 0;
    return 0;
}
#endif

void zElastiGirlPlayer::LimbPicker(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == activeLimbID) {
                state->Data = state->MultiFile->Files[i].File;
            }
        }
    }
}

void zElastiGirlPlayer::LeftLimbPicker(xAnimPlay* play, xAnimState* state)
{
    activeLimbID = leftArm.id;
    LimbPicker(play, state);
}

U32 zElastiGirlPlayer::SpinAgainCheck(xAnimTransition*, xAnimSingle*)
{
    return spinInfo.numSpins < spinInfo.maxSpins;
}

U32 zElastiGirlPlayer::SpinAgainCB(xAnimTransition*, xAnimSingle*)
{
    spinInfo.numSpins++;
    return 0;
}

U32 zElastiGirlPlayer::SpinEndCheck(xAnimTransition*, xAnimSingle*)
{
    return spinInfo.numSpins >= spinInfo.maxSpins;
}

void zElastiGirlPlayer::SpinBefore(xAnimPlay*, xAnimState* state)
{
    if (!spinInfo.numSpins) {
        xVec3 left;
        xVec3 right;
        GetBonePos(&left, leftArm.anchor.boneIndex, &leftArm.anchor.offset, (xMat4x3*)model->Mat);
        GetBonePos(&right, rightArm.anchor.boneIndex, &rightArm.anchor.offset, (xMat4x3*)model->Mat);
        left.y -= sSpinYDrop;
        right.y -= sSpinYDrop;
        xVec3SMul(&spinInfo.center, &left, 0.5f);
        xVec3AddScaled(&spinInfo.center, &right, 0.5f);
        xVec3SubFrom(&left, &spinInfo.center);
        spinInfo.radius = xVec3Length(&left);

        F32 yaw = xatan2(left.x, left.z);
        if (yaw > M_PI) {
            yaw -= 2.0f * M_PI;
        }
        spinInfo.lastYaw = yaw + sSpinMaxLag;
        xVec3Init(&spinInfo.vel, 0.0f, 0.0f, 0.0f);
        xVec3Init(&spinInfo.posSpringDisp, 0.0f, 0.0f, 0.0f);

        LimbTurnOn(&leftArm);
        leftArm.flags |= 0x4;
        leftArm.flags &= ~0x2;
        leftArm.factor = 1.0f;
        leftArm.factorSpeed = 0.0f;
        LimbTurnOn(&rightArm);
        rightArm.flags |= 0x4;
        rightArm.flags &= ~0x2;
        rightArm.factor = 1.0f;
        rightArm.factorSpeed = 0.0f;

        spinInfo.radius = sSpinMinRadius;
        spinInfo.speed = sSpinMinSpeed;

        zAttackStateRunTimeData* asData = &zCombatGetFrom(this)->runningAttackData;
        GetBonePos(&asData->bonePosVel[0].currPos, leftArm.anchor.boneIndex, &leftArm.anchor.offset,
                   (xMat4x3*)model->Mat);
        xVec3Copy(&asData->bonePosVel[0].currVel, (xVec3*)&model->Mat->right);
        xVec3AddTo(&asData->bonePosVel[0].currVel, (xVec3*)&model->Mat->at);
        xVec3Copy(&asData->bonePosVel[0].oldPos, &asData->bonePosVel[0].currPos);
        xVec3Copy(&asData->bonePosVel[0].oldVel, &asData->bonePosVel[0].currVel);
        GetBonePos(&asData->bonePosVel[1].currPos, rightArm.anchor.boneIndex, &rightArm.anchor.offset,
                   (xMat4x3*)model->Mat);
        xVec3Inv(&asData->bonePosVel[1].currVel, &asData->bonePosVel[0].currVel);
        xVec3Copy(&asData->bonePosVel[1].oldPos, &asData->bonePosVel[1].currPos);
        xVec3Copy(&asData->bonePosVel[1].oldVel, &asData->bonePosVel[1].currVel);

#if IN_JUL19
        if (hAttackSpinLoop == ISNDHANDLE_INVALID) {
            hAttackSpinLoop = xSndMgrPlay(hAttackSpinLoopGroup, xSnd_FOLLOW, NULL, NULL, this);
        }
#endif
        spinInfo.numSpins = 1;

        zCombat* combat = GetCombat();
        const zAttackTableState* attack = combat->runningAttack;
        if (!attack || attack->state != state->ID) {
            attack = combat->FindAttackState(state->ID);
        }

        S32 level = state->Name[20] - '1';
        spinInfo.maxRadius = sSpinLevel[level].maxRadius;
        spinInfo.maxSpins = sSpinLevel[level].maxSpins;
    }
}

void zElastiGirlPlayer::SpinEndBefore(xAnimPlay* play, xAnimState* state)
{
    leftArm.flags |= 0x2;
    rightArm.flags |= 0x2;

    F32 speed = -1.0f / (state->Data->Duration - play->Single->Time);
    if (speed > -sMinFactorSpeed) {
        speed = -sMinFactorSpeed;
    }
    leftArm.factorSpeed = speed;
    rightArm.factorSpeed = speed;
#if IN_JUL19
    if (hAttackSpinLoop != ISNDHANDLE_INVALID) {
        xSndMgrStop(hAttackSpinLoop);
    }
#endif
    spinInfo.numSpins = 0;
}

void zElastiGirlPlayer::SpinState(xAnimState*, xAnimSingle* single)
{
    F32 dt = globals.update_dt;

    xVec3 left;
    xVec3 right;
    GetBonePos(&left, leftArm.anchor.boneIndex, &leftArm.anchor.offset, (xMat4x3*)model->Mat);
    GetBonePos(&right, rightArm.anchor.boneIndex, &rightArm.anchor.offset, (xMat4x3*)model->Mat);
    left.y -= sSpinYDrop;
    right.y -= sSpinYDrop;

    xVec3 center;
    xVec3SMul(&center, &left, 0.5f);
    xVec3AddScaled(&center, &right, 0.5f);
    xVec3SubFrom(&left, &center);

    F32 yaw = xatan2(left.x, left.z);
    if (yaw > M_PI) {
        yaw -= 2.0f * M_PI;
    }

    xVec3AddScaled(&spinInfo.center, &spinInfo.vel, dt);
    xVec3 disp;
    xVec3Sub(&disp, &center, &spinInfo.center);
    xVec3 accel;
    xVec3SMul(&accel, &disp, sSpinPosSpringK);
    xVec3 dispVel;
    xVec3Sub(&dispVel, &disp, &spinInfo.posSpringDisp);
    xVec3SMulBy(&dispVel, 1.0f / dt);
    xVec3AddScaled(&accel, &dispVel, sSpinPosSpringD);
    xVec3AddScaled(&spinInfo.vel, &accel, dt);
    xVec3AddScaled(&spinInfo.center, &accel, xsqr(dt));
    xVec3Copy(&spinInfo.posSpringDisp, &disp);

    F32 spinYaw = yaw + sSpinMaxLag;
    F32 yawVel = spinYaw - spinInfo.lastYaw;
    if (yawVel < -M_PI) {
        yawVel += 2.0f * M_PI;
    }
    if (yawVel > M_PI) {
        yawVel -= 2.0f * M_PI;
    }
    spinInfo.lastYaw = spinYaw;
    yawVel /= dt;

    spinInfo.speed += dt * (sSpinMaxSpeed - sSpinMinSpeed) / sSpinRampTime;
    if (spinInfo.speed > sSpinMaxSpeed) {
        spinInfo.speed = sSpinMaxSpeed;
    }
    single->CurrentSpeed = spinInfo.speed;

    spinInfo.radius += dt * (spinInfo.maxRadius - sSpinMinRadius) / sSpinRampTime;
    if (spinInfo.radius > spinInfo.maxRadius) {
        spinInfo.radius = spinInfo.maxRadius;
    }

    disp.y = 0.0f;
    disp.x = isin(spinYaw);
    disp.z = icos(spinYaw);

    xRay3 ray;
    xCollis rayCollis;
    ray.min_t = 0.1f;
    ray.max_t = spinInfo.radius;
    xVec3Copy(&ray.origin, &spinInfo.center);
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    rayCollis.flags = k_HIT_CALC_DIST;
    xVec3Copy(&ray.dir, &disp);
    xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
    xVec3Copy(&leftArm.touchPoint, &spinInfo.center);
    if (rayCollis.flags & k_HIT_IT) {
        xVec3AddScaled(&leftArm.touchPoint, &ray.dir, rayCollis.dist);
    } else {
        xVec3AddScaled(&leftArm.touchPoint, &ray.dir, ray.max_t);
    }

    ray.min_t = 0.1f;
    ray.max_t = spinInfo.radius;
    xVec3Copy(&ray.origin, &spinInfo.center);
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    rayCollis.flags = k_HIT_CALC_DIST;
    xVec3Inv(&ray.dir, &disp);
    xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
    xVec3Copy(&rightArm.touchPoint, &spinInfo.center);
    if (rayCollis.flags & k_HIT_IT) {
        xVec3AddScaled(&rightArm.touchPoint, &ray.dir, rayCollis.dist);
    } else {
        xVec3AddScaled(&rightArm.touchPoint, &ray.dir, ray.max_t);
    }

    zAttackStateRunTimeData* asData = &zCombatGetFrom(this)->runningAttackData;
    xVec3 vel;
    vel.y = 0.0f;
    vel.x = spinInfo.radius * (disp.z * yawVel);
    vel.z = spinInfo.radius * (-disp.x * yawVel);
    xVec3Copy(&asData->bonePosVel[0].currPos, &leftArm.touchPoint);
    xVec3Add(&asData->bonePosVel[0].currVel, &spinInfo.vel, &vel);
    xVec3Copy(&asData->bonePosVel[1].currPos, &rightArm.touchPoint);
    xVec3Inv(&asData->bonePosVel[1].currVel, &vel);
    xVec3AddTo(&asData->bonePosVel[1].currVel, &spinInfo.vel);
}

#if IN_JUL19
void zElastiGirlPlayer::WheelBefore(xAnimPlay*, xAnimState*)
{
    if (hAttackWheelLoop == ISNDHANDLE_INVALID) {
        hAttackWheelLoop = xSndMgrPlay(hAttackWheelLoopGroup, xSnd_FOLLOW, NULL, NULL, this);
    }
}

void zElastiGirlPlayer::WheelEndBefore(xAnimPlay*, xAnimState*)
{
    if (hAttackWheelLoop != ISNDHANDLE_INVALID) {
        xSndMgrStop(hAttackWheelLoop);
    }
}
#endif

U32 zElastiGirlPlayer::EGirlTakeDamageCB(xAnimTransition* tran, xAnimSingle*)
{
    leftArm.flags |= 0x2;
    rightArm.flags |= 0x2;

    F32 blend = tran->BlendRecip;
    if (blend > -sMinFactorSpeed) {
        blend = -sMinFactorSpeed;
    }
    leftArm.factorSpeed = blend;
    rightArm.factorSpeed = blend;

    zCamRemove(fpCam, true);
    egirlFlags.firstPerson = 0;

    xModelInstance* m = GetAtomic(eEA_Head);
    m->Flags |= ModelInstance_Render;
    m = GetAtomic(eEA_Hair);
    m->Flags |= ModelInstance_Render;

    if (currGrapple) {
        zEntEvent(currGrapple->grap, eEventDismount);
        currGrapple = NULL;
        egirlFlags.swinging = 0;
        xVec3Init(&targUp, 0.0f, 1.0f, 0.0f);
        upSpeed = M_PI_2;
#if IN_JUL19
        Set_needStandUpSpeed(true);
#else
        Set_needStandUpSpeed();
        xSndMgrPlay(hSwingGrabReleaseGroup, 0x800, NULL, NULL, this);
#endif
    }

#if IN_JUL19
    if (grabTarget) {
        if (IsStaticCarry(grabTarget)) {
            zThrowableSystemLaunchWithVelocity(grabTarget, &grabTargetVel);
        } else {
            F32 params[6] = { grabTargetVel.x, grabTargetVel.y, grabTargetVel.z };
            zEntEvent(this, grabTarget, eEventControlOn, params);
        }

        egirlFlags.grabbing = 0;
        grabTarget = NULL;
        throwTarget = NULL;
    }
#else
    StopGrabbing();
    grabTarget = NULL;
    grappleTarget = NULL;
    punchTarget = NULL;
    targetToPunch = NULL;
#endif
    return 0;
}

#if !IN_JUL19
U32 zElastiGirlPlayer::EGirlEmergencyExitCB(xAnimTransition* tran, xAnimSingle* anim)
{
    EGirlTakeDamageCB(tran, anim);
    LimbTurnOff(&leftArm);
    LimbTurnOff(&rightArm);
    return 0;
}
#endif

U32 zElastiGirlPlayer::CombatWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return WalkNormalCheck(tran, anim) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

U32 zElastiGirlPlayer::CombatWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return WalkEnemyCheck(tran, anim) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

U32 zElastiGirlPlayer::CombatSlipCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return SlipCheck(tran, anim) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

U32 zElastiGirlPlayer::CombatRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return RunNormalCheck(tran, anim) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

U32 zElastiGirlPlayer::CombatRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return RunEnemyCheck(tran, anim) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

void zElastiGirlPlayer::SeedLimbPattern(zElasticLimb* limb)
{
    S32 i;
    S32 j;
    F32 param[5];
    F32 curr;
    F32 newSlope;
    F32 oldSlope;
    F32 newValue;
    F32 oldValue;
    F32 lastSlope;
    F32 lastValue;

    for (i = 0; i < 3; i++) {
        curr = 0.0f;
        for (j = 0; j < 5; j++) {
            param[j] = curr + 0.5f * xurand() + 0.5f;
            curr = param[j];
        }

        curr = 5.0f / param[4];
        for (j = 0; j < 5; j++) {
            param[j] *= curr;
        }
        param[4] = 5.0f;

        curr = 0.0f;
        newSlope = 4.0f * xurand() - 2.0f;
        newValue = xurand() - 0.5f;
        lastSlope = newSlope;
        lastValue = newValue;
        for (j = 0; j < 5; j++) {
            oldSlope = newSlope;
            oldValue = newValue;
            if (j < 4) {
                newSlope = 4.0f * xurand() - 2.0f;
                newValue = 2.0f * xurand() - 1.0f;
            } else {
                newSlope = lastSlope;
                newValue = lastValue;
            }
            xFuncPiece_EndPointsAndSlopes(&limb->func[i][j], curr, param[j], oldValue, newValue, oldSlope, newSlope);
            curr = param[j];
        }
    }
}

void zElastiGirlPlayer::LimbUpdate(zElasticLimb* limb, F32 dt)
{
    S32 i;
    xVec3 disp;
    F32 dist;
    F32 inv = 1.0f / 6.0f;
    xMat4x3* basis;

    xMat4x3Copy((xMat4x3*)limb->end.atomic->Mat, (xMat4x3*)model->Mat);

    if (limb->factor >= 0.0f && limb->factorSpeed < 0.0f) {
        limb->factor += dt * limb->factorSpeed;
    }
    if (limb->factor < 0.0f && limb->factorSpeed < 0.0f) {
        if (limb->flags & 0x2) {
            LimbTurnOff(limb);
            return;
        }
        limb->factor = 0.0f;
    }
    if (limb->factor < 1.0f && limb->factorSpeed > 0.0f) {
        limb->factor += dt * limb->factorSpeed;
        if (limb->factor > 1.0f) {
            limb->factor = 1.0f;
        }
    }

    xVec3Init(&limb->basis[0].pos, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 6; i++) {
        iModelTagEval(limb->begin.atomic->Data, &limb->begin.tags[i], limb->begin.atomic->Mat, &limb->section[0][i]);
        xVec3AddScaled(&limb->basis[0].pos, &limb->section[0][i], inv);
    }
    for (i = 0; i < 6; i++) {
        xVec3SubFrom(&limb->section[0][i], &limb->basis[0].pos);
    }

    basis = &limb->basis[0];
    GetBonePos(&disp, limb->begin.boneIndex, &g_O3, (xMat4x3*)limb->begin.atomic->Mat);
    GetBonePos(&basis->at, limb->begin.toBoneIndex, &g_O3, (xMat4x3*)limb->begin.atomic->Mat);
    xVec3SubFrom(&basis->at, &disp);
    F32 len = xVec3Length(&basis->at);
    if (len > 0.01f) {
        xVec3SMulBy(&basis->at, 1.0f / len);
    } else {
        GetBoneDir(&basis->at, limb->begin.boneIndex, &limb->begin.boneDir, (xMat4x3*)limb->begin.atomic->Mat);
        xVec3Normalize(&basis->at, &basis->at);
    }
    xVec3Inv(&basis->up, &limb->section[0][0]);
    xVec3Cross(&basis->right, &basis->up, &basis->at);
    xVec3Normalize(&basis->right, &basis->right);
    xVec3Cross(&basis->up, &basis->at, &basis->right);

    xVec3 anchorPos;
    GetBonePos(&anchorPos, limb->anchor.boneIndex, &limb->anchor.offset, (xMat4x3*)limb->end.atomic->Mat);
    if (limb->flags & 0x8) {
        if (limb->flags & 0x4) {
            limb->flags &= ~0x4;
            xVec3Copy(&limb->origTP, &anchorPos);
        }

        limb->currTime += dt;
        if (limb->currTime > limb->targTime) {
            if (limb->flags & 0x10) {
                limb->beginParam = 0.0f;
                limb->endParam = 0.0f;
                limb->amplitude = 0.0f;
            }
            xVec3Copy(&limb->touchPoint, &limb->targTP);
            limb->flags &= ~0x18;
        } else {
            F32 frac = limb->currTime / limb->targTime;
            F32 t = xFuncPiece_Eval(limb->interpFunc, limb->currTime);
            xVec3SMul(&limb->touchPoint, &limb->origTP, 1.0f - t);
            xVec3AddScaled(&limb->touchPoint, &limb->targTP, t);
            if (limb->flags & 0x10) {
                F32 s = limb->currTime / limb->interpFunc[0].end;
                if (s <= 1.0f) {
                    limb->beginParam = 5.0f * (1.0f - 2.0f * frac + xsqr(frac));
                    limb->endParam = 5.0f;
                    limb->amplitude = -s * s + s;
                } else {
                    limb->beginParam = 5.0f * (s - 1.0f);
                    limb->endParam = 0.1f + limb->beginParam;
                    limb->amplitude = 0.0f;
                }
            }
        }
    } else if (limb->flags & 0x4) {
        limb->flags &= ~0x4;
        xVec3Copy(&limb->touchPoint, &anchorPos);
    }

    xVec3 interpTP;
    xVec3SMul(&interpTP, &limb->touchPoint, limb->factor);
    xVec3AddScaled(&interpTP, &anchorPos, 1.0f - limb->factor);

    basis = &limb->basis[1];
    xVec3Sub(&basis->at, &interpTP, &limb->basis[0].pos);
    xVec3AddScaled(&basis->at, &limb->basis[0].at, sBaseAtOffset);
    xVec3Normalize(&basis->at, &basis->at);
    xVec3Init(&basis->right, basis->at.z, 0.0f, -basis->at.x);
    xVec3Cross(&basis->up, &basis->at, &basis->right);
    xVec3Normalize(&basis->up, &basis->up);
    xVec3Cross(&basis->right, &basis->up, &basis->at);

    xMat4x3 tmpMat;
    xMat4x3 tmpMat2;
    xMat4x3Copy(&tmpMat, (xMat4x3*)&limb->end.atomic->Mat[limb->end.boneIndex]);
    xMat4x3Copy(&tmpMat2, basis);
    if (limb->end.boneDir.x < 0.0f) {
        xVec3 swap;
        xVec3Copy(&swap, &tmpMat2.at);
        xVec3Copy(&tmpMat2.at, &tmpMat2.right);
        xVec3Inv(&tmpMat2.right, &swap);
    } else {
        xVec3 swap;
        xVec3Copy(&swap, &tmpMat2.at);
        xVec3Inv(&tmpMat2.at, &tmpMat2.right);
        xVec3Copy(&tmpMat2.right, &swap);
    }
    xMat3x3Transpose(&tmpMat, &tmpMat);
    xMat3x3Mul(&tmpMat2, &tmpMat, &tmpMat2);
    xMat4x3Copy(&tmpMat, (xMat4x3*)limb->end.atomic->Mat);

    xQuat qTarg;
    xQuat qOrig;
    xQuat qCurr;
    xQuatFromMat(&qOrig, &tmpMat);
    xQuatFromMat(&qTarg, &tmpMat2);
    xQuatSlerp(&qCurr, &qOrig, &qTarg, limb->factor);
    xQuatToMat(&qCurr, (xMat3x3*)limb->end.atomic->Mat);
    xVec3Copy((xVec3*)&limb->end.atomic->Mat->pos, (xVec3*)&model->Mat->pos);

    GetBonePos(&anchorPos, limb->anchor.boneIndex, &limb->anchor.offset, (xMat4x3*)limb->end.atomic->Mat);
    xVec3SubFrom(&anchorPos, &interpTP);
    xVec3SubFrom((xVec3*)&limb->end.atomic->Mat->pos, &anchorPos);

    xVec3Init(&limb->basis[1].pos, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 6; i++) {
        iModelTagEval(limb->end.atomic->Data, &limb->end.tags[i], limb->end.atomic->Mat, &limb->section[1][i]);
        xVec3AddScaled(&limb->basis[1].pos, &limb->section[1][i], inv);
    }
    for (i = 0; i < 6; i++) {
        xVec3SubFrom(&limb->section[1][i], &limb->basis[1].pos);
    }

    xVec3Sub(&disp, &limb->basis[0].pos, &limb->basis[1].pos);
    dist = xVec3Length(&disp);
    if (dist < sMinParamDist) {
        dist = sMinParamDist;
    }
    if (dist > sMaxParamDist) {
        dist = sMaxParamDist;
    }

    limb->baseFunc[0].next = NULL;
    xFuncPiece_EndPointsAndSlopes(&limb->baseFunc[0], 0.0f, dist, limb->basis[0].pos.x, limb->basis[1].pos.x,
                                  limb->basis[0].at.x, limb->basis[1].at.x);
    limb->baseFunc[1].next = NULL;
    xFuncPiece_EndPointsAndSlopes(&limb->baseFunc[1], 0.0f, dist, limb->basis[0].pos.y, limb->basis[1].pos.y,
                                  limb->basis[0].at.y, limb->basis[1].at.y);
    limb->baseFunc[2].next = NULL;
    xFuncPiece_EndPointsAndSlopes(&limb->baseFunc[2], 0.0f, dist, limb->basis[0].pos.z, limb->basis[1].pos.z,
                                  limb->basis[0].at.z, limb->basis[1].at.z);
}

void zElastiGirlPlayer::Vec2VecMat(xMat3x3* mat, xVec3* from, xVec3* to)
{
    xVec3 axis;
    xVec3Cross(&axis, from, to);
    xMat3x3Rot(mat, &axis, xasin(xVec3Normalize(&axis, &axis)));
}

F32 zElastiGirlPlayer::StepLength(F32 length)
{
    F32 len = length * sStepLengthFactor;
    if (len < sMinStepLength) {
        len = sMinStepLength;
    }
    if (len > sMaxStepLength) {
        len = sMaxStepLength;
    }
    return len;
}

void zElastiGirlPlayer::GetLitNormal(xVec3* norm, U8* r, U8* g, U8* b)
{
    U32 i;
    xLightKit* lkit = model->LightKit;
    F32 red = sAmbientRed;
    F32 grn = sAmbientGreen;
    F32 blu = sAmbientBlue;
    RwMatrix* mat;
    F32 dot;

    for (i = 0; i < lkit->lightCount; i++) {
        xLightKitLight* light = &lkit->lightList[i];
        switch (light->type) {
        case 1:
            red += light->color.red;
            grn += light->color.green;
            blu += light->color.blue;
            break;
        case 2:
            mat = RwFrameGetMatrix(RpLightGetFrame(light->platLight));
            dot = -mat->at.x * norm->x + -mat->at.y * norm->y + -mat->at.z * norm->z;
            if (dot > 0.0f) {
                red += light->color.red * dot;
                grn += light->color.green * dot;
                blu += light->color.blue * dot;
            }
            break;
        }
    }

    if (red > 1.0f) {
        red = 1.0f;
    }
    if (grn > 1.0f) {
        grn = 1.0f;
    }
    if (blu > 1.0f) {
        blu = 1.0f;
    }
    *r = 255.0f * red;
    *g = 255.0f * grn;
    *b = 255.0f * blu;
}

void zElastiGirlPlayer::LimbRender(zElasticLimb* limb)
{
    S32 i;
    S32 j;
    F32 maxParam;
    F32 curr;
    F32 inv;
    F32 frac;
    F32 mult;
    F32 param;
    F32 oldparam;
    xFuncPiece* xI;
    xFuncPiece* yI;
    xFuncPiece* zI;
    xVec3 pos;
    xVec3 lastPos;
    xVec3 at;
    xVec3 lastAt;
    xFuncPiece baseDerv[3];
    xFuncPiece derv[3];
    F32 invSectionRadius;
    U8 r;
    U8 g;
    U8 b;
    RwIm3DVertex* vert;
    S32 currVert;
    xVec3 crossSection[6];

    maxParam = limb->baseFunc[0].end;
    inv = 1.0f / maxParam;
    xI = limb->func[0];
    yI = limb->func[1];
    zI = limb->func[2];
    curr = 0.0f;
    invSectionRadius = 1.0f / sSectionRadius;

    xDrawSetColor(g_YELLOW);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)limb->rast);

    vert = gRenderArr.m_vertex;
    oldparam = 0.0f;
    currVert = 0;
    xVec3Copy(&pos, &limb->basis[0].pos);
    for (i = 0; i < 3; i++) {
        baseDerv[i].next = NULL;
        xFuncPiece_Derivative(&baseDerv[i], &limb->baseFunc[i]);
        derv[i].next = NULL;
        xFuncPiece_Derivative(&derv[i], limb->func[i]);
    }

    for (i = 0; i < 6; i++) {
        F32 ang = (M_PI / 3.0f) * i;
        crossSection[i].x = sSectionRadius * isin(ang);
        crossSection[i].y = sSectionRadius * -icos(ang);
        crossSection[i].z = 0.0f;
        xMat3x3RMulVec(&crossSection[i], &limb->basis[0], &crossSection[i]);

        xVec3 norm;
        xVec3Normalize(&norm, &crossSection[i]);
        GetLitNormal(&norm, &r, &g, &b);
        RwIm3DVertexSetPos(&vert[currVert], limb->section[0][i].x + pos.x, limb->section[0][i].y + pos.y,
                           limb->section[0][i].z + pos.z);
        RwIm3DVertexSetRGBA(&vert[currVert], r, g, b, 255);
        RwIm3DVertexSetU(&vert[currVert], sMinU);
        RwIm3DVertexSetV(&vert[currVert], sMinV + sRangeV * i / 5.0f);
        currVert++;
    }

    xVec3Copy(&at, &limb->basis[0].at);
    for (curr += StepLength(curr); curr < maxParam && currVert + 12 <= IRENDER_NUM_VERTEX &&
                                   (currVert + 12) * 2 <= IRENDER_NUM_INDEX;
         curr += StepLength(curr)) {
        frac = curr * inv;
        F32 f2 = xsqr(frac);
        F32 f3 = f2 * frac;
        param = limb->beginParam * (1.0f - frac) + limb->endParam * frac;
        if (param > 5.0f) {
            param -= 5 * (S32)(param / 5.0f);
        }
        if (param < oldparam) {
            xI = limb->func[0];
            yI = limb->func[1];
            zI = limb->func[2];
        }
        oldparam = param;

        xVec3Copy(&lastPos, &pos);
        xVec3Copy(&lastAt, &at);
        mult = 4.0f * limb->amplitude * (frac + (f3 - 2.0f * f2));

        pos.x = xFuncPiece_Eval(&limb->baseFunc[0], curr);
        pos.y = xFuncPiece_Eval(&limb->baseFunc[1], curr);
        pos.z = xFuncPiece_Eval(&limb->baseFunc[2], curr);
        xFuncPiece* oldX = xI;
        xFuncPiece* oldY = yI;
        xFuncPiece* oldZ = zI;
        pos.x += mult * xFuncPiece_Eval(xI, param, &xI);
        pos.y += mult * xFuncPiece_Eval(yI, param, &yI);
        pos.z += mult * xFuncPiece_Eval(zI, param, &zI);
        if (xI != oldX) {
            xFuncPiece_Derivative(&derv[0], xI);
        }
        if (yI != oldY) {
            xFuncPiece_Derivative(&derv[1], yI);
        }
        if (zI != oldZ) {
            xFuncPiece_Derivative(&derv[2], zI);
        }

        at.x = xFuncPiece_Eval(&baseDerv[0], curr);
        at.y = xFuncPiece_Eval(&baseDerv[1], curr);
        at.z = xFuncPiece_Eval(&baseDerv[2], curr);
        at.x += mult * xFuncPiece_Eval(&derv[0], param);
        at.y += mult * xFuncPiece_Eval(&derv[1], param);
        at.z += mult * xFuncPiece_Eval(&derv[2], param);
        xVec3SMulBy(&at, 1.0f / xVec3Length(&at));

        xMat3x3 rotMat;
        Vec2VecMat(&rotMat, &lastAt, &at);
        for (j = 0; j < 6; j++) {
            xMat3x3RMulVec(&crossSection[j], &rotMat, &crossSection[j]);

            xVec3 norm;
            xVec3SMul(&norm, &crossSection[j], invSectionRadius);
            GetLitNormal(&norm, &r, &g, &b);
            RwIm3DVertexSetPos(&vert[currVert], pos.x + crossSection[j].x, pos.y + crossSection[j].y,
                               pos.z + crossSection[j].z);
            RwIm3DVertexSetRGBA(&vert[currVert], r, g, b, 255);
            RwIm3DVertexSetU(&vert[currVert], sMinU + sRangeU * (curr / maxParam));
            RwIm3DVertexSetV(&vert[currVert], sMinV + sRangeV * j / 5.0f);
            currVert++;
        }

        if (sDrawRadius > 0.0f) {
            xDrawLine(&lastPos, &pos);
        }
    }

    if (sDrawRadius > 0.0f) {
        xDrawLine(&pos, &limb->basis[1].pos);
    }

    S32 bestStart = 0;
    F32 bestDot = -1e9f;
    for (i = 0; i < 6; i++) {
        F32 dot = xVec3Dot(&crossSection[0], &limb->section[1][i]);
        if (dot > bestDot) {
            bestDot = dot;
            bestStart = i;
        }
    }

    S32 k = 0;
    i = bestStart;
    do {
        xVec3 norm;
        xVec3Normalize(&norm, &limb->section[1][i]);
        GetLitNormal(&norm, &r, &g, &b);
        RwIm3DVertexSetPos(&vert[currVert], limb->section[1][i].x + limb->basis[1].pos.x,
                           limb->section[1][i].y + limb->basis[1].pos.y, limb->section[1][i].z + limb->basis[1].pos.z);
        RwIm3DVertexSetRGBA(&vert[currVert], r, g, b, 255);
        RwIm3DVertexSetU(&vert[currVert], sMinU + sRangeU);
        RwIm3DVertexSetV(&vert[currVert], sMinV + sRangeV * k / 5.0f);
        currVert++;
        i++;
        k++;
        if (i >= 6) {
            i -= 6;
        }
    } while (i != bestStart);
#if IN_JUL19
    RwIm3DTransform(vert, currVert, NULL, rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
#endif

    S32 numSections = currVert / 6;
    U16* indx = gRenderArr.m_index;
    S32 currIndx = 0;
    for (i = 0; i < 6; i++) {
        S32 p2 = i + 1;
        if (p2 == 6) {
            p2 = 0;
        }
        for (j = 0; j < numSections; j++) {
            indx[currIndx] = i + j * 6;
            currIndx++;
            indx[currIndx] = p2 + j * 6;
            currIndx++;
        }
#if IN_JUL19
        RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRISTRIP, indx, currIndx);
#else
        xIMRenderIndexedLegacy(vert, currVert, NULL, rwPRIMTYPETRISTRIP, indx, currIndx);
#endif
        currIndx = 0;
    }
#if IN_JUL19
    RwIm3DEnd();
#endif

    limb->numVerts = currVert;
    limb->numTris = numSections * 12;
}

void zElastiGirlPlayer::LimbTurnOn(zElasticLimb* limb)
{
    limb->limbAtomic->Flags &= ~ModelInstance_Render;
    limb->flags |= 0x1;
}

void zElastiGirlPlayer::LimbTurnOff(zElasticLimb* limb)
{
    limb->limbAtomic->Flags |= ModelInstance_Render;
    limb->flags &= ~0x3;
}
