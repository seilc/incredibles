#ifndef ZMRINCREDIBLEPLAYER_H
#define ZMRINCREDIBLEPLAYER_H

#include "zCommonPlayer.h"
#include "zCamSwing.h"
#include "zSplash.h"
#if IN_JUL19
#include "zSlide.h"
#endif

struct xNearFloorPoly;
struct zHangableObject;
struct zShrapnelAsset;
struct zZipLine;
struct zZipLineCam;

namespace x
{
    struct NURBS;
} // namespace x

namespace zNPC
{
    struct friendly;
} // namespace zNPC

enum LedgeState
{
    LedgeState_None,
    LedgeState_JumpInterp,
    LedgeState_Grab,
    LedgeState_Idle,
    LedgeState_Left,
    LedgeState_Right,
    LedgeState_NPCGrab,
    LedgeState_Count,
    LedgeState_ForceSize = FORCEENUMSIZEINT
};

struct LedgeGrabParams
{
    LedgeState state;
    struct
    {
        U8 inLedgeAnim : 1;
        U8 allowedToMove : 1;
        U8 tryingLeft : 1;
        U8 tryingRight : 1;
        U8 foundValidLedge : 1;
        U32 pad : 27;
    } flags;
    F32 delay;
    xVec3 playerToLedge;
    xVec3 player_bound_pos;
    xVec3 grab_position;
    xVec3 flipUpTrans;
};

struct zPlayerCarryInfo
{
    xEnt* grabbed;
    U32 grabbedModelID;
#if !IN_JUL19
    U32 animCode;
#endif
    xEnt* throwTarget;
    xVec3 targetVelocity;
    U32 lerpedIn;
    xMat4x3 spin;
    xQuat startQuat;
#if IN_JUL19
    bool orientToPlayer;
#else
    xQuat endQuat;
    xVec3 objScale;
#endif
    xVec3 physicsTranslation;
#if !IN_JUL19
    F32 radius;
#endif
    xVec3* currentTarget;
    xVec3 targetLastPosition;
    bool dontTarget;
    bool lobAtMe;
#if !IN_JUL19
    bool orientToPlayer;
    bool destroyed;
    bool staticCarry;
#endif
    F32 targetRot;
    F32 startRot;
    U32 grabTarget;
    xVec3 grabOffset;
    F32 grabLerpMin;
    F32 grabLerpMax;
    F32 grabLerpLast;
    U32 grabYclear;
};

enum SwimExitState
{
    SES_NONE,
    SES_WANT_REACH,
    SES_REACHING,
    SES_PULLING,
    SES_PULL_DONE
};

enum ZipLineState
{
    ZIPLINE_NONE,
    ZIPLINE_INITIAL,
    ZIPLINE_GRABBING,
    ZIPLINE_MOVING,
    ZIPLINE_EXITING,
    ZIPLINE_INIT_DEATH,
    ZIPLINE_DEATH
};

enum ZipLineSwitchType
{
    SWITCH_LEFT,
    SWITCH_RIGHT,
    SWITCH_NONE
};

struct zip_data
{
    bool is_hit;
    bool env_damage;
    bool dismount_when_hit;
    x::NURBS* spline;
    xEnt* entity;
    zNPC::friendly* buddy;
    enum
    {
        FORWARD,
        BACKWARD
    } direction;
    xVec3 position;
    xVec3 forward;
    xVec3 switch_offset;
    ZipLineSwitchType switch_type;
#if !IN_JUL19
    ZipLineSwitchType switching;
#endif
    F32 offset;
    S32 swing_side;
    F32 swing_begin;
    F32 swing_time;
    F32 swing;
    F32 u;
    F32 lean;
    F32 lean_center;
    F32 vel;
    F32 accel;
#if !IN_JUL19
    F32 timer;
#endif
};

