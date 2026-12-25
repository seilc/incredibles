#include "xCommon.h"
#include "zMrIncrediblePlayer.h"

#include "iAnim.h"
#include "xCollideSweptSphere.h"
#include "xDebugGraph.h"
#include "xEntBoulder.h"
#include "xModelAsset.h"
#include "xOneLinerManager.h"
#include "xRumbleManager.h"
#include "xSplineAsset.h"
#include "xSurface.h"
#include "zBomb.h"
#include "zCam.h"
#include "zCombatCombo.h"
#include "zCombatSystem.h"
#include "zCombo.h"
#include "zEGenerator.h"
#include "zEntSimpleObj.h"
#include "zGrid.h"
#include "zHangable.h"
#include "zHashes.h"
#include "zHudIncredimeter.h"
#include "zIncrediSlam.h"
#include "zMain.h"
#include "zNPCFriendly.h"
#include "zNPCMeleeShielded.h"
#include "zNPCTypes.h"
#include "zQuaternion.h"
#include "zReticle.h"
#include "zSurface.h"
#include "zThrowableSystem.h"
#include "zZipLine.h"
#if IN_JUL19
#include "zSlideCamera.h"
#include "zSlideTrack.h"
#endif

namespace
{
    F32 ZIPLINE_DETECT_RADIUS = 3.0f;
    F32 ZIPLINE_ANIMATION_MOVE_SPEED = 5.0f;
    F32 ZIPLINE_MOVE_TO_POINT_SPEED = 12.0f;
    F32 ZIPLINE_EXIT_SPEED = 12.0f;
    F32 ZIPLINE_MAX_VEL = 30.0f;
    F32 ZIPLINE_MIN_VEL = 5.0f;
    F32 ZIPLINE_RECOVER_TIME = 1.0f;
    F32 ZIPLINE_SWING_BLEND_TIME = 0.4f;
    F32 ZIPLINE_SWING_TIME = 0.6f;
    F32 ZIPLINE_SWING_CENTER = 0.75f;
#if IN_JUL19
    S32 ZIPLINE_HIT_DAMAGE_DYN = 20;
    S32 ZIPLINE_HIT_DAMAGE_STAT = 20;
    S32 ZIPLINE_HIT_DAMAGE_ENV = 1000;
#else
    S32 ZIPLINE_HIT_DAMAGE_DYN = 10;
    S32 ZIPLINE_HIT_DAMAGE_STAT = 10;
    S32 ZIPLINE_HIT_DAMAGE_ENV = 10;
#endif
    F32 ZIPLINE_DISTANCE_CORRECT = 2.0f;
    F32 ZIPLINE_FORCE_MODIFIER = 0.5f;
    F32 ZIPLINE_GRAVITY = 10.0f;
    F32 ZIPLINE_LEAN_SMOOTH_CONSTANT = 5.0f;
    F32 ZIPLINE_SWITCH_SPEED = 15.0f;
    F32 ZIPLINE_TURN_MAX = 5.0f;
    F32 ZIPLINE_CAMERA_FOLLOW_DISTANCE = 7.0f;
    F32 ZIPLINE_CAMERA_BELOW_PLAYER = 1.5f;
    F32 ZIPLINE_CAMERA_TURN_SPEED_MOVING = 1.0f;
    F32 ZIPLINE_CAMERA_TURN_SPEED_INITIAL = 5.0f;
    F32 ZIPLINE_DEATH_DELAY = 2.0f;

    S32 RIGHTPALMBONE = 43;
    xVec3 RIGHTPALMOFFSET = { -0.05f, 0.0f, 0.0f };
#if !IN_JUL19
    S32 LEFTPALMBONE = 29;
    xVec3 LEFTPALMOFFSET = { 0.05f, 0.0f, 0.0f };
    S32 LEDGE_NPC_BONE = 2;
    xVec3 LEDGE_NPC_OFFSET = { 0.0f, 0.0f, 0.0f };
    F32 LEDGE_NPC_TOSS_AT = -2.5f;
    F32 LEDGE_NPC_TOSS_UP = -10.0f;
    F32 LEDGE_NPC_TOSS_LEFT = -5.0f;
#endif
    xVec3 GRABOFFSET = { 0.065598488f, 0.38253781f, 0.91900069f };

#if !IN_JUL19
    const S32 headBones[] = { 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, -1 };
#endif

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool StillCarried(xEnt* ent)
    {
        switch (ent->baseType) {
        case eBaseTypeNPC:
            return ((zNPC::common*)ent)->carried();
        case eBaseTypeProjBomb:
            return ((z::bomb*)ent)->carried();
        default:
            return true;
        }
    }
#endif
} // namespace

static z::smoke_trail::smoke_config zipline_smoke_settings;
static zNPC::light_dust::config grab_dust_config;
#if !IN_JUL19
static zNPC::light_dust::config ledge_dirt_config;
#endif

void zMrIncrediblePlayer::Init(xEntAsset* asset)
{
    zipline_smoke_settings = z::smoke_trail::default_config;
    zipline_smoke_settings.SMOKE_ALPHA_DELTA = -3.0f;
    zipline_smoke_settings.SMOKE_EMIT_RATE = 50.0f;
    zipline_smoke_settings.SMOKE_ROTATION_DELTA_MAX = 5.0f;
    zipline_smoke_settings.SMOKE_ROTATION_DELTA_MIN = -5.0f;
    zipline_smoke_settings.SMOKE_SIZE_DELTA = 0.5f;
    zipline_smoke_settings.SMOKE_START_SIZE = 0.15f;
    zipline_smoke_settings.SMOKE_VELOCITY.y = 0.0f;
    zipline_smoke_settings.START_ALPHA = 0.4f;
    zipline_smoke_settings.VELOCITY_RANDOM = 3.0f;

    zNPC::light_dust::setup();

    grab_dust_config = zNPC::light_dust::default_config;
    grab_dust_config.b = 105;
    grab_dust_config.g = 105;
    grab_dust_config.glow = 0.4f;
    grab_dust_config.gravity = 7.0f;
    grab_dust_config.max_rot = 2.0f;
    grab_dust_config.max_size = 0.35f;
    grab_dust_config.min_life = 0.6f;
    grab_dust_config.min_rot = -2.0f;
    grab_dust_config.r = 105;
    grab_dust_config.size_delta = 0.4f;
    grab_dust_config.slow = 15.0f;
    grab_dust_config.velocity_min = 6.0f;
    grab_dust_config.velocity_max = 6.0f;
    total_grab_dust_time = 1.0f;

#if !IN_JUL19
    ledge_dirt_config = zNPC::light_dust::default_config;
#if IN_AUG05 || IN_AUG10
    ledge_dirt_config.emit_rate = 100.0f;
    ledge_dirt_config.glow = 1.0f;
#else
    ledge_dirt_config.emit_rate = 150.0f;
    ledge_dirt_config.glow = 0.3f;
#endif
    ledge_dirt_config.gravity = 2.0f;
    ledge_dirt_config.max_life = 0.7f;
    ledge_dirt_config.max_rot = 15.0f;
    ledge_dirt_config.max_size = 0.1f;
    ledge_dirt_config.min_life = 0.5f;
    ledge_dirt_config.min_rot = -15.0f;
    ledge_dirt_config.min_size = 0.1f;
    ledge_dirt_config.size_delta = 0.5f;
    ledge_dirt_config.slow = 0.0f;
    ledge_dirt_config.velocity_min = 0.5f;
    ledge_dirt_config.velocity_max = 0.5f;
#endif

    zCommonPlayer::Init(asset);
#if IN_JUL19
    refract = true;
    reflect = false;
#else
    Init_Ledge();

    left_hand_bone_index = 28;
    npc_to_grab = NULL;

    Set_refract(true);
    Set_reflect(false);
#endif
    InitAtomicRenderOrder();
#if IN_JUL19
    actor.Init();
#endif

    zccombo.init();
    new zIncrediSlam;
    new zIncrediSlam;

    crouch_jump.Init(this, "Crouch");
    swim_jump.Init(this, "Crouch");

    swimWalkEnterSplashType = zSplashFindType("Player Walk Splash");
    swimFallEnterSplashType = zSplashFindType("Player Fall Splash");

    zipLineCam = new (eMemStaticType_0, 0) zZipLineCam;
    zipLineCam->create();
    zipLineCam->add_tweaks("Camera|Zipline|");

#if IN_JUL19
    slideCam = new (eMemStaticType_0, 0) zSlideCam;
    slideCam->create();
    slideCam->add_tweaks("Camera|Slide|");
#endif

    prev_at = frame->mat.at;
    prev_bi_normal.x = prev_bi_normal.z = 0.0f;
    prev_bi_normal.y = 1.0f;
    x_lean = y_lean = 1.0f;
    last_sign = 0.0f;
    swimExitFeedback = 0;

#if IN_JUL19
    swingCam = new (eMemStaticType_0, 0) zCamSwing;
    swingCam->create();
    swingCam->add_tweaks("Camera|Swing|");
    swingCam->create();
    swingCam->yawSpeed = 2.0f;
    swingCam->unlockedLag = 1.0f;
    swingCam->orient.euler.pitch = 0.075f;
    swingCam->coord.cylinder.dist = 5.0f;
    swingCam->coord.cylinder.height = 2.0f;
    swingCam->cfg_common.blend_time = 0.5f;
    swingCam->camSwingFlags = k_ZCAMSWING_UNLOCKED;
    left_hand_bone_index = 28;
#else
    swingCam.create();
    swingCam.yawSpeed = 2.0f;
    swingCam.unlockedLag = 1.0f;
    swingCam.pref[0].dist = 5.0f;
    swingCam.pref[0].height = 3.0f;
    swingCam.pref[0].pitchCorrect = 0.2f;
    swingCam.pref[0].targetHeight = 1.0f;
    swingCam.pref[1].dist = 5.0f;
    swingCam.pref[1].height = 1.25f;
    swingCam.pref[1].pitchCorrect = 0.1f;
    swingCam.pref[1].targetHeight = 0.5f;
    swingCam.pref[2].dist = 5.0f;
    swingCam.pref[2].height = -0.5f;
    swingCam.pref[2].pitchCorrect = 0.0f;
    swingCam.pref[2].targetHeight = 0.0f;
    swingCam.distSpeed = 1.0f;
    swingCam.heightSpeed = 1.0f;
    swingCam.lockFactorSpeed = 3.0f;
    swingCam.unlockFactorSpeed = 1.0f;
    swingCam.cfg_common.blend_time = 0.5f;
    swingCam.camSwingFlags = k_ZCAMSWING_UNLOCKED;
#endif

    xVec3Init(&leftFoot.offset, 0.0f, -0.005f, 0.0f);
    leftFoot.bone = 58;
    xVec3Init(&leftFoot.lockPos, 0.0f, 0.0f, 0.0f);
    xVec3Init(&rightFoot.offset, 0.0f, -0.005f, 0.0f);
    rightFoot.bone = 62;
    xVec3Init(&rightFoot.lockPos, 0.0f, 0.0f, 0.0f);

#if IN_JUL19 || IN_AUG05
    hGroupSwimSplash = xSndMgrGetSoundGroup(xStrHash("SwimEnterSplash"));
    hGroupSwimSplashBig = xSndMgrGetSoundGroup(xStrHash("SwimEnterSplashBig"));
#endif
    hGroupSwimExit = xSndMgrGetSoundGroup(xStrHash("SwimExit"));
    hGroupSwimIdle = xSndMgrGetSoundGroup(xStrHash("SwimIdle"));
    hGroupSwimAround = xSndMgrGetSoundGroup(xStrHash("SwimAround"));
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    hSwimAround = ISNDHANDLE_INVALID;
    hSwimIdle = ISNDHANDLE_INVALID;
#endif
    pickupSmall = xSndMgrGetSoundGroup(xStrHash("PickupSmall"));
    throwSmall = xSndMgrGetSoundGroup(xStrHash("ThrowSmall"));
    pickupMed = xSndMgrGetSoundGroup(xStrHash("PickupMedium"));
    throwMed = xSndMgrGetSoundGroup(xStrHash("ThrowMedium"));
    pickupLarge = xSndMgrGetSoundGroup(xStrHash("PickupLarge"));
    throwLarge = xSndMgrGetSoundGroup(xStrHash("ThrowLarge"));
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    swingGrabRelease = xSndMgrGetSoundGroup(xStrHash("MrI_Swing_Grab_Release_SGRP"));
    swingForward = xSndMgrGetSoundGroup(xStrHash("MrI_Swing_Forward_SGRP"));
    swingBack = xSndMgrGetSoundGroup(xStrHash("MrI_Swing_Back_SGRP"));
#endif

    swimRingsEmitted = 0.0f;
    swimPlumesEmitted1 = 0.0f;
    swimPlumesEmitted2 = 0.0f;
    splashTimerLeft = 0.0f;
    splashBonePosLeftZ0 = 0.0f;
    splashBonePosLeftZ1 = 0.0f;
    splashBonePosLeftZ2 = 0.0f;
    splashTimerRight = 0.0f;
    splashBonePosRightZ0 = 0.0f;
    splashBonePosRightZ1 = 0.0f;
    splashBonePosRightZ2 = 0.0f;
    outOfWaterTimer = 0.0f;
    outOfWaterPlumesEmitted1 = 0.0f;
    outOfWaterPlumesEmitted2 = 0.0f;
    outOfWaterPlumesEmitted3 = 0.0f;
    outOfWaterPlumesEmitted4 = 0.0f;
    outOfWaterPlumesEmitted5 = 0.0f;
    outOfWaterPlumesEmitted6 = 0.0f;

    outOfWaterEmitter.emit_end = 0.2f;
    outOfWaterEmitter.rate = 50.0f;
    outOfWaterEmitter.radius = 0.1f;
    outOfWaterEmitter.vel_min = 3.2f;
    outOfWaterEmitter.vel_delta = 2.0f;
    outOfWaterEmitter.vel_angle = 0.27925268f;
    outOfWaterEmitter.age_rate_min = 0.3333f;
    outOfWaterEmitter.age_rate_delta = 0.6666f;
    outOfWaterEmitter.y_accel = -14.0f;
    outOfWaterEmitter.color.r = 200;
    outOfWaterEmitter.color.g = 255;
    outOfWaterEmitter.color.b = 255;
    outOfWaterEmitter.color.a = 75;
    outOfWaterEmitter.size_min = 0.1f;
    outOfWaterEmitter.size_delta = 0.2f;
    outOfWaterEmitter.size_scale = 1.5f;
    outOfWaterEmitter.age_rate = 0.33333f;

    swimEmitter.emit_end = 0.2f;
    swimEmitter.rate = 500.0f;
    swimEmitter.radius = 0.1f;
    swimEmitter.vel_min = 4.0f;
    swimEmitter.vel_delta = 2.0f;
    swimEmitter.vel_angle = 0.27925268f;
    swimEmitter.age_rate_min = 0.3333f;
    swimEmitter.age_rate_delta = 0.6666f;
    swimEmitter.y_accel = -14.0f;
    swimEmitter.color.r = 200;
    swimEmitter.color.g = 255;
    swimEmitter.color.b = 255;
    swimEmitter.color.a = 75;
    swimEmitter.size_min = 0.1f;
    swimEmitter.size_delta = 0.2f;
    swimEmitter.size_scale = 1.5f;
    swimEmitter.age_rate = 0.33333f;

#if !IN_JUL19
    ledge_dirt_drop_time = 0.1f;
    ledge_dirt_offset = 0.5f;
    ledge_dirt_wait_time = 0.5f;
#endif
}

#if !IN_JUL19
void zMrIncrediblePlayer::Init_Ledge()
{
    xAnimState* state = xAnimTableGetState(model->Anim->Table, "LedgeUp01");
    if (state && state->Data && state->Data->PhysicsData) {
        xAnimPhysicsData* phys = state->Data->PhysicsData;
        xVec3Copy(&ledge.flipUpTrans, &phys->tranTable[phys->tranCount - 1]);
    } else {
        xVec3Copy(&ledge.flipUpTrans, &g_O3);
    }
    ledge.delay = 0.0f;
    ledge.state = LedgeState_None;
    ledge.flags.inLedgeAnim = 0;
}
#endif

void zMrIncrediblePlayer::InitAtomicRenderOrder()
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
    char buffer[256];
    while (param) {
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

void zMrIncrediblePlayer::SceneSetup()
{
    zThrowableSystemUseStrongVel(true);
    if (globals.playerTag == IDTAG('P','L','Y','4')) {
        zCombatEffects::PunchEffect::SetPunchEffectColor(g_RED);
    } else {
        xColor lightBlue = { 0x00, 0x80, 0xFF, 0xFF };
        zCombatEffects::PunchEffect::SetPunchEffectColor(lightBlue);
    }
    zCommonPlayer::SceneSetup();
}

void zMrIncrediblePlayer::Reset()
{
    zCommonPlayer::Reset();
#if IN_JUL19
    xEntSetNostepNormAngle(unk1164);
    globals.player.SlideTrackSliding = 0;
    actor.active = false;
    actor.Reset();
#endif
    surfSlickness = 1;
    surfFriction = 1.0f;
    surfDamping = minVelmag;
    lastSlickness = 1;
    surfSticky = 0;
#if IN_JUL19
    unk1164 = 0.34906584f;
    unk1168 = 0.17453292f;
#endif
    surfSticky = 0;
    swimming = false;
    cameraInSwimMode = false;
    swimExitState = SES_NONE;
    swimLevel = 0.0f;
    delayBeforeWalkingDiveSplash = 0.0f;
    carry.grabbed = NULL;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    carry.animCode = 0;
#endif
    carry.grabTarget = 0;
    carry.throwTarget = NULL;
    carry.currentTarget = NULL;
    carry.dontTarget = false;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    carry.destroyed = false;
#endif
    grabFound = NULL;
    grabUnconscious = false;
    grabFailed = false;
    tossObject = NULL;
    zipLineState = ZIPLINE_NONE;
    zipLine = NULL;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zip.u = 0.0f;
    zip.buddy = NULL;
#endif
    dodgeBlurring = false;
    hangObj = NULL;
    zHangable_AttachPlayer(NULL);
#if !IN_JUL19
    ledge.state = LedgeState_None;
    ledge.delay = 0.0f;
    ledge.flags.inLedgeAnim = 0;
    has_grabbed_ledge = false;
    ledge_dirt_time = 0.0f;
    ledge_dirt_wait = 0.0f;
#endif
}

void zMrIncrediblePlayer::BeginUpdate(F32 dt)
{
    S32 num_bones = model->Anim->BoneCount;
    for (xModelInstance* m = model; m; m = m->Next) {
        for (S32 i = 0; i < num_bones; i++) {
            m->Mat[i + 1].pos.x -= bone_adjust.x;
            m->Mat[i + 1].pos.y -= bone_adjust.y;
            m->Mat[i + 1].pos.z -= bone_adjust.z;
        }
    }

    zCommonPlayer::BeginUpdate(dt);

    if (swimExitFeedback == 1) {
        xVec3AddTo(&frame->mat.pos, &swimExitFeedbackDisp);
        swimExitFeedback = 0;
    }
}

void zMrIncrediblePlayer::EndUpdate(F32 dt)
{
    zCommonPlayer::EndUpdate(dt);
    Update_SwimAdjust(dt);
    HangEndUpdate(dt);
    if (carry.grabbed) {
        Update_GrabObject(dt);
    } else if (tossObject) {
        Update_GrabUnconsciousObject(dt);
    }
}

void zMrIncrediblePlayer::Update(F32 dt)
{
    zCommonPlayer::Update(dt);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    U32 animCode = 0;
    if (carry.grabbed && carry.grabbedModelID) {
        animCode = zThrowableSystemGetAnimCode(carry.grabbedModelID);
    }
    {
#else
    Update_Ledge(dt);

    if (carry.grabbed && carry.grabbedModelID) {
        U32 animCode = carry.animCode;
#endif
        switch (animCode) {
        case HASH_Small:
            pOneLinerSys->Inform(eOL_CARRY_SMALL, true, -1.0f);
            break;
        case HASH_Large:
            pOneLinerSys->Inform(eOL_CARRY_LARGE, true, -1.0f);
            break;
        case HASH_Medium:
            pOneLinerSys->Inform(eOL_CARRY_MEDIUM, true, -1.0f);
            break;
        default:
            pOneLinerSys->Inform(eOL_CARRY_SMALL, false, -1.0f);
            pOneLinerSys->Inform(eOL_CARRY_LARGE, false, -1.0f);
            pOneLinerSys->Inform(eOL_CARRY_MEDIUM, false, -1.0f);
            break;
        }
    }

    if (!turret) {
        zccombo.update(dt);
    } else {
        zccombo.clear();
    }

    stepfx.Update_StepFX(dt, 57, 58, 61, 62, this);
    Update_Particles(dt);
    Update_FX(dt);
    Update_Crouch(dt);
    SurfDamageCheck(dt);
    SurfDamageUpdate(dt);
#if IN_JUL19
    Update_Slide(dt);
#endif
    Update_Swim(dt);
    Update_DrippingWaterEffect(dt);
    Update_PlayerColors();
    Update_Control();

    if (Get_floor_collision() && !hangObj) {
#if IN_JUL19
        if (swingCam->started()) {
            zCamRemove(*swingCam, false);
        }
#else
        if (swingCam.started()) {
            zCamRemove(swingCam, false);
        }
#endif
        if (Get_needStandUpSpeed()) {
            upSpeed = 2 * M_PI;
#if IN_JUL19
            Set_needStandUpSpeed(false);
#else
            Clear_needStandUpSpeed();
#endif
        }
    }

#if IN_JUL19
    if (hangObj && !swingCam->started()) {
        zCamAdd(*swingCam, false);
        swingCam->camSwingFlags &= ~k_ZCAMSWING_UNLOCKED;
    }
#else
    if (hangObj && !swingCam.started()) {
        zCamAdd(swingCam, false);
        swingCam.camSwingFlags &= ~k_ZCAMSWING_UNLOCKED;
    }
#endif
}

void zMrIncrediblePlayer::RenderEffects()
{
}

#if !IN_JUL19
bool zMrIncrediblePlayer::LedgeMove(F32 dt)
{
    if (ledge.state == LedgeState_JumpInterp) {
#if IN_AUG05 || IN_AUG10
        if ((xEntGetAnimFlags(this) & 0xF) != 4 && (xEntGetAnimFlags(this) & 0xF) != 7) {
#else
        U32 animType = xEntGetAnimFlags(this) & 0xF;
        if (animType != 4 && animType != 7) {
#endif
            ledge.state = LedgeState_None;
            return true;
        }
    }

    xEntTurnToFace(this, &ledge.playerToLedge, 10.0f, dt);

    xVec3 dest = ledge.grab_position;
    dest.y -= 2.71f;
    xVec3 diff = ledge.playerToLedge * 0.22f;
    dest -= diff;

    xVec3 working = dest - frame->mat.pos;

    if (ledge.state == LedgeState_JumpInterp) {
        GetJump();
        if (update_motion.y < 0.0f && frame->mat.pos.y <= dest.y + 0.5f) {
            ledge.state = LedgeState_Grab;
        }
    }

    if (ledge.state == LedgeState_JumpInterp) {
        frame->dpos.x = 0.0f;
        frame->dpos.z = 0.0f;
        frame->dvel.x = 0.0f;
        frame->dvel.z = 0.0f;
        frame->vel.x = 0.0f;
        frame->vel.z = 0.0f;
        working.y = 0.0f;
    } else {
        frame->setDpos().assign(0.0f);
        frame->dvel.assign(0.0f);
        frame->vel.assign(0.0f);
    }

    F32 len = xsqrt(working.length2());
    F32 maxSpeed = 10.0f * dt;
    if (len > maxSpeed) {
        working *= maxSpeed / len;
        frame->mat.pos += working;
    } else {
        frame->mat.pos.x = dest.x;
        frame->mat.pos.z = dest.z;
        if (ledge.state != LedgeState_JumpInterp) {
            frame->mat.pos.y = dest.y;
        }
    }

    frame->mode |= k_XENT_SET_POS;

    return len > EPSILON;
}

void zMrIncrediblePlayer::LedgeTestEnemyAboveNone()
{
    if (ledge_grab_entity) {
        ledge_grab_entity = NULL;
        zReticle_ActiveOff();
    }
}

void zMrIncrediblePlayer::LedgeTestEnemyAbove(xEnt* ent)
{
    if (ledge_grab_entity) {
        if (ent == ledge_grab_entity) {
            xVec3 pos = ent->frame->mat.pos;
            pos.y += 1.0f;
            zReticle_MoveActive(&pos);
            return;
        }

        LedgeTestEnemyAboveNone();
    }

    ledge_grab_entity = ent;

    xVec3 pos = ledge_grab_entity->frame->mat.pos;
    pos.y += 1.0f;
    zReticle_NewActive(&pos, 1.0f);
}

void zMrIncrediblePlayer::Update_LedgeTestEnemyAbove(F32 dt)
{
    if (!(xEntGetAnimFlags(this) & 0x400)) {
        LedgeTestEnemyAboveNone();
        return;
    }

    xVec3 start;
    LedgeThrowHandPos(start);
    start.y += 1.0f;

    xVec3 end;
    xVec3AddScaled(end, start, frame->mat.at, 1.0f);

    xSweptSphere sws;
    xSweptSpherePrepare(&sws, &start, &end, 0.5f);
    if (!xSweptSphereToNPC(&sws, globals.sceneCur, this, 0xFF)) {
        LedgeTestEnemyAboveNone();
        return;
    }

    LedgeTestEnemyAbove((xEnt*)sws.optr);
}

class BoundHitsObject
{
    const xSphere* sphere;
    bool* done;

public:
    BoundHitsObject(const xSphere* _sphere, bool* _done) : sphere(_sphere), done(_done) {}

    bool operator()(xEnt& ent) const
    {
        if (ent.baseType != eBaseTypePlayer && (ent.chkby & k_XENT_COLLTYPE_PC)) {
            xCollis collis;
            collis.flags = 0;
            xSphereHitsBound(sphere, &ent.bound, &collis);
            if (collis.flags & k_HIT_IT) {
                *done = true;
                return false;
            }
        }

        return true;
    }
};

bool SphereCollideCheck(const xSphere* sphere)
{
    xCollis collis;
    collis.flags = 0;
    xSphereHitsEnv(sphere, globals.sceneCur->env, &collis);
    if (collis.flags & k_HIT_IT) {
        return true;
    }

    xBound tempBound;
    tempBound.type = k_XBOUNDTYPE_SPHERE;
    xQuickCullForSphere(&tempBound.qcd, sphere);
    tempBound.sph = *sphere;

    bool hitIt = false;
    BoundHitsObject callback(sphere, &hitIt);
    xGridCheckBound(npcs_grid, tempBound, tempBound.qcd, callback);
    if (!hitIt) {
        xGridCheckBound(colls_grid, tempBound, tempBound.qcd, callback);
    }
    if (!hitIt) {
        xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, callback);
    }

    return hitIt;
}

bool zMrIncrediblePlayer::LedgeTestLandingPosition()
{
    F32 radius = 1.2f * collisionMasterRadius;

    xSphere sph;
    xMat3x3RMulVec(&sph.center, &frame->mat, &ledge.flipUpTrans);
    xVec3AddTo(&sph.center, &frame->mat.pos);
    sph.r = radius;
    sph.center.y += 0.25f + radius;

    return !SphereCollideCheck(&sph);
}
#endif

void zMrIncrediblePlayer::HangEndUpdate(F32 dt)
{
    if (hangObj) {
        xVec3 touchPoint, offset;
#if IN_JUL19
        xVec3Init(&offset, 0.075f, 0.0f, 0.0f);

        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, (xMat4x3*)&model->Mat[29], (xMat4x3*)model->Mat);
#else
        xVec3Init(&offset, 0.0f, 0.0f, 0.0f);

        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, (xMat4x3*)&model->Mat[32], (xMat4x3*)model->Mat);
#endif

        xMat3x3RMulVec(&touchPoint, &tmpMat, &offset);
        xVec3AddTo(&touchPoint, &tmpMat.pos);
        xVec3Sub(&touchPoint, &hangObj->handle, &touchPoint);

        xVec3 hangTargPos;
        xVec3Add(&hangTargPos, (xVec3*)&model->Mat->pos, &touchPoint);

        if (hangBlendPercent < 1.0f) {
            xMat4x3* hObjMat = (xMat4x3*)hangObj->object->model->Mat;

            xVec3 delta, initPos;
            xMat3x3RMulVec(&initPos, hObjMat, &hangInitPos);
            xVec3AddTo(&initPos, &hObjMat->pos);

            xVec3Sub(&delta, &hangTargPos, &initPos);
            xVec3SMulBy(&delta, hangBlendPercent);
            xVec3Add((xVec3*)&model->Mat->pos, &initPos, &delta);
        } else {
            xVec3Copy((xVec3*)&model->Mat->pos, &hangTargPos);
        }

        for (xModelInstance* minst = model; minst; minst = minst->Next) {
            xVec3Copy((xVec3*)&minst->Mat->pos, (xVec3*)&model->Mat->pos);
        }

        xVec3Copy((xVec3*)&rootMat.pos, (xVec3*)&model->Mat->pos);
        xVec3AddScaled((xVec3*)&rootMat.pos, (xVec3*)&model->Mat->up, CENTER_OF_MASS_HEIGHT);
        rootMat.pos.y -= CENTER_OF_MASS_HEIGHT;
    }
}

void zMrIncrediblePlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    U32 animFlags = xEntGetAnimFlags(this);
#if IN_JUL19
    bool isHanging = animFlags & 0x400;
#else
    bool isHanging = ledge.state != LedgeState_None;
#endif

    frame->mode = 0;
    frame->mode &= ~k_XENT_DROT_EULER;
    frame->mode &= ~k_XENT_LOCAL_DPOS;

    if (!IsDead() && !isHanging) {
        F32 px = -globals.pad0->analog1.x, pz = -globals.pad0->analog1.y;
        AbsControl(px, pz, dt);
#if IN_JUL19
        if (globals.player.SlideTrackSliding & 0x2) {
            if (SLIDE_CAM) {
                slideCam->prev_tgt_pos = this->frame->mat.pos;
            }

            F32 angle, mag;
            DampenControls(&angle, &mag, px, pz, dt);
            F32 velx = 0.0f, velz = 0.0f;

            if (SLIDE_TRACK && actor.state != 2) {
                slidetrack.Move(this, dt, angle, mag, 0, px, pz, &velx, &velz);
            }
            actor.impulse.x += 0.01f * velx;
            actor.impulse.z += 0.01f * velz;
            slide.Update(this, px, pz, dt, &actor);
        }
#endif
        Move_Crouch(dt);
    }

    Update_ZipLine(dt);

    if (animFlags & 0x100000) {
        xVec3 dpos = frame->getDpos();
        zCommonPlayer::Move(s, dt, frame);
        if (zipLineState != ZIPLINE_GRABBING && zipLineState != ZIPLINE_DEATH) {
            Update_ZipLineCollisions();
        }
        if (zipLineState != ZIPLINE_INIT_DEATH) {
            frame->setDpos() = dpos;
        }
    } else {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (animFlags & 0x400000) {
#else
        if ((animFlags & 0x400000) && currAction) {
#endif
            xVec3 dpos;
            xVec3Sub(&dpos, &currAction->playerMat.pos, &frame->mat.pos);
            if (!(animFlags & 0x800000)) {
                dpos.y = 0.0f;
            }
            frame->setDpos() = dpos;
            frame->mode |= k_XENT_SET_DPOS;
            xMat3x3Copy(&frame->mat, &currAction->playerMat);
        }

        if (hangObj) {
            xVec3 dpos;
            zHangable_PlayerDPos(&dpos);
            frame->setDpos() = dpos;
        }

        zCommonPlayer::Move(s, dt, frame);

#if !IN_JUL19
        bool bLedgeMoving = false;
        if (ledge.state != LedgeState_None) {
            bLedgeMoving = LedgeMove(dt);
        }
        if (bLedgeMoving) {
            pOneLinerSys->Inform(eOL_LEDGE_MOVE, true, -1.0f);
        } else {
            pOneLinerSys->Inform(eOL_LEDGE_MOVE, 0, -1.0f);
        }
#endif
    }
}