struct zMrIncrediblePlayer : zCommonPlayer
{
    S32 lastSlickness;
    F32 minVelmag;
    F32 surfDamping;
    S32 surfSlickness;
    F32 surfFriction;
#if IN_JUL19
    F32 unk1164;
    F32 unk1168;
#endif
    U32 surfSticky;
#if IN_JUL19
    xSndGroupHandle hGroupSwimSplash;
    xSndGroupHandle hGroupSwimSplashBig;
#endif
    xSndGroupHandle hGroupSwimExit;
    xSndGroupHandle hGroupSwimAround;
    xSndGroupHandle hGroupSwimIdle;
    iSndHandle hSwimAround;
    iSndHandle hSwimIdle;
    xSndGroupHandle pickupSmall;
    xSndGroupHandle throwSmall;
    xSndGroupHandle pickupMed;
    xSndGroupHandle throwMed;
    xSndGroupHandle pickupLarge;
    xSndGroupHandle throwLarge;
#if IN_JUL19
    // GUESSED NAMES
    zSlide slide;
    zActor actor;
#else
    xSndGroupHandle swingGrabRelease;
    xSndGroupHandle swingForward;
    xSndGroupHandle swingBack;
    LedgeGrabParams ledge;
    xEnt* ledge_grab_entity;
#endif
    U32 crouchMove;
    F32 crouchDRot;
    jump crouch_jump;
#if !IN_JUL19
    F32 lastSwingPhase;
    F32 swingPhase;
#endif
    F32 lerpVel;
#if !IN_JUL19
    F32 ledge_dirt_wait_time;
    F32 ledge_dirt_wait;
    F32 ledge_dirt_time;
    F32 ledge_dirt_drop_time;
    F32 ledge_dirt_emit_remaining1;
    F32 ledge_dirt_emit_remaining2;
    F32 ledge_dirt_offset;
#endif
    U32* atomics_order;
    U32 atomics_count;
    F32 grab_emit_remaining;
    F32 grab_dust_time;
    F32 total_grab_dust_time;
    F32 zipline_emit_remaining;
    bool swimming;
    bool cameraInSwimMode;
    bool has_grabbed_ledge;
    F32 swimLevel;
    S32 swimWalkEnterSplashType;
    S32 swimFallEnterSplashType;
    S32 swimSplashType;
    F32 delayBeforeWalkingDiveSplash;
    jump swim_jump;
    SwimExitState swimExitState;
    U8 swimExitFeedback;
    xVec3 swimExitFeedbackDisp;
    xVec3 swimExitGrabPos;
    F32 swimExitStartAdjust;
    F32 swimExitLastAdjust;
    F32 swimExitTime;
    xVec3 bone_adjust;
    bool crouchRolling;
    bool crouchRunning;
    bool dodgeBlurring;
    F32 crouchRollVelocity;
    F32 crouchRunVelocity;
    zPlayerCarryInfo carry;
    xEnt* grabFound;
    xEnt* tossObject;
    bool grabFailed;
    bool grabUnconscious;
    bool grabHolding;
#if !IN_JUL19
    S32 grabMrIBone;
    xVec3 grabMrIOffset;
#endif
    xVec3 grabTransPerSec;
    F32 grabRotPerSec;
    S32 grabNPCBone;
    xVec3 grabNPCOffset;
    zShrapnelAsset* grabBadGuyShrap;
    ZipLineState zipLineState;
    zZipLine* zipLine;
    F32 zipLineAnimationOffset;
    zZipLineCam* zipLineCam;
#if IN_JUL19
    U8 zipLineOldPen; // GUESSED NAME
#endif
    xVec3 prev_at;
    xVec3 prev_bi_normal;
    F32 x_lean;
    F32 y_lean;
    F32 last_sign;
    zip_data zip;
    zHangableObject* lastHang;
    F32 lastHangTimer;
    zHangableObject* hangObj;
    xMat3x3 hangObjMat;
    F32 hangBlendSpeed;
    F32 hangBlendPercent;
    xVec3 hangInitPos;
    F32 hangInitYaw;
    F32 hangChangeYaw;
#if IN_JUL19
    zCamSwing* swingCam;
#else
    zCamSwing swingCam;
#endif
    S32 groundThrowDamage;
    S32 lightThrowDamage;
    S32 fierceThrowDamage;
    F32 swimRingsEmitted;
    F32 swimPlumesEmitted1;
    F32 swimPlumesEmitted2;
    F32 splashTimerLeft;
    F32 splashBonePosLeftZ0;
    F32 splashBonePosLeftZ1;
    F32 splashBonePosLeftZ2;
    F32 splashTimerRight;
    F32 splashBonePosRightZ0;
    F32 splashBonePosRightZ1;
    F32 splashBonePosRightZ2;
    F32 outOfWaterTimer;
    F32 outOfWaterStartTime;
    F32 outOfWaterPlumesEmitted1;
    F32 outOfWaterPlumesEmitted2;
    F32 outOfWaterPlumesEmitted3;
    F32 outOfWaterPlumesEmitted4;
    F32 outOfWaterPlumesEmitted5;
    F32 outOfWaterPlumesEmitted6;
    SwimEmitter swimEmitter;
    SwimEmitter outOfWaterEmitter;
#if IN_JUL19
    U8 unk16D8[8];
#else
    S32 left_hand_bone_index;
    xEnt* npc_to_grab;
#endif

    virtual void Init(xEntAsset* asset);
    virtual void SceneSetup();
    virtual void BoundUpdate(xVec3* pos);
    virtual bool AllowInteraction(zInteraction* interaction);
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();
#if IN_JUL19
    xEnt* GetGrabbedObject() const { return carry.grabbed; }
#else
    virtual xEnt* GetCarriedEntity() { return carry.grabbed; }
    virtual S32* GetHeadBones();
#endif
    virtual void RenderEffects();
    virtual bool IsSwimming() const;
    virtual void ParseIni();
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);
    virtual bool CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
    virtual F32 InitialDepenetrationVelocity();
#if !IN_JUL19
    virtual xVec3 get_target();
#endif
#if IN_JUL19
    virtual void BreakGrab() { carry.grabbed = NULL; }
    virtual xEnt* Carrying() { return carry.grabbed; }
    virtual xEnt* GetGrabbed() { return carry.grabbed; }
#else
    virtual void BreakGrab();
#endif
    virtual bool DoCriticalCollisionCheck() const;
    virtual const char* GetComboSection(S32 section) const;
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual F32 GetHierarchyMasterRadius() const;
    virtual void AbsControl(F32 x, F32 z, F32 dt);
    virtual S32 SwingUpdate(F32 mag, F32 angle, F32 dt);
    virtual bool AcceptInput(zAttackTableInput input);
#if !IN_JUL19
    virtual void RunAttackFinish(zAttackTableEntry* entry);
#endif

    void Init_Ledge();
    void InitAtomicRenderOrder();
    bool LedgeMove(F32);
    void LedgeTestEnemyAboveNone();
    void LedgeTestEnemyAbove(xEnt*);
    void Update_LedgeTestEnemyAbove(F32);
    bool LedgeTestLandingPosition();
    void HangEndUpdate(F32);
    void Update_Particles(F32);
    void Update_FX(F32);
    void Update_Crouch(F32);
    void Update_PlayerColors();
    void Update_SwimAdjust(F32);
    bool SuperSlamming() const;
    void Update_Swim(F32);
#if IN_JUL19
    void Update_Slide(F32);