bool zMrIncrediblePlayer::DoCriticalCollisionCheck() const
{
    return zCommonPlayer::DoCriticalCollisionCheck() && zipLineState == ZIPLINE_NONE;
}

void zMrIncrediblePlayer::AbsControl(F32 x, F32 z, F32 dt)
{
    xAnimSingle* single = model->Anim->Single;
    xAnimState* state = single->State;

    if (carry.grabTarget) {
        if (state->ID != HASH_CarryPickup01 && state->ID != HASH_CarryThrow01 && state->ID != HASH_CarryThrow02 &&
            state->ID != xStrHash("CarryThrowBegin02") && state->ID != xStrHash("CarryThrowLoop02")) {
            carry.grabTarget = 0;
        } else {
            frame->mode &= ~k_XENT_SET_DPOS;

            F32 diffAngle = carry.targetRot - frame->rot.angle;
            if (diffAngle > M_PI) {
                diffAngle -= 2 * M_PI;
            } else if (diffAngle < -M_PI) {
                diffAngle = 2 * M_PI + diffAngle;
            }

            frame->drot.angle = 4.0f * diffAngle * dt;
            frame->mode |= k_XENT_SET_DROT;
            if (xabs(frame->drot.angle) < 0.006f) {
                if (xabs(diffAngle) > 0.006f) {
                    diffAngle = diffAngle > 0.0f ? 0.006f : -0.006f;
                }
                frame->drot.angle = diffAngle;
            }

            F32 atime = single->Time;
            if (carry.grabLerpLast < carry.grabLerpMax && atime > carry.grabLerpMin &&
                carry.grabLerpMax > carry.grabLerpMin) {
                diffAngle = -((MIN(carry.grabLerpMax, atime) - MAX(carry.grabLerpMin, carry.grabLerpLast)) /
                              (carry.grabLerpMax - carry.grabLerpMin));
                frame->setDpos().x = diffAngle * carry.grabOffset.x;
                frame->setDpos().z = diffAngle * carry.grabOffset.z;
                frame->mode |= k_XENT_SET_DPOS;
                carry.grabLerpLast = atime;
            }
            return;
        }
    }

    if (crouchMove == 10) {
        frame->drot.angle = crouchDRot;
        frame->mode |= k_XENT_SET_DROT;
        crouchMove = 0;
    }

    zCommonPlayer::AbsControl(x, z, dt);

#if IN_JUL19
    if (globals.player.SlideTrackSliding & 0x2) {
        S32 unused = 0;
        slide.Move(this, dt, &actor, unused, false);
    }
#endif
}

void zMrIncrediblePlayer::ParseIni()
{
    zCommonPlayer::ParseIni();

    GetParameter("CrouchRunVelocity", &crouchRunVelocity, 5.0f);
    GetParameter("ZipLine.RECOVER_TIME", &ZIPLINE_RECOVER_TIME, ZIPLINE_RECOVER_TIME);
    GetParameter("ZipLine.SWING_BLEND_TIME", &ZIPLINE_SWING_BLEND_TIME, ZIPLINE_SWING_BLEND_TIME);
    GetParameter("ZipLine.SWING_TIME", &ZIPLINE_SWING_TIME, ZIPLINE_SWING_TIME);
    GetParameter("ZipLine.SWING_CENTER", &ZIPLINE_SWING_CENTER, ZIPLINE_SWING_CENTER);
    GetParameter("ZipLine.HIT_DAMAGE_STAT", &ZIPLINE_HIT_DAMAGE_STAT, ZIPLINE_HIT_DAMAGE_STAT);
    GetParameter("ZipLine.HIT_DAMAGE_DYN", &ZIPLINE_HIT_DAMAGE_DYN, ZIPLINE_HIT_DAMAGE_DYN);
    GetParameter("ZipLine.HIT_DAMAGE_ENV", &ZIPLINE_HIT_DAMAGE_ENV, ZIPLINE_HIT_DAMAGE_ENV);
    GetParameter("ZipLine.MAX_VELOCITY", &ZIPLINE_MAX_VEL, ZIPLINE_MAX_VEL);
    GetParameter("ZipLine.MIN_VELOCITY", &ZIPLINE_MIN_VEL, ZIPLINE_MIN_VEL);
    GetParameter("ZipLine.LEAN_SMOOTH_CONSTANT", &ZIPLINE_LEAN_SMOOTH_CONSTANT, ZIPLINE_LEAN_SMOOTH_CONSTANT);
    GetParameter("ZipLine.FORCE_MODIFIER", &ZIPLINE_FORCE_MODIFIER, ZIPLINE_FORCE_MODIFIER);
    GetParameter("ZipLine.GRAVITY", &ZIPLINE_GRAVITY, ZIPLINE_GRAVITY);
    GetParameter("ZipLine.ANIMATION_MOVE_SPEED", &ZIPLINE_ANIMATION_MOVE_SPEED, ZIPLINE_ANIMATION_MOVE_SPEED);
    GetParameter("ZipLine.MOVE_TO_POINT_SPEED", &ZIPLINE_MOVE_TO_POINT_SPEED, ZIPLINE_MOVE_TO_POINT_SPEED);
    GetParameter("ZipLine.EXIT_SPEED", &ZIPLINE_EXIT_SPEED, ZIPLINE_EXIT_SPEED);
    GetParameter("ZipLine.DISTANCE_CORRECT", &ZIPLINE_DISTANCE_CORRECT, ZIPLINE_DISTANCE_CORRECT);
    GetParameter("ZipLine.TURN_MAX", &ZIPLINE_TURN_MAX, ZIPLINE_TURN_MAX);
    GetParameter("ZipLine.CAMERA_FOLLOW_DISTANCE", &ZIPLINE_CAMERA_FOLLOW_DISTANCE, ZIPLINE_CAMERA_FOLLOW_DISTANCE);
    GetParameter("ZipLine.CAMERA_BELOW_PLAYER", &ZIPLINE_CAMERA_BELOW_PLAYER, ZIPLINE_CAMERA_BELOW_PLAYER);
    GetParameter("ZipLine.CAMERA_TURN_SPEED_INITIAL", &ZIPLINE_CAMERA_TURN_SPEED_INITIAL,
                 ZIPLINE_CAMERA_TURN_SPEED_INITIAL);
    GetParameter("ZipLine.CAMERA_TURN_SPEED_MOVE", &ZIPLINE_CAMERA_TURN_SPEED_MOVING, ZIPLINE_CAMERA_TURN_SPEED_MOVING);

    GetParameter("ZipLine.Offset", &zip.offset, -1.8f);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (globals.sceneCur->sceneID == IDTAG('O','M','0','1')) {
        zip.offset = -2.1f;
    }
#endif

    GetParameter("Carry.GrabLerpMin", &carry.grabLerpMin, 0.0f);
    GetParameter("Carry.GrabLerpMax", &carry.grabLerpMax, 0.2f);
    GetParameter("GroundThrowDamage", &groundThrowDamage, 0);
    GetParameter("LightThrowDamage", &lightThrowDamage, 0);
    GetParameter("FierceThrowDamage", &fierceThrowDamage, 0);
}

void zMrIncrediblePlayer::BoundUpdate(xVec3* pos)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xVec3 animOffset = frame->mat.pos - *(xVec3*)&model->Mat->pos;
    xVec3 rootPos = get_bone_world_position(0);
    animOffset += *(xVec3*)&model->Mat->pos;
#else
    xVec3 animOffset = frame->mat.pos;
    xVec3 rootPos = get_bone_world_position(0);
#endif
    animOffset -= rootPos;

    if (zipLineState == ZIPLINE_NONE) {
        xVec3Copy(&bound.sph.center, &frame->mat.pos);
        bound.sph.r = 0.65f;
        xVec3AddScaled(&bound.sph.center, (xVec3*)&model->Mat->up, bound.sph.r);
    } else {
        bound.sph.r = 0.65f;
        xVec3 boneSum = get_bone_world_position(55) + get_bone_world_position(55);
        bound.sph.center = boneSum * 0.5f + animOffset;
    }

    numExtraSpheres = 0;

    U32 animFlags = xEntGetAnimFlags(this);
    U32 playerMove = animFlags & 0xF;
    if (!(animFlags & 0x100200) && playerMove != 6 && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES) {
        numExtraSpheres++;
        xSphere* sph = &extraSpheres[numExtraSpheres - 1];
        sph->center = get_bone_world_position(5);
        sph->center += animOffset;
        sph->r = 0.58f;
        if (IsSwimming() == true) {
            sph->center.y = bound.sph.center.y;
#if IN_JUL19
        }
#else
        } else if (sph->center.y - sph->r < bound.sph.center.y - bound.sph.r) {
            sph->center.y = sph->r + (bound.sph.center.y - bound.sph.r);
        }
#endif
    }

    bool isJumpStart = false;
    if (strcmp(model->Anim->Single->State->Name, "JumpStart03") == 0) {
        isJumpStart = true;
    }

    if (isJumpStart == true && numExtraSpheres + 2 <= MAX_EXTRA_SPHERES) {
        numExtraSpheres += 2;
        xSphere* sph = &extraSpheres[numExtraSpheres - 2];
        sph->center = get_bone_world_position(27);
        sph->center += animOffset;
        sph->r = 0.4f;
        sph = &extraSpheres[numExtraSpheres - 1];
        sph->center = get_bone_world_position(41);
        sph->center += animOffset;
        sph->r = 0.4f;
    }

#if IN_JUL19
    if (GetGrabbedObject() && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES) {
#else
    if (carry.grabbed && IsStaticCarry(carry.grabbed) && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES) {
#endif
        numExtraSpheres++;
        xSphere* sph = &extraSpheres[numExtraSpheres - 1];
        sph->center = get_bone_world_position(7);
        sph->center += animOffset;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        sph->center.y += 1.5f * 0.6f;
        sph->r = 0.6f;
#else
        sph->center.y += 1.5f * carry.radius;
        sph->r = carry.radius;
#endif
    }

#if IN_JUL19
    if (currAction && (currAction->type == eInteractionTypeTurn || currAction->type == eInteractionTypeLift)) {
#else
    if ((currAction && (currAction->type == eInteractionTypeTurn || currAction->type == eInteractionTypeLift)) ||
        ledge.state != LedgeState_None) {
#endif
        xVec3AddScaled(&bound.sph.center, (xVec3*)&model->Mat->at, -0.4f);
        numExtraSpheres = 0;
    }

    xBoundUpdate(&bound);
    QuickCullMergeExtraSpheres();
    zGridUpdateEnt(this);
}

void zMrIncrediblePlayer::Update_Particles(F32 dt)
{
}

void zMrIncrediblePlayer::Update_FX(F32 dt)
{
    if (globals.player.ShockRadius) {
        globals.player.ShockRadius += 6.0f * dt;
        if (globals.player.ShockRadius > 4.0f) {
            globals.player.ShockRadius = 4.0f;
        }

        for (U32 i = 0; i < sc->num_npcs; i++) {
            sc->gravity = sc->gravity;
            globals.player.ShockRadiusOld = globals.player.ShockRadiusOld;
            floorDist[i] = floorDist[i];
        }

        if (globals.player.ShockRadius == 4.0f) {
            globals.player.ShockRadius = 0.0f;
        } else {
            globals.player.ShockRadiusOld = globals.player.ShockRadius;
        }
    }
}

void zMrIncrediblePlayer::Update_Crouch(F32 dt)
{
    F32 angle = xClampAngle0_2PI(GetStickCameraAngle() - GetFacingAngle());

    bool pressed = false;
    if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A)) {
        pressed = true;
    }

    if (globals.player.ControlOff || !(globals.pad0->on & k_XPAD_R1)) {
        crouchDRot = 0.0f;
        crouchMove = 0;
        zCamGetDefault()->set_strafe(false);
    } else if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_A) && GetStickMagnitude() > 0.5f) {
        zCamGetDefault()->set_strafe(true);
        if (angle <= M_PI / 4 || angle > 7 * M_PI / 4) {
            if (pressed) {
                crouchMove = 1;
            } else {
                crouchMove = 2;
            }
            crouchDRot = angle;
        } else if (angle <= 3 * M_PI / 4) {
            if (pressed) {
                crouchMove = 3;
            } else {
                crouchMove = 4;
            }
            crouchDRot = angle - M_PI / 2;
        } else if (angle <= 5 * M_PI / 4) {
            if (pressed) {
                crouchMove = 5;
            } else {
                crouchMove = 6;
            }
            crouchDRot = angle - M_PI;
        } else {
            if (pressed) {
                crouchMove = 7;
            } else {
                crouchMove = 8;
            }
            crouchDRot = angle - 3 * M_PI / 2;
        }
    } else {
        crouchDRot = 0.0f;
        if (!GetJump() && crouch_jump.Check()) {
            crouchMove = 9;
        } else {
            crouchMove = 0;
        }
    }
}

bool zMrIncrediblePlayer::IsSwimming() const
{
    return swimming == true;
}

bool zMrIncrediblePlayer::AcceptInput(zAttackTableInput input)
{
    U32 animFlags = model->Anim->Single->State->UserFlags;

    switch (input) {
    case zATI_TAP1:
    case zATI_TAP2: {
        U32 playerMove = animFlags & 0xF;
        if (playerMove != 4 && playerMove != 7 && playerMove != 6 && !globals.player.ControlOff &&
            (globals.pad0->on & k_XPAD_R1)) {
            return false;
        }
        break;
    }
    }

    return true;
}

#if !IN_JUL19 && !IN_AUG05
void zMrIncrediblePlayer::RunAttackFinish(zAttackTableEntry* entry)
{
    zCommonPlayer::RunAttackFinish(entry);
    ledge.state = LedgeState_None;
#if !IN_AUG10
    StopDodgeBlur();
#endif
}
#endif

void zMrIncrediblePlayer::Update_PlayerColors()
{
    for (xModelInstance* minst = model; minst; minst = minst->Next) {
        minst->Flags &= (U16)~ModelInstance_ExternalColor;
    }
}

void zMrIncrediblePlayer::Update_SwimAdjust(F32 dt)
{
    static F32 desired_down = 0.0f;
    F32 last_desired_down = desired_down;
    desired_down = 0.0f;

    if (IsSwimming()) {
        if ((swimExitState == SES_REACHING && strcmp(model->Anim->Single->State->Name, "SwimReach01")) ||
            (swimExitState == SES_PULLING && strcmp(model->Anim->Single->State->Name, "SwimPullUp01"))) {
            swimExitState = SES_PULL_DONE;
        }
    }

    F32 this_frame_adjust_down = 0.0f;
    xVec3 next_frame_displacement;
    bool have_next_frame_disp = false;

    if (IsSwimming() && swimExitState != SES_NONE) {
        if (swimExitState == SES_WANT_REACH) {
            this_frame_adjust_down = swimExitStartAdjust;
        } else if (swimExitState == SES_REACHING || swimExitState == SES_PULLING) {
            xVec3 bone_pos;
            xMat4x3Toworld(&bone_pos, (xMat4x3*)model->Mat, (xVec3*)&model->Mat[43].pos);

            xVec3 hand_pos = bone_pos;
            hand_pos.y -= swimExitLastAdjust;

            xVec3 drawn_hand;
            xVec3Sub(&drawn_hand, &swimExitGrabPos, &hand_pos);

            if (swimExitState == SES_REACHING) {
                F32 time_remain = model->Anim->Single->State->Data->Duration - swimExitTime;
                if (time_remain < 0.001f) {
                    time_remain = 0.001f;
                }
                xVec3SMulBy(&drawn_hand, dt >= time_remain ? 1.0f : dt / time_remain);
            }

            have_next_frame_disp = true;
            xVec3Init(&next_frame_displacement, drawn_hand.x, 0.0f, drawn_hand.z);

            if (drawn_hand.y > 0.0f) {
                if (swimExitLastAdjust > 0.0f) {
                    if (swimExitLastAdjust > drawn_hand.y) {
                        this_frame_adjust_down = swimExitLastAdjust - drawn_hand.y;
                    } else {
                        next_frame_displacement.y = drawn_hand.y - swimExitLastAdjust;
                        this_frame_adjust_down = 0.0f;
                    }
                } else {
                    next_frame_displacement.y = drawn_hand.y;
                }
            } else {
                this_frame_adjust_down = swimExitLastAdjust - drawn_hand.y;
            }

            swimExitTime += dt;
        } else if (swimExitState == SES_PULL_DONE) {
            swimming = false;
            swimExitState = SES_NONE;
        }
    } else {
        this_frame_adjust_down = swimLevel;
        if (this_frame_adjust_down > 1.4f) {
            this_frame_adjust_down = 1.4f;
        }
    }

    static bool no_down = false;
    if (no_down == true) {
        this_frame_adjust_down = 0.0f;
    }

    if (have_next_frame_disp == true) {
        swimExitFeedback = 1;
        swimExitFeedbackDisp = next_frame_displacement;
    } else {
        xVec3Init(&next_frame_displacement, 0.0f, 0.0f, 0.0f);
    }

    swimExitLastAdjust = this_frame_adjust_down;
    bone_adjust = next_frame_displacement;
    bone_adjust.y -= this_frame_adjust_down;

    S32 num_bones = model->Anim->BoneCount;
    for (xModelInstance* m = model; m; m = m->Next) {
        for (S32 i = 0; i < num_bones; i++) {
            m->Mat[i + 1].pos.x += bone_adjust.x;
            m->Mat[i + 1].pos.y += bone_adjust.y;
            m->Mat[i + 1].pos.z += bone_adjust.z;
        }
    }
}

bool zMrIncrediblePlayer::AllowInteraction(zInteraction* interaction)
{
#if !IN_JUL19 && !IN_AUG05
    if (currAction) {
        return false;
    }
    if (currentHitType != eHitType_None) {
        return false;
    }
#endif
    if (carry.grabbed) {
        return false;
    }
    if (IsSwimming()) {
        return false;
    }
    if (GetCombat()->runningAttack) {
        return false;
    }
#if IN_JUL19
    return hangObj == NULL;
#else
    if (hangObj) {
        return false;
    }

    U32 id = model->Anim->Single->State->ID;
    if (id == xStrHash("CrouchDodgeFront01") || id == xStrHash("CrouchDodgeBack01") ||
        id == xStrHash("CrouchDodgeLeft01") || id == xStrHash("CrouchDodgeRight01")) {
        return false;
    }

#if !IN_AUG05 && !IN_AUG10
    crouchMove = 0;
#endif
    return true;
#endif
}

#if !IN_JUL19
bool zMrIncrediblePlayer::SuperSlamming() const
{
    static const U32 slam_state_id[8] = {
        HASH_AttackSlamFall02, HASH_AttackSlamFall03, HASH_AttackSlamFall04, HASH_AttackSlamFall05,
        HASH_AttackSlamLand02, HASH_AttackSlamLand03, HASH_AttackSlamLand04, HASH_AttackSlamLand05,
    };

    U32 state_id = model->Anim->Single->State->ID;
    const U32* id = slam_state_id;
    const U32* end_id = slam_state_id + 8;
    for (; id != end_id; id++) {
        if (state_id == *id) {
            return true;
        }
    }

    return false;
}
#endif

bool zMrIncrediblePlayer::CollisionResponse(const xVec3&, const SphereCollisionResults& scene_collide, xVec3& response_dpos)
{
    if (hangObj) {
        F32 velIntoCollision = xVec3Dot(&hangObj->vel, &scene_collide.normal);
        if (velIntoCollision < 0.0f) {
            velIntoCollision *= -1.15f;
            xVec3AddScaled(&hangObj->vel, &scene_collide.normal, velIntoCollision);
        }
    }

    if (zipLine && scene_collide.optr && xBaseIsEntity((xBase*)scene_collide.optr)) {
        zCombatDamageInfo info;
        info.damage = 1;
        xVec3Copy(&info.direction, &frame->mat.at);
        info.from = this;
        xVec3Copy(&info.hitLocation, &scene_collide.contact);
        xVec3Copy(&info.knockback, &xVec3::m_Null);
        info.source = zHS_GENERAL;
        info.target = zHT_GENERAL;
        zCombatDamage((xEnt*)scene_collide.optr, info);
    }

    if (scene_collide.optr) {
        xBase* base = (xBase*)scene_collide.optr;
#if !IN_JUL19 && !IN_AUG05
        if (base->baseType == eBaseTypeNPC && currAction) {
            Damage(zCombatDamageInfo(NULL, 1, zHS_GENERAL, zHT_GENERAL, scene_collide.normal, xVec3::m_Null,
                                     xVec3::m_Null));
        }
#endif

        zNPC::common* npc = (zNPC::common*)scene_collide.optr;
        if (base->baseType == eBaseTypeNPC && npc->navigation_behavior && npc->navigation_behavior->on_mesh()) {
            xVec3 normal_part_response_dpos = scene_collide.normal * response_dpos.dot(scene_collide.normal);
            xVec3 npc_dpos = normal_part_response_dpos * 0.5f;
            npc->frame->dpos = npc_dpos;
            npc->navigation_behavior->collide(SECS_PER_VBLANK);
            npc_dpos = npc->frame->dpos;
            npc->navigation_behavior->apply_dpos(0.0f);
            npc->model->Mat->pos = npc->frame->mat.pos.m_RwV3d;
            npc->bupdate(npc, &npc->frame->mat.pos);
            response_dpos = response_dpos - normal_part_response_dpos + npc_dpos;
            return true;
        }

        if (base->baseType == eBaseTypeNPCShield) {
            ((zNPC::shield*)base)->player_collide();
        }
    }

    xVec3AddScaled(response_dpos, scene_collide.normal, -response_dpos.dot(scene_collide.normal));

    bool clear_vertical_response = false;
    if (IsSwimming() && scene_collide.normal.y > 0.0f && scene_collide.normal.y < 0.7f) {
        clear_vertical_response = true;
    }
    if (clear_vertical_response == true) {
        response_dpos.y = 0.0f;
    }

    return true;
}

void zMrIncrediblePlayer::Update_Swim(F32 dt)
{
    if (swimExitState == SES_REACHING) {
        Start_DrippingWaterEffect(dt);
    }

    if (IsSwimming()) {
        flags |= k_XENT_NO_SHADOW;

        if (hSwimAround == XSNDMGR_INVALID_SND_HANDLE) {
            hSwimAround = xSndMgrPlay(hGroupSwimAround, xSnd_FOLLOW, NULL, NULL, this);
        }
        if (hSwimIdle == XSNDMGR_INVALID_SND_HANDLE) {
            hSwimIdle = xSndMgrPlay(hGroupSwimIdle, xSnd_FOLLOW, NULL, NULL, this);
        }
        if (xEntGetAnimFlags(this) & 0x2000000) {
#if IN_JUL19
            xSndMgrSetVolume(hSwimIdle, 1.0f);
            xSndMgrSetVolume(hSwimAround, 0.0f);
#else
            xSndMgrSetVolume(hSwimIdle, 1.0f, false);
            xSndMgrSetVolume(hSwimAround, 0.0f, false);
#endif
        } else {
#if IN_JUL19
            xSndMgrSetVolume(hSwimIdle, 0.0f);
            xSndMgrSetVolume(hSwimAround, 1.0f);
#else
            xSndMgrSetVolume(hSwimIdle, 0.0f, false);
            xSndMgrSetVolume(hSwimAround, 1.0f, false);
#endif
        }

        if (swimExitState != SES_PULLING && swimExitState != SES_PULL_DONE) {
            xMat4x3* mat = xEntGetFrame(this);
            xModelInstance* playerModel = ZPLAYER->model;
            xVec3 splash_loc;
            F32 forward = 0.0f;
            splash_loc.x = -0.1f + (mat->pos.x + mat->at.x * forward);
#if IN_JUL19
            splash_loc.y = 0.15f + (mat->pos.y + mat->at.y * forward);
#else
            splash_loc.y = 0.18f + (mat->pos.y + mat->at.y * forward);
#endif
            splash_loc.z = -0.12f + (mat->pos.z + mat->at.z * forward);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            xVec3 velocity = frame->mat.pos - frame->oldmat.pos;
            F32 speed = xsqrt(xsqr(velocity.x) + xsqr(velocity.y) + xsqr(velocity.z));
            zEmitSwimRings(swimRingsEmitted, splash_loc, speed, dt);
#else
            xVec3 velocity;
            xVec3Sub(&velocity, &frame->mat.pos, &frame->oldmat.pos);
            F32 speed = xsqrt(xsqr(velocity.x) + xsqr(velocity.y) + xsqr(velocity.z));
            zEmitSwimRings(swimRingsEmitted, splash_loc, velocity, speed, dt);
#endif

            if (speed > 0.014f) {
                splashBonePosLeftZ2 = splashBonePosLeftZ1;
                splashBonePosLeftZ1 = splashBonePosLeftZ0;
                splashBonePosLeftZ0 = playerModel->Mat[30].pos.z;
                if (splashTimerLeft > 0.0f) {
                    xMat4x3 matBone;
                    xModelGetBoneMat(matBone, *playerModel, 30);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                    xVec3 pos = matBone.pos + bone_adjust;
#else
                    xVec3 pos;
                    xVec3Add(&pos, &matBone.pos, &bone_adjust);
#endif
                    zEmitSwimSplashes(swimEmitter, swimPlumesEmitted1, pos, 1.0f, dt);
                    splashTimerLeft -= dt;
                } else if (splashBonePosLeftZ0 < splashBonePosLeftZ1 && splashBonePosLeftZ1 > splashBonePosLeftZ2) {
                    splashTimerLeft = 3.0f * speed + 0.08f;
                }

                splashBonePosRightZ2 = splashBonePosRightZ1;
                splashBonePosRightZ1 = splashBonePosRightZ0;
                splashBonePosRightZ0 = playerModel->Mat[43].pos.z;
                if (splashTimerRight > 0.0f) {
                    xMat4x3 matBone;
                    xModelGetBoneMat(matBone, *playerModel, 43);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                    xVec3 pos = matBone.pos + bone_adjust;
#else
                    xVec3 pos;
                    xVec3Add(&pos, &matBone.pos, &bone_adjust);
#endif
                    zEmitSwimSplashes(swimEmitter, swimPlumesEmitted2, pos, 1.0f, dt);
                    splashTimerRight -= dt;
                } else if (splashBonePosRightZ0 < splashBonePosRightZ1 && splashBonePosRightZ1 > splashBonePosRightZ2) {
                    splashTimerRight = 3.0f * speed + 0.08f;
                }
            }
        }

        if (hSwimAround == XSNDMGR_INVALID_SND_HANDLE) {
            hSwimAround = xSndMgrPlay(hGroupSwimAround, xSnd_FOLLOW, NULL, NULL, this);
        }
        if (hSwimIdle == XSNDMGR_INVALID_SND_HANDLE) {
            hSwimIdle = xSndMgrPlay(hGroupSwimIdle, xSnd_FOLLOW, NULL, NULL, this);
        }
        if (xEntGetAnimFlags(this) & 0x2000000) {
#if IN_JUL19
            xSndMgrSetVolume(hSwimIdle, 1.0f);
            xSndMgrSetVolume(hSwimAround, 0.0f);
#else
            xSndMgrSetVolume(hSwimIdle, 1.0f, false);
            xSndMgrSetVolume(hSwimAround, 0.0f, false);
#endif
        } else {
#if IN_JUL19
            xSndMgrSetVolume(hSwimIdle, 0.0f);
            xSndMgrSetVolume(hSwimAround, 1.0f);
#else
            xSndMgrSetVolume(hSwimIdle, 0.0f, false);
            xSndMgrSetVolume(hSwimAround, 1.0f, false);
#endif
        }
    } else {
        if (hSwimIdle != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(hSwimIdle);
        }
        if (hSwimAround != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(hSwimAround);
        }
        flags &= (U8)~k_XENT_NO_SHADOW;
    }

    if (cameraInSwimMode != swimming) {
        cameraInSwimMode = swimming;
        zCamGetDefault();
        F32 pitch = swimming ? DEG2RAD(-15.0f) : 0.0f;
        zCamGetDefault()->set_pitch_offset(pitch, 5.0f);
    }

    if (swimming == true && swimExitState != SES_NONE) {
        return;
    }

    bool over_water = IsCollisionSwimmable();
    if (!over_water && swimLevel > 5.0f * dt && Get_floor_collision() == 1 && floor_normal.y < 0.7f) {
        over_water = true;
    }

    if (!over_water) {
        swimming = false;
        swimLevel = 0.0f;
    } else {
        xRay3 groundray;
        groundray.origin = frame->mat.pos;
        groundray.dir.assign(0.0f, -1.0f, 0.0f);
        groundray.min_t = 0.0f;
        groundray.max_t = 10.0f;
        groundray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis groundcoll;
        groundcoll.flags = 0;
        groundcoll.dist = 10.0f;
        groundcoll.optr = NULL;
        groundcoll.mptr = NULL;

        xRayHitsSceneFlags(sc, &groundray, &groundcoll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_ENV);
        swimLevel = groundcoll.dist;
        if (swimming == true) {
            swimming = swimLevel > 1.2f;
        } else {
            swimming = swimLevel > 1.4f;
        }
    }

    F32 desiredAdjust = swimLevel;
    if (desiredAdjust > 1.4f) {
        desiredAdjust = 1.4f;
    }

    if (swimming == true && swimExitState == SES_NONE && swim_jump.Check() == true &&
        CheckSwimJumpEnv(swimExitGrabPos) == true) {
        swimExitState = SES_WANT_REACH;
        swimExitStartAdjust = desiredAdjust;
        swimExitLastAdjust = desiredAdjust;
    }

    if (delayBeforeWalkingDiveSplash > 0.0f) {
        delayBeforeWalkingDiveSplash -= dt;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (delayBeforeWalkingDiveSplash <= 0.0f) {
#else
        if (IsSwimming() && delayBeforeWalkingDiveSplash <= 0.0f) {
#endif
            xMat4x3* mat = xEntGetFrame(this);
            xVec3 splash_loc;
            splash_loc.x = mat->pos.x + mat->at.x;
#if IN_JUL19
            splash_loc.y = 0.075f + (mat->pos.y + mat->at.y);
#else
            splash_loc.y = mat->pos.y + mat->at.y;
#endif
            splash_loc.z = mat->pos.z + mat->at.z;
            zSplashEmit(swimWalkEnterSplashType, splash_loc);
        }
    }
}

void zMrIncrediblePlayer::Start_DrippingWaterEffect(F32)
{
    outOfWaterTimer = 5.0f;
    outOfWaterStartTime = 5.0f;
}

void zMrIncrediblePlayer::Update_DrippingWaterEffect(F32 dt)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    if (outOfWaterTimer > 0.0f) {
        xModelInstance* playerModel = ZPLAYER->model;
        model->Flags |= ModelInstance_ExternalColor;
        F32 color = 0.3f + 0.7f * (1.0f - outOfWaterTimer / outOfWaterStartTime);
#else
    xModelInstance* playerModel = ZPLAYER->model;
    GetLorezModel();

    if (IsSwimming()) {
        model->Flags |= ModelInstance_ExternalColor;
        model->GreenMultiplier = 0.3f;
        model->BlueMultiplier = 0.3f;
        model->RedMultiplier = 0.3f;
    } else {
        model->Flags |= ModelInstance_ExternalColor;
        model->GreenMultiplier = 1.0f;
        model->BlueMultiplier = 1.0f;
        model->RedMultiplier = 1.0f;
    }

    if (outOfWaterTimer > 0.0f) {
        model->Flags |= ModelInstance_ExternalColor;
        F32 color = IsSwimming() ? 0.3f : 0.3f + 0.7f * (1.0f - outOfWaterTimer / outOfWaterStartTime);
#endif
        model->GreenMultiplier = color;
        model->BlueMultiplier = color;
        model->RedMultiplier = color;

        if (outOfWaterTimer >= 2.0f) {
            F32 rateAdjust = 0.65f * ((outOfWaterTimer - 2.0f) / (outOfWaterStartTime - 2.0f));
            xMat4x3 matBone;
            xVec3 pos;

            outOfWaterEmitter.vel_min = 2.0f;
            outOfWaterEmitter.rate = 50.0f * rateAdjust;
            xModelGetBoneMat(matBone, *playerModel, 4);
            pos = matBone.pos + bone_adjust;
            zEmitSwimDrips(outOfWaterEmitter, outOfWaterPlumesEmitted1, pos, 1.0f, dt);

            outOfWaterEmitter.vel_min = 2.0f;
            outOfWaterEmitter.rate = 25.0f * rateAdjust;
            xModelGetBoneMat(matBone, *playerModel, 28);
            pos = matBone.pos + bone_adjust;
            zEmitSwimDrips(outOfWaterEmitter, outOfWaterPlumesEmitted2, pos, 1.0f, dt);

            xModelGetBoneMat(matBone, *playerModel, 42);
            pos = matBone.pos + bone_adjust;
            zEmitSwimDrips(outOfWaterEmitter, outOfWaterPlumesEmitted3, pos, 1.0f, dt);

            xModelGetBoneMat(matBone, *playerModel, 54);
            pos = matBone.pos + bone_adjust;
            zEmitSwimDrips(outOfWaterEmitter, outOfWaterPlumesEmitted4, pos, 1.0f, dt);

            outOfWaterEmitter.rate = 12.0f * rateAdjust;
            xModelGetBoneMat(matBone, *playerModel, 27);
            pos = matBone.pos + bone_adjust;
            zEmitSwimDrips(outOfWaterEmitter, outOfWaterPlumesEmitted5, pos, 1.0f, dt);

            xModelGetBoneMat(matBone, *playerModel, 41);
            pos = matBone.pos + bone_adjust;
            zEmitSwimDrips(outOfWaterEmitter, outOfWaterPlumesEmitted6, pos, 1.0f, dt);

            outOfWaterTimer -= dt;
        }
    } else {
        model->Flags &= (U16)~ModelInstance_ExternalColor;
    }
}

bool zMrIncrediblePlayer::FindPotentialLedgeOutDist(F32& dist, const xVec3& start, const xVec3& dir, F32 radius)
{
    xVec3 end;
    xVec3AddScaled(end, start, dir, 3.0f * radius);

    xSweptSphere sws;
    xSweptSpherePrepare(&sws, &start, &end, radius);

    U32 collisionFlags = 0;
    if (!FindShortestCollision(sws, collisionFlags, 0)) {
        return false;
    }

    dist = sws.curdist;
    return true;
}

bool zMrIncrediblePlayer::FindLowestColumnPoint(xVec3& point, F32& normal_y, const xVec3& pos, F32 radius)
{
    xVec3 start = { pos.x, pos.y + 8.0f * radius, pos.z };
    xVec3 end = { pos.x, pos.y + radius, pos.z };

    xSweptSphere sws;
    xSweptSpherePrepare(&sws, &start, &end, radius);

    U32 collisionFlags;
    if (!FindShortestCollision(sws, collisionFlags, 0) || sws.dist - sws.curdist < 0.01f) {
        point = pos;
        return false;
    }

    xSweptSphereGetResults(&sws);
    point = sws.worldContact;
    normal_y = sws.worldNormal.y;
    return true;
}

F32 zMrIncrediblePlayer::InitialDepenetrationVelocity()
{
    if (IsSwimming() == true && swimExitState == SES_NONE) {
        return 10.0f;
    }
    if (xEntGetAnimFlags(this) & 0x4000000) {
        return 20.0f;
    }
    return zPlayer::InitialDepenetrationVelocity();
}

bool zMrIncrediblePlayer::CheckSwimJumpEnv(xVec3& water_exit_grab_point)
{
    F32 height0, height1, height2;
    xVec3* cur_pos = (xVec3*)&model->Mat->pos;
    xVec3* facing = &frame->mat.at;
    F32 sphere_radius = collisionMasterRadius;

    F32 dist;
    if (!FindPotentialLedgeOutDist(dist, *cur_pos, *facing, sphere_radius)) {
        return false;
    }

    xVec3 column_bottom;
    column_bottom = *cur_pos;
    xVec3 obstruction_point;
    F32 normal_y;
    if (FindLowestColumnPoint(obstruction_point, normal_y, column_bottom, sphere_radius) == true) {
        return false;
    }

    U32 first_blocked_column;
    for (first_blocked_column = 1; first_blocked_column < 3; first_blocked_column++) {
        xVec3AddScaled(column_bottom, *cur_pos, *facing, sphere_radius * first_blocked_column);
        if (FindLowestColumnPoint(obstruction_point, normal_y, column_bottom, sphere_radius)) {
            break;
        }
    }
    if (first_blocked_column >= 3) {
        return false;
    }

    xVec3 offset;
    xVec3Sub(offset, obstruction_point, *cur_pos);
    F32 dist0 = offset.dot(*facing);
    height0 = offset.y;

    xVec3AddScaled(column_bottom, *cur_pos, *facing, sphere_radius * (first_blocked_column + 1));
    xVec3 obstruction_point2;
    if (!FindLowestColumnPoint(obstruction_point2, normal_y, column_bottom, sphere_radius)) {
        return false;
    }
    xVec3Sub(offset, obstruction_point2, *cur_pos);
    F32 dist1 = offset.dot(*facing);
    height1 = offset.y;

    xVec3AddScaled(column_bottom, *cur_pos, *facing, sphere_radius * (first_blocked_column + 2));
    xVec3 obstruction_point3;
    if (!FindLowestColumnPoint(obstruction_point3, normal_y, column_bottom, sphere_radius)) {
        return false;
    }
    xVec3Sub(offset, obstruction_point3, *cur_pos);
    F32 dist2 = offset.dot(*facing);
    height2 = offset.y;

    if (normal_y < 0.9f) {
        return false;
    }

    if (0.05f + dist0 > dist1) {
        if (0.05f + dist1 > dist2) {
            return false;
        }
        if (xabs((height2 - height1) / (dist2 - dist1)) > 0.36f) {
            return false;
        }
        water_exit_grab_point = obstruction_point2;
#if IN_JUL19
        return true;
#endif
    } else if (0.05f + dist1 > dist2) {
        if (xabs((height1 - height0) / (dist1 - dist0)) > 0.36f) {
            return false;
        }
        water_exit_grab_point = obstruction_point;
#if IN_JUL19
        return true;
#endif
    } else {
        F32 obs_point_slope = xabs((height1 - height0) / (dist1 - dist0));
        if (obs_point_slope > 7.0f) {
            if (xabs((height2 - height1) / (dist2 - dist1)) > 0.36f) {
                return false;
            }
            water_exit_grab_point = obstruction_point2;
#if IN_JUL19
            return true;
#endif
        } else {
            if (obs_point_slope > 0.36f) {
                return false;
            }
            if (xabs((height2 - height0) / (dist2 - dist0)) > 0.36f) {
                return false;
            }
            water_exit_grab_point = obstruction_point;
#if IN_JUL19
            return true;
#endif
        }
    }

#if !IN_JUL19
    return !(water_exit_grab_point.y - cur_pos->y > 1.1f);
#endif
}

#if !IN_JUL19
void zMrIncrediblePlayer::BreakGrab()
{
    carry.grabbed = NULL;
    zReticle_ActiveOff();
}
#endif

void zMrIncrediblePlayer::RemoveCarriedObject()
{
    if (carry.grabbed) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        carry.staticCarry = IsStaticCarry(carry.grabbed);
#endif
        if (carry.grabbed->baseType != eBaseTypeNPC) {
            xBaseEnable(carry.grabbed);
        }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        carry.grabbed->chkby |= k_XENT_COLLTYPE_PC;
        carry.grabbed->penby |= k_XENT_COLLTYPE_PC;
        carry.grabbed = NULL;
#endif
    }
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    carry.grabbed = NULL;
#endif
    zReticle_ActiveOff();
}