#endif
    void Start_DrippingWaterEffect(F32);
    void Update_DrippingWaterEffect(F32);
    bool FindPotentialLedgeOutDist(F32&, const xVec3&, const xVec3&, F32);
    bool FindLowestColumnPoint(xVec3&, F32&, const xVec3&, F32);
    bool CheckSwimJumpEnv(xVec3&);
    void RemoveCarriedObject();
    void Update_GrabObject(F32);
    void Update_GrabUnconsciousObject(F32);
    void Update_ZipLine(F32);
    void ZipLineCheckForSwitch();
    bool SwitchZipLine(const xVec3&, const xVec3&);
    zZipLine* ZipLineCheck();
    void ZipLineAttach(bool);
    void ZipLineAdvance(F32);
    void SetupZipline();
    void Update_ZipLineStateNone(F32);
    void Update_ZipLineStateInitial(F32);
    void Update_ZipLineStateDeath(F32);
    void Update_ZipLineStateInitDeath(F32);
    void Update_ZipLinePosition(F32, bool, bool);
    void Update_ZipLineStateGrabbing(F32);
    void Update_ZipLineCollisions();
    void Update_ZipLineStateMoving(F32);
    bool Update_ZipLineBlendToCharacter(F32);
    void Update_ZipLineStateExiting(F32);
    void CheckForHangables(F32);
    F32 CalcSwingLerp(F32);
    void Update_Ledge(F32);
    bool Update_LedgeHandleDetect(xNearFloorPoly&, xVec3&, xVec3&);
    bool IsCollisionSwimmable() const;
    void TryWhifGrab();
    void TryGrab();
    void DoDrop();
    void DoThrow();
    void DoDestroyGrab();
    void GetThrowTargets();
    void SurfDamageUpdate(F32);
    void StartDodgeBlur();
    void StopDodgeBlur();
    void Move_Crouch(F32);
    U32 SwimCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 NoSwimCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimReachCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 BeachedWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 BeachedRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDownCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchUpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRunCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipBuddyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipBuddyHitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipDeathCheck(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19
    U32 ZipDeathPauseCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 NotZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WasSlidingJumpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 NoSlideCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WasSlidingJumpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimEnterCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 StopBlurCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 CrouchJumpFromAttackCheck(xAnimTransition* tran, xAnimSingle* anim);
    void CrouchRunCB(xAnimState*, xAnimSingle*);
    U32 SwimGrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimFallEnterCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimExitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimReachCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimPullCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimPullDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchJumpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchJumpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchLandCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrIJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrICrouchJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrICrouchCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchFrontCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchLeftCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchBackCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRightCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrIJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrICrouchJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrICrouchCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchFrontCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchLeftCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchBackCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRightCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeEndCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeDelayedFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeDelayedLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeDelayedBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeDelayedRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeDelayedCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeJumpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchDodgeJumpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabThrowCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ThrowNPCLoopCheck(xAnimTransition* tran, xAnimSingle* anim);
    void ThrowNPCLoopState(xAnimState*, xAnimSingle*);
    U32 ThrowNPCLoopCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ThrowNPCEndCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ThrowNPCEndCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabUnconsciousCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WhifHitCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabThrowLight(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabThrowFierce(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabThrowNPCFierce(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryDropCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryHitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HandHurtCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryDeathCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarriedObjectDestroyed(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryHitAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryHitRunCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 PickedUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineLaunchCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillIdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillIdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim);
    void GrabBeforeEnter(xAnimPlay* play, xAnimState* state);
    U32 GrabUnconsciousCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GroundTossCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GroundTossEndCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeUpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    void LedgeThrowHandPos(xVec3&);
#endif
    U32 LedgeDownCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeFinishCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownFinishCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeLeftCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeRightCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeLeftDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeRightDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpUpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGoToIdleCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowGrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HandHurtCheck(xAnimTransition* tran, xAnimSingle* anim);
    void UpdateCarryAnimCode();
    void GrabCarryBeforeEnter(xAnimPlay* play, xAnimState* state);
    void ChargeStandCB(xAnimState*, xAnimSingle*);
    void ChargeCrouchCB(xAnimState*, xAnimSingle*);
    void ChargeBefore(xAnimPlay* play, xAnimState* state);
    void ZipLineMatrixManipulator(xAnimPlay*, xQuat*, xVec3*, S32);
    U32 ZipLineGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineHitDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineCycleCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineExitFlipCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineExitDropCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipSwitchLand(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipSwitchLeft(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipSwitchLeftCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipSwitchRight(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipSwitchRightCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipSwitchLandedCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HangCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HangCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HangDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HangDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    void BulletTimeBefore(xAnimPlay* play, xAnimState* state);
    U32 ActionIsNullCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnReadyCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnIdleCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnReleaseCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnReleaseCB(xAnimTransition* tran, xAnimSingle* anim);
    void LaunchBeforeEnter(xAnimPlay* play, xAnimState* state);
    U32 ActionLaunchIntroCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchGrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchFlingCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchQuitCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchQuitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchLiftCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchApexCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchLandCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftStruggleCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftTossCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftDropCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftSuccessCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrITakeDamageCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrIDeathCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrILaunchDamageCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrILandCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 StartSlamEffectCB(xAnimTransition* tran, xAnimSingle* anim);
    void SlamFallBefore(xAnimPlay* play, xAnimState* state);
    U32 TurretStartCB(xAnimTransition* tran, xAnimSingle* anim);

    static U32 anTurretStartCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->TurretStartCB(tran, anim); }
    static U32 anActionLiftDoneCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLiftDoneCB(tran, anim); }
    static U32 anActionLiftDropCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLiftDropCheck(tran, anim); }
    static U32 anActionLiftTossCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLiftTossCheck(tran, anim); }
    static U32 anActionLiftStruggleCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLiftStruggleCB(tran, anim); }
    static U32 anActionLiftGrabCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLiftGrabCheck(tran, anim); }
    static U32 anActionLaunchDoneCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchDoneCB(tran, anim); }
    static U32 anActionLaunchQuitCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchQuitCB(tran, anim); }
    static U32 anActionLaunchQuitCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchQuitCheck(tran, anim); }
    static U32 anActionLaunchLandCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchLandCheck(tran, anim); }
    static U32 anActionLaunchApexCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchApexCheck(tran, anim); }
    static U32 anActionLaunchLiftCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchLiftCB(tran, anim); }
    static U32 anActionLaunchFlingCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchFlingCheck(tran, anim); }
    static U32 anActionLaunchGrabCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchGrabCB(tran, anim); }
    static U32 anActionLaunchIntroCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLaunchIntroCheck(tran, anim); }
    static U32 anActionTurnReleaseCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionTurnReleaseCB(tran, anim); }
    static U32 anActionTurnReleaseCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionTurnReleaseCheck(tran, anim); }
    static U32 anActionTurnLeftCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionTurnLeftCheck(tran, anim); }
    static U32 anActionTurnRightCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionTurnRightCheck(tran, anim); }
    static U32 anActionTurnIdleCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionTurnIdleCheck(tran, anim); }
    static U32 anActionTurnReadyCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionTurnReadyCB(tran, anim); }
    static U32 anActionTurnGrabCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionTurnGrabCheck(tran, anim); }
    static U32 anHangDoneCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->HangDoneCB(tran, anim); }
    static U32 anHangDoneCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->HangDoneCheck(tran, anim); }
    static U32 anHangCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->HangCB(tran, anim); }
    static U32 anHangCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->HangCheck(tran, anim); }
    static U32 anZipDeathCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipDeathCheck(tran, anim); }
    static U32 anZipLineHitDoneCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipLineHitDoneCB(tran, anim); }
    static U32 anZipBuddyHitCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipBuddyHitCB(tran, anim); }
    static U32 anZipLineExitDropCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipLineExitDropCheck(tran, anim); }
    static U32 anZipLineExitFlipCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipLineExitFlipCheck(tran, anim); }
    static U32 anZipSwitchRightCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipSwitchRightCB(tran, anim); }
    static U32 anZipSwitchRight(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipSwitchRight(tran, anim); }
    static U32 anZipSwitchLandedCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipSwitchLandedCB(tran, anim); }
    static U32 anZipSwitchLand(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipSwitchLand(tran, anim); }
    static U32 anZipSwitchLeftCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipSwitchLeftCB(tran, anim); }
    static U32 anZipSwitchLeft(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipSwitchLeft(tran, anim); }
    static U32 anMrITakeDamageCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrITakeDamageCB(tran, anim); }
    static U32 anZipLineLaunchCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipLineLaunchCheck(tran, anim); }
    static U32 anZipLineCycleCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipLineCycleCB(tran, anim); }
    static U32 anZipBuddyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipBuddyCheck(tran, anim); }
    static U32 anZipLineGrabCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipLineGrabCheck(tran, anim); }
    static U32 anSwimExitCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimExitCB(tran, anim); }
    static U32 anNoSwimCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->NoSwimCheck(tran, anim); }
    static U32 anBeachedRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->BeachedRunNormalCheck(tran, anim); }
    static U32 anBeachedWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->BeachedWalkNormalCheck(tran, anim); }
    static U32 anCrouchUpCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchUpCheck(tran, anim); }
    static U32 anCrouchDownCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDownCheck(tran, anim); }
    static U32 anMrILaunchDamageCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrILaunchDamageCB(tran, anim); }
    static U32 anCarryDeathCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CarryDeathCB(tran, anim); }
    static U32 anCarryDropCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CarryDropCB(tran, anim); }
    static U32 anSwimPullDoneCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimPullDoneCB(tran, anim); }
    static U32 anSwimPullCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimPullCB(tran, anim); }
    static U32 anSwimReachCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimReachCB(tran, anim); }
    static U32 anSwimReachCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimReachCheck(tran, anim); }
    static U32 anSwimFallEnterCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimFallEnterCB(tran, anim); }
    static U32 anSwimCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimCheck(tran, anim); }
    static U32 anStartSlamEffectCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->StartSlamEffectCB(tran, anim); }
    static U32 anHandHurtCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->HandHurtCB(tran, anim); }
    static U32 anHandHurtCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->HandHurtCheck(tran, anim); }
    static U32 anCarryHitCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CarryHitCB(tran, anim); }
    static U32 anGrabKillCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabKillCB(tran, anim); }
    static U32 anGrabKillRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabKillRunEnemyCheck(tran, anim); }
    static U32 anGrabKillRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabKillRunNormalCheck(tran, anim); }
    static U32 anGrabKillWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabKillWalkEnemyCheck(tran, anim); }
    static U32 anGrabKillWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabKillWalkNormalCheck(tran, anim); }
    static U32 anGrabKillIdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabKillIdleEnemyCheck(tran, anim); }
    static U32 anGrabKillIdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabKillIdleNormalCheck(tran, anim); }
    static U32 anLedgeGoToIdleCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeGoToIdleCB(tran, anim); }
    static U32 anLedgeThrowDoneCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeThrowDoneCB(tran, anim); }
    static U32 anLedgeThrowGrabCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeThrowGrabCB(tran, anim); }
    static U32 anLedgeThrowGrabCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeThrowGrabCheck(tran, anim); }
    static U32 anLedgeThrowCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeThrowCB(tran, anim); }
    static U32 anLedgeThrowCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeThrowCheck(tran, anim); }
#if !IN_JUL19
    static U32 anLedgeGrabCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeGrabCB(tran, anim); }
    static U32 anLedgeGrabCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeGrabCheck(tran, anim); }
#endif
    static U32 anLedgeJumpUpCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeJumpUpCB(tran, anim); }
    static U32 anLedgeJumpUpCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeJumpUpCheck(tran, anim); }
    static U32 anLedgeRightDoneCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeRightDoneCheck(tran, anim); }
    static U32 anLedgeLeftDoneCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeLeftDoneCheck(tran, anim); }
    static U32 anLedgeRightCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeRightCB(tran, anim); }
    static U32 anLedgeRightCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeRightCheck(tran, anim); }
    static U32 anLedgeLeftCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeLeftCB(tran, anim); }
    static U32 anLedgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeLeftCheck(tran, anim); }
    static U32 anLedgeDownCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeDownCB(tran, anim); }
    static U32 anLedgeDownCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeDownCheck(tran, anim); }
    static U32 anLedgeGrabUpCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeGrabUpCB(tran, anim); }
    static U32 anLedgeUpCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeUpCheck(tran, anim); }
    static U32 anGroundTossEndCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GroundTossEndCB(tran, anim); }
    static U32 anGroundTossCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GroundTossCB(tran, anim); }
    static U32 anGrabThrowNPCFierce(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabThrowNPCFierce(tran, anim); }
    static U32 anThrowNPCEndCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ThrowNPCEndCB(tran, anim); }
    static U32 anThrowNPCEndCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ThrowNPCEndCheck(tran, anim); }
    static U32 anThrowNPCLoopCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ThrowNPCLoopCB(tran, anim); }
    static U32 anThrowNPCLoopCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ThrowNPCLoopCheck(tran, anim); }
    static U32 anGrabThrowCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabThrowCB(tran, anim); }
    static U32 anGrabThrowFierce(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabThrowFierce(tran, anim); }
    static U32 anGrabThrowLight(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabThrowLight(tran, anim); }
    static U32 anGrabDoneCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabDoneCB(tran, anim); }
    static U32 anPickedUpCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->PickedUpCB(tran, anim); }
    static U32 anGrabCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabCB(tran, anim); }
    static U32 anWhifHitCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->WhifHitCheck(tran, anim); }
    static U32 anGrabCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabCheck(tran, anim); }
    static U32 anGrabUnconsciousCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabUnconsciousCB(tran, anim); }
    static U32 anGrabUnconsciousCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabUnconsciousCheck(tran, anim); }