#if !IN_JUL19
xVec3 zMrIncrediblePlayer::get_target()
{
    xVec3 centerPos = zCommonPlayer::get_target();
    if (carry.grabbed)
        centerPos.y -= 0.5f;
#if !IN_AUG05 && !IN_AUG10
    else if (IsSwimming())
        centerPos.y -= 0.5f;
#endif
    return centerPos;
}

S32* zMrIncrediblePlayer::GetHeadBones()
{
    return (S32*)headBones;
}
#endif

void zMrIncrediblePlayer::Update_GrabObject(F32 dt)
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (!StillCarried(carry.grabbed)) {
        RemoveCarriedObject();
        return;
    }
#endif

    grab_dust_time -= dt;
    if (grab_dust_time > 0.0f && grab_dust_time < 0.3f) {
        zNPC::light_dust::emit(xEntGetFrame(carry.grabbed)->pos, g_Y3, grab_emit_remaining, g_O3, dt,
                               &grab_dust_config);
    }

    char tmpStateName[256];
    xAnimSingle* playerAnim = model->Anim->Single;
    bool finishedAnimation = false;

    carry.grabbed->penby &= (U8)~k_XENT_COLLTYPE_PC;
    carry.grabbed->chkby &= (U8)~k_XENT_COLLTYPE_PC;

    strcpy(tmpStateName, playerAnim->State->Name);
    strcat(tmpStateName, "X");
    zNPC::common* npc;
    xAnimState* itemAnim = xAnimTableGetState(model->Anim->Table, tmpStateName);

    if (!IsStaticCarry(carry.grabbed)) {
        npc = (zNPC::common*)carry.grabbed;
        if (!npc->model) {
            RemoveCarriedObject();
            return;
        }

        xAnimSingle* pcSingle = model->Anim->Single;
        xAnimSingle* npcSingle = npc->model->Anim->Single;
        if (strcmp(pcSingle->State->Name, npcSingle->State->Name + 5) == 0) {
            npcSingle->Time = pcSingle->Time;
            npcSingle->CurrentSpeed = pcSingle->CurrentSpeed;
        }

        F32 currLerp = pcSingle->Time / carry.grabLerpMax;
        S32 rightState = strcmp(npcSingle->State->Name, "CA_T_CarryPickup01") == 0;
        if (!rightState && !carry.lerpedIn) {
            currLerp = 0.0f;
        }

        if ((rightState || !carry.lerpedIn) && currLerp < 1.0f) {
            F32 currRot = carry.startRot + currLerp * (carry.targetRot - carry.startRot);
            xMat3x3Rot((xMat3x3*)npc->model->Mat, &g_Y3, M_PI + currRot);
            xVec3SMul((xVec3*)&npc->model->Mat->pos, &carry.spin.pos, 1.0f - currLerp);
            xVec3AddScaled((xVec3*)&npc->model->Mat->pos, (xVec3*)&model->Mat->pos, currLerp);
        } else {
            carry.lerpedIn = 1;
            xVec3Inv((xVec3*)&npc->model->Mat->right, (xVec3*)&model->Mat->right);
            xVec3Copy((xVec3*)&npc->model->Mat->up, (xVec3*)&model->Mat->up);
            xVec3Inv((xVec3*)&npc->model->Mat->at, (xVec3*)&model->Mat->at);
            xVec3Copy((xVec3*)&npc->model->Mat->pos, (xVec3*)&model->Mat->pos);
        }

        if (npc->frame) {
            xMat4x3Copy(&npc->frame->mat, (xMat4x3*)npc->model->Mat);
        }
    } else {
        if (carry.grabbed->baseType == eBaseTypeBoulder) {
            xEntBoulder* boul = (xEntBoulder*)carry.grabbed;
            xVec3Init(&boul->vel, 0.0f, 0.0f, 0.0f);
            boul->angVel = 0.0f;
        }

        if (itemAnim) {
            if (itemAnim->BeforeEnter) {
                itemAnim->BeforeEnter(model->Anim, itemAnim, this);
            }

            xVec3 tmptran;
            xQuat tmpquat;
            F32 time = 0.03336667f + model->Anim->Single->Time;
            xAnimFileEval(itemAnim->Data, time, model->Anim->Single->BilinearLerp, 1, &tmptran, &tmpquat);

            xAnimSingle* single = model->Anim->Single;
            if (single->Blend && single->Blend->State) {
                strcpy(tmpStateName, single->Blend->State->Name);
                strcat(tmpStateName, "X");
                xAnimState* blendState = xAnimTableGetState(model->Anim->Table, tmpStateName);
                if (blendState) {
                    if (blendState->BeforeEnter) {
                        blendState->BeforeEnter(model->Anim, blendState, this);
                    }

                    xQuat blendquat;
                    xVec3 blendtran;
                    xAnimFileEval(blendState->Data, 0.03336667f + single->Blend->Time, single->Blend->BilinearLerp, 1,
                                  &blendtran, &blendquat);
                    iAnimBlend(single->BlendFactor, single->Tran->BlendRecip, single->Tran->BlendOffset, NULL, 1,
                               &blendtran, &blendquat, &tmptran, &tmpquat, &tmptran, &tmpquat);
                }
            }

            tmpquat.s = -tmpquat.s;
            xMat4x3 objMat;
            xQuatToMat(&tmpquat, &objMat);
            objMat.pos = tmptran;

            finishedAnimation = time >= itemAnim->Data->Duration * itemAnim->Speed;

            xEntBoulder* boul = NULL;
            xVec3 rotatedLC;
            F32 restHeight;
            if (carry.grabbed->baseType == eBaseTypeBoulder) {
                boul = (xEntBoulder*)carry.grabbed;
                xMat3x3RMulVec(&rotatedLC, (xMat3x3*)boul->model->Mat, &boul->localCenter);
                restHeight = xsqr(boul->bound.sph.r) - 0.3f;
                if (restHeight > 0.0f) {
                    restHeight = xsqrt(restHeight);
                } else {
                    restHeight = 0.0f;
                }
            }

            if (carry.grabTarget) {
                xMat4x3 targetMat;
                xMat3x3Rot(&targetMat, &g_Y3, carry.targetRot);
                targetMat.pos = frame->mat.pos;
                xMat4x3Mul(&objMat, &objMat, &targetMat);
                if (carry.grabLerpMin < carry.grabLerpMax && carry.grabLerpLast < carry.grabLerpMax) {
                    F32 lerp = (carry.grabLerpLast - carry.grabLerpMin) / (carry.grabLerpMax - carry.grabLerpMin);
                    if (lerp <= 0.0f) {
                        objMat.pos.x -= carry.grabOffset.x;
                        objMat.pos.z -= carry.grabOffset.z;
                    } else {
                        objMat.pos.x -= carry.grabOffset.x * (1.0f - lerp);
                        objMat.pos.z -= carry.grabOffset.z * (1.0f - lerp);
                    }
                }

#if IN_JUL19 || IN_AUG05
#if IN_JUL19
                if (!carry.grabYclear) {
#else
                if (!carry.orientToPlayer && !carry.grabYclear) {
#endif
                    if (!carry.grabbed->model) {
                        RemoveCarriedObject();
                        return;
                    }

                    F32 bottom = carry.grabbed->model->Mat->pos.y;
                    if (bottom > objMat.pos.y) {
                        if (carry.grabbed->baseType == eBaseTypeBoulder) {
                            bottom = boul->model->Mat->pos.y + rotatedLC.y - restHeight;
                        }
                        if (bottom > objMat.pos.y) {
                            objMat.pos.y = bottom;
                        }
                    } else {
                        carry.grabYclear = 1;
                    }
                }
#endif
            } else {
                xMat4x3Mul(&objMat, &objMat, &frame->mat);
            }

            if (model->Anim->Single->State->Data->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
                carry.physicsTranslation += frame->mat.pos - frame->oldmat.pos;
            }
            objMat.pos -= carry.physicsTranslation;

            if (carry.orientToPlayer) {
#if IN_JUL19
                xQuat endQuat;
                xQuat orient;
                endQuat.s = 1.0f;
                endQuat.v.x = endQuat.v.y = endQuat.v.z = 0.0f;
                xQuatSlerp(&orient, &carry.startQuat, &endQuat,
                           model->Anim->Single->Time / model->Anim->Single->State->Data->Duration);
                xQuatToMat(&orient, &carry.spin);
#else
                F32 lerp = (carry.grabLerpLast - carry.grabLerpMin) / (carry.grabLerpMax - carry.grabLerpMin);
                lerp = MIN(1.0f, lerp);
                lerp = MAX(0.0f, lerp);
                xQuat orient;
                xQuatSlerp(&orient, &carry.startQuat, &carry.endQuat, lerp);
                xQuatToMat(&orient, &carry.spin);
#if !IN_AUG05 && !IN_AUG10
                xMat3x3MulScale(&carry.spin, &carry.spin, &carry.objScale);
#endif
#endif
            }
            xMat4x3Mul(&objMat, &carry.spin, &objMat);

#if !IN_JUL19
            if (carry.grabTarget) {
                if (!carry.grabYclear) {
                    if (!carry.grabbed->model) {
                        RemoveCarriedObject();
                        return;
                    }

#if IN_AUG05
                    F32 bottom = carry.grabbed->model->Mat->pos.y;
                    if (bottom > objMat.pos.y) {
                        if (carry.grabbed->baseType == eBaseTypeBoulder) bottom = boul->model->Mat->pos.y + rotatedLC.y - restHeight;
                        if (bottom > objMat.pos.y)
                            objMat.pos.y = bottom;
                    } else {
#else
                    F32 bottom;
                    if (carry.grabbed->baseType == eBaseTypeBoulder)
                        bottom = boul->model->Mat->pos.y + rotatedLC.y - restHeight;
                    else
                        bottom = carry.grabbed->model->Mat->pos.y;
                    if (bottom > objMat.pos.y) {
                        objMat.pos.y = bottom;
                    } else {
#endif
                        carry.grabYclear = 1;
                    }
                }
            }
#endif

            if (carry.grabbed->baseType == eBaseTypeBoulder) {
                objMat.pos.y += restHeight;
                xVec3Copy(&boul->bound.sph.center, &objMat.pos);
                xMat3x3RMulVec(&rotatedLC, &objMat, &boul->localCenter);
                xVec3SubFrom(&objMat.pos, &rotatedLC);
            }

            if (carry.grabbed->model) {
#if IN_JUL19
                *carry.grabbed->model->Mat = *(RwMatrix*)&objMat;
                if (carry.grabbed->frame) {
                    carry.grabbed->frame->mat = objMat;
                }
                carry.grabbed->bupdate(carry.grabbed, &objMat.pos);
#else
#if IN_AUG05 || IN_AUG10
                xVec3 model_scale;
#else
                xVec3 oldCenter;
                xBoundGetCenter(&carry.grabbed->bound, &oldCenter);
#endif
                xMat4x3& model_mat = *(xMat4x3*)carry.grabbed->model->Mat;
#if IN_AUG05 || IN_AUG10
                xMat3x3GetScale(&model_mat, &model_scale);
                xMat3x3MulScale(&model_mat, &objMat, &model_scale);
                model_mat.pos = objMat.pos;
#else
                model_mat = objMat;
#endif
                if (carry.grabbed->frame) {
                    carry.grabbed->frame->mat = model_mat;
                }
                carry.grabbed->bupdate(carry.grabbed, &objMat.pos);
#endif

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
                if (IsStaticCarry(carry.grabbed) && (xEntGetAnimFlags(this) & 0x80000)) {
                    xVec3 newCenter;
                    xBoundGetCenter(&carry.grabbed->bound, &newCenter);
                    xSweptSphere sws(oldCenter, newCenter, carry.radius);
                    if (xSweptSphereToScene(&sws, globals.sceneCur, carry.grabbed, k_XENT_COLLTYPE_PC, 0)) {
                        xEnt* ent = carry.grabbed;
                        RemoveCarriedObject();
                        xSweptSphereGetResults(&sws);
                        zThrowableProperty* prop = zThrowableSystemGetProperty(ent->asset->modelInfoID);
                        xVec3 vel;
                        xVec3Sub(vel, sws.end, sws.start);
                        xVec3ScaleC(vel, 1.0f / dt);
                        if (prop->collideCB(ent, (xEnt*)sws.optr, &sws.worldContact, &vel, prop->collideCBData) & 1) {
                            prop->destroyCB(ent, prop->destroyCBData, true);
                        }
                        carry.destroyed = true;
                        return;
                    }
                }
#endif

                xModelEval(carry.grabbed->model);
                RwMatrixUpdate(carry.grabbed->model->Mat);
                if (carry.grabbed->baseType == eBaseTypeStatic) {
                    zEntSimpleObj_MoveUpdate((zEntSimpleObj*)carry.grabbed);
                }
            } else {
                RemoveCarriedObject();
            }
        } else {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            carry.grabbed->chkby |= k_XENT_COLLTYPE_PC;
#endif
            RemoveCarriedObject();
        }
    }

    S32 in_throwing_anim = playerAnim->State->ID == HASH_CarryThrow01 || playerAnim->State->ID == HASH_CarryThrow02;
    if (carry.grabbed) {
#if IN_JUL19 || IN_AUG05
        if (!in_throwing_anim) {
#else
        if (in_throwing_anim) {
            if (carry.currentTarget) {
                zReticle_MoveActive(carry.currentTarget, 1.5f);
            }
        } else {
#endif
            xEnt* oldTargetEnt = carry.throwTarget;
            GetThrowTargets();
            if (oldTargetEnt) {
                if (carry.throwTarget == oldTargetEnt) {
                    carry.targetVelocity = (*carry.currentTarget - carry.targetLastPosition) / dt;
                } else {
                    carry.targetVelocity = g_O3;
                }
            }
            if (carry.currentTarget) {
                carry.targetLastPosition = *carry.currentTarget;
            }
        }
    }

    if (in_throwing_anim && finishedAnimation) {
        if (carry.grabbed) {
            carry.grabbed->penby |= k_XENT_COLLTYPE_PC;
            carry.grabbed->chkby |= k_XENT_COLLTYPE_PC;
        }
        DoThrow();
    }
}

void zMrIncrediblePlayer::Update_GrabUnconsciousObject(F32 dt)
{
    if (!grabHolding) {
        xMat3x3 rot;
        xMat3x3RotY(&rot, grabRotPerSec * dt);
        xMat3x3Mul(&frame->mat, &frame->mat, &rot);
        xVec3AddScaled(&frame->mat.pos, &grabTransPerSec, dt);
    } else {
        xVec3 anchorPos;
#if IN_JUL19
        GetBonePos(&anchorPos, RIGHTPALMBONE, &RIGHTPALMOFFSET, (xMat4x3*)model->Mat);
#else
        GetBonePos(&anchorPos, grabMrIBone, &grabMrIOffset, (xMat4x3*)model->Mat);
#endif

        xMat3x3 rot;
        xVec3 disp;
        xVec3Sub(&disp, (xVec3*)&model->Mat->pos, &anchorPos);
        F32 len2 = xVec3Length2(&disp);
        if (len2 > EPSILON) {
            xVec3SMulBy(&disp, 1.0f / xsqrt(len2));

            xVec3 axis;
            xVec3Cross(&axis, (xVec3*)&tossObject->model->Mat->up, &disp);
            F32 ang;
            len2 = xVec3Length2(&axis);
            if (len2 < EPSILON) {
                xVec3Copy(&axis, (xVec3*)&tossObject->model->Mat->right);
                ang = 0.0f;
            } else {
                ang = xsqrt(len2);
                xVec3SMulBy(&axis, 1.0f / ang);
                ang = xasin(ang);
                if (xVec3Dot(&disp, (xVec3*)&tossObject->model->Mat->up) < 0.0f) {
                    ang = M_PI - ang;
                }
            }

            ang -= M_PI / 2;
            F32 maxAng = 2 * M_PI * dt;
            if (ang < -maxAng) {
                ang = -maxAng;
            } else if (ang > maxAng) {
                ang = maxAng;
            }
            xMat3x3Rot(&rot, &axis, ang);
        } else {
            xMat3x3Copy(&rot, &g_I3);
        }

        xMat3x3Mul((xMat3x3*)tossObject->model->Mat, (xMat3x3*)tossObject->model->Mat, &rot);

        xVec3 grabHandle;
        GetBonePos(&grabHandle, grabNPCBone, &grabNPCOffset, (xMat4x3*)tossObject->model->Mat);
        xVec3SubFrom(&anchorPos, &grabHandle);
        xVec3AddTo((xVec3*)&tossObject->model->Mat->pos, &anchorPos);
    }
}

void zMrIncrediblePlayer::Update_ZipLine(F32 dt)
{
#if IN_JUL19
    if (zipLineState != ZIPLINE_NONE) {
#else
    if (zipLineState != ZIPLINE_NONE && zipLineState != ZIPLINE_DEATH) {
#endif
        Set_gravityDisabled();
    }

    switch (zipLineState) {
    case ZIPLINE_NONE:
        Update_ZipLineStateNone(dt);
        break;
    case ZIPLINE_INITIAL:
        Update_ZipLineStateInitial(dt);
        targUp = currUp = frame->mat.up;
        break;
    case ZIPLINE_GRABBING:
        Update_ZipLineStateGrabbing(dt);
        targUp = currUp = frame->mat.up;
        break;
    case ZIPLINE_MOVING:
        Update_ZipLineStateMoving(dt);
#if IN_JUL19
        ZipLineCheckForSwitch();
#endif
        targUp = currUp = frame->mat.up;
        break;
    case ZIPLINE_EXITING:
        Update_ZipLineStateExiting(dt);
        break;
    case ZIPLINE_INIT_DEATH:
        Update_ZipLineStateInitDeath(dt);
        targUp = currUp = frame->mat.up;
        break;
    case ZIPLINE_DEATH:
        Update_ZipLineStateDeath(dt);
        targUp = currUp = frame->mat.up;
        break;
    }
}

void zMrIncrediblePlayer::ZipLineCheckForSwitch()
{
    zip.switch_type = SWITCH_NONE;
    if (globals.player.ControlOff) {
        return;
    }
    if (!(globals.pad0->pressed & k_XPAD_A)) {
        return;
    }

    if (globals.pad0->analog1.x > globals.player.g.AnalogMin) {
        zip.switch_type = SWITCH_RIGHT;
    } else if (globals.pad0->analog1.x < -globals.player.g.AnalogMin) {
        zip.switch_type = SWITCH_LEFT;
    }
}

bool zMrIncrediblePlayer::SwitchZipLine(const xVec3&, const xVec3& direction)
{
    F32 closest_distance = HUGE;
    zZipLine* closest_zipline = NULL;
    xVec3 closest_point;
    F32 closest_u;

    for (S32 i = 0; i < globals.sceneCur->baseCount[eBaseTypeZipLine]; i++) {
        zZipLine* zipline = &((zZipLine*)globals.sceneCur->baseList[eBaseTypeZipLine])[i];
#if IN_JUL19
        if (!zipline->enabled || zipline == zipLine || !zipline->asset->startSplineID) {
            continue;
        }

        F32 distance;
        U32 size;
        F32 u;
        x::NURBS* spline = (x::NURBS*)xSTFindAsset(zipline->asset->startSplineID, &size);
        xVec3 point = spline->project_point(zip.position, &u, &distance, HUGE);
#else
#if IN_AUG05 || IN_AUG10
        if (!zipline->enabled || zipline == zipLine)
#else
        if (!zipline->enabled || zipline == zipLine || zipline->asset->spline == zipLine->asset->spline)
#endif
            continue;

        F32 distance, u;
        xVec3 point = zipline->asset->spline->project_point(zip.position, &u, &distance, HUGE);
#endif
        if (distance < closest_distance && direction.dot(zip.position - point) > 0.0f) {
            closest_distance = distance;
            closest_zipline = zipline;
            closest_point = point;
            closest_u = u;
        }
    }

    if (closest_distance < 8.0f) {
        zipLine = closest_zipline;
        zip.switch_offset = zip.position - closest_point;
        zip.position = closest_point;
        zip.u = closest_u;
        ZipLineAttach(true);
        return true;
    }
    return false;
}

zZipLine* zMrIncrediblePlayer::ZipLineCheck()
{
    if (!GetJump() || GetCombat()->runningAttack) {
        return NULL;
    }

#if IN_JUL19
    zScene* zsc = (zScene*)sc;
    const xVec3* center = xEntGetCenter(this);
#else
    xVec3 handPos;
    GetBonePos(&handPos, 29, &xVec3::m_Null, (xMat4x3*)model->Mat);

    zScene* zsc = (zScene*)sc;
#endif
    for (S32 i = 0; i < zsc->baseCount[eBaseTypeZipLine]; i++) {
        zZipLine* zipline = &((zZipLine*)zsc->baseList[eBaseTypeZipLine])[i];
        if (!zipline->enabled) {
            continue;
        }

        xVec3 diff;
#if IN_JUL19
        xVec3Sub(&diff, center, &zipline->asset->position);
        if (xVec3Length2(&diff) < xsqr(ZIPLINE_DETECT_RADIUS)) {
            zip.env_damage = false;
            zEntEvent(zipline, eEventZipLineMount);
            return zipline;
        }
#else
        xVec3Sub(&diff, &handPos, &zipline->asset->position);
        if (xVec3Length2(&diff) < xsqr(ZIPLINE_DETECT_RADIUS)) {
            F32 distance, u;
            zipline->asset->spline->project_point(handPos, &u, &distance, HUGE);
            if (distance < 2.0f) {
                zip.u = u;
                zip.env_damage = false;
                zip.dismount_when_hit = false;
                zEntEvent(zipline, eEventZipLineMount);
                return zipline;
            }
            return NULL;
        }
#endif
    }

    return NULL;
}

void zMrIncrediblePlayer::ZipLineAttach(bool use_frame_direction)
{
    zZipLineAsset& asset = *zipLine->asset;
#if IN_JUL19
    U32 size;
    zip.spline = (x::NURBS*)xSTFindAsset(asset.startSplineID, &size);
#else
    zip.spline = asset.spline;
#endif
    zip.vel = asset.speed;

    if (!use_frame_direction) {
        F32 start_dist2 = (zip.spline->evaluate(zip.spline->start()) - frame->mat.pos).length2();
        if (start_dist2 > (zip.spline->evaluate(zip.spline->end()) - frame->mat.pos).length2()) {
#if IN_JUL19
            zip.u = zip.spline->end();
#endif
            zip.direction = zip_data::BACKWARD;
        } else {
#if IN_JUL19
            zip.u = zip.spline->start();
#endif
            zip.direction = zip_data::FORWARD;
        }
        zip.position = zip.spline->evaluate(zip.u);
    } else if (zip.spline->evaluate(zip.u, 1).dot(frame->mat.at) < 0.0f) {
        zip.direction = zip_data::BACKWARD;
    } else {
        zip.direction = zip_data::FORWARD;
    }

    zip.forward = zip.spline->evaluate(zip.u, 1);
    zip.forward.safe_normalize(frame->mat.at);
#if IN_JUL19
    zip.entity = (xEnt*)zSceneFindObject(asset.boundEntityID);
#else
    zip.entity = asset.boundEntity;
#endif
    zip.buddy = NULL;

    zNPC::common* npc = (zNPC::common*)zip.entity;
    if (npc && npc->baseType == eBaseTypeNPC && npc->get_type() == NPC_TYPE_FRIENDLY) {
        zip.buddy = (zNPC::friendly*)npc;
        zipLineState = ZIPLINE_MOVING;
        zipLineCam->set_target(frame->mat);
        zCamAdd(*zipLineCam, false);
        zip.lean = 1.0f;
        zip.swing_time = HUGE;
#if !IN_JUL19
        zip.switch_type = SWITCH_NONE;
        zip.switching = SWITCH_NONE;
        Set_collisionOn();
#endif
    }

    pOneLinerSys->Inform(eOL_ZIPLINE, (void*)NULL, -1.0f);
}

void zMrIncrediblePlayer::ZipLineAdvance(F32 dist)
{
    if (xfeq0(dist)) {
        return;
    }

    F32 begin_u, end_u;
    if (zip.direction == zip_data::FORWARD) {
        begin_u = zip.u;
        end_u = zip.u + 3.0f * dist;
        zip.forward = zip.spline->evaluate(zip.u, 1);
    } else {
        begin_u = zip.u;
        end_u = zip.u - 3.0f * dist;
        zip.forward = -zip.spline->evaluate(zip.u, 1);
    }
    zip.forward.safe_normalize(frame->mat.at);

    if (!zip.spline->circle_intersect(zip.u, zip.position, begin_u, end_u, zip.position, dist)) {
        zEntEvent(zipLine, this, eEventZipLineDismount);
    }
}

void zMrIncrediblePlayer::SetupZipline()
{
    zZipLineReset(zipLine);
    zipLineState = ZIPLINE_INITIAL;
    zip.switch_offset = g_O3;
#if IN_JUL19
    zipLineOldPen = collis->pen;
    collis->pen = 0;
#else
    Clear_collisionOn();
#endif
    zipLineAnimationOffset = ZIPLINE_DISTANCE_CORRECT;
    ZipLineAttach(false);
}

void zMrIncrediblePlayer::Update_ZipLineStateNone(F32)
{
    zipLine = ZipLineCheck();
    if (zipLine) {
        SetupZipline();
    }
}

#if IN_JUL19
void zMrIncrediblePlayer::Update_Slide(F32 dt)
{
    static bool use_slide_cam = false;

    if (slidetrack.Update(this)) {
        globals.player.SlideTrackSliding |= 0x2;
    } else if (actor.active && actor.state == 1) {
        globals.player.SlideTrackSliding = 0;
        actor.active = false;
        actor.Init();
    }

    if (globals.player.SlideTrackSliding & 0x2) {
        actor.active = true;
        actor.dt = dt;
        CollisionOnOff(true);

        if (!use_slide_cam) {
            slideCam->target = xEntGetFrame(this);
            slideCam->setCurrTgtPos(slideCam->target->pos, slideCam->target->up);
            slideCam->setPrevTgtPos(slideCam->target->pos, slideCam->target->up);
            slideCam->cam_pos = slideCam->curr_tgt_pos;
            use_slide_cam = true;
            if (SLIDE_CAM) {
                zCamAdd(*slideCam, false);
            }
            actor.vel = frame->vel;
            actor.state = 1;
        }

        F32 x = 1.0f + globals.pad0->analog1.x / 128.0f;
        x_lean += dt * (4.0f * (MAX(0.0f, MIN(x, 2.0f)) - x_lean));
        F32 y = 1.0f + globals.pad0->analog1.y / 128.0f;
        y_lean += dt * (4.0f * (MAX(0.0f, MIN(y, 1.0f)) - y_lean));

        if (std::fabsf(y_lean) < 0.9f) {
            model->Anim->Single->BilinearLerp[0] = y_lean;
        } else {
            model->Anim->Single->BilinearLerp[0] = x_lean;
        }
    } else {
        actor.Init();
        actor.active = false;
        CollisionOnOff(false);

        if (use_slide_cam && !GetJump()) {
            use_slide_cam = false;
            if (SLIDE_CAM) {
                zCamRemove(*slideCam, false);
            }
            actor.state = 1;
        }
    }
}
#endif

void zMrIncrediblePlayer::Update_ZipLineStateInitial(F32 dt)
{
#if !IN_JUL19
    zip.timer = 0.0f;
#endif
    pflags = 0;
    frame->mode = 0;
    SetJump(NULL);
    xMat4x3Copy(&frame->mat, (xMat4x3*)model->Mat);

    if (zipLineAnimationOffset > 0.0f) {
        zipLineAnimationOffset -= ZIPLINE_ANIMATION_MOVE_SPEED * dt;
        if (zipLineAnimationOffset < 0.0f) {
            zipLineAnimationOffset = 0.0f;
        }
    }

    xVec3 diff = zip.position + frame->mat.up * zip.offset - frame->mat.pos;
    F32 diffLength2 = xVec3Length2(&diff);
    if (diffLength2 > 0.001f) {
        F32 diffLength = xsqrt(diffLength2);
        diff *= ZIPLINE_MOVE_TO_POINT_SPEED * dt / diffLength;
        frame->mat.pos += diff;
    }

    bool done = true;
    xMat3x3 rotation;
    if (!xVec3Rotate(&rotation, &frame->mat.at, &zip.forward, ZIPLINE_TURN_MAX * dt)) {
        xMat3x3 temp;
        xMat3x3Mul(&temp, &frame->mat, &rotation);
        xMat3x3Copy(&frame->mat, &temp);
        done = false;
    }

    zipLineCam->set_target(frame->mat);
    zCamAdd(*zipLineCam, false);

    if (zipLineAnimationOffset == 0.0f && done) {
        zip.lean = 1.0f;
        zip.swing_time = HUGE;
        zipLineState = ZIPLINE_GRABBING;
        if (!has_grabbed_zipline) {
            zEntEvent(this, eEventFirstZipLine);
        }
    }

    frame->mode = k_XENT_SET_POS;
    collis->pen = 0;
#if !IN_JUL19
    zip.switch_type = SWITCH_NONE;
    zip.switching = SWITCH_NONE;
#endif
}

void zMrIncrediblePlayer::Update_ZipLineStateDeath(F32 dt)
{
#if IN_JUL19
    if (zip.swing_time <= ZIPLINE_DEATH_DELAY) {
        frame->vel = 0.0f;
        if (zip.swing_time + dt > ZIPLINE_DEATH_DELAY) {
            frame->setDpos().assign(0.0f);
            pflags = 2;
            Clear_gravityDisabled();
            frame->mode = k_XENT_SET_VEL;
            collis->pen = zipLineOldPen;
            zipLineAnimationOffset = 0.0f;
        }
    }
#endif

    if (zip.entity) {
        Update_ZipLinePosition(dt, false, true);
    }

#if IN_JUL19
    zip.swing_time += dt;
#endif
}

void zMrIncrediblePlayer::Update_ZipLineStateInitDeath(F32 dt)
{
    F32 angle = M_PI / 2 * zip.lean;
    frame->mat.up = -frame->mat.right * icos(angle) + frame->mat.up * isin(angle);
    frame->mat.at = zip.forward;
    xVec3Cross(&frame->mat.right, &frame->mat.at, &frame->mat.up);

    if (zip.entity) {
        Update_ZipLinePosition(dt, false, true);
    }

#if IN_JUL19
    if (zip.buddy) {
        xVec3 bonePos;
        bonePos.m_RwV3d = model->Mat[6].pos;
        xMat3x3RMulVec(&bonePos, (xMat3x3*)model->Mat, &bonePos);
        xVec3 boneOffset;
        boneOffset.x = 0.02140653f;
        boneOffset.y = 1.244625f;
        boneOffset.z = 0.2118383f;
        xMat3x3RMulVec(&boneOffset, &frame->mat, &boneOffset);
        frame->mat.pos += bonePos - boneOffset;
    } else {
#else
    if (!zip.buddy) {
#endif
        frame->mat.pos = frame->oldmat.pos + (frame->mat.up - frame->mat.right * isin(M_PI / 2 * (zip.lean - 1.0f))) * ZIPLINE_DISTANCE_CORRECT;
    }

#if IN_JUL19
    zip.swing_time = 0.0f;
#else
    Clear_gravityDisabled();
    Clear_collisionOn();
    zipLineAnimationOffset = 0.0f;
#endif
    zipLineState = ZIPLINE_DEATH;
}

void zMrIncrediblePlayer::Update_ZipLinePosition(F32 dt, bool movePlayer, bool leanAllowed)
{
    ZipLineAdvance(zip.vel * dt);

    F32 dist = zip.switch_offset.length();
    if (movePlayer) {
        xVec3 newPlayerPos;
        if (zip.buddy) {
            newPlayerPos = zip.position;
        } else if (dist) {
            F32 new_dist = MAX(0.0f, dist - ZIPLINE_SWITCH_SPEED * dt);
            zip.switch_offset *= new_dist / dist;
            newPlayerPos = zip.position + frame->mat.up * zip.offset + zip.switch_offset;
        } else {
            newPlayerPos = zip.position + frame->mat.up * zip.offset;
        }

        xVec3 forward = -zip.forward;
        xMat3x3LookVec(&frame->mat, &forward);
        frame->mat.pos = newPlayerPos;
        zipLineCam->set_target(frame->mat);
        frame->mat.pos = frame->oldmat.pos;
        frame->setDpos() = newPlayerPos - frame->mat.pos;
        frame->mode = k_XENT_SET_DPOS | 0x40;
    }

    xVec3 direction = { 0.0f, -1.0f, 0.0f };
    direction += zip.spline->evaluate(zip.u, 2) * ZIPLINE_FORCE_MODIFIER * zip.vel;
    direction.safe_normalize(g_O3);

    F32 lean_center = 1.0f;
    if (leanAllowed) {
        lean_center = direction.dot(frame->mat.right);

        if ((xEntGetAnimFlags(this) & 0x1000000) && !(zipLine->asset->flags & 0x1) && movePlayer) {
            S32 trySwing = 0;
            F32 mag = globals.pad0->analog1.x / 128.0f;
            if (mag > ZIPLINE_SWING_CENTER) {
                trySwing = 1;
            } else if (mag < -ZIPLINE_SWING_CENTER) {
                trySwing = -1;
            }

            if (zip.swing_side == 0 && trySwing != 0) {
                zip.swing_side = trySwing;
                zip.swing_time = 0.0f;
                zip.swing_begin = zip.swing;
            } else if (zip.swing_time > ZIPLINE_SWING_TIME && zip.swing_side == -trySwing) {
                zip.swing_side = trySwing;
                zip.swing_time = 0.0f;
                zip.swing_begin = zip.swing;
            } else if (zip.swing_time > ZIPLINE_RECOVER_TIME && trySwing == 0) {
                zip.swing_side = 0;
            }

            zip.swing_time += dt;
            S32 side = zip.swing_side;
            if (side != 0) {
                if (zip.swing_time < ZIPLINE_SWING_TIME) {
                    if (zip.swing_time < ZIPLINE_SWING_BLEND_TIME) {
                        F32 mag = side - zip.swing_begin;
                        F32 param = M_PI / 2 * zip.swing_time / ZIPLINE_SWING_BLEND_TIME;
                        zip.swing = zip.swing_begin + mag * isin(param);
                    } else {
                        zip.swing = side;
                    }
                } else if (zip.swing_time < ZIPLINE_RECOVER_TIME) {
                    F32 param = M_PI * (zip.swing_time - ZIPLINE_SWING_TIME) / (ZIPLINE_RECOVER_TIME - ZIPLINE_SWING_TIME);
                    zip.swing = 0.5f * side * (1.0f + icos(param));
                } else {
                    zip.swing = 0.0f;
                }
            } else {
                zip.swing = 0.0f;
            }
        } else {
            zip.swing = 0.0f;
        }

        xDebugGraphAdd("Player|Zip Line|swing|", zip.swing);

        F32 desiredLean = 1.0f + zip.swing + lean_center;
        desiredLean = CLAMP(desiredLean, 0.0f, 2.0f);
        F32 diffLerp = desiredLean - zip.lean;
        zip.lean += dt * (diffLerp * ZIPLINE_LEAN_SMOOTH_CONSTANT);
        model->Anim->Single->BilinearLerp[0] = zip.lean;
    }

    F32 angle = M_PI / 2 * zip.lean;
    xVec3 upVector = -frame->mat.right * icos(angle) + frame->mat.up * isin(angle);
    if (movePlayer) {
        xVec3 hangVector = -upVector * zipLine->asset->hang_length;
        frame->setDpos() += hangVector;
    }

    F32 diffCenterLerp = lean_center - zip.lean_center;
    zip.lean_center += dt * (diffCenterLerp * ZIPLINE_LEAN_SMOOTH_CONSTANT);

    if (zip.buddy) {
        xMat4x3 buddyMat;
        xVec3 forward = -zip.forward;
        xMat3x3LookVec(&buddyMat, &forward);
        xModelInstance* buddyModel = zip.buddy->model;
        buddyMat.pos = zip.position;
        while (buddyModel) {
            if (buddyModel->Anim) {
                buddyModel->Anim->Single->BilinearLerp[0] = zip.lean;
            }
            xMat4x3Copy((xMat4x3*)buddyModel->Mat, &buddyMat);
            buddyModel = buddyModel->Next;
        }
    } else if (zip.entity) {
        xMat3x3 mat;
        mat.at = zip.forward;
        if (zipLine->asset->flags & 0x4) {
            F32 lean = M_PI / 2 * (1.0f + zip.lean_center);
            mat.up = -frame->mat.right * icos(lean) + frame->mat.up * isin(lean);
        } else {
            mat.up = upVector;
        }
        xVec3Cross(&mat.right, &mat.at, &mat.up);

        for (xModelInstance* entModel = zip.entity->model; entModel; entModel = entModel->Next) {
            entModel->Mat->pos = zip.position.m_RwV3d;
            xMat3x3Copy((xMat3x3*)entModel->Mat, &mat);
        }
    }

    zip.vel -= dt * (zip.forward.y * ZIPLINE_GRAVITY);
    zip.vel = CLAMP(zip.vel, ZIPLINE_MIN_VEL, ZIPLINE_MAX_VEL);
}

void zMrIncrediblePlayer::Update_ZipLineStateGrabbing(F32 dt)
{
    Update_ZipLinePosition(dt, true, false);
    zipline_emit_remaining = 0.0f;
}

void zMrIncrediblePlayer::Update_ZipLineCollisions()
{
#if IN_JUL19
    if (zip.env_damage && (collisionFlags & zPLAYER_COLLISION_ENV)) {
        Damage(zCombatDamageInfo(NULL, ZIPLINE_HIT_DAMAGE_ENV, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null,
                                 xVec3::m_Null));
    }
    if (collisionFlags & zPLAYER_COLLISION_STATDYN) {
        Damage(zCombatDamageInfo(NULL, ZIPLINE_HIT_DAMAGE_DYN, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null,
                                 xVec3::m_Null));
    }
    if (collisionFlags & 0x8) {
        Damage(zCombatDamageInfo(NULL, ZIPLINE_HIT_DAMAGE_STAT, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null,
                                 xVec3::m_Null));
    }
#else
    if (zip.timer >= 0.2f && zip.switching == SWITCH_NONE) {
        S32 damage = 0;
        if (zip.env_damage && (collisionFlags & zPLAYER_COLLISION_ENV)) {
            damage = ZIPLINE_HIT_DAMAGE_ENV;
        }
        if (collisionFlags & zPLAYER_COLLISION_STATDYN) {
            damage += ZIPLINE_HIT_DAMAGE_DYN;
        }
        if (collisionFlags & 0x8) {
            damage += ZIPLINE_HIT_DAMAGE_STAT;
        }
        if (damage) {
            Damage(zCombatDamageInfo(NULL, ZIPLINE_HIT_DAMAGE_ENV, zHS_GENERAL, zHT_GENERAL, -frame->mat.at,
                                     xVec3::m_Null, xVec3::m_Null));
            if (zip.dismount_when_hit) {
                HandleEvent(this, eEventZipLineDismount, NULL, NULL, 0);
            }
        }
    }
#endif

    if (GetCombat()->currentHitPoints <= 0) {
        zipLineState = ZIPLINE_INIT_DEATH;
        zip.swing_time = 0.0f;
        xRumble::effect* rumbleEffect = (xRumble::effect*)zSceneFindObject(xStrHash("MRI_HIT_ENV"));
        if (rumbleEffect) {
            xRumble::Manager::Get().Add(xglobals->pad0, rumbleEffect);
        }
    }
}

void zMrIncrediblePlayer::Update_ZipLineStateMoving(F32 dt)
{
#if IN_JUL19
    if (!zip.buddy) {
#else
    zip.timer += dt;
    if (zip.timer > 0.2f) {
        ZipLineCheckForSwitch();
    }

    if (!zip.buddy && zip.switching == SWITCH_NONE) {
#endif
        xVec3 vel = frame->mat.at * zip.vel;
        xVec3 pos = frame->mat.pos - frame->mat.up * zip.offset;
        z::smoke_trail::emit(zipline_emit_remaining, pos, vel, dt, &zipline_smoke_settings);
    }

    Update_ZipLinePosition(dt, true, true);
#if IN_JUL19
    collis->pen = 0;
#endif
}

bool zMrIncrediblePlayer::Update_ZipLineBlendToCharacter(F32 dt)
{
    if (zipLineAnimationOffset < ZIPLINE_DISTANCE_CORRECT) {
        F32 delta = ZIPLINE_EXIT_SPEED * dt;
        if (zipLineAnimationOffset + delta >= ZIPLINE_DISTANCE_CORRECT) {
            delta = ZIPLINE_DISTANCE_CORRECT - zipLineAnimationOffset;
        }
        zipLineAnimationOffset += delta;
        return true;
    }
    return false;
}

void zMrIncrediblePlayer::Update_ZipLineStateExiting(F32 dt)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xVec3Init(&targUp, 0.0f, 1.0f, 0.0f);
    upSpeed = M_PI_4;
#if IN_JUL19
    Set_needStandUpSpeed(true);
#else
    Set_needStandUpSpeed();
#endif
#else
    xVec3Init(lastAxis, 0.0f, 0.0f, 1.0f);
    xVec3Init(targUp, 0.0f, 1.0f, 0.0f);
    xVec3Init(currUp, 0.0f, 1.0f, 0.0f);
    upSpeed = 1.0f;
    upDist = 0.0f;
    xVec3Init(&targUp, 0.0f, 1.0f, 0.0f);

    frame->mat.at.y = 0.0f;
    frame->mat.at.safe_normalize(xVec3::m_UnitAxisZ);
    xVec3Copy(&frame->mat.up, &xVec3::m_UnitAxisY);
    xVec3Cross(frame->mat.right, frame->mat.up, frame->mat.at);
    xMat3x3Copy((xMat3x3*)model->Mat, &frame->mat);
#endif

    if (!Update_ZipLineBlendToCharacter(dt)) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        zip.buddy = NULL;
#endif
        zipLineState = ZIPLINE_NONE;
        pflags = 2;
    }
}

void zMrIncrediblePlayer::CheckForHangables(F32 blendSpeed)
{
    if (hangObj) {
        return;
    }

    S32 numHangers = zHangable_NumHangableObjects();
    for (S32 i = 0; i < numHangers; i++) {
        zHangableObject* hang = zHangable_GetHangableObject(i);
        if (lastHangTimer > 0.0f && hang == lastHang) {
            continue;
        }
        if (!(hang->hangable->flags & 0x1)) {
            continue;
        }

        xVec3 disp;
        xVec3Sub(&disp, &hang->handle, &frame->mat.pos);
        xVec3AddScaled(&disp, &frame->mat.up, -1.5f);
        if (xVec3Length2(&disp) >= xsqr(2.0f)) {
            continue;
        }

        hangObj = hang;
        upSpeed = 100.0f;
        zHangable_AttachPlayer(hangObj);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        xSndMgrPlay(swingGrabRelease, xSnd_FOLLOW, NULL, NULL, hangObj->object);
        lastSwingPhase = 0.0f;
        swingPhase = 0.0f;
#endif
        xVec3Sub(&hangObj->vel, &frame->mat.pos, &frame->oldmat.pos);
        xVec3SMulBy(&hangObj->vel, 1.0f / globals.update_dt);
        hangInitYaw = xatan2(model->Mat->at.x, model->Mat->at.z);
        hangChangeYaw = hangInitYaw;

        if (hangObj->hangable->flags & 0x8) {
            xMat3x3 newCenterMat;
            xMat3x3Transpose(&newCenterMat, (xMat3x3*)model->Mat);
            xMat3x3Mul(&newCenterMat, &hangObj->centerMat, &newCenterMat);
            xMat3x3Copy(&hangObj->centerMat, &newCenterMat);
        } else if ((hangObj->hangable->flags & 0x2) && !(hangObj->hangable->flags & 0x4)) {
            xVec3 axis;
            if (xVec3Dot(&hangObj->centerMat.right, (xVec3*)&model->Mat->at) < 0.0f) {
                xVec3Inv(&axis, &hangObj->centerMat.right);
            } else {
                xVec3Copy(&axis, &hangObj->centerMat.right);
            }
            hangChangeYaw = xatan2(axis.x, axis.z);
        } else if ((hangObj->hangable->flags & 0x4) && !(hangObj->hangable->flags & 0x2)) {
            xVec3 axis;
            if (xVec3Dot(&hangObj->centerMat.at, (xVec3*)&model->Mat->at) < 0.0f) {
                xVec3Inv(&axis, &hangObj->centerMat.at);
            } else {
                xVec3Copy(&axis, &hangObj->centerMat.at);
            }
            hangChangeYaw = xatan2(axis.x, axis.z);
        }

        hangChangeYaw -= hangInitYaw;
        if (hangChangeYaw < -M_PI) {
            hangChangeYaw += 2 * M_PI;
        } else if (hangChangeYaw > M_PI) {
            hangChangeYaw -= 2 * M_PI;
        }

        xMat4x3* hObjMat = (xMat4x3*)hangObj->object->model->Mat;
        xVec3Sub(&disp, (xVec3*)&model->Mat->pos, &hObjMat->pos);
        hangInitPos.x = xVec3Dot(&disp, &hObjMat->right);
        hangInitPos.y = xVec3Dot(&disp, &hObjMat->up);
        hangInitPos.z = xVec3Dot(&disp, &hObjMat->at);
        hangBlendPercent = 0.0f;
        hangBlendSpeed = blendSpeed;
        break;
    }
}

static const F32 drivingLerpTable[12] = {
    -0.3f * M_PI, 0.0f, 0.55f * M_PI, 1.0f, 1.35f * M_PI, 2.0f, 1.55f * M_PI, 0.0f, 1.7f * M_PI, 0.0f, 2.55f * M_PI, 1.0f
};
static const F32 reactionLerpTable[12] = {
    -0.35f * M_PI, 1.75f, 0.35f * M_PI, 1.0f, 0.7f * M_PI, 0.25f, 1.4f * M_PI, 1.0f, 1.65f * M_PI, 1.75f, 2.35f * M_PI, 1.0f
};

F32 zMrIncrediblePlayer::CalcSwingLerp(F32 mag)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    F32 phase;
#endif
    zHangableAsset* hAsset = hangObj->hangable->hangableAsset;
    xVec3 pivot;
    xMat3x3RMulVec(&pivot, (xMat3x3*)hangObj->object->model->Mat, &hAsset->pivot);
    xVec3AddTo(&pivot, (xVec3*)&hangObj->object->model->Mat->pos);

    xVec3 disp;
    xVec3Sub(&disp, &hangObj->handle, &pivot);
    F32 height = hangObj->radius + disp.y;

    xVec3 vel;
    xVec3Sub(&vel, &hangObj->vel, &hangObj->objVel);
    xVec3AddScaled(&vel, (xVec3*)&model->Mat->right, -xVec3Dot(&vel, (xVec3*)&model->Mat->right));
    F32 len2 = xVec3Length2(&vel);

    F32 kinMult;
    F32 kinetic = 0.5f * len2;
    F32 potMult = height * hangObj->hangable->hangableAsset->onGravity;
    F32 total = kinetic + potMult;
    if (total != 0.0f) {
        kinMult = kinetic / total;
        potMult /= total;
    } else {
        kinMult = 1.0f;
        potMult = 0.0f;
    }

    F32 driveMult = -hangObj->lastDisp.x * model->Mat->at.x - -hangObj->lastDisp.z * model->Mat->at.z;
    F32 len = xsqrt(xsqr(hangObj->lastDisp.x) + xsqr(hangObj->lastDisp.z));
    if (len > EPSILON) {
        driveMult /= len;
    } else {
        driveMult = 0.0f;
    }
    if (driveMult < 0.0f) {
        driveMult = -driveMult;
    }

    F32 reactMult;
    F32 dot = xVec3Dot((xVec3*)&model->Mat->at, &vel);
    if (len2 > EPSILON) {
        reactMult = dot / xsqrt(len2);
    } else {
        reactMult = 0.0f;
    }
    if (reactMult < 0.0f) {
        reactMult = -reactMult;
    }

    driveMult = reactMult = driveMult * potMult + reactMult * kinMult;
    if (total < 20.0f) {
        F32 fade = total / 20.0f;
        reactMult *= fade * fade * fade;
    }

    F32 factor, lowLim, highLim;
    if (xVec3Dot(&vel, (xVec3*)&model->Mat->at) > 0.0f) {
        if (vel.y < 0.0f) {
            factor = kinMult;
            lowLim = 1.5f * M_PI;
            highLim = 2 * M_PI;
        } else {
            factor = potMult;
            lowLim = 0.0f;
            highLim = M_PI / 2;
        }
    } else {
        if (vel.y < 0.0f) {
            factor = kinMult;
            lowLim = M_PI / 2;
            highLim = M_PI;
        } else {
            factor = potMult;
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

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    phase = lowLim + factor * (highLim - lowLim);

    F32 drivingLerp = LerpTableEval(phase, drivingLerpTable, ARRAY_LENGTH(drivingLerpTable));
    F32 reactionLerp = LerpTableEval(phase, reactionLerpTable, ARRAY_LENGTH(reactionLerpTable));
#else
    lastSwingPhase = swingPhase;
    swingPhase = lowLim + factor * (highLim - lowLim);

    F32 drivingLerp = LerpTableEval(swingPhase, drivingLerpTable, ARRAY_LENGTH(drivingLerpTable));
    F32 reactionLerp = LerpTableEval(swingPhase, reactionLerpTable, ARRAY_LENGTH(reactionLerpTable));
#endif
    drivingLerp = 1.0f + (drivingLerp - 1.0f) * driveMult;
    reactionLerp = 1.0f + (reactionLerp - 1.0f) * reactMult;
    return drivingLerp * mag + reactionLerp * (1.0f - mag);
}

S32 zMrIncrediblePlayer::SwingUpdate(F32 mag, F32 angle, F32 dt)
{
    if (!hangObj) {
        if (lastHangTimer > 0.0f) {
            lastHangTimer -= dt;
        }
#if !IN_JUL19
        swingCam.smooth_pref_factor(0.0f, dt);
#endif
        return 0;
    }

    lastHangTimer = -1.0f;

    zHangableAsset* hAsset = hangObj->hangable->hangableAsset;
    xVec3 pivot;
    xMat3x3RMulVec(&pivot, (xMat3x3*)hangObj->object->model->Mat, &hAsset->pivot);
    xVec3AddTo(&pivot, (xVec3*)&hangObj->object->model->Mat->pos);

    xVec3 disp;
    xVec3Sub(&disp, &hangObj->handle, &pivot);
    xVec3Normalize(&disp, &disp);
    xVec3Inv(&targUp, &disp);
#if !IN_JUL19
    swingCam.set_pref_factor(&targUp, dt);
#endif

    xVec3 dir;
    xVec3Init(&dir, isin(angle), 0.0f, icos(angle));
    xVec3 force;
    xVec3SMul(&force, &dir, 3.0f * mag);
    xVec3Dot(&force, &disp);
    xVec3AddTo(&hangObj->accel, &force);

    F32 oldLerp = model->Anim->Single->BilinearLerp[0];
    F32 targLerp = CalcSwingLerp(mag);
    F32 lerpAccel = 15.0f * (targLerp - oldLerp) - 6.0f * lerpVel;
    lerpVel += lerpAccel * dt;
    model->Anim->Single->BilinearLerp[0] += lerpVel * dt;
    model->Anim->Single->Blend->BilinearLerp[0] += lerpVel * dt;

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (lastSwingPhase <= 0.575f * M_PI && lastSwingPhase > 0.575f * M_PI - M_PI / 2 && swingPhase > 0.575f * M_PI &&
        swingPhase < 0.575f * M_PI + M_PI / 2) {
        xSndMgrPlay(swingBack, xSnd_FOLLOW, NULL, NULL, hangObj->object);
    } else if (lastSwingPhase <= 1.575f * M_PI && lastSwingPhase > 1.575f * M_PI - M_PI / 2 && swingPhase > 1.575f * M_PI &&
               swingPhase < 1.575f * M_PI + M_PI / 2) {
        xSndMgrPlay(swingForward, xSnd_FOLLOW, NULL, NULL, hangObj->object);
    }
#endif

    if (hangBlendPercent < 1.0f) {
        hangBlendPercent += hangBlendSpeed * dt;
        if (hangBlendPercent > 1.0f) {
            hangBlendPercent = 1.0f;
        }
    }

    if (!(hangObj->hangable->hangableAsset->hangFlags & 0x8)) {
        xMat3x3RotY((xMat3x3*)&frame->mat, hangInitYaw + hangBlendPercent * hangChangeYaw);
    }

    return 1;
}

#if !IN_JUL19
void zMrIncrediblePlayer::Update_Ledge(F32 dt)
{
    ledge.flags.allowedToMove = 0;
    ledge.flags.foundValidLedge = 0;

    bool on_ledge_now = (xEntGetAnimFlags(this) & 0x400) != 0;

    if (ledge.flags.inLedgeAnim != on_ledge_now) {
        if (on_ledge_now) {
            zCamGetDefault()->track_target();
        } else {
            zCamGetDefault()->track_ground();
        }

        ledge.flags.inLedgeAnim = on_ledge_now;
    }

    if (globals.player.bCheatMode) {
        ledge.state = LedgeState_None;
        return;
    }

    if (ledge.state == LedgeState_None) {
        if (ledge.delay > 0.0f) {
            ledge.delay -= dt;
            if (ledge.delay <= 0.0f) {
                ledge.delay = 0.0f;
            } else {
                return;
            }
        }

        U32 animFlags = xEntGetAnimFlags(this);
        if ((animFlags & 0xF) != 4 && (animFlags & 0xF) != 7) {
            return;
        }
    }

    Update_LedgeTestEnemyAbove(dt);

    ledge.flags.tryingLeft = 0;
    ledge.flags.tryingRight = 0;
    if (ledge.state == LedgeState_Idle) {
        if (globals.pad0->analog[0].offset.x < -0.5f) {
            ledge.flags.tryingLeft = 1;
        } else if (globals.pad0->analog[0].offset.x > 0.5f) {
            ledge.flags.tryingRight = 1;
        }
    }

    bool movingLeft = ledge.state == LedgeState_Left || ledge.flags.tryingLeft;
    bool movingRight = ledge.state == LedgeState_Right || ledge.flags.tryingRight;
    bool moving = movingLeft || movingRight;
    if ((xEntGetAnimFlags(this) & 0x400) && !moving) {
        return;
    }

    xVec3 centerPos;
    xVec3Copy(&centerPos, &frame->mat.pos);
    xVec3AddScaled(&centerPos, &frame->mat.up, 2.71f);

    xVec3 horizontalDirection;
    if (moving) {
        if (movingLeft) {
            xVec3Copy(&horizontalDirection, &frame->mat.right);
        } else {
            xVec3Inv(&horizontalDirection, &frame->mat.right);
        }
        xVec3SMulBy(&horizontalDirection, 3.0f * dt);
        xVec3AddTo(&centerPos, &horizontalDirection);

        xVec3 offset;
        xVec3SMul(&offset, &frame->mat.up, 0.5f);
        xVec3AddScaled(&offset, &frame->mat.at, -0.3f);
        xVec3AddTo(&centerPos, &offset);
    }

    xNearFloorPoly nfpoly;
    nfpoly.box.upper.x = centerPos.x + 2.0f;
    nfpoly.box.upper.y = centerPos.y + 1.0f;
    nfpoly.box.upper.z = centerPos.z + 2.0f;
    nfpoly.box.lower.x = centerPos.x - 2.0f;
    nfpoly.box.lower.y = centerPos.y - 1.0f;
    nfpoly.box.lower.z = centerPos.z - 2.0f;
    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

    if (xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
        if (!Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection)) {
            nfpoly.box.upper.x += 0.2f * frame->mat.at.x - 0.2f;
            nfpoly.box.upper.z += 0.2f * frame->mat.at.z - 0.2f;
            nfpoly.box.lower.x += 0.2f * frame->mat.at.x + 0.2f;
            nfpoly.box.lower.z += 0.2f * frame->mat.at.z + 0.2f;
            nfpoly.center.x += 0.2f * frame->mat.at.x;
            nfpoly.center.z += 0.2f * frame->mat.at.z;

            if (xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
                Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection);
            }
        }
    }

    if (ledge.state == LedgeState_JumpInterp && !ledge.flags.foundValidLedge) {
        ledge.state = LedgeState_None;
    }

    if (ledge_dirt_time > 0.0f) {
        if (ledge_dirt_time - dt <= 0.0f && ledge_dirt_wait < 0.0f) {
            ledge_dirt_wait = ledge_dirt_wait_time;
        }

        ledge_dirt_wait -= dt;
        if (ledge_dirt_wait < 0.0f) {
            xVec3 velocity = (frame->mat.pos - frame->oldmat.pos) / dt;
            xVec3 position = frame->mat.pos;
            position.y += 2.71f;
            position += frame->mat.at * 0.22f;
            position += frame->mat.right * ledge_dirt_offset;
            zNPC::light_dust::emit(position, g_Y3, ledge_dirt_emit_remaining1, velocity, dt, &ledge_dirt_config);
            position -= frame->mat.right * ledge_dirt_offset * 2.0f;
            zNPC::light_dust::emit(position, g_Y3, ledge_dirt_emit_remaining2, velocity, dt, &ledge_dirt_config);
        }
    }

    ledge_dirt_time -= dt;
}

bool zMrIncrediblePlayer::Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3& horizontalDirection)
{
    xSurface* surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
    if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
        return false;
    }

    S32 firstPoint, secondPoint, thirdPoint;
    xVec3 closestEdge;

    if (nfpoly.nearedge >= 0) {
        firstPoint = nfpoly.nearedge % 3;
        secondPoint = (firstPoint + 1) % 3;
        thirdPoint = (secondPoint + 1) % 3;

        xVec3Sub(&closestEdge, &nfpoly.vert[firstPoint], &nfpoly.vert[secondPoint]);
        xVec3Normalize(&closestEdge, &closestEdge);
    } else {
        xVec3 prevEdge, nextEdge;
#if IN_AUG05 || IN_AUG10
        S32 prevVert = (nfpoly.nearvert - 1) % 3;
        S32 nextVert = (nfpoly.nearvert + 1) % 3;
#else
        S32 prevVert = abs((nfpoly.nearvert - 1) % 3);
        S32 nextVert = abs((nfpoly.nearvert + 1) % 3);
#endif

        xVec3Sub(&prevEdge, &nfpoly.vert[prevVert], &nfpoly.vert[nfpoly.nearvert]);
        xVec3Normalize(&prevEdge, &prevEdge);
        xVec3Sub(&nextEdge, &nfpoly.vert[nfpoly.nearvert], &nfpoly.vert[nextVert]);
        xVec3Normalize(&nextEdge, &nextEdge);

        F32 prevDot = xVec3Dot(&prevEdge, &frame->mat.right);
        F32 nextDot = xVec3Dot(&nextEdge, &frame->mat.right);
        if (prevDot > nextDot) {
            xVec3Copy(&closestEdge, &prevEdge);
            firstPoint = prevVert;
            secondPoint = nfpoly.nearvert;
            thirdPoint = (nfpoly.nearvert + 1) % 3;
        } else {
            xVec3Copy(&closestEdge, &nextEdge);
            firstPoint = nfpoly.nearvert;
            secondPoint = nextVert;
            thirdPoint = (nextVert + 1) % 3;
        }
    }

    xVec3Cross(&ledge.playerToLedge, &closestEdge, &g_Y3);
    ledge.playerToLedge.safe_normalize(frame->mat.at);

    F32 neardx = nfpoly.nearpt.x - centerPos.x, neardz = nfpoly.nearpt.z - centerPos.z;
    F32 nearmag = xsqrt(xsqr(neardx) + xsqr(neardz));
    F32 nearDotFacing = neardx * nfpoly.facingVec.x + neardz * nfpoly.facingVec.z;
    if (nearmag < EPSILON || nearDotFacing / nearmag < 0.2588f) {
        return false;
    }

    bool movingLeft = ledge.state == LedgeState_Left || ledge.flags.tryingLeft;
    bool movingRight = ledge.state == LedgeState_Right || ledge.flags.tryingRight;

    S32 start = 0, end = 3;
    if (movingLeft) {
        start = 1;
    } else if (movingRight) {
        end = 2;
    }

    xVec3 right_offset;
    xVec3Cross(&right_offset, &g_Y3, &ledge.playerToLedge);
    right_offset.safe_normalize(frame->mat.right);

    bool failed = false;
    for (S32 i = start; !failed && i < end; i++) {
        xRay3 groundray;
        xCollis groundcoll;
        xVec3Copy(&groundray.origin, &centerPos);
#if IN_AUG05
        groundray.origin += ledge.playerToLedge * 0.22f;
#else
        groundray.origin.y += 0.05f + 1.0f;
        groundray.origin += ledge.playerToLedge * -0.28f;
#endif
        groundray.origin += right_offset * ((i - 1) * bound.sph.r);
        groundray.dir.x = 0.0f;
        groundray.dir.y = -1.0f;
        groundray.dir.z = 0.0f;
        groundray.min_t = 0.0f;
#if IN_AUG05
        groundray.max_t = 3.0f;
#else
        groundray.max_t = 0.05f + (3.0f + 1.0f);
#endif
        groundray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        groundcoll.flags = 0;
        groundcoll.dist = HUGE;
        groundcoll.optr = NULL;
        groundcoll.mptr = NULL;

        xRayHitsSceneFlags(sc, &groundray, &groundcoll, 0x10, 0x26);

        if (groundcoll.dist < HUGE) {
            failed = true;
        }
    }

    if (failed) {
        return true;
    }

    xVec3 point = nfpoly.nearpt;
    xVec3 rightDirGuess = g_O3;
    right_offset = nfpoly.vert[secondPoint] - nfpoly.vert[firstPoint];
    right_offset.safe_normalize(frame->mat.right);
    if (xVec3Dot(&right_offset, &frame->mat.right) < 0.0f)
        xVec3Inv(&right_offset, &right_offset);
    right_offset *= 0.56f;

    xVec3 box_width = { 0.3f, 0.3f, 0.3f };
    xVec3 hand_box_fudge;
    xVec3SMul(&hand_box_fudge, &frame->mat.at, -0.02f);
    hand_box_fudge.y += 0.02f;

    if (!movingRight) {
        nfpoly.box.upper = point + right_offset + hand_box_fudge + box_width;
        nfpoly.box.lower = point + right_offset + hand_box_fudge - box_width;

        nfpoly.floorDot = 0.866f;
        nfpoly.facingDot = -1.0f;
        nfpoly.facingVec = frame->mat.at;
        xVec3Add(&nfpoly.center, &point, &right_offset);

        if (!xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
            return true;
        }

        surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
        if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
            return true;
        }

        xVec3AddTo(&rightDirGuess, &point);
        xVec3SubFrom(&rightDirGuess, &nfpoly.nearpt);
    }

    if (!movingLeft) {
        nfpoly.box.upper = point - right_offset + hand_box_fudge + box_width;
        nfpoly.box.lower = point - right_offset + hand_box_fudge - box_width;

        nfpoly.floorDot = 0.866f;
        nfpoly.facingDot = -1.0f;
        nfpoly.facingVec = frame->mat.at;
        xVec3Sub(&nfpoly.center, &point, &right_offset);

        if (!xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
            return true;
        }

        surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
        if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
            return true;
        }

        xVec3SubFrom(&rightDirGuess, &point);
        xVec3AddTo(&rightDirGuess, &nfpoly.nearpt);
    }

    ledge.grab_position = point;

    rightDirGuess.y = 0.0f;
    rightDirGuess.safe_normalize(frame->mat.right);
    xVec3Cross(&ledge.playerToLedge, &rightDirGuess, &g_Y3);

    xVec3 toFirst, toSecond, toThird;
    xVec3Sub(&toFirst, &nfpoly.vert[firstPoint], &centerPos);
    xVec3Sub(&toSecond, &nfpoly.vert[secondPoint], &centerPos);
    xVec3Sub(&toThird, &nfpoly.vert[thirdPoint], &centerPos);

    S32 count = (xsignbit(xVec3Dot(&toFirst, &ledge.playerToLedge))) +
                (xsignbit(xVec3Dot(&toSecond, &ledge.playerToLedge))) +
                (xsignbit(xVec3Dot(&toThird, &ledge.playerToLedge)));

    if (count != 0 && count != 3) {
        return true;
    }

    if (count > 0) {
        xVec3Sub(&ledge.playerToLedge, &g_O3, &ledge.playerToLedge);
    }

    if (ledge.state == LedgeState_None) {
        ledge.state = LedgeState_JumpInterp;
    }

    ledge.flags.foundValidLedge = 1;

    bool moving = movingLeft || movingRight;
    if (moving) {
        frame->mode |= k_XENT_SET_POS;
        frame->mat.pos += horizontalDirection;
        ledge.flags.allowedToMove = 1;
        if (ledge_dirt_time <= 0.0f) {
            ledge_dirt_time = ledge_dirt_drop_time;
        }
    }

    return true;
}
#endif

bool zMrIncrediblePlayer::IsCollisionSwimmable() const
{
    xSurface* surface = GetFloorSurface();
    if (surface) {
        zSurfAssetIN* asset = ((zSurfaceProps*)surface->moprops)->asset;
        if (asset) {
            return asset->swimmable_surface != 0;
        }
        return false;
    }
    return false;
}

#define MAX_CARRY_OBJECTS 32 // GUESSED NAME
#define MAX_THROW_TARGETS 32 // GUESSED NAME

class grab_collide_callback
{
public:
    grab_collide_callback(zPlayer* player, U32& zscNumEnts, xEnt** zscEnts) : m_pPlayer(player), m_zscNumEnts(zscNumEnts), m_ppZscEnts(zscEnts)
    {
    }

    bool operator()(xEnt& ent)
    {
        if (!(ent.chkby & k_XENT_COLLTYPE_PC)) {
            return true;
        }

        if (ent.moreFlags & k_MORE_FLAGS_THROWABLE) {
            if (m_zscNumEnts < MAX_CARRY_OBJECTS - 1) {
                m_ppZscEnts[m_zscNumEnts] = &ent;
                m_zscNumEnts++;
            } else {
                return false;
            }
        }

        return true;
    }

    zPlayer* m_pPlayer;
    U32& m_zscNumEnts;
    xEnt** m_ppZscEnts;
};