#if !IN_JUL19
    static U32 anLedgeFinishCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeFinishCB(tran, anim); }
#endif
    static U32 anCrouchDodgeJumpCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeJumpCB(tran, anim); }
    static U32 anCrouchDodgeJumpCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeJumpCheck(tran, anim); }
    static U32 anCrouchDodgeEndCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeEndCB(tran, anim); }
    static U32 anCrouchDodgeCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeCB(tran, anim); }
    static U32 anCrouchDodgeRightCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeRightCheck(tran, anim); }
    static U32 anCrouchDodgeBackCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeBackCheck(tran, anim); }
    static U32 anCrouchDodgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeLeftCheck(tran, anim); }
    static U32 anCrouchDodgeFrontCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeFrontCheck(tran, anim); }
    static U32 anCrouchRightCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchRightCombatCheck(tran, anim); }
    static U32 anCrouchBackCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchBackCombatCheck(tran, anim); }
    static U32 anCrouchLeftCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchLeftCombatCheck(tran, anim); }
    static U32 anCrouchFrontCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchFrontCombatCheck(tran, anim); }
    static U32 anCrouchDodgeDelayedCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeDelayedCB(tran, anim); }
    static U32 anCrouchDodgeDelayedRightCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeDelayedRightCheck(tran, anim); }
    static U32 anCrouchDodgeDelayedBackCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeDelayedBackCheck(tran, anim); }
    static U32 anCrouchDodgeDelayedLeftCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeDelayedLeftCheck(tran, anim); }
    static U32 anCrouchDodgeDelayedFrontCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchDodgeDelayedFrontCheck(tran, anim); }
    static U32 anCrouchJumpCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchJumpCB(tran, anim); }
    static U32 anCrouchJumpCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchJumpCheck(tran, anim); }
    static U32 anCrouchLandCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchLandCheck(tran, anim); }
    static U32 anMrICrouchCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrICrouchCombatCheck(tran, anim); }
    static U32 anMrIJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrIJumpCombatCheck(tran, anim); }
    static U32 anCrouchRunCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchRunCheck(tran, anim); }
    static U32 anCrouchRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchRunEnemyCheck(tran, anim); }
    static U32 anCrouchRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchRunNormalCheck(tran, anim); }
    static void anChargeStandCB(xAnimState* state, xAnimSingle* anim, void* object) { ((zMrIncrediblePlayer*)object)->ChargeStandCB(state, anim); }
    static void anChargeBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zMrIncrediblePlayer*)object)->ChargeBefore(play, state); }
    static void anChargeCrouchCB(xAnimState* state, xAnimSingle* anim, void* object) { ((zMrIncrediblePlayer*)object)->ChargeCrouchCB(state, anim); }
    static void anBulletTimeBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zMrIncrediblePlayer*)object)->BulletTimeBefore(play, state); }
    static void anSlamFallBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zMrIncrediblePlayer*)object)->SlamFallBefore(play, state); }
    static void anLaunchBeforeEnter(xAnimPlay* play, xAnimState* state, void* object) { ((zMrIncrediblePlayer*)object)->LaunchBeforeEnter(play, state); }
    static void anZipLineMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount) { ((zMrIncrediblePlayer*)play->Object)->ZipLineMatrixManipulator(play, quat, tran, boneCount); }
    static void anCrouchRunCB(xAnimState* state, xAnimSingle* anim, void* object) { ((zMrIncrediblePlayer*)object)->CrouchRunCB(state, anim); }
    static void anThrowNPCLoopState(xAnimState* state, xAnimSingle* anim, void* object) { ((zMrIncrediblePlayer*)object)->ThrowNPCLoopState(state, anim); }
    static void anGrabCarryBeforeEnter(xAnimPlay* play, xAnimState* state, void* object) { ((zMrIncrediblePlayer*)object)->GrabCarryBeforeEnter(play, state); }
    static U32 anActionLiftSuccessCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionLiftSuccessCB(tran, anim); }
    static U32 anActionIsNullCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ActionIsNullCheck(tran, anim); }
    static U32 anMrIDeathCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrIDeathCB(tran, anim); }
    static U32 anCarryHitRunCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CarryHitRunCheck(tran, anim); }
    static U32 anCarryHitAnyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CarryHitAnyCheck(tran, anim); }
    static U32 anSwimGrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimGrabDestroyCB(tran, anim); }
    static U32 anCrouchRightCarryCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchRightCarryCheck(tran, anim); }
    static U32 anCrouchBackCarryCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchBackCarryCheck(tran, anim); }
    static U32 anCrouchLeftCarryCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchLeftCarryCheck(tran, anim); }
    static U32 anCrouchFrontCarryCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchFrontCarryCheck(tran, anim); }
    static U32 anMrICrouchCarryCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrICrouchCarryCheck(tran, anim); }
    static U32 anMrICrouchJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrICrouchJumpCarryCheck(tran, anim); }
    static U32 anMrIJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrIJumpCarryCheck(tran, anim); }
    static U32 anCarriedObjectDestroyed(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CarriedObjectDestroyed(tran, anim); }
    static U32 anLedgeDownFinishCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->LedgeDownFinishCB(tran, anim); }
    static U32 anMrILandCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrILandCB(tran, anim); }
    static U32 anMrICrouchJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->MrICrouchJumpCombatCheck(tran, anim); }
    static void anGrabBeforeEnter(xAnimPlay* play, xAnimState* state, void* object) { ((zMrIncrediblePlayer*)object)->GrabBeforeEnter(play, state); }
    static U32 anGrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->GrabDestroyCB(tran, anim); }
    static U32 anCrouchJumpFromAttackCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->CrouchJumpFromAttackCheck(tran, anim); }
#if IN_JUL19
    static U32 anStopBlurCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->StopBlurCB(tran, anim); }
    static U32 anZipDeathPauseCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipDeathPauseCheck(tran, anim); }
    static U32 anNotZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->NotZipDuckCheck(tran, anim); }
    static U32 anZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->ZipDuckCheck(tran, anim); }
    static U32 anSwimEnterCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->SwimEnterCB(tran, anim); }
    static U32 anWasSlidingJumpCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->WasSlidingJumpCB(tran, anim); }
    static U32 anWasSlidingJumpCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->WasSlidingJumpCheck(tran, anim); }
    static U32 anNoSlideCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zMrIncrediblePlayer*)object)->NoSlideCheck(tran, anim); }
#endif
};

#endif