void zMrIncrediblePlayer::TryWhifGrab()
{
    const zAttackTableState* attack = GetCombat()->runningAttack;
    F32 time = model->Anim->Single->Time;
    if (time < attack->attackStart || (attack->attackEnd > attack->attackStart && time > attack->attackEnd)) {
        return;
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    for (S32 j = 0; j < 3; j++) {
#endif
        xSphere grabSphere;
#if !IN_JUL19
        grabSphere.r = attack->attackRadius;
#endif
        GetBonePos(&grabSphere.center, attack->hitBone[0].bone + 1, &attack->hitBone[0].boneOffset, (xMat4x3*)model->Mat);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        grabSphere.center.y += 0.2f * (j - 1);
#endif

        xBound grabBound;
        xBoundFromSphere(grabBound, grabSphere);
        U32 zscNumEnts = 0;
        xQuickCullForBound(&grabBound.qcd, &grabBound);
        xEnt* zscEnts[MAX_CARRY_OBJECTS];
        grab_collide_callback cb(this, zscNumEnts, zscEnts);
        xGridCheckBound(npcs_grid, grabBound, grabBound.qcd, cb);

        for (U32 i = 0; i < zscNumEnts; i++) {
            xEnt* grabent = zscEnts[i];
            if (!grabent->model || !xEntIsVisible(grabent) || grabent->baseType != eBaseTypeNPC || IsStaticCarry(grabent)) {
                continue;
            }

            zNPC::common* npc = (zNPC::common*)grabent;
            if (!npc->grabbable(eGrabTypeMrIStanding)) {
                continue;
            }

            xVec3 disp;
            xVec3Sub(&disp, &grabent->bound.sph.center, &grabSphere.center);
#if IN_JUL19
            if (xVec3Length2(&disp) < xsqr(0.75f * grabent->bound.sph.r)) {
#elif IN_AUG05 || IN_AUG10
            F32 maxDist2 = 0.75f * grabent->bound.sph.r;
            maxDist2 *= maxDist2;
            if (xVec3Length2(&disp) < maxDist2) {
#else
            if (xVec3Length2(&disp) < xsqr(grabent->bound.sph.r + grabSphere.r)) {
#endif
                grabFound = grabent;
                grabUnconscious = false;
                return;
            }
        }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    }
#endif
}

void zMrIncrediblePlayer::TryGrab()
{
    U32 zscNumEnts = 0;
    xEnt* zscEnts[MAX_CARRY_OBJECTS];
    xSphere normSphere, lowSphere;

    xVec3 offset = { 0.0f, 1.0f, 0.9f };
    GetBonePos(&normSphere.center, 1, &offset, (xMat4x3*)model->Mat);

    normSphere.r = 1.25f;
    xVec3Copy(&lowSphere.center, &normSphere.center);
    lowSphere.center.y -= sProjBoundShift;
    lowSphere.r = 1.25f;

    xBound normBound;
    xBoundFromSphere(normBound, normSphere);
    xQuickCullForBound(&normBound.qcd, &normBound);
    xBound lowBound;
    xBoundFromSphere(lowBound, lowSphere);
    xQuickCullForBound(&lowBound.qcd, &lowBound);

    xQuickCullMerge(&normBound.qcd, &normBound.qcd, &lowBound.qcd);

    grab_collide_callback cb(this, zscNumEnts, zscEnts);
    xGridCheckBound(colls_grid, normBound, normBound.qcd, cb);
    xGridCheckBound(colls_oso_grid, normBound, normBound.qcd, cb);
    xGridCheckBound(npcs_grid, normBound, normBound.qcd, cb);

    F32 bestDot = -1.0f;
    xEnt* bestEnt = NULL;

    for (U32 i = 0; i < zscNumEnts; i++) {
        xEnt* grabent = zscEnts[i];
        zNPC::common* npc = (zNPC::common*)grabent;

        if (!IsStaticCarry(grabent) && npc->grabbable(eGrabTypeMrIGroundToss)) {
            if (!xBoundHitsBound(lowBound, grabent->bound)) {
                continue;
            }
        } else {
            if (!xBoundHitsBound(normBound, grabent->bound)) {
                continue;
            }
        }

        xVec3 center;
        xBoundGetCenter(&grabent->bound, &center);

        if (grabent->baseType != eBaseTypeNPC && center.y < frame->mat.pos.y - 0.2f) {
            continue;
        }

        if (!grabent->model || !xEntIsVisible(grabent) || !(grabent->moreFlags & k_MORE_FLAGS_THROWABLE) || grabent->driving_count) {
            continue;
        }

        if (!IsStaticCarry(grabent)) {
            if (!npc->grabbable(eGrabTypeMrIGroundToss)) {
                continue;
            }

            xVec3 offset;
            S32 bone = npc->grabOffset(&offset);
            if (bone < 0) {
                continue;
            }

            xVec3 grabPos;
            GetBonePos(&grabPos, bone, &offset, (xMat4x3*)grabent->model->Mat);

            xVec3 disp;
            xVec3Sub(&disp, &grabPos, (xVec3*)&model->Mat->pos);
            if (xVec3Length2(&disp) < xsqr(1.5f)) {
                bestEnt = grabent;
                grabUnconscious = true;
                grabNPCBone = bone;
                xVec3Copy(&grabNPCOffset, &offset);
                break;
            }
        } else {
            if (grabent->baseType == eBaseTypeNPC && !npc->grabbable(eGrabTypeMrIGroundToss)) {
                continue;
            }

            if (!grabent->model) {
                continue;
            }

            if (grabent->driving_count) {
                continue;
            }

            xVec3 disp;
            xVec3Sub(&disp, xBoundCenter(&grabent->bound), xBoundCenter(&ZPLAYER->bound));
            F32 dist = xVec3Length(&disp);
#if !IN_JUL19
            if (dist > 2.5f) {
                continue;
            }
#endif

            if (dist > EPSILON) {
                xVec3SMulBy(&disp, 1.0f / dist);

                xRay3 ray;
                xCollis rayCollis;
                rayCollis.flags = 0;
                xVec3Copy(&ray.origin, xBoundCenter(&ZPLAYER->bound));
                xVec3Copy(&ray.dir, &disp);
                ray.min_t = 0.0f;
                ray.max_t = dist;
                ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

                xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);

                if (rayCollis.flags & k_HIT_IT) {
                    if (rayCollis.optr != grabent) {
                        continue;
                    }
                }
            }

            F32 newDot = xVec3Dot(&disp, (xVec3*)&model->Mat->at);
            // BUG: bestDot is never updated
            if (bestDot < newDot) {
                bestEnt = grabent;
                grabUnconscious = false;
            }
        }
    }

    grabFound = bestEnt;

    if (grabFound && IsStaticCarry(grabFound) && grabFound->driver) {
        grabFound->driver->driving_count--;
        grabFound->driver = NULL;
    }

    if (!grabFound) {
        grabFailed = true;
    }
}

void zMrIncrediblePlayer::DoDrop()
{
#if IN_JUL19
    zReticle_ActiveOff();
    if (carry.grabbed) {
        if (IsStaticCarry(carry.grabbed)) {
            zThrowableSystemDrop(carry.grabbed, (xVec3*)&model->Mat->at);
        } else {
            zEntEvent(this, carry.grabbed, eEventThrown);
        }
#else
    if (carry.grabbed) {
        zReticle_ActiveOff();
#if IN_AUG05 || IN_AUG10
        if (IsStaticCarry(carry.grabbed) &&
            (carry.grabbed->baseType != eBaseTypeNPC || ((zNPC::common*)carry.grabbed)->carried())) {
#else
        if (IsStaticCarry(carry.grabbed) && StillCarried(carry.grabbed)) {
#endif
            zThrowableSystemDrop(carry.grabbed, (xVec3*)&model->Mat->at);
        }
        zEntEvent(this, carry.grabbed, eEventDrop);
#endif
        RemoveCarriedObject();
        carry.throwTarget = NULL;
        carry.currentTarget = NULL;
        setThrowTarget(NULL);
    }
}

void zMrIncrediblePlayer::DoThrow()
{
    if (carry.grabbed) {
        if (IsStaticCarry(carry.grabbed)) {
#if IN_AUG05 || IN_AUG10
            if (carry.grabbed->baseType != eBaseTypeNPC || ((zNPC::common*)carry.grabbed)->carried()) {
#elif !IN_JUL19
            if (StillCarried(carry.grabbed)) {
#endif
                zEntEvent(this, carry.grabbed, eEventThrown);
                if (carry.currentTarget) {
                    zThrowableSystemLaunchPoint(this, carry.grabbed, carry.throwTarget, carry.currentTarget, &carry.targetVelocity, carry.lobAtMe);
                } else {
                    zThrowableSystemLaunchDirection(carry.grabbed, (xVec3*)&model->Mat->at);
                }
#if !IN_JUL19
            }
#endif
        } else {
            zNPC::common* npc = (zNPC::common*)carry.grabbed;
            if (carry.throwTarget) {
                F32 toParam[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
                zEntEvent(this, npc, eEventThrown, toParam, carry.throwTarget, carry.throwTarget->id);
            } else {
                zEntEvent(this, npc, eEventThrown);
            }
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        U32 animCode = zThrowableSystemGetAnimCode(carry.grabbedModelID);
#else
        U32 animCode = carry.animCode;
#endif
        switch (animCode) {
        case HASH_Small:
            pOneLinerSys->Inform(eOL_THROW_LIGHT, (void*)NULL, -1.0f);
            if (throwSmall != ISND_INVALID_SND_GROUP_HANDLE) {
                xSndMgrPlay(throwSmall, 0, NULL);
            }
            break;
        case HASH_Large:
            pOneLinerSys->Inform(eOL_THROW_HEAVY, (void*)NULL, -1.0f);
            if (throwLarge != ISND_INVALID_SND_GROUP_HANDLE) {
                xSndMgrPlay(throwLarge, 0, NULL);
            }
            break;
        case HASH_Medium:
        default:
            pOneLinerSys->Inform(eOL_THROW_MEDIUM, (void*)NULL, -1.0f);
            if (throwMed != ISND_INVALID_SND_GROUP_HANDLE) {
                xSndMgrPlay(throwMed, 0, NULL);
            }
            break;
        }

        RemoveCarriedObject();
        carry.throwTarget = NULL;
        carry.currentTarget = NULL;
        setThrowTarget(NULL);
    }
}

void zMrIncrediblePlayer::DoDestroyGrab()
{
    xEnt* grabbed = carry.grabbed;
    RemoveCarriedObject();
    if (grabbed && xEntIsVisible(grabbed)) {
#if IN_JUL19
        zThrowableSystemDestroy(grabbed);
#else
        zThrowableSystemDestroy(grabbed, true);
#endif
    }
}

void zMrIncrediblePlayer::GetThrowTargets()
{
    xVec3* newTarget = NULL;
    xEnt* newTargetEnt = NULL;
    bool lobAtMe = false;

    if (!carry.dontTarget) {
        zThrowableSystemTarget targets[MAX_THROW_TARGETS];
        S32 numTargets = zThrowableSystemFindTargets(carry.grabbed, (xVec3*)&model->Mat->at, targets, carry.throwTarget, MAX_THROW_TARGETS);
        S32 currentTarget = 0;
        if (numTargets > 0) {
            xRay3 ray;
            xVec3Copy(&ray.origin, &frame->mat.pos);
            ray.origin.y += 1.5f;
            ray.min_t = 0.0f;

            for (S32 i = 0; i < 6 && currentTarget < numTargets; i++) {
                if (!targets[currentTarget].ent) {
                    newTarget = (xVec3*)targets[currentTarget].target;
                    lobAtMe = targets[currentTarget].lobAtMe;
                    break;
                }

                xVec3Sub(ray.dir, *targets[currentTarget].target, ray.origin);
                ray.max_t = xVec3Normalize(&ray.dir, &ray.dir);
                ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

                xCollis collisionRecord;
                collisionRecord.flags = 0;
                collisionRecord.dist = HUGE;
                collisionRecord.optr = NULL;
                collisionRecord.mptr = NULL;
                xRayHitsSceneFlags(globals.sceneCur, &ray, &collisionRecord, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV);

                xEnt* hitEnt = (xEnt*)collisionRecord.optr;
                if (!(collisionRecord.flags & k_HIT_IT) || hitEnt == targets[currentTarget].ent ||
                    (hitEnt && hitEnt->baseType == eBaseTypeNPCShield && ((zNPC::shield*)hitEnt)->get_owner() == targets[currentTarget].ent)) {
                    newTarget = (xVec3*)targets[currentTarget].target;
                    newTargetEnt = (xEnt*)targets[currentTarget].ent;
                    lobAtMe = targets[currentTarget].lobAtMe;
                    break;
                }

                currentTarget++;
            }
        }
    }

    if (!newTarget) {
        if (carry.currentTarget) {
            zReticle_ActiveOff();
        }
    } else {
        xVec3 reticle_pos = *newTarget;
        if (newTargetEnt) {
            xSphere s;
            xBoundGetSphere(s, newTargetEnt->bound);
            xVec3 dir;
            xVec3Sub(dir, globals.cam->mat.pos, newTargetEnt->frame->mat.pos);
            dir.normalize();
            dir.y = 0.0f;
            xVec3AddScaled(&reticle_pos, &dir, s.r);
        }

        if (carry.currentTarget != newTarget) {
            zReticle_NewActive(&reticle_pos, 1.5f);
        } else {
            zReticle_MoveActive(&reticle_pos, 1.5f);
        }
    }

    carry.currentTarget = newTarget;
    carry.throwTarget = newTargetEnt;
    carry.lobAtMe = lobAtMe;
}

void zMrIncrediblePlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventZipLineDismount:
        zipLineState = ZIPLINE_EXITING;
        zipLineAnimationOffset = 0.0f;
        zCamRemove(*zipLineCam, false);
#if IN_JUL19
        collis->pen = zipLineOldPen;
#else
        Set_collisionOn();
#endif
        break;
    case eEventZipLineMount:
        zipLineState = ZIPLINE_INITIAL;
        zipLine = (zZipLine*)toParamWidget;
        SetupZipline();
        break;
    case eEventZipLineEnvDamage:
        zip.env_damage = true;
#if !IN_JUL19
        if (!xfeq0(toParam[0])) {
            zip.dismount_when_hit = true;
        }
        break;
#if IN_AUG05 || IN_AUG10
    case eEventDrop:
        DoDrop();
        return;
#endif
    case eEventFirstLedgeGrab:
        has_grabbed_ledge = true;
#endif
        break;
    default:
        zCommonPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        break;
    }
}

void zMrIncrediblePlayer::SurfDamageUpdate(F32)
{
    if (!CanTakeDamage()) {
        return;
    }

    xCollis* coll = &collis->colls[0];
    xCollis* cend = coll + collis->idx;
    for (; coll < cend; coll++) {
        if (!(coll->flags & k_HIT_IT)) {
            continue;
        }

        xSurface* surf = zSurfaceGetSurface(coll);
        if (!surf || surf->state != 0) {
            continue;
        }

        S32 damaged = 0;
        zSurfaceProps* prop = (zSurfaceProps*)surf->moprops;
        if (!prop || !prop->asset) {
            continue;
        }

        switch (prop->asset->game_damage_type) {
        case 4:
        case 6:
            Damage(zCombatDamageInfo(surf, 1, zHS_EXPLOSION, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
            damaged = 1;
            break;
        case 1: {
            xEnt* cent = (xEnt*)coll->optr;
            if (cent && cent->baseType == eBaseTypeEGenerator && !(((zEGenerator*)coll->optr)->flags & 0x1)) {
                break;
            }
        }
        case 2:
        case 3:
        case 5:
            if (!IsDead()) {
#if IN_JUL19
                Damage(zCombatDamageInfo(surf, GetCurrentHitPoints(), zHS_EXPLOSION, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
#else
                Damage(zCombatDamageInfo(surf, GetMaximumHitPoints(), zHS_EXPLOSION, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
#endif
                damaged = 1;
            }
            break;
        }

        if (damaged) {
            break;
        }
    }
}

void zMrIncrediblePlayer::StartDodgeBlur()
{
    if (mblur_active() || mblur_activate(0.0f, 0.0f)) {
        dodgeBlurring = true;
        mblur_set_lifetime(0.07f, 0.1f);
        mblur_set_alpha(0.2f, 0.1f);
    }
}

void zMrIncrediblePlayer::StopDodgeBlur()
{
    if (dodgeBlurring && mblur_active()) {
        mblur_set_lifetime(0.0f, 0.1f);
        mblur_set_alpha(0.0f, 0.1f);
    }
    dodgeBlurring = false;
}

void zMrIncrediblePlayer::Move_Crouch(F32 dt)
{
    if (crouchRunning) {
        xVec3 dpos = *(xVec3*)&model->Mat->at;
        xAnimSingle* single = model->Anim->Single;
        xVec3SMul(&dpos, &dpos, crouchRunVelocity * dt * (1.0f - single->Time / single->State->Data->Duration));
        frame->setDpos().x = dpos.x;
        frame->setDpos().z = dpos.z;
        frame->mode |= k_XENT_SET_DPOS;
        crouchRunning = false;
    }
}

const char* zMrIncrediblePlayer::GetComboSection(S32 section) const
{
    switch (section) {
    case 5:
        return "Crouch";
    case 6:
        return "CrouchJump";
    default:
        return zCommonPlayer::GetComboSection(section);
    }
}

xHierarchyBoundInitData* zMrIncrediblePlayer::GetHierarchyBoundInitData() const
{
    static xHierarchyBoundInitData bounds[] = {
        { 3, 0.425f, 1 },
        { 6, 0.3f, 1 },
        { 5, 0.35f, 1 },
        { 55, 0.2f, 3 },
        { 59, 0.2f, 4 },
        { 56, 0.15f, 3 },
        { 60, 0.15f, 4 },
        { 27, 0.2f, 3 },
        { 41, 0.2f, 4 },
        { 28, 0.15f, 3 },
        { 42, 0.15f, 4 },
        { 26, 0.2f, 3 },
        { 40, 0.2f, 4 },
        { -2, 0.0f, 0 },
    };

    return bounds;
}

F32 zMrIncrediblePlayer::GetHierarchyMasterRadius() const
{
    return 1.15f;
}

namespace
{
    const F32 GTOSSCOMBODELAY = 0.25f;
    const F32 CROUCHCOMBODELAY = 0.4f;
    const F32 LANDATTACKCOMBODELAY = 0.3f;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    const F32 GOLFIDLECOMBODELAY = 0.1f;
#else
    const F32 GOLFIDLECOMBODELAY = 0.01f;
#endif
    const F32 GOLFCROUCHCOMBODELAY = 0.275f;
} // namespace

void zMrIncrediblePlayer::AddStates(xAnimTable* table)
{
    zCommonPlayer::AddStates(table);

    xAnimTableNewStateMany(table, "JumpStart01", 2, AnimState_EndTransition, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "JumpStart03", AnimState_EndTransition, 0x19007, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "JumpStart04", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewStateMany(table, "Fall01", 2, AnimState_EndTransition, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Fall03", AnimState_EndTransition, 0x19007, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Fall04", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Fall05", AnimState_EndTransition, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewStateMany(table, "FallHigh01", 2, AnimState_EndLoop, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "FallHigh03", AnimState_EndLoop, 0x1007, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "FallHigh04", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "FallHigh05", AnimState_EndLoop, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "PickupWhif01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "CarryPickup01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewState(table, "CarryIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryWalk01", AnimState_EndLoop, 0x23, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryThrow01", AnimState_EndTransition, 0x4080048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryThrow02", AnimState_EndTransition, 0x4080048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
#else
    xAnimTableNewState(table, "CarryIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryWalk01", AnimState_EndLoop, 0x23, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryThrow01", AnimState_EndTransition, 0x4080048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryThrow02", AnimState_EndTransition, 0x4080048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
#endif
    xAnimTableNewState(table, "CarryThrowBegin02", AnimState_EndTransition, 0x4080048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "CarryThrowLoop02", AnimState_EndTranToSelf, 0x4080048, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, anThrowNPCLoopState);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewState(table, "CarryHit01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryHit02", AnimState_EndTransition, 0x23, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryDeath01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
#else
    xAnimTableNewState(table, "CarryHit01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryHit02", AnimState_EndTransition, 0x23, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryDeath01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
#endif
    xAnimTableNewState(table, "GroundGrab01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GroundToss01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GroundTossEnd01", AnimState_EndTransition, 0x24000, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&GTOSSCOMBODELAY, NULL);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewState(table, "CarryPickup01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryIdle01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryWalk01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryThrow01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryThrow02X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryHit01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryHit02X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
    xAnimTableNewState(table, "CarryDeath01X", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabBeforeEnter);
#else
    xAnimTableNewState(table, "CarryPickup01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryIdle01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryWalk01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryThrow01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryThrow02X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryHit01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryHit02X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
    xAnimTableNewState(table, "CarryDeath01X", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anGrabCarryBeforeEnter);
#endif
    xAnimTableNewState(table, "CrouchDown01", AnimState_EndTransition, 0x15046, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "CrouchIdle01", AnimState_EndLoop, 0x15026, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "CrouchUp01", AnimState_EndTransition, 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewStateMany(table, "CrouchRun01", 2, AnimState_EndTransition, 0x15046, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, anCrouchRunCB);
    xAnimTableNewState(table, "CrouchDodgeLeft01", AnimState_EndTransition, 0x35046, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&CROUCHCOMBODELAY, NULL);
    xAnimTableNewState(table, "CrouchDodgeRight01", AnimState_EndTransition, 0x35046, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&CROUCHCOMBODELAY, NULL);
    xAnimTableNewState(table, "CrouchDodgeBack01", AnimState_EndTransition, 0x35046, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&CROUCHCOMBODELAY, NULL);
    xAnimTableNewState(table, "CrouchDodgeFront01", AnimState_EndTransition, 0x35046, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&CROUCHCOMBODELAY, NULL);
    xAnimTableNewState(table, "SwimEnter01", AnimState_EndTransition, 0x40005, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimFallEnter01", AnimState_EndTransition, 0x40005, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimIdle01", AnimState_EndLoop, 0x2040005, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimMove01", AnimState_EndLoop, 0x40025, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimExit01", AnimState_EndTransition, 0x40005, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimReach01", AnimState_EndTransition, 0x40045, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimPullUp01", AnimState_EndTransition, 0x40045, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimDeath01", AnimState_EndStop, 0x40245, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "SlideSkidCycle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideCycle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideIdle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideSkid01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideLeft01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideRight01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideJump01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideJumpLand01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlidePunch01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideHit01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideCrouchDown01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideCrouchIdle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideCrouchUp01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideDownIn01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideDownCycle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SlideDownOut01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    xAnimTableNewState(table, "ZipGrab01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipCycle01", AnimState_EndLoop, 0x1100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "BuddyZip01", AnimState_EndLoop, 0x1100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "BuddyZipHit01", AnimState_EndTransition, 0x1100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ZipDown01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipHit01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
#if IN_JUL19
    xAnimTableNewState(table, "ZipPullUp01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipHoldUp01", AnimState_EndLoop, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipLetDown01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
#endif
    xAnimTableNewState(table, "ZipSwitchLeftLand01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipSwitchLeftLaunch01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipSwitchLeftCycle01", AnimState_EndLoop, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipSwitchRightLand01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipSwitchRightLaunch01", AnimState_EndTransition, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
    xAnimTableNewState(table, "ZipSwitchRightCycle01", AnimState_EndLoop, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anZipLineMatrixManipulator);
#if IN_JUL19
    xAnimTableNewState(table, "ZipDeathPause01", AnimState_EndLoop, 0x100040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ZipDeath01", AnimState_EndLoop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
    xAnimTableNewState(table, "ZipDeath01", AnimState_EndStop, 0x100240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    xAnimTableNewState(table, "ActionTurnGrab01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionTurnIdle01", AnimState_EndLoop, 0x400040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionTurnLeft01", AnimState_EndLoop, 0x400040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionTurnRight01", AnimState_EndLoop, 0x400040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionTurnLToR01", AnimState_EndTransition, 0x400040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionTurnRToL01", AnimState_EndTransition, 0x400040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionTurnRelease01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLaunchIntro01", AnimState_EndTransition, 0x400040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLaunchBeforeEnter);
    xAnimTableNewState(table, "ActionLaunchGrab01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLaunchBeforeEnter);
    xAnimTableNewState(table, "ActionLaunchIdle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLaunchBeforeEnter);
    xAnimTableNewState(table, "ActionLaunchFling01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLaunchBeforeEnter);
    xAnimTableNewState(table, "ActionLaunchLift01", AnimState_EndLoop, 0xC00040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLaunchApex01", AnimState_EndTransition, 0xC00040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLaunchFall01", AnimState_EndLoop, 0xC00040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLaunchLand01", AnimState_EndTransition, 0xC00040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLiftGrab01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLiftStruggle01", AnimState_EndTransition, 0x400040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLiftToss01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "ActionLiftDrop01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLeft01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLeft04", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLeft05", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchLeft07", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchRight01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchRight03", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchRight05", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewStateMany(table, "AttackSlam01", 2, AnimState_EndTransition, 0x4002009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackSlamFall01", AnimState_EndLoop, 0x8002009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anBulletTimeBefore);
    xAnimTableNewState(table, "AttackSlamFall02", AnimState_EndLoop, 0x4002009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSlamFallBefore);
    xAnimTableNewState(table, "AttackSlamFall03", AnimState_EndLoop, 0x8002009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSlamFallBefore);
    xAnimTableNewState(table, "AttackSlamFall04", AnimState_EndLoop, 0x8002009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSlamFallBefore);
    xAnimTableNewState(table, "AttackSlamFall05", AnimState_EndLoop, 0x8002009, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anSlamFallBefore);
    xAnimTableNewState(table, "AttackSlamLand01", AnimState_EndTransition, 0x8034040, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&LANDATTACKCOMBODELAY, anBulletTimeBefore);
    xAnimTableNewState(table, "AttackSlamLand02", AnimState_EndTransition, 0x8000040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anBulletTimeBefore);
    xAnimTableNewState(table, "AttackRamBegin01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackRamLoop01", AnimState_EndLoop, 0x8000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackRamEnd01", AnimState_EndTransition, 0x8000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackRam02", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackChargeCrouch01", AnimState_EndTransition, 0x4001008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackCrouch01", AnimState_EndTransition, 0x4001008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackCrouch02", AnimState_EndTransition, 0x4001008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeCrouchCB);
    xAnimTableNewState(table, "AttackCrouch03", AnimState_EndTransition, 0x4001008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeCrouchCB);
    xAnimTableNewState(table, "AttackCrouch04", AnimState_EndTransition, 0x4001008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeCrouchCB);
    xAnimTableNewState(table, "AttackCrouch05", AnimState_EndTransition, 0x4001008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeCrouchCB);
    xAnimTableNewState(table, "AttackGolfSwing01", AnimState_EndTransition, 0x4001008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "GolfToIdle01", AnimState_EndTransition, 0x25006, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&GOLFIDLECOMBODELAY, NULL);
    xAnimTableNewState(table, "GolfToCrouch01", AnimState_EndTransition, 0x35006, 1.0f, NULL, NULL, 0.0f, NULL, (void*)&GOLFCROUCHCOMBODELAY, NULL);
    xAnimTableNewState(table, "AttackChargeClap01", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchRight11", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "AttackPunchRight12", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeStandCB);
    xAnimTableNewState(table, "AttackPunchRight13", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeStandCB);
    xAnimTableNewState(table, "AttackPunchRight14", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeStandCB);
    xAnimTableNewState(table, "AttackPunchRight15", AnimState_EndTransition, 0x4000008, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anChargeBefore, anChargeStandCB);
    xAnimTableNewState(table, "HitFront01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "HitBack01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchFront01", AnimState_EndLoop, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchBack01", AnimState_EndLoop, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchLandFront01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LaunchLandBack01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "DeathLandFront01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "DeathLandBack01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SwimHit01", AnimState_EndTransition, 0x200040, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
    xAnimTableNewStateMany(table, "Death01", 2, AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
#if !IN_JUL19
    xAnimTableNewState(table, "Death03", AnimState_EndLoop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
#endif
    xAnimTableNewState(table, "HitCrouchFront01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
    xAnimTableNewState(table, "HitCrouchBack01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
    xAnimTableNewState(table, "PunchHitWallRight01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Idle07", AnimState_EndTransition, 0x2004000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "PunchHitWallLeft01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Idle08", AnimState_EndTransition, 0x2004000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "RamHitWall01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "HangSwing01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if !IN_JUL19
    xAnimTableNewState(table, "LedgeGrab01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewStateMany(table, "LedgeIdle01", 2, AnimState_EndTranToSelf, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeLeft01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeRight01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeThrowReach01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeThrowAbort01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeThrowToss01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeThrowTossEnd01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeDown01", AnimState_EndTransition, 0x440, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeUp01", AnimState_EndTransition, 0x440, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeJumpUpStart01", AnimState_EndTransition, 0x440, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeJumpUpEnd01", AnimState_EndTransition, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeJumpUpCycle01", AnimState_EndLoop, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
}

void zMrIncrediblePlayer::AddTransitions(xAnimTable* table)
{
    zCommonPlayer::AddTransitions(table);

    xAnimTableNewTransition(table, "Run01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "Run02", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "Walk01", "Run01", anRunNormalCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "Walk02", "Run02", anRunEnemyCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Idle* Walk# Move# Run# Land*# Jump* Fall* AttackSlamFall*", "SlideCycle01", zSlideCallbacks::zSlideCheck, zSlideCallbacks::zSlideCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SlideCycle01", "Idle01", anNoSlideCheck, zSlideCallbacks::zSlideCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SlideCrouchUp01", "SlideCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SlideCycle01", "SlideCrouchDown01", anCrouchDownCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SlideCrouchDown01", "SlideCrouchIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SlideCrouchDown01 SlideCrouchIdle01", "SlideCrouchUp01", anCrouchUpCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SlideCycle01", "SlideJump01", anWasSlidingJumpCheck, anWasSlidingJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SlideJump01", "SlideJumpLand01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SlideJumpLand01", "SlideCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Walk# Move# Run# Land*# Jump* Fall* AttackSlamFall*", "SlideDownIn01", zSlideCallbacks::zSlideDownCheck, zSlideCallbacks::zSlideCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SlideDownIn01", "SlideDownCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SlideDownCycle01", "Idle01", anNoSlideCheck, zSlideCallbacks::zSlideCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "CrouchUp01", "Walk01", anWalkNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CrouchUp01", "Walk02", anWalkEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CrouchUp01", "Run01", anRunNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CrouchUp01", "Run02", anRunEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CrouchUp01", "Move01", anSlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle*", "CrouchDown01", anCrouchDownCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Walk# Move# Land01 LandHigh#", "CrouchDown01", anCrouchDownCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "Land02", "CrouchRun01", anCrouchRunNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Land02", "CrouchRun02", anCrouchRunEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Run{#}", "CrouchRun@", anCrouchRunCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Idle* Walk# Move# Land01 LandHigh02", "JumpStart01", anJumpCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Attack*", "JumpStart01", anMrIJumpCombatCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xAnimTableNewTransition(table, "Attack*", "JumpStart03", anMrICrouchJumpCombatCheck, anCrouchJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "Attack*", "CrouchDown01", anMrICrouchCombatCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackRamBegin01", "AttackRamEnd01", anControlOffCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackRamLoop01", "AttackRamEnd01", anControlOffCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Run# Land02", "JumpStart02", anJumpCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "JumpStart{#}", "Fall~", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Fall{#}", "FallHigh@", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "JumpStart<#;03> Fall<#;03>", "Land01", anLandWalkCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "JumpStart<#;03> Fall<#;03>", "Land02", anLandRunCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "JumpStart<#;03> Fall<#;03>", "Land01", anLandWalkCheck, anMrILandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "JumpStart<#;03> Fall<#;03>", "Land02", anLandRunCheck, anMrILandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
#if IN_JUL19
    xAnimTableNewTransition(table, "Jump*03 Fall03", "CrouchDown01", anCrouchLandCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
    xAnimTableNewTransition(table, "Jump*03 Fall03", "LandHigh01", anLandCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "FallHigh#", "LandHigh01", anLandCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#elif IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "Jump*03 Fall03", "CrouchDown01", anCrouchLandCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
    xAnimTableNewTransition(table, "Jump*03 Fall03", "LandHigh01", anLandCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "FallHigh#", "LandHigh01", anLandCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "Jump*03 Fall03", "CrouchDown01", anCrouchLandCheck, anMrILandCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
    xAnimTableNewTransition(table, "Jump*03 Fall03", "LandHigh01", anLandCheck, anMrILandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "FallHigh#", "LandHigh01", anLandCheck, anMrILandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Land02", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 900, 0, 0.08f);
    xAnimTableNewTransition(table, "Land02", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 900, 0, 0.08f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Land# LandHigh02", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LandHigh02", "CrouchDown01", anCrouchDownCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LandHigh01", "LandHigh02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Walk# Move# Run# AttackCrouch#", "JumpStart04", anJumpSpringCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "JumpStart04", "Fall04", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Walk# Move#", "Fall01", anFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Run#", "Fall02", anFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CrouchDown01 CrouchRun#", "JumpStart03", anCrouchJumpCheck, anCrouchJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CrouchIdle01", "JumpStart03", anCrouchJumpCheck, anCrouchJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "AttackCrouch#", "JumpStart03", anCrouchJumpFromAttackCheck, anCrouchJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "JumpStart03", "CrouchDodgeFront01", anCrouchDodgeDelayedFrontCheck, anCrouchDodgeDelayedCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "JumpStart03", "CrouchDodgeLeft01", anCrouchDodgeDelayedLeftCheck, anCrouchDodgeDelayedCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "JumpStart03", "CrouchDodgeBack01", anCrouchDodgeDelayedBackCheck, anCrouchDodgeDelayedCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "JumpStart03", "CrouchDodgeRight01", anCrouchDodgeDelayedRightCheck, anCrouchDodgeDelayedCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "CrouchRun#", "CrouchIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CrouchDown01", "CrouchIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "CrouchDown01", "CrouchUp01", anCrouchUpCheck, NULL, AnimTransition_TimeReverse, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CrouchIdle01", "CrouchUp01", anCrouchUpCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "CrouchUp01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CrouchUp01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CrouchUp01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CrouchUp01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CrouchUp01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CrouchUp01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CrouchUp01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
    xAnimTableNewTransition(table, "Attack*", "CrouchDodgeFront01", anCrouchFrontCombatCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "Attack*", "CrouchDodgeLeft01", anCrouchLeftCombatCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "Attack*", "CrouchDodgeBack01", anCrouchBackCombatCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "Attack*", "CrouchDodgeRight01", anCrouchRightCombatCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GolfToCrouch01 CrouchDown01 CrouchRun# CrouchIdle01", "CrouchDodgeFront01", anCrouchDodgeFrontCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToCrouch01 CrouchDown01 CrouchRun# CrouchIdle01", "CrouchDodgeLeft01", anCrouchDodgeLeftCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToCrouch01 CrouchDown01 CrouchRun# CrouchIdle01", "CrouchDodgeBack01", anCrouchDodgeBackCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToCrouch01 CrouchDown01 CrouchRun# CrouchIdle01", "CrouchDodgeRight01", anCrouchDodgeRightCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "CrouchDodge*", "CrouchIdle01", anCrouchDownCheck, anCrouchDodgeEndCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CrouchDodge*", "CrouchUp01", anCrouchUpCheck, anCrouchDodgeEndCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CrouchDodge*", "JumpStart01", anCrouchDodgeJumpCheck, anCrouchDodgeJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Jump* Fall*", "LedgeGrab01", anLedgeGrabCheck, anLedgeGrabCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeUp01", "Idle01", NULL, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "LedgeDown01", "Fall01", NULL, anLedgeFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#else
    xAnimTableNewTransition(table, "LedgeDown01", "Fall01", NULL, anLedgeDownFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#endif
    xAnimTableNewTransition(table, "Idle* Walk# Move# Run#", "GroundGrab01", anGrabUnconsciousCheck, anGrabUnconsciousCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move# Run#", "CarryPickup01", anGrabCheck, anGrabCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "PickupWhif01", "CarryPickup01", anWhifHitCheck, anGrabCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryPickup01", "CarryIdle01", NULL, anPickedUpCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xAnimTableNewTransition(table, "CarryThrow*", "Idle01", anCarriedObjectDestroyed, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "CarryIdle01", "CarryWalk01", anAnyMoveCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryWalk01", "CarryIdle01", anAnyStopCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "CarryThrow01", "Idle01", anIdleNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Idle02", anIdleEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Walk01", anWalkNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Walk02", anWalkEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Run01", anRunNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Run02", anRunEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Move01", anSlipCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
#endif
    xAnimTableNewTransition(table, "CarryThrow02", "Idle01", anIdleNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow02", "Idle02", anIdleEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow02", "Walk01", anWalkNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow02", "Walk02", anWalkEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow02", "Run01", anRunNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow02", "Run02", anRunEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow02", "Move01", anSlipCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xAnimTableNewTransition(table, "CarryThrow01", "Idle01", anIdleNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Idle02", anIdleEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Walk01", anWalkNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Walk02", anWalkEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Run01", anRunNormalCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Run02", anRunEnemyCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow01", "Move01", anSlipCheck, anGrabDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
    xAnimTableNewTransition(table, "Carry*", "Idle01", anControlOffCheck, anCarryDropCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow#", "JumpStart01", anMrIJumpCarryCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow#", "JumpStart03", anMrICrouchJumpCarryCheck, anCrouchJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryThrow#", "CrouchDown01", anMrICrouchCarryCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow#", "CrouchDodgeFront01", anCrouchFrontCarryCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow#", "CrouchDodgeLeft01", anCrouchLeftCarryCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow#", "CrouchDodgeBack01", anCrouchBackCarryCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryThrow#", "CrouchDodgeRight01", anCrouchRightCarryCheck, anCrouchDodgeCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
#endif
    xAnimTableNewTransition(table, "CarryIdle01", "CarryThrow01", anGrabThrowLight, anGrabThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryWalk01", "CarryThrow01", anGrabThrowLight, anGrabThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryIdle01", "CarryThrow02", anGrabThrowFierce, anGrabThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryWalk01", "CarryThrow02", anGrabThrowFierce, anGrabThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryThrowBegin02", "CarryThrowLoop02", anThrowNPCLoopCheck, anThrowNPCLoopCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "CarryThrowLoop02", "CarryThrowLoop02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "CarryThrowLoop02", "CarryThrow02", anThrowNPCEndCheck, anThrowNPCEndCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "CarryThrowBegin02", "CarryThrow02", NULL, anThrowNPCEndCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "CarryIdle01", "CarryThrowBegin02", anGrabThrowNPCFierce, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryWalk01", "CarryThrowBegin02", anGrabThrowNPCFierce, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "GroundGrab01", "GroundToss01", NULL, anGroundTossCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GroundToss01", "GroundTossEnd01", NULL, anGroundTossEndCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GroundTossEnd01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GroundTossEnd01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GroundTossEnd01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GroundTossEnd01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GroundTossEnd01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GroundTossEnd01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GroundTossEnd01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.05f);
#if !IN_JUL19
    xAnimTableNewTransition(table, "LedgeIdle01", "LedgeIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge*Grab*", "LedgeIdle01", NULL, anLedgeGoToIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle01", "LedgeIdle02", anInactiveCheck, anInactiveCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle02", "LedgeIdle01", NULL, anInactiveCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle#", "LedgeUp01", anLedgeUpCheck, anLedgeGrabUpCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeGrab01 LedgeLeft01 LedgeRight01", "LedgeUp01", anLedgeUpCheck, anLedgeGrabUpCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.1f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle#", "LedgeDown01", anLedgeDownCheck, anLedgeDownCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeLeft01 LedgeRight01", "LedgeDown01", anLedgeDownCheck, anLedgeDownCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle# LedgeRight01", "LedgeLeft01", anLedgeLeftCheck, anLedgeLeftCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle# LedgeLeft01", "LedgeRight01", anLedgeRightCheck, anLedgeRightCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeLeft01", "LedgeIdle01", anLedgeLeftDoneCheck, anLedgeGoToIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeRight01", "LedgeIdle01", anLedgeRightDoneCheck, anLedgeGoToIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeIdle# LedgeLeft01 LedgeRight01", "LedgeJumpUpStart01", anLedgeJumpUpCheck, anLedgeJumpUpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeJumpUpStart01", "LedgeJumpUpEnd01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeJumpUpEnd01", "LedgeJumpUpCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeJumpUpEnd01", "LedgeGrab01", anLedgeGrabCheck, anLedgeGrabCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeJumpUpCycle01", "LedgeGrab01", anLedgeGrabCheck, anLedgeGrabCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle# LedgeLeft01 LedgeRight01", "LedgeThrowReach01", anLedgeThrowCheck, anLedgeThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowReach01", "LedgeThrowToss01", anLedgeThrowGrabCheck, anLedgeThrowGrabCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowReach01", "LedgeThrowAbort01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowAbort01", "LedgeIdle01", NULL, anLedgeGoToIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowToss01", "LedgeThrowTossEnd01", NULL, anLedgeThrowDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowTossEnd01", "LedgeIdle01", NULL, anLedgeGoToIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Carry<*;(Throw#|Death#|Hit*)>", "Idle01", anGrabKillIdleNormalCheck, anGrabKillCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Carry<*;(Throw#|Death#|Hit*)>", "Idle02", anGrabKillIdleEnemyCheck, anGrabKillCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Carry<*;(Throw#|Death#|Hit*)>", "Walk01", anGrabKillWalkNormalCheck, anGrabKillCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Carry<*;(Throw#|Death#|Hit*)>", "Walk02", anGrabKillWalkEnemyCheck, anGrabKillCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Carry<*;(Throw#|Death#|Hit*)>", "Run01", anGrabKillRunNormalCheck, anGrabKillCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Carry<*;(Throw#|Death#|Hit*)>", "Run02", anGrabKillRunEnemyCheck, anGrabKillCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "Carry<*;(Throw#|Death#|Hit*)>", "SwimEnter01", anSwimCheck, anGrabDestroyCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#else
    xAnimTableNewTransition(table, "Carry<*;(Death#)>", "SwimFallEnter01", anSwimCheck, anSwimGrabDestroyCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "CarryHit*", "Idle01", anIdleNormalCheck, anCarryHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CarryHit*", "Idle02", anIdleEnemyCheck, anCarryHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CarryHit*", "Walk01", anWalkNormalCheck, anCarryHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CarryHit*", "Walk02", anWalkEnemyCheck, anCarryHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CarryHit*", "Run01", anRunNormalCheck, anCarryHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "CarryHit*", "Run02", anRunEnemyCheck, anCarryHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "AttackPunchRight#", "PunchHitWallRight01", anHandHurtCheck, anHandHurtCB, 0, 0, 0.0f, 0.0f, 4000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackPunchLeft#", "PunchHitWallLeft01", anHandHurtCheck, anHandHurtCB, 0, 0, 0.0f, 0.0f, 4000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackRam#", "RamHitWall01", anHandHurtCheck, anHandHurtCB, 0, 0, 0.0f, 0.0f, 4000, 0, 0.05f);
    xAnimTableNewTransition(table, "PunchHitWallRight01", "Idle07", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 4000, 0, 0.05f);
    xAnimTableNewTransition(table, "PunchHitWallLeft01", "Idle08", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 4000, 0, 0.05f);
    xAnimTableNewTransition(table, "Idle07", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 4000, 0, 0.05f);
    xAnimTableNewTransition(table, "Idle08", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 4000, 0, 0.05f);
    xAnimTableNewTransition(table, "RamHitWall01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.01f);
    xAnimTableNewTransition(table, "RamHitWall01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.01f);
    xAnimTableNewTransition(table, "RamHitWall01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.01f);
    xAnimTableNewTransition(table, "RamHitWall01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.01f);
    xAnimTableNewTransition(table, "RamHitWall01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.01f);
    xAnimTableNewTransition(table, "RamHitWall01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.01f);
    xAnimTableNewTransition(table, "RamHitWall01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackPunch* AttackRamEnd01 AttackRam02", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunch* AttackRamEnd01 AttackRam02", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunch* AttackRamEnd01 AttackRam02", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunch* AttackRamEnd01 AttackRam02", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunch* AttackRamEnd01 AttackRam02", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunch* AttackRamEnd01 AttackRam02", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackPunch* AttackRamEnd01 AttackRam02", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSlam01", "AttackSlamFall01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "AttackSlam01", "AttackSlamLand01", anLandCheck, anLandCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "AttackSlamFall01", "AttackSlamLand01", anLandCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
#else
    xAnimTableNewTransition(table, "AttackSlam01", "AttackSlamLand01", anLandCheck, anMrILandCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "AttackSlamFall01", "AttackSlamLand01", anLandCheck, anMrILandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
#endif
    xAnimTableNewTransition(table, "AttackSlamFall02", "AttackSlamLand02", anLandCheck, anStartSlamEffectCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackSlamFall03", "AttackSlamLand02", anLandCheck, anStartSlamEffectCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackSlamFall04", "AttackSlamLand02", anLandCheck, anStartSlamEffectCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackSlamFall05", "AttackSlamLand02", anLandCheck, anStartSlamEffectCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackSlamLand#", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackSlamLand#", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackSlamLand#", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackSlamLand#", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackSlamLand#", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackSlamLand#", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackSlamLand#", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.01f);
    xAnimTableNewTransition(table, "AttackCrouch#", "CrouchIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "AttackGolfSwing01", "GolfToCrouch01", anCrouchDownCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.05f);
    xAnimTableNewTransition(table, "AttackGolfSwing01", "GolfToIdle01", anCrouchUpCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.05f);
    xAnimTableNewTransition(table, "GolfToCrouch01", "CrouchIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToIdle01", "JumpStart01", anJumpCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "GolfToIdle01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToIdle01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToIdle01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToIdle01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToIdle01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToIdle01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "GolfToIdle01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "Walk# Run# Move# SwimExit01 Land# Crouch* AttackPunch*", "SwimEnter01", anSwimCheck, anSwimEnterCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "Walk# Run# Move# SwimExit01 Land# Crouch* AttackPunch*", "SwimFallEnter01", anSwimCheck, anSwimFallEnterCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Idle* Fall* JumpStart* LandHigh# AttackSlam* AttackRam* LaunchFront01 LaunchBack01", "SwimFallEnter01", anSwimCheck, anSwimFallEnterCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "SwimExit01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimExit01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimExit01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimExit01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimExit01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimExit01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimExit01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "SwimExit01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "SwimIdle# SwimMove# SwimEnter# SwimFallEnter#", "SwimReach01", anSwimReachCheck, anSwimReachCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimReach01", "SwimPullUp01", NULL, anSwimPullCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "SwimPullUp01*", "Idle01", NULL, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Swim*", "SwimHit01", anHitAnyCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "SwimPullUp01*", "Idle01", anIdleNormalCheck, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimPullUp01*", "Idle02", anIdleEnemyCheck, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimPullUp01*", "Walk01", anWalkNormalCheck, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimPullUp01*", "Walk02", anWalkEnemyCheck, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimPullUp01*", "Run01", anRunNormalCheck, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimPullUp01*", "Run02", anRunEnemyCheck, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimPullUp01*", "Move01", anSlipCheck, anSwimPullDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Swim<*;(Death*|Hit*)>", "SwimHit01", anHitAnyCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Swim*", "LaunchFront01", anLaunchFrontCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Swim*", "LaunchBack01", anLaunchBackCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "Crouch*", "HitCrouchFront01", anHitFrontCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Crouch*", "HitCrouchBack01", anHitBackCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Slide<*;SlideHit01>", "SlideHit01", anHitAnyCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "Carry<*;(Death*|Throw#|Hit*)>", "CarryHit01", anHitAnyCheck, anCarryDropCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Slide<*;SlideHit01>", "SlideHit01", anHitAnyCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Carry<*;(Death*|Throw#|Hit*)>", "CarryHit02", anHitRunCheck, anCarryDropCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* CarryHit#", "Death01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if !IN_JUL19
    xAnimTableNewTransition(table, "Fall*", "Death03", anInfiniteFallDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Walk# Move# Run# Attack*", "Death02", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Swim*", "SwimDeath01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Carry<*;(Hit#|Throw#)>", "CarryDeath01", anDeathCheck, anCarryDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitCrouch* Crouch*", "Death01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SwimHit01", "SwimDeath01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* Action* LaunchLand*", "HitFront01", anHitFrontCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* Action* LaunchLand*", "HitBack01", anHitBackCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* HitFront01 HitBack01 LaunchBack01 Crouch* Action* HangSwing01", "LaunchFront01", anLaunchFrontCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* HitFront01 HitBack01 LaunchFront01 Crouch* Action* HangSwing01", "LaunchBack01", anLaunchBackCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#else
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* HitFront01 HitBack01 LaunchBack01 Crouch* Action*", "LaunchFront01", anLaunchFrontCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* HitFront01 HitBack01 LaunchFront01 Crouch* Action*", "LaunchBack01", anLaunchBackCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
#else
    xAnimTableNewTransition(table, "Carry<*;(Death*|Hit*)>", "CarryHit01", anCarryHitAnyCheck, anCarryDropCB, 0, 0, 0.0f, 0.0f, 2100, 0, 0.0f);
    xAnimTableNewTransition(table, "Carry<*;(Death*|Hit*)>", "CarryHit02", anCarryHitRunCheck, anCarryDropCB, 0, 0, 0.0f, 0.0f, 2000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* CarryHit# Action*", "Death01", anDeathCheck, anMrIDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "<*;Death#>", "Death03", anInfiniteFallDeathCheck, anMrIDeathCB, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Move# Run# Attack*", "Death02", anDeathCheck, anMrIDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Swim*", "SwimDeath01", anDeathCheck, anMrIDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Carry<*;Hit#>", "CarryDeath01", anDeathCheck, anCarryDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "HitCrouch* Crouch*", "Death01", anDeathCheck, anMrIDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimHit01", "SwimDeath01", anDeathCheck, anMrIDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* Action* LaunchLand* PickupWhif* Carry<*;(Death*|Hit*)> HitBack01", "HitFront01", anHitFrontCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* Action* LaunchLand* PickupWhif* Carry<*;(Death*|Hit*)> HitFront01", "HitBack01", anHitBackCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* HitFront01 HitBack01 LaunchBack01 Crouch* Action* PickupWhif* Carry<*;(Death*|Hit*)>", "LaunchFront01", anLaunchFrontCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack* HitFront01 HitBack01 LaunchFront01 Crouch* Action* PickupWhif* Carry<*;(Death*|Hit*)>", "LaunchBack01", anLaunchBackCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "HangSwing01", "LaunchFront01", anHitEitherFrontCheck, anMrILaunchDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "HangSwing01", "LaunchBack01", anHitEitherBackCheck, anMrILaunchDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if !IN_JUL19
    xAnimTableNewTransition(table, "Ledge*", "LaunchFront01", anHitEitherFrontCheck, anMrILaunchDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Ledge*", "LaunchBack01", anHitEitherBackCheck, anMrILaunchDamageCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "LaunchFront01", "DeathLandFront01", anLandDeadCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchBack01", "DeathLandBack01", anLandDeadCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchFront01", "LaunchLandFront01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchBack01", "LaunchLandBack01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Idle02", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitFront01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Idle02", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "HitBack01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Idle02", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Idle02", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "Hit*", "Fall01", anFallCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "Hit*", "Idle01", anHitDoneCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Idle02", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandFront01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Idle01", anIdleNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Idle02", anIdleEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Walk01", anWalkNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Walk02", anWalkEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Run01", anRunNormalCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Run02", anRunEnemyCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchLandBack01", "Move01", anSlipCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "SwimHit01", "SwimIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#else
    xAnimTableNewTransition(table, "SwimHit01", "SwimIdle01", anSwimCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimHit01", "Idle01", NULL, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "HitCrouch*", "CrouchIdle01", anCrouchDownCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "HitCrouch*", "CrouchUp01", anCrouchUpCheck, anHitCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#if IN_JUL19
    xAnimTableNewTransition(table, "SlideHit01", "SlideIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "LedgeJumpUpCycle01", "FallHigh01", anJumpFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "LedgeJumpAway01", "FallHigh01", NULL, anLedgeJumpAwayDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "SwimFallEnter01", "SwimIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimEnter01", "SwimIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Walk01", anBeachedWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Run01", anBeachedRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimExit01", "Idle01", anIdleAnyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimIdle01", "SwimMove01", anMoveAnyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimMove01", "SwimIdle01", anIdleAnyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SwimIdle01 SwimMove01 SwimEnter01 SwimFallEnter01", "SwimExit01", anNoSwimCheck, anSwimExitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack*", "ZipGrab01", anZipLineGrabCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle* Fall* Jump* Land* Walk# Move# Run# Attack*", "BuddyZip01", anZipBuddyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ZipGrab01", "ZipCycle01", NULL, anZipLineCycleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ZipDown01", "Fall01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19
    xAnimTableNewTransition(table, "ZipCycle01", "ZipPullUp01", anZipDuckCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipPullUp01", "ZipHoldUp01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ZipHoldUp01", "ZipLetDown01", anNotZipDuckCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ZipPullUp01", "ZipLetDown01", anNotZipDuckCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipLetDown01", "ZipPullUp01", anZipDuckCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipLetDown01", "ZipCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipCycle* Zip*Up* Zip*Down* ZipGrab01", "ZipSwitchLeftLaunch01", anZipSwitchLeft, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#else
    xAnimTableNewTransition(table, "Zip*", "LaunchFront01", anZipLineLaunchCheck, anMrITakeDamageCB, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "ZipCycle* Zip*Down* ZipGrab01", "ZipSwitchLeftLaunch01", anZipSwitchLeft, anZipSwitchLeftCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#endif
    xAnimTableNewTransition(table, "ZipSwitchLeftLand01", "ZipCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipSwitchLeftLaunch01", "ZipSwitchLeftCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipSwitchRightLaunch01", "ZipSwitchRightCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#if IN_JUL19
    xAnimTableNewTransition(table, "ZipSwitchRight*", "ZipSwitchRightLand01", anZipSwitchLand, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipSwitchLeft*", "ZipSwitchLeftLand01", anZipSwitchLand, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#else
    xAnimTableNewTransition(table, "ZipSwitchRight*", "ZipSwitchRightLand01", anZipSwitchLand, anZipSwitchLandedCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ZipSwitchLeft*", "ZipSwitchLeftLand01", anZipSwitchLand, anZipSwitchLandedCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#endif
    xAnimTableNewTransition(table, "ZipSwitchRightLand01", "ZipCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#if IN_JUL19
    xAnimTableNewTransition(table, "ZipCycle* Zip*Up* Zip*Down* ZipGrab01", "ZipSwitchRightLaunch01", anZipSwitchRight, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#else
    xAnimTableNewTransition(table, "ZipCycle* Zip*Down* ZipGrab01", "ZipSwitchRightLaunch01", anZipSwitchRight, anZipSwitchRightCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#endif
    xAnimTableNewTransition(table, "Zip* BuddyZip*", "ZipDown01", anZipLineExitFlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Zip*  BuddyZip*", "Fall01", anZipLineExitDropCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Zip*", "ZipHit01", anHitAnyCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#if IN_JUL19
    xAnimTableNewTransition(table, "BuddyZip*", "BuddyZipHit01", anHitAnyCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#else
    xAnimTableNewTransition(table, "BuddyZip*", "BuddyZipHit01", anHitAnyCheck, anZipBuddyHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
#endif
    xAnimTableNewTransition(table, "ZipHit01", "ZipCycle01", NULL, anZipLineHitDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "BuddyZipHit01", "BuddyZip01", NULL, anZipLineHitDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 2000, 0, 0.1f);
#if IN_JUL19
    xAnimTableNewTransition(table, "ZipCycle01 BuddyZip01", "ZipDeathPause01", anZipDeathPauseCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ZipDeathPause01", "ZipDeath01", anZipDeathCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "ZipCycle01 BuddyZip01", "ZipDeath01", anZipDeathCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Jump* Fall* ActionLaunchLift01 ActionLaunchApex01 ActionLaunchFall01", "HangSwing01", anHangCheck, anHangCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.25f);
    xAnimTableNewTransition(table, "HangSwing01", "Fall01", anHangDoneCheck, anHangDoneCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Idle* Walk* Move* Run* Land*", "ActionTurnGrab01", anActionTurnGrabCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnGrab01", "ActionTurnIdle01", NULL, anActionTurnReadyCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xAnimTableNewTransition(table, "ActionTurnGrab01", "Idle01", anActionIsNullCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "ActionTurnIdle01", "ActionTurnLeft01", anActionTurnLeftCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnIdle01", "ActionTurnRight01", anActionTurnRightCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRight01 ActionTurnLeft01", "ActionTurnIdle01", anActionTurnIdleCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRight01", "ActionTurnRToL01", anActionTurnLeftCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRToL01", "ActionTurnLeft01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRToL01", "ActionTurnLToR01", anActionTurnRightCheck, NULL, AnimTransition_TimeReverse, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnLeft01", "ActionTurnLToR01", anActionTurnRightCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnLToR01", "ActionTurnRight01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnLToR01", "ActionTurnRToL01", anActionTurnLeftCheck, NULL, AnimTransition_TimeReverse, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnIdle01 ActionTurnRight01 ActionTurnLeft01 ActionTurnLToR01 ActionTurnRToL01", "ActionTurnRelease01", anActionTurnReleaseCheck, anActionTurnReleaseCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRelease01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRelease01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRelease01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRelease01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRelease01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRelease01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionTurnRelease01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Idle* Walk* Move* Run* Land*", "ActionLaunchIntro01", anActionLaunchIntroCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#else
    xAnimTableNewTransition(table, "Idle* Walk* Move* Run* Land* CrouchIdle01 CrouchDown01 CrouchUp01 CrouchRun#", "ActionLaunchIntro01", anActionLaunchIntroCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "ActionLaunchIntro01", "ActionLaunchGrab01", NULL, anActionLaunchGrabCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLaunchGrab01", "ActionLaunchIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLaunchIdle01", "ActionLaunchFling01", anActionLaunchFlingCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchFling01", "ActionLaunchLift01", NULL, anActionLaunchLiftCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLaunchLift01", "ActionLaunchApex01", anActionLaunchApexCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ActionLaunchLift01 ActionLaunchApex01", "ActionLaunchFall01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLaunchLift01 ActionLaunchApex01 ActionLaunchFall01", "ActionLaunchLand01", anActionLaunchLandCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "ActionLaunchGrab01 ActionLaunchIdle01 ActionLaunchLand01", "Idle01", anActionLaunchQuitCheck, anActionLaunchQuitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchFling01 ActionLaunchLift01 ActionLaunchApex01 ActionLaunchFall01", "Fall01", anActionLaunchQuitCheck, anActionLaunchQuitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchLand01", "Idle01", anIdleNormalCheck, anActionLaunchDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchLand01", "Idle02", anIdleEnemyCheck, anActionLaunchDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchLand01", "Walk01", anWalkNormalCheck, anActionLaunchDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchLand01", "Walk02", anWalkEnemyCheck, anActionLaunchDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchLand01", "Run01", anRunNormalCheck, anActionLaunchDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchLand01", "Run02", anRunEnemyCheck, anActionLaunchDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 900, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchLand01", "Move01", anSlipCheck, anActionLaunchDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk* Move* Run* Land*", "ActionLiftGrab01", anActionLiftGrabCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLiftGrab01", "ActionLiftStruggle01", NULL, anActionLiftStruggleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xAnimTableNewTransition(table, "ActionLiftGrab01", "Idle01", anActionIsNullCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "ActionLiftStruggle01", "ActionLiftToss01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimTableNewTransition(table, "ActionLiftStruggle01", "ActionLiftToss01", anActionLiftTossCheck, anActionLiftDoneCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "ActionLiftStruggle01", "ActionLiftToss01", anActionLiftTossCheck, anActionLiftSuccessCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "ActionLiftStruggle01", "ActionLiftDrop01", anActionLiftDropCheck, anActionLiftDoneCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftToss01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftToss01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftToss01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftToss01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftToss01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftToss01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftToss01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftDrop01", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftDrop01", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftDrop01", "Walk01", anWalkNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftDrop01", "Walk02", anWalkEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftDrop01", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftDrop01", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLiftDrop01", "Move01", anSlipCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
#if IN_JUL19
    xAnimTableNewTransition(table, "<*;Turret01>", "Turret01", anTurretStartCheck, anStopBlurCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "<*;Turret01>", "Turret01", anTurretStartCheck, anTurretStartCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
}

U32 zMrIncrediblePlayer::SwimCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return swimming == true;
}

U32 zMrIncrediblePlayer::NoSwimCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return swimming == false;
}

U32 zMrIncrediblePlayer::SwimReachCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return swimming == true && swimExitState == SES_WANT_REACH;
}

U32 zMrIncrediblePlayer::BeachedWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return swimming == false && WalkNormalCheck(tran, anim);
}

U32 zMrIncrediblePlayer::BeachedRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return swimming == false && RunNormalCheck(tran, anim);
}

#if IN_JUL19
U32 zMrIncrediblePlayer::WasSlidingJumpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (SLIDE_JUMP_ON_TRACK) {
        return !GetJump() && slide_jump.Check();
    }
    return 0;
}

U32 zMrIncrediblePlayer::NoSlideCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    SetJump(NULL);
    return !(globals.player.SlideTrackSliding & 0x2);
}

U32 zMrIncrediblePlayer::WasSlidingJumpCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (SLIDE_JUMP_ON_TRACK) {
        SetJump(&slide_jump);
        zJumpOnSlide(this, &actor);
        return 0;
    }
    return 1;
}
#endif

U32 zMrIncrediblePlayer::CrouchDownCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1);
}

U32 zMrIncrediblePlayer::CrouchUpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return globals.player.ControlOff || !(globals.pad0->on & k_XPAD_R1);
}

U32 zMrIncrediblePlayer::CrouchRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1);
}

U32 zMrIncrediblePlayer::CrouchRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1) && !IsEnemyNear();
}

U32 zMrIncrediblePlayer::CrouchRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1) && IsEnemyNear();
}

U32 zMrIncrediblePlayer::ZipBuddyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return zip.buddy && zipLineState == ZIPLINE_MOVING;
}

#if IN_JUL19
U32 zMrIncrediblePlayer::ZipDeathPauseCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return zipLineState == ZIPLINE_INIT_DEATH || zipLineState == ZIPLINE_DEATH;
}
#endif

#if !IN_JUL19
U32 zMrIncrediblePlayer::ZipBuddyHitCB(xAnimTransition* tran, xAnimSingle* anim)
{
    F32 toParam[4] = { 1.0f / tran->BlendRecip };
    zip.buddy->system_event(this, zip.buddy, eEventHit, toParam, NULL, 0);
    return 0;
}
#endif

U32 zMrIncrediblePlayer::ZipDeathCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19
    return zip.swing_time > ZIPLINE_DEATH_DELAY;
#else
    return zipLineState == ZIPLINE_INIT_DEATH || zipLineState == ZIPLINE_DEATH;
#endif
}

void zMrIncrediblePlayer::CrouchRunCB(xAnimState* state, xAnimSingle* anim)
{
    crouchRunning = true;
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
U32 zMrIncrediblePlayer::SwimEnterCB(xAnimTransition* tran, xAnimSingle* anim)
{
    delayBeforeWalkingDiveSplash = 0.5f;
#if !IN_AUG10
    xSndMgrPlay(hGroupSwimSplash, 0, NULL);
#endif
    StopDodgeBlur();
    return 0;
}
#endif

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::SwimGrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim)
{
    GrabDestroyCB(tran, anim);
    SwimFallEnterCB(tran, anim);
    return 0;
}
#endif

U32 zMrIncrediblePlayer::SwimFallEnterCB(xAnimTransition* tran, xAnimSingle* anim)
{
    InitMoveSupression(2);
    InitMoveSupression(0, 0.0f, 1.0f);
    InitMoveSupression(1, 0.2f, 0.1f);
    InitMoveSupression(2, 0.7f, 1.0f);
#if IN_JUL19
    xVec3 pos = xEntGetFrame(this)->pos;
    pos.y += 0.075f;
    zSplashEmit(swimFallEnterSplashType, pos);
#else
    zSplashEmit(swimFallEnterSplashType, xEntGetFrame(this)->pos);
#endif
#if IN_JUL19 || IN_AUG05
    xSndMgrPlay(hGroupSwimSplashBig, 0, NULL);
#endif
    currentHitType = eHitType_None;
    return 0;
}

U32 zMrIncrediblePlayer::SwimExitCB(xAnimTransition* tran, xAnimSingle* anim)
{
    InitMoveSupression(2);
    InitMoveSupression(0, 0.0f, 1.0f);
    InitMoveSupression(1, 0.2f, 0.1f);
    InitMoveSupression(2, 0.7f, 1.0f);
    xSndMgrPlay(hGroupSwimExit, 0, NULL);
    return 0;
}

U32 zMrIncrediblePlayer::SwimReachCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (swimming == true && swimExitState == SES_WANT_REACH) {
        swimExitState = SES_REACHING;
        swimExitTime = 0.0f;
    }
    return 0;
}

U32 zMrIncrediblePlayer::SwimPullCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (swimming == true && swimExitState == SES_REACHING) {
        swimExitState = SES_PULLING;
        swimExitTime = 0.0f;
    }
    return 0;
}

U32 zMrIncrediblePlayer::SwimPullDoneCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (swimming == true && swimExitState == SES_PULLING) {
        swimExitState = SES_PULL_DONE;
        swimExitTime = 0.0f;
    }
    return 0;
}

U32 zMrIncrediblePlayer::CrouchJumpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 9;
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
U32 zMrIncrediblePlayer::CrouchJumpFromAttackCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < 0.5f * anim->State->Data->Duration) {
        return 0;
    }
    return !GetJump() && crouch_jump.Check();
}
#endif

U32 zMrIncrediblePlayer::CrouchJumpCB(xAnimTransition* tran, xAnimSingle* anim)
{
    SetJump(&crouch_jump);
    return 0;
}

U32 zMrIncrediblePlayer::CrouchLandCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1);
}

U32 zMrIncrediblePlayer::MrIJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !GetJump() && normal_jump.Check() && (globals.player.ControlOff || !(globals.pad0->on & k_XPAD_R1)) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::MrICrouchJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !GetJump() && crouch_jump.Check() && !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}
#endif

U32 zMrIncrediblePlayer::MrICrouchCombatCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !GetJump() && !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1) &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->crouchBreakTime);
}

U32 zMrIncrediblePlayer::CrouchFrontCombatCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 1 &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

U32 zMrIncrediblePlayer::CrouchLeftCombatCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 3 &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

U32 zMrIncrediblePlayer::CrouchBackCombatCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 5 &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

U32 zMrIncrediblePlayer::CrouchRightCombatCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 7 &&
           (!GetCombat()->runningAttack || anim->Time >= GetCombat()->runningAttack->jumpBreakTime);
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::MrIJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !GetJump() && normal_jump.Check() && (globals.player.ControlOff || !(globals.pad0->on & k_XPAD_R1)) &&
           !carry.grabbed && carry.staticCarry;
}

U32 zMrIncrediblePlayer::MrICrouchJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !GetJump() && crouch_jump.Check() && !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1) &&
           !carry.grabbed && carry.staticCarry;
}

U32 zMrIncrediblePlayer::MrICrouchCarryCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !GetJump() && !globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1) && !carry.grabbed &&
           carry.staticCarry;
}

U32 zMrIncrediblePlayer::CrouchFrontCarryCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 1 && !carry.grabbed && carry.staticCarry;
}

U32 zMrIncrediblePlayer::CrouchLeftCarryCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 3 && !carry.grabbed && carry.staticCarry;
}

U32 zMrIncrediblePlayer::CrouchBackCarryCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 5 && !carry.grabbed && carry.staticCarry;
}

U32 zMrIncrediblePlayer::CrouchRightCarryCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 7 && !carry.grabbed && carry.staticCarry;
}
#endif

U32 zMrIncrediblePlayer::CrouchDodgeFrontCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 1;
}

U32 zMrIncrediblePlayer::CrouchDodgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 3;
}

U32 zMrIncrediblePlayer::CrouchDodgeBackCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 5;
}

U32 zMrIncrediblePlayer::CrouchDodgeRightCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return crouchMove == 7;
}

U32 zMrIncrediblePlayer::CrouchDodgeCB(xAnimTransition* tran, xAnimSingle* anim)
{
    crouchMove = 10;
    StartDodgeBlur();
    zCombo_Add(0.0f, eComboType_CrouchRoll);
    return 0;
}

U32 zMrIncrediblePlayer::CrouchDodgeEndCB(xAnimTransition* tran, xAnimSingle* anim)
{
    StopDodgeBlur();
    return 0;
}

U32 zMrIncrediblePlayer::CrouchDodgeDelayedFrontCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return anim->Time < 0.1f && crouchMove == 2;
}

U32 zMrIncrediblePlayer::CrouchDodgeDelayedLeftCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return anim->Time < 0.1f && crouchMove == 4;
}

U32 zMrIncrediblePlayer::CrouchDodgeDelayedBackCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return anim->Time < 0.1f && crouchMove == 6;
}

U32 zMrIncrediblePlayer::CrouchDodgeDelayedRightCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return anim->Time < 0.1f && crouchMove == 8;
}

U32 zMrIncrediblePlayer::CrouchDodgeDelayedCB(xAnimTransition* tran, xAnimSingle* anim)
{
    SetJump(NULL);
    return CrouchDodgeCB(tran, anim);
}

U32 zMrIncrediblePlayer::CrouchDodgeJumpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_R1)) {
        return 0;
    }
    if (anim->Time < *(F32*)anim->State->CallbackData) {
        return 0;
    }
    return JumpCheck(tran, anim);
}

U32 zMrIncrediblePlayer::CrouchDodgeJumpCB(xAnimTransition* tran, xAnimSingle* anim)
{
    CrouchDodgeEndCB(tran, anim);
    JumpCB(tran, anim);
    return 0;
}

U32 zMrIncrediblePlayer::GrabThrowCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!IsStaticCarry(carry.grabbed)) {
        DoThrow();
    } else {
        setThrowTarget(carry.currentTarget);
        F32 angle;
        if (carry.currentTarget) {
            angle = zThrowableSystemGetLaunchPointAngle(this, carry.grabbed, carry.throwTarget, carry.currentTarget,
                                                        &carry.targetVelocity);
        } else {
            angle = zThrowableSystemGetLaunchDirAngle();
        }
        model->Anim->Single->BilinearLerp[0] = CLAMP(angle / M_PI_4, 0.0f, 1.0f);
    }
    return 0;
}

U32 zMrIncrediblePlayer::GrabDoneCB(xAnimTransition* tran, xAnimSingle* anim)
{
    setThrowTarget(NULL);
    return 0;
}

U32 zMrIncrediblePlayer::ThrowNPCLoopCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!GetCurrentIncrediPower() || globals.player.ControlOff || !(globals.pad0->on & k_XPAD_C)) {
        return 0;
    }
    return 1;
}

void zMrIncrediblePlayer::ThrowNPCLoopState(xAnimState* state, xAnimSingle* anim)
{
    if (globals.player.ControlOff || !(globals.pad0->on & k_XPAD_C)) {
#if IN_JUL19
        Set_buttonHolding(false);
#else
        Clear_buttonHolding();
#endif
    }
}

U32 zMrIncrediblePlayer::ThrowNPCLoopCB(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19
    Set_buttonHolding(true);
#else
    Set_buttonHolding();
#endif
    return 0;
}

U32 zMrIncrediblePlayer::ThrowNPCEndCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!GetCurrentIncrediPower() || !Get_buttonHolding()) {
        return 1;
    }
    return 0;
}

U32 zMrIncrediblePlayer::ThrowNPCEndCB(xAnimTransition* tran, xAnimSingle* anim)
{
    DoThrow();
    return 0;
}

U32 zMrIncrediblePlayer::GrabCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!carry.grabbed && !tossObject && !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_B)) {
        TryGrab();
    }
    return grabFound && !grabUnconscious;
}

U32 zMrIncrediblePlayer::GrabUnconsciousCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return grabFound && grabUnconscious;
}

U32 zMrIncrediblePlayer::WhifHitCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    TryWhifGrab();
    return grabFound != NULL;
}

U32 zMrIncrediblePlayer::GrabThrowLight(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_B);
}

U32 zMrIncrediblePlayer::GrabThrowFierce(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_C) && IsStaticCarry(carry.grabbed);
}

U32 zMrIncrediblePlayer::GrabThrowNPCFierce(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_C) && !IsStaticCarry(carry.grabbed);
}

U32 zMrIncrediblePlayer::CarryDropCB(xAnimTransition* tran, xAnimSingle* anim)
{
    DoDrop();
    return 0;
}

U32 zMrIncrediblePlayer::CarryHitCB(xAnimTransition* tran, xAnimSingle* anim)
{
    return HitCB(tran, anim);
}

U32 zMrIncrediblePlayer::HandHurtCB(xAnimTransition* tran, xAnimSingle* anim)
{
    pOneLinerSys->Inform(eOL_HAND_HURT, true, -1.0f);
    return 0;
}

U32 zMrIncrediblePlayer::CarryDeathCB(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    DeathCB(tran, anim);
#else
    MrIDeathCB(tran, anim);
#endif
    DoThrow();
    return 0;
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::CarriedObjectDestroyed(xAnimTransition* tran, xAnimSingle* anim)
{
    if (carry.destroyed) {
        carry.destroyed = false;
        return 1;
    }
    return 0;
}

U32 zMrIncrediblePlayer::CarryHitAnyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return carry.grabbed && HitAnyCheck(tran, anim);
}

U32 zMrIncrediblePlayer::CarryHitRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return carry.grabbed && HitRunCheck(tran, anim);
}
#endif

U32 zMrIncrediblePlayer::PickedUpCB(xAnimTransition* tran, xAnimSingle* anim)
{
    carry.orientToPlayer = false;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zEntEvent(this, carry.grabbed, eEventCarried);
#else
    xVec3Init(&carry.objScale, 1.0f, 1.0f, 1.0f);
    if (carry.grabbed) {
        zEntEvent(this, carry.grabbed, eEventCarried);
    }
#endif
    pOneLinerSys->Inform(eOL_CARRY_SMALL, (void*)NULL, -1.0f);
    return 0;
}

U32 zMrIncrediblePlayer::GrabCB(xAnimTransition* tran, xAnimSingle* anim)
{
    carry.grabbed = grabFound;

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    switch (carry.grabbed->bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        carry.radius = carry.grabbed->bound.sph.r;
        break;
    case k_XBOUNDTYPE_BOX:
    case k_XBOUNDTYPE_OBB:
    {
        F32 tx = carry.grabbed->bound.box.box.upper.x - carry.grabbed->bound.box.box.lower.x;
        // BUG: upper.y and upper.z swapped
        F32 ty = carry.grabbed->bound.box.box.upper.z - carry.grabbed->bound.box.box.lower.y;
        F32 tz = carry.grabbed->bound.box.box.upper.y - carry.grabbed->bound.box.box.lower.z;
        carry.radius = MIN3(tx, ty, tz);
        break;
    }
    }
#endif

    carry.currentTarget = NULL;
    carry.throwTarget = NULL;
    carry.grabbedModelID = grabFound->asset->modelInfoID;
    carry.physicsTranslation.assign(0.0f);
    carry.grabTarget = TRUE;
    carry.grabYclear = FALSE;
    carry.lerpedIn = FALSE;
    zEntEvent(grabFound, eEventPickup);

    if (carry.grabbed->baseType != eBaseTypeNPC) {
        xBaseDisable(carry.grabbed);
    }

#if IN_JUL19
    switch (zThrowableSystemGetAnimCode(carry.grabbedModelID)) {
#else
    zThrowableProperty* props = zThrowableSystemGetProperty(carry.grabbedModelID);
    U32 throwFlags = props->flags;
#if IN_AUG05 || IN_AUG10
    U32 animCode = zThrowableSystemGetAnimCode(carry.grabbedModelID);
    switch (animCode) {
#else

    UpdateCarryAnimCode();
    switch (carry.animCode) {
#endif
#endif
    case HASH_Small:
        pOneLinerSys->Inform(eOL_LIFT_LIGHT, (void*)NULL, -1.0f);
        if (pickupSmall != ISND_INVALID_SND_GROUP_HANDLE) {
            xSndMgrPlay(pickupSmall, 0, NULL);
        }
        break;
    case HASH_Large:
        pOneLinerSys->Inform(eOL_LIFT_HEAVY, (void*)NULL, -1.0f);
        if (pickupLarge != ISND_INVALID_SND_GROUP_HANDLE) {
            xSndMgrPlay(pickupLarge, 0, NULL);
        }
        break;
    case HASH_Medium:
    default:
        pOneLinerSys->Inform(eOL_LIFT_MEDIUM, (void*)NULL, -1.0f);
        if (pickupMed != ISND_INVALID_SND_GROUP_HANDLE) {
            xSndMgrPlay(pickupMed, 0, NULL);
        }
    }

    if (grabFound->baseType == eBaseTypeBoulder) {
        carry.targetRot = xatan2(grabFound->bound.sph.center.x - frame->mat.pos.x,
                                 grabFound->bound.sph.center.z - frame->mat.pos.z);
    } else {
        carry.targetRot = xatan2(grabFound->model->Mat->pos.x - frame->mat.pos.x,
                                 grabFound->model->Mat->pos.z - frame->mat.pos.z);
    }

    if (grabFound->baseType == eBaseTypeNPC) {
        grabFound->chkby &= (U8)~k_XENT_COLLTYPE_PC;
        grab_dust_time = 0.0f;
        zCombo_Add(0.0f, eComboType_NonDecreasing);
    } else {
        grab_dust_time = total_grab_dust_time;
    }

    carry.grabLerpLast = 0.0f;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    GrabBeforeEnter(anim->Play, anim->State);
#else
    GrabCarryBeforeEnter(anim->Play, anim->State);
#endif

    xAnimState* stat = xAnimTableGetState(model->Anim->Table, "CarryPickup01X");
    if (stat) {
        if (grabFound->baseType == eBaseTypeNPC) {
            zNPC::common* npc = (zNPC::common*)grabFound;
            carry.grabOffset.x = 0.0f;
            carry.grabOffset.y = 0.0f;
            carry.grabOffset.z = 0.0f;

            xVec3Copy(&carry.spin.pos, (xVec3*)&grabFound->model->Mat->pos);

            carry.startRot = M_PI + xatan2(npc->model->Mat->at.x, npc->model->Mat->at.z);
            carry.startRot = xDangleClamp(carry.startRot);
            if (carry.startRot > carry.targetRot + M_PI) {
                carry.startRot -= 2.0f * M_PI;
            } else if (carry.startRot < carry.targetRot - M_PI) {
                carry.startRot += 2.0f * M_PI;
            }

            carry.orientToPlayer = npc->player_orient_carry();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            xVec3Init(&carry.objScale, 1.0f, 1.0f, 1.0f);
#endif
        } else {
            if (stat->BeforeEnter) {
                stat->BeforeEnter(model->Anim, stat, this);
            }

            xVec3 tmptran;
            xQuat tmpquat;
            xMat4x3 objMat, targetMat;
            iAnimEval(stat->Data->RawData[0], 0.03336667f, 1, &tmptran, &tmpquat);
            xQuatToMat(&tmpquat, &objMat);
            objMat.pos = tmptran;
            xMat3x3Rot(&targetMat, &g_Y3, carry.targetRot);
            targetMat.pos = frame->mat.pos;
            xMat4x3Mul(&objMat, &objMat, &targetMat);
            if (grabFound->baseType == eBaseTypeBoulder) {
#if IN_JUL19
                F32 restHeight = xsqr(grabFound->bound.sph.r) - 0.3f;
#else
                xEntBoulder* boul = (xEntBoulder*)grabFound;
                F32 rsqr = xsqr(boul->bound.sph.r);
                F32 restHeight = rsqr - 0.3f;
#endif
                if (restHeight > 0.0f) {
                    restHeight = xsqrt(restHeight);
                } else {
                    restHeight = 0.0f;
                }

#if IN_JUL19
                carry.grabOffset.x = objMat.pos.x - grabFound->bound.sph.center.x;
                carry.grabOffset.y = restHeight + (objMat.pos.y - grabFound->bound.sph.center.y);
                carry.grabOffset.z = objMat.pos.z - grabFound->bound.sph.center.z;
            } else {
                carry.grabOffset.x = objMat.pos.x - grabFound->model->Mat->pos.x;
                carry.grabOffset.y = objMat.pos.y - grabFound->model->Mat->pos.y;
                carry.grabOffset.z = objMat.pos.z - grabFound->model->Mat->pos.z;
            }
        }
    } else {
        carry.grabOffset.x = 0.0f;
        carry.grabOffset.y = 0.0f;
        carry.grabOffset.z = 0.0f;
    }
#else
                carry.grabOffset = objMat.pos - grabFound->bound.sph.center;
                carry.grabOffset.y += restHeight;
            } else {
                carry.grabOffset = objMat.pos - *(xVec3*)&grabFound->model->Mat->pos;
            }
        }
    } else {
        carry.grabOffset = xVec3::m_Null;
    }
#endif

    if (IsStaticCarry(carry.grabbed)) {
        xMat3x3Rot(&carry.spin, &g_Y3, -carry.targetRot);
        xMat3x3Mul(&carry.spin, (xMat3x3*)grabFound->model->Mat, &carry.spin);
#if IN_JUL19
        xVec3Init(&carry.spin.pos, 0.0f, 0.0f, 0.0f);
#else
        carry.spin.pos = xVec3::m_Null;
#endif
    }

    xQuatFromMat(&carry.startQuat, &carry.spin);

#if !IN_JUL19
    if (throwFlags & 0x1) {
#if IN_AUG05 || IN_AUG10
        if (grabFound->model->Mat->up.y < 0.0f) {
#else
        xMat4x3& model_mat = *(xMat4x3*)grabFound->model->Mat;
        if (model_mat.up.y < 0.0f) {
#endif
            xQuatFromAxisAngle(&carry.endQuat, &xVec3::m_UnitAxisX, M_PI);
            carry.spin.pos.y = grabFound->bound.box.box.upper.y;
        } else {
            xQuatIdent(&carry.endQuat);
            carry.spin.pos.y = -grabFound->bound.box.box.lower.y;
        }

#if !IN_AUG05 && !IN_AUG10
        carry.spin.pos.y *= xVec3Length(&grabFound->bound.mat->at);
#endif
        carry.orientToPlayer = true;
#if !IN_AUG05 && !IN_AUG10
        xMat3x3GetScale(&model_mat, &carry.objScale);
#endif
    } else if (throwFlags & 0x2) {
        xMat4x3& model_mat = *(xMat4x3*)grabFound->model->Mat;
        xVec3 cross, prefer_up;
        xMat3x3RMulVec(&prefer_up, &model_mat, &props->preferUp);

        cross.cross_ypos(prefer_up);
        F32 len = cross.length2();
        if (len > xsqr(0.0001f)) {
            carry.orientToPlayer = true;
#if !IN_AUG05 && !IN_AUG10
            xMat3x3GetScale(&model_mat, &carry.objScale);
#endif
            len = xsqrt(len);
            F32 turnAng = xrmod(M_PI + xatan2(len, prefer_up.y)) - M_PI;
            cross /= len;

            xMat3x3 rot_mat;
            xMat3x3Rot(&rot_mat, &cross, turnAng);
            xMat3x3 end_mat;
            xMat3x3Mul(&end_mat, &model_mat, &rot_mat);
            xQuatFromMat(&carry.endQuat, &end_mat);
        }

        carry.spin.pos = props->preferOffset;
    }
#endif

    grabFound = NULL;
    return 0;
}

#if !IN_JUL19
U32 zMrIncrediblePlayer::ZipLineLaunchCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return zip.dismount_when_hit && (currentHitType == eHitType_FrontAir || currentHitType == eHitType_BackAir);
}
#endif

#if IN_JUL19
U32 zMrIncrediblePlayer::ZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return zipLine && !(zipLine->asset->flags & 0x2) && !globals.player.ControlOff &&
           (globals.pad0->pressed & k_XPAD_A);
}

U32 zMrIncrediblePlayer::NotZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return globals.player.ControlOff || !(globals.pad0->on & k_XPAD_A);
}
#endif

U32 zMrIncrediblePlayer::GrabKillIdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return IdleNormalCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIncrediblePlayer::GrabKillIdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return IdleEnemyCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIncrediblePlayer::GrabKillWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return WalkNormalCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIncrediblePlayer::GrabKillWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return WalkEnemyCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIncrediblePlayer::GrabKillRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return RunNormalCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIncrediblePlayer::GrabKillRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return RunEnemyCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIncrediblePlayer::GrabKillCB(xAnimTransition* tran, xAnimSingle* anim)
{
    RemoveCarriedObject();
    return 0;
}

U32 zMrIncrediblePlayer::GrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim)
{
    DoDestroyGrab();
    return 0;
}

U32 zMrIncrediblePlayer::GrabUnconsciousCB(xAnimTransition* tran, xAnimSingle* anim)
{
    tossObject = grabFound;
    grabFound = NULL;
    grabHolding = false;

    xVec3 grabHandle;
    GetBonePos(&grabHandle, grabNPCBone, &grabNPCOffset, (xMat4x3*)tossObject->model->Mat);
    xVec3 grabDir;
    GetBoneDir(&grabDir, 0, &GRABOFFSET, (xMat4x3*)model->Mat);
    xVec3 grabDirXZ;
    xVec3Init(&grabDirXZ, grabDir.x, 0.0f, grabDir.z);
    xVec3 dispXZ;
    xVec3Sub(&dispXZ, (xVec3*)&tossObject->model->Mat->pos, (xVec3*)&model->Mat->pos);
    dispXZ.y = 0.0f;
    xVec3SMulBy(&grabDirXZ, 1.0f / xVec3Length(&grabDirXZ));
    F32 len = xVec3Length(&dispXZ);
    if (len > EPSILON) {
        xVec3SMulBy(&dispXZ, 1.0f / len);
        xVec3 cross;
        xVec3Cross(&cross, &grabDirXZ, &dispXZ);
        F32 turnAng = xasin(cross.y);
        xMat3x3 rotMat;
        xMat3x3RotY(&rotMat, turnAng);
        xMat3x3RMulVec(&grabDir, &rotMat, &grabDir);
        grabRotPerSec = cross.y / anim->State->Data->Duration;
    } else {
        grabRotPerSec = 0.0f;
    }

    xVec3AddTo(&grabDir, (xVec3*)&model->Mat->pos);
    xVec3Sub(&grabTransPerSec, &grabHandle, &grabDir);
    xVec3SMulBy(&grabTransPerSec, 1.0f / anim->State->Data->Duration);
    grabTransPerSec.y = 0.0f;
    return 0;
}

U32 zMrIncrediblePlayer::GroundTossCB(xAnimTransition* tran, xAnimSingle* anim)
{
    grabHolding = true;

    xVec3 dir;
    xVec3Init(&dir, 0.0f, 10.0f, 0.0f);
    zCombatDamage(tossObject, zCombatDamageInfo(this, groundThrowDamage, zHS_THROW, zHT_GENERAL, dir,
                                                xVec3::m_Null, xVec3::m_Null));
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zEntEvent(tossObject, eEventControlOff);
#else
    zEntEvent(this, 0, tossObject, eEventControlOff, NULL, tossObject, tossObject->id);
#endif
    zCombo_Add(1.5f, eComboType_Throw);
    S32 mult = zCombo_GetPowerMult();
    ZPLAYER->GiveIncrediPower(mult * 2, false);

#if !IN_JUL19
    grabMrIBone = RIGHTPALMBONE;
    xVec3Copy(&grabMrIOffset, &RIGHTPALMOFFSET);
#endif
    return 0;
}

U32 zMrIncrediblePlayer::GroundTossEndCB(xAnimTransition* tran, xAnimSingle* anim)
{
    xVec3 vel;
    xVec3SMul(&vel, (xVec3*)&model->Mat->at, -12.5f);
    xVec3AddScaled(&vel, (xVec3*)&model->Mat->up, 7.5f);
    xVec3AddScaled(&vel, (xVec3*)&model->Mat->right, 3.0f);
    F32 toParam[6] = { vel.x, vel.y, vel.z };
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zEntEvent(this, tossObject, eEventControlOn, toParam);
#else
    zEntEvent(this, 0, tossObject, eEventControlOn, toParam, tossObject, tossObject->id);
#endif

    grabHolding = false;
    tossObject = NULL;
    return 0;
}

#if !IN_JUL19
U32 zMrIncrediblePlayer::LedgeUpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!LedgeTestLandingPosition()) {
        return 0;
    }
    if (globals.pad0->analog[0].offset.y >= -0.5f) {
        return 0;
    }
    if (globals.player.ControlOff || !(globals.pad0->pressed & k_XPAD_A)) {
        return 0;
    }
    return 1;
}

U32 zMrIncrediblePlayer::LedgeDownCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return globals.pad0->analog1.y > 64 && !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A);
}

U32 zMrIncrediblePlayer::LedgeGrabCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return ledge.state == LedgeState_Grab;
}

U32 zMrIncrediblePlayer::LedgeGrabCB(xAnimTransition* tran, xAnimSingle* anim)
{
    SetJump(NULL);
    if (!has_grabbed_ledge) {
        zEntEvent(this, eEventFirstLedgeGrab);
    }
    pOneLinerSys->Inform(eOL_LEDGE_GRAB, (void*)NULL, -1.0f);
    return 0;
}

U32 zMrIncrediblePlayer::LedgeThrowCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_C);
}

U32 zMrIncrediblePlayer::LedgeThrowGrabCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return ledge_grab_entity != NULL;
}

void zMrIncrediblePlayer::LedgeThrowHandPos(xVec3& pos)
{
    xMat4x3Toworld(&pos, (xMat4x3*)model->Mat, (xVec3*)&model->Mat[left_hand_bone_index + 1].pos);
}

U32 zMrIncrediblePlayer::LedgeDownCB(xAnimTransition* tran, xAnimSingle* anim)
{
    ledge.delay = 0.475f;
    ledge.state = LedgeState_None;
    pOneLinerSys->Inform(eOL_LEDGE_JUMP_DOWN, (void*)NULL, -1.0f);
    return 0;
}

U32 zMrIncrediblePlayer::LedgeJumpUpCB(xAnimTransition* tran, xAnimSingle* anim)
{
    pOneLinerSys->Inform(eOL_LEDGE_JUMP_UP, (void*)NULL, -1.0f);
    ledge.delay = 0.25f;
    ledge.state = LedgeState_None;
    return 0;
}

U32 zMrIncrediblePlayer::LedgeThrowCB(xAnimTransition* tran, xAnimSingle* anim)
{
    ledge.state = LedgeState_NPCGrab;
    return 0;
}

U32 zMrIncrediblePlayer::LedgeGrabUpCB(xAnimTransition* tran, xAnimSingle* anim)
{
    ledge.state = LedgeState_None;
    pOneLinerSys->Inform(eOL_LEDGE_FLIP, (void*)NULL, -1.0f);
    ledge.delay = 1.0f;
    return 0;
}

U32 zMrIncrediblePlayer::LedgeFinishCB(xAnimTransition* tran, xAnimSingle* anim)
{
    extraIdleTimer = 0.0f;
    jumpAttackDelayTimer = 0.0f;
    return 0;
}

#if !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::LedgeDownFinishCB(xAnimTransition* tran, xAnimSingle* anim)
{
    xVec3Init(&frame->vel, 0.0f, -5.5f, 0.0f);
    return LedgeFinishCB(tran, anim);
}
#endif

U32 zMrIncrediblePlayer::LedgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return ledge.flags.tryingLeft && ledge.flags.allowedToMove;
}

U32 zMrIncrediblePlayer::LedgeRightCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return ledge.flags.tryingRight && ledge.flags.allowedToMove;
}

U32 zMrIncrediblePlayer::LedgeLeftCB(xAnimTransition* tran, xAnimSingle* anim)
{
    ledge.state = LedgeState_Left;
    return 0;
}

U32 zMrIncrediblePlayer::LedgeRightCB(xAnimTransition* tran, xAnimSingle* anim)
{
    ledge.state = LedgeState_Right;
    return 0;
}

U32 zMrIncrediblePlayer::LedgeLeftDoneCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return globals.pad0->analog[0].offset.x > -0.5f || !ledge.flags.allowedToMove;
}

U32 zMrIncrediblePlayer::LedgeRightDoneCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return globals.pad0->analog[0].offset.x < 0.5f || !ledge.flags.allowedToMove;
}

U32 zMrIncrediblePlayer::LedgeJumpUpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !globals.player.ControlOff && (globals.pad0->on & k_XPAD_A);
}

U32 zMrIncrediblePlayer::LedgeGoToIdleCB(xAnimTransition* tran, xAnimSingle* anim)
{
    ledge.state = LedgeState_Idle;
    return 0;
}

U32 zMrIncrediblePlayer::LedgeThrowGrabCB(xAnimTransition* tran, xAnimSingle* anim)
{
    grabHolding = true;

    xVec3 dir;
    xVec3Init(&dir, 0.0f, 10.0f, 0.0f);
    tossObject = ledge_grab_entity;
    zCombatDamage(tossObject, zCombatDamageInfo(this, groundThrowDamage, zHS_THROW, zHT_GENERAL, dir,
                                                xVec3::m_Null, xVec3::m_Null));
#if IN_AUG05 || IN_AUG10
    zEntEvent(tossObject, eEventControlOff);
#else
    zEntEvent(this, 0, tossObject, eEventControlOff, NULL, tossObject, tossObject->id);
#endif
    zCombo_Add(1.5f, eComboType_Throw);
    S32 mult = zCombo_GetPowerMult();
    ZPLAYER->GiveIncrediPower(mult * 2, false);

    grabMrIBone = LEFTPALMBONE;
    xVec3Copy(&grabMrIOffset, &LEFTPALMOFFSET);
    grabNPCBone = LEDGE_NPC_BONE;
    xVec3Copy(&grabNPCOffset, &LEDGE_NPC_OFFSET);
    return 0;
}

U32 zMrIncrediblePlayer::LedgeThrowDoneCB(xAnimTransition* tran, xAnimSingle* anim)
{
    xVec3 vel;
    xVec3SMul(&vel, (xVec3*)&model->Mat->at, LEDGE_NPC_TOSS_AT);
    xVec3AddScaled(&vel, (xVec3*)&model->Mat->up, LEDGE_NPC_TOSS_UP);
    xVec3AddScaled(&vel, (xVec3*)&model->Mat->right, LEDGE_NPC_TOSS_LEFT);
    F32 toParam[6] = { vel.x, vel.y, vel.z };
#if IN_AUG05 || IN_AUG10
    zEntEvent(this, tossObject, eEventControlOn, toParam);
#else
    zEntEvent(this, 0, tossObject, eEventControlOn, toParam, tossObject, tossObject->id);
#endif

    grabHolding = false;
    tossObject = NULL;
    return 0;
}
#endif

U32 zMrIncrediblePlayer::HandHurtCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return GetCombat()->hitEnv;
#else
    return GetCombat()->hitEnv && !GetCombat()->hitObject;
#endif
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zMrIncrediblePlayer::GrabBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    U32 animCode;
    if (IsStaticCarry(carry.grabbed)) {
        animCode = zThrowableSystemGetAnimCode(carry.grabbedModelID);
    } else {
        animCode = ((zNPC::common*)carry.grabbed)->get_throw_anim_code();
    }

    for (U32 i = 0; i < state->MultiFile->Count; i++) {
        if (state->MultiFile->Files[i].ID == animCode) {
            state->Data = state->MultiFile->Files[i].File;
            return;
        }
    }
}
#else
void zMrIncrediblePlayer::UpdateCarryAnimCode()
{
    if (IsStaticCarry(carry.grabbed)) {
        carry.animCode = zThrowableSystemGetAnimCode(carry.grabbedModelID);
    } else {
        carry.animCode = ((zNPC::common*)carry.grabbed)->get_throw_anim_code();
    }
}

void zMrIncrediblePlayer::GrabCarryBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    for (U32 i = 0; i < state->MultiFile->Count; i++) {
        if (state->MultiFile->Files[i].ID == carry.animCode) {
            state->Data = state->MultiFile->Files[i].File;
            return;
        }
    }
}
#endif

void zMrIncrediblePlayer::ChargeStandCB(xAnimState* state, xAnimSingle* anim)
{
    if (!Get_chargeStarted()) {
        return;
    }

    zCombat* combat = GetCombat();
    const zAttackTableState* attack = combat->runningAttack;
    if (!attack || attack->state != anim->State->ID) {
        attack = combat->FindAttackState(anim->State->ID);
    }
    if (!attack || anim->Time < attack->climaxTime) {
        return;
    }

#if IN_JUL19
    Set_chargeStarted(false);
#else
    Clear_chargeStarted();
#endif
    F32 interp = (state->Name[17] - '2') / 3.0f;

    xMat4x3 slamMat;
    xVec3Copy(&slamMat.pos, &frame->mat.pos);
    xVec3Inv(&slamMat.up, &frame->mat.at);
    xVec3Copy(&slamMat.right, &frame->mat.right);
    xVec3Copy(&slamMat.at, &frame->mat.up);
    xMat3x3 rot;
    xMat3x3RotY(&rot, 0.1f);
    xMat3x3Mul(&slamMat, &slamMat, &rot);
    xVec3AddScaled(&slamMat.pos, &slamMat.up, -0.3f);
    xVec3 newPos;
    xMat3x3RMulVec(&newPos, &frame->mat, &attack->climaxOffset);
    xVec3AddTo(&slamMat.pos, &newPos);
    xVec3SMulBy(&slamMat.right, 0.25f * interp + 0.25f);
    xVec3SMulBy(&slamMat.at, 0.25f * interp + 0.25f);
    xVec3SMulBy(&slamMat.up, 0.2f * interp + 0.8f);
    zIncrediSlamMgr::StartSlam(slamMat, attack->attackRadius, 0, &zIncrediSlam::default_config, this, false);
}

void zMrIncrediblePlayer::ChargeCrouchCB(xAnimState* state, xAnimSingle* anim)
{
    if (!Get_chargeStarted()) {
        return;
    }

    zCombat* combat = GetCombat();
    const zAttackTableState* attack = combat->runningAttack;
    if (!attack || attack->state != anim->State->ID) {
        attack = combat->FindAttackState(anim->State->ID);
    }
    if (!attack || anim->Time < attack->climaxTime) {
        return;
    }

#if IN_JUL19
    Set_chargeStarted(false);
#else
    Clear_chargeStarted();
#endif
    F32 interp = (state->Name[13] - '2') / 3.0f;

    xMat4x3 slamMat;
    xMat4x3Copy(&slamMat, &frame->mat);
    xVec3 newPos;
    xMat3x3RMulVec(&newPos, &frame->mat, &attack->climaxOffset);
    newPos.y = 0.0f;
    xVec3AddTo(&slamMat.pos, &newPos);
    xVec3SMulBy(&slamMat.right, 0.5f * interp + 0.5f);
    xVec3SMulBy(&slamMat.at, 0.5f * interp + 0.5f);
    xVec3SMulBy(&slamMat.up, 0.2f * interp + 0.8f);
    zIncrediSlamMgr::StartSlam(slamMat, attack->attackRadius, 0, &zIncrediSlam::default_config, ZPLAYER, true);
}

void zMrIncrediblePlayer::ChargeBefore(xAnimPlay* play, xAnimState* state)
{
#if IN_JUL19
    Set_chargeStarted(true);
#else
    Set_chargeStarted();
#endif
}

void zMrIncrediblePlayer::ZipLineMatrixManipulator(xAnimPlay*, xQuat*, xVec3*, S32)
{
}

U32 zMrIncrediblePlayer::ZipLineGrabCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return zipLineState == ZIPLINE_INITIAL;
}

U32 zMrIncrediblePlayer::ZipLineHitDoneCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zip.lean = 1.0f;
    SetJump(NULL);
    return HitCB(tran, anim);
}

U32 zMrIncrediblePlayer::ZipLineCycleCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zip.lean = 1.0f;
    zipLineState = ZIPLINE_MOVING;
#if !IN_JUL19
    Set_collisionOn();
#endif
    return 0;
}

U32 zMrIncrediblePlayer::ZipLineExitFlipCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !zipLine || !zipLine->asset ||
           (zipLineState == ZIPLINE_EXITING && zipLine->asset->dismount_type == 1);
}

U32 zMrIncrediblePlayer::ZipLineExitDropCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return !zipLine || !zipLine->asset ||
           (zipLineState == ZIPLINE_EXITING && zipLine->asset->dismount_type == 0);
}

U32 zMrIncrediblePlayer::ZipSwitchLand(xAnimTransition* tran, xAnimSingle* anim)
{
    return zip.switch_offset.length2() < 0.01f;
}

U32 zMrIncrediblePlayer::ZipSwitchLeft(xAnimTransition* tran, xAnimSingle* anim)
{
    return zip.switch_type == SWITCH_LEFT && SwitchZipLine(frame->mat.pos, -frame->mat.right);
}

#if !IN_JUL19
U32 zMrIncrediblePlayer::ZipSwitchLeftCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zip.switching = SWITCH_LEFT;
#if !IN_AUG05 && !IN_AUG10
    zip.swing_side = 0;
    zip.swing_time = 0.0f;
#endif
    return 0;
}
#endif

U32 zMrIncrediblePlayer::ZipSwitchRight(xAnimTransition* tran, xAnimSingle* anim)
{
    return zip.switch_type == SWITCH_RIGHT && SwitchZipLine(frame->mat.pos, frame->mat.right);
}

#if !IN_JUL19
U32 zMrIncrediblePlayer::ZipSwitchRightCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zip.switching = SWITCH_RIGHT;
#if !IN_AUG05 && !IN_AUG10
    zip.swing_side = 0;
    zip.swing_time = 0.0f;
#endif
    return 0;
}

U32 zMrIncrediblePlayer::ZipSwitchLandedCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zip.switching = SWITCH_NONE;
    zip.timer = 0.0f;
    return 0;
}
#endif

U32 zMrIncrediblePlayer::HangCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    CheckForHangables(tran->BlendRecip);
    return hangObj != NULL;
}

U32 zMrIncrediblePlayer::HangCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (hangObj->hangable->hangableAsset->hangFlags & 0x8) {
        anim->State->UserFlags &= ~0x40;
    } else {
        anim->State->UserFlags |= 0x40;
    }

    if (currAction) {
        zEntEvent(currAction, eEventStop);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        currAction = NULL;
#endif
    }

#if IN_JUL19
    if (!swingCam->started()) {
        zCamAdd(*swingCam, false);
    }
    swingCam->camSwingFlags &= ~k_ZCAMSWING_UNLOCKED;
#else
    if (!swingCam.started()) {
        zCamAdd(swingCam, false);
    }
    swingCam.camSwingFlags &= ~k_ZCAMSWING_UNLOCKED;
#endif

    SetJump(NULL);
    anim->BilinearLerp[0] = 1.0f;
    anim->Blend->BilinearLerp[0] = 1.0f;
    lerpVel = 0.0f;
    zEntEvent(hangObj->hangable, eEventMount);
    return 0;
}

U32 zMrIncrediblePlayer::HangDoneCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return hangObj && ((!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A)) ||
                       !(hangObj->hangable->flags & 0x1));
}

U32 zMrIncrediblePlayer::HangDoneCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zHangableAsset* asset = hangObj->hangable->hangableAsset;
    zHangable_AttachPlayer(NULL);

    xVec3 pivot;
    xMat3x3RMulVec(&pivot, (xMat3x3*)hangObj->object->model->Mat, &asset->pivot);
    xVec3AddTo(&pivot, (xVec3*)&hangObj->object->model->Mat->pos);
    xVec3 disp;
    xVec3Sub(&disp, &hangObj->handle, &pivot);
    xVec3Normalize(&disp, &disp);
    xVec3 cross;
    xVec3Init(&cross, disp.z, 0.0f, -disp.x);
    F32 len = xVec3Normalize(&cross, &cross);
    F32 ang = xasin(len);
    if (disp.y > 0.0f) {
        ang = M_PI - ang;
    }
    xMat3x3 rotMat;
    xMat3x3Rot(&rotMat, &cross, ang);
    xMat3x3Mul(&hangObj->centerMat, (xMat3x3*)hangObj->object->model->Mat, &rotMat);

    lastHang = hangObj;
    lastHangTimer = 1.0f;
    xVec3Init(&frame->vel, 0.0f, 0.0f, 0.0f);
    zEntEvent(hangObj->hangable, eEventDismount);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xSndMgrPlay(swingGrabRelease, xSnd_FOLLOW, NULL, NULL, hangObj->object);
#endif
    hangObj = NULL;

    xVec3Init(&targUp, 0.0f, 1.0f, 0.0f);
    upSpeed = M_PI_4;
#if IN_JUL19
    Set_needStandUpSpeed(true);
    swingCam->camSwingFlags |= k_ZCAMSWING_UNLOCKED;
#else
    Set_needStandUpSpeed();
    swingCam.camSwingFlags |= k_ZCAMSWING_UNLOCKED;
#endif
    SetJump(&swing_jump);
    return 0;
}

void zMrIncrediblePlayer::BulletTimeBefore(xAnimPlay* play, xAnimState* state)
{
    zccombo.setEnabled(true);
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::ActionIsNullCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return currAction == NULL;
}
#endif

U32 zMrIncrediblePlayer::ActionTurnGrabCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!currAction) {
        return 0;
    }
    if (currAction->type != eInteractionTypeTurn) {
        return 0;
    }
    return autoMoveSpeed < 0.5f;
}

U32 zMrIncrediblePlayer::ActionTurnReadyCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerControlOn(CONTROL_OWNER_INTERACTION);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zInteraction_Ready(currAction);
#else
    if (currAction) {
        zInteraction_Ready(currAction);
    }
#endif
    return 0;
}

U32 zMrIncrediblePlayer::ActionTurnIdleCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zTurn*)currAction)->turnState == eTurnStateIdle;
#else
    return !currAction ? 0 : ((zTurn*)currAction)->turnState == eTurnStateIdle;
#endif
}

U32 zMrIncrediblePlayer::ActionTurnLeftCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zTurn*)currAction)->turnState == eTurnStateTurnLeft;
#else
    return !currAction ? 0 : ((zTurn*)currAction)->turnState == eTurnStateTurnLeft;
#endif
}

U32 zMrIncrediblePlayer::ActionTurnRightCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zTurn*)currAction)->turnState == eTurnStateTurnRight;
#else
    return !currAction ? 0 : ((zTurn*)currAction)->turnState == eTurnStateTurnRight;
#endif
}

U32 zMrIncrediblePlayer::ActionTurnReleaseCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zTurn*)currAction)->turnState == eTurnStateReleased;
#else
    return !currAction || ((zTurn*)currAction)->turnState == eTurnStateReleased;
#endif
}

U32 zMrIncrediblePlayer::ActionTurnReleaseCB(xAnimTransition* tran, xAnimSingle* anim)
{
    currAction = NULL;
    return 0;
}

void zMrIncrediblePlayer::LaunchBeforeEnter(xAnimPlay* play, xAnimState* state)
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (!currAction) {
        return;
    }
#endif

    U32 launchType = ((zLaunch*)currAction)->launchAsset->launchType;
    for (U32 i = 0; i < state->MultiFile->Count; i++) {
        if (state->MultiFile->Files[i].ID == launchType) {
            state->Data = state->MultiFile->Files[i].File;
            return;
        }
    }
}

U32 zMrIncrediblePlayer::ActionLaunchIntroCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!currAction) {
        return 0;
    }
    if (currAction->type != eInteractionTypeLaunch) {
        return 0;
    }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (!currAction)
        return 0;
#endif
    if (((zLaunch*)currAction)->launchState == eLaunchStateIntro)
        return 1;
    return 0;
}

U32 zMrIncrediblePlayer::ActionLaunchGrabCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zLaunch* launch = (zLaunch*)currAction;
    launch->launchState = eLaunchStateWindupGrab;
    xVec3Copy((xVec3*)&model->Mat->pos, (xVec3*)&launch->object->model->Mat->pos);
    xMat3x3RotY((xMat3x3*)model->Mat, launch->jumpYaw);
    xMat4x3Copy(&frame->mat, (xMat4x3*)model->Mat);
    zCamGetDefault()->track_target();
    return 0;
}

U32 zMrIncrediblePlayer::ActionLaunchFlingCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zLaunch*)currAction)->launchState == eLaunchStateFlingBegin;
#else
    return !currAction ? 0 : ((zLaunch*)currAction)->launchState == eLaunchStateFlingBegin;
#endif
}

U32 zMrIncrediblePlayer::ActionLaunchQuitCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zLaunch*)currAction)->launchState == eLaunchStateReleased;
#else
    return !currAction || ((zLaunch*)currAction)->launchState == eLaunchStateReleased;
#endif
}

U32 zMrIncrediblePlayer::ActionLaunchQuitCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zCamGetDefault()->track_ground();
    zEntEvent(currAction, eEventFailure);
    zEntEvent(currAction, eEventStop);
    currAction = NULL;
    return 0;
}

U32 zMrIncrediblePlayer::ActionLaunchLiftCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zLaunch_GotoLiftState((zLaunch*)currAction);
    return 0;
}

U32 zMrIncrediblePlayer::ActionLaunchApexCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zLaunch*)currAction)->launchState == eLaunchStateFlungFall;
#else
    return !currAction ? 0 : ((zLaunch*)currAction)->launchState == eLaunchStateFlungFall;
#endif
}

U32 zMrIncrediblePlayer::ActionLaunchLandCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zLaunch*)currAction)->launchState == eLaunchStateFlungLand;
#else
    return !currAction ? 0 : ((zLaunch*)currAction)->launchState == eLaunchStateFlungLand;
#endif
}

U32 zMrIncrediblePlayer::ActionLaunchDoneCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zLaunch* launch = (zLaunch*)currAction;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (launch) {
#endif
        launch->launchState = eLaunchStateReleased;
        zEntEvent(launch, eEventStop);
        currAction = NULL;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    }
#endif
    zCamGetDefault()->track_ground();
    return 0;
}

U32 zMrIncrediblePlayer::ActionLiftGrabCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (!currAction) {
        return 0;
    }
    if (currAction->type != eInteractionTypeLift) {
        return 0;
    }
    return autoMoveSpeed < 0.5f;
}

U32 zMrIncrediblePlayer::ActionLiftStruggleCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerControlOn(CONTROL_OWNER_INTERACTION);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zInteraction_Ready(currAction);
#else
    if (currAction) {
        zInteraction_Ready(currAction);
    }
#endif
    anim->CurrentSpeed = 0.0f;
    return 0;
}

U32 zMrIncrediblePlayer::ActionLiftTossCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zLift*)currAction)->liftState == eLiftStateToss;
#else
    return !currAction ? 0 : ((zLift*)currAction)->liftState == eLiftStateToss;
#endif
}

U32 zMrIncrediblePlayer::ActionLiftDropCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return ((zLift*)currAction)->liftState == eLiftStateDrop || ((zLift*)currAction)->liftState == eLiftStateIdle;
#else
    return !currAction || ((zLift*)currAction)->liftState == eLiftStateDrop ||
           ((zLift*)currAction)->liftState == eLiftStateIdle;
#endif
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::ActionLiftSuccessCB(xAnimTransition* tran, xAnimSingle* anim)
{
    pIncredimeter->set((F32)GetCurrentHitPoints() / GetMaximumHitPoints(),
                       (F32)GetCurrentIncrediPower() / GetMaximumIncrediPower(), 1.0f, false);
    return ActionLiftDoneCB(tran, anim);
}
#endif

U32 zMrIncrediblePlayer::ActionLiftDoneCB(xAnimTransition* tran, xAnimSingle* anim)
{
    currAction = NULL;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    pIncredimeter->set((F32)GetCurrentHitPoints() / GetMaximumHitPoints(),
                       (F32)GetCurrentIncrediPower() / GetMaximumIncrediPower(), 1.0f, false);
#endif
    return 0;
}

U32 zMrIncrediblePlayer::MrITakeDamageCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (hangObj) {
        HangDoneCB(tran, anim);
    }

    if (currAction) {
        zEntEvent(currAction, eEventStop);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        zPlayerControlOn(CONTROL_OWNER_INTERACTION);
#endif
        currAction = NULL;
    }

#if !IN_JUL19
    if (tossObject && grabHolding) {
        if (ledge.state != LedgeState_None) {
            LedgeThrowDoneCB(tran, anim);
        } else {
            GroundTossEndCB(tran, anim);
        }
    } else {
        tossObject = NULL;
        grabHolding = false;
    }

    ledge.state = LedgeState_None;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    StopDodgeBlur();
#endif
    return 0;
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::MrIDeathCB(xAnimTransition* tran, xAnimSingle* anim)
{
    MrITakeDamageCB(tran, anim);
    DeathCB(tran, anim);
    return 0;
}
#endif

U32 zMrIncrediblePlayer::MrILaunchDamageCB(xAnimTransition* tran, xAnimSingle* anim)
{
    if (currentHitType == eHitType_FrontGround) {
        currentHitType = eHitType_FrontAir;
    } else if (currentHitType == eHitType_BackGround) {
        currentHitType = eHitType_BackAir;
    }
    MrITakeDamageCB(tran, anim);
    xVec3Copy(&damageVec, &frame->vel);
    return 0;
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
U32 zMrIncrediblePlayer::MrILandCB(xAnimTransition* tran, xAnimSingle* anim)
{
    ledge.state = LedgeState_None;
    LandCB(tran, anim);
    return 0;
}
#endif

U32 zMrIncrediblePlayer::StartSlamEffectCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zCombat* combat = GetCombat();
    if (combat->runningAttack && combat->runningAttack->hitEffect == zAHE_DOWN_SMASH_HUGE) {
        xMat4x3 slamMat;
        xVec3Copy(&slamMat.pos, &frame->mat.pos);
        xMat3x3SMul(&slamMat, &frame->mat, 0.25f * combat->runningAttack->attackRadius);
        zIncrediSlamMgr::StartSlam(slamMat, combat->runningAttack->attackRadius, combat->runningAttack->damage,
                                   &zIncrediSlam::default_config, ZPLAYER, true);
    }
    return 0;
}

void zMrIncrediblePlayer::SlamFallBefore(xAnimPlay* play, xAnimState* state)
{
#if IN_JUL19
    if (!gInfinitePower) {
        GiveIncrediPower(-GetCurrentIncrediPower(), false);
    }
#endif
    BulletTimeBefore(play, state);
}

#if IN_JUL19
U32 zMrIncrediblePlayer::StopBlurCB(xAnimTransition* tran, xAnimSingle* anim)
{
    dodgeBlurring = false;
    mblur_deactivate();
    return 0;
}
#endif

#if !IN_JUL19
U32 zMrIncrediblePlayer::TurretStartCB(xAnimTransition* tran, xAnimSingle* anim)
{
    DoDrop();
#if IN_AUG05 || IN_AUG10
    dodgeBlurring = false;
    mblur_deactivate();
#else
    StopDodgeBlur();
#endif
    return 0;
}
#endif
