#ifndef ZCOMMONPLAYER_H
#define ZCOMMONPLAYER_H

#include "zPlayer.h"
#include "zGlobals.h"

struct pointer_asset;
struct zParEmitter;
struct xHierarchyBoundInitData;
struct zSurfAssetIN;
class zKaboomMinigame;

namespace xRumble
{
    struct effect;
} // namespace xRumble

#if IN_JUL19
struct zCommonPlayer;

struct jump_ledge : jump
{
    virtual bool Check();
    virtual void Init(zCommonPlayer* p, const char* n);

    bool ShouldCheckLedge();

    F32 check_delay; // GUESSED NAME
};
#endif

// zCommonPlayer::MoveInfo
// GUESSED NAMES
#define k_MOVEINFO_IDLE 0x1
#define k_MOVEINFO_WALK 0x2
#define k_MOVEINFO_RUN 0x4
#define k_MOVEINFO_SNEAK 0x8

struct zCommonPlayer : zPlayer
{
    enum HitType
    {
        eHitType_None = -1,
        eHitType_BackGround,
        eHitType_FrontGround,
        eHitType_BackAir,
        eHitType_FrontAir
    };

    struct FootLockInfo
    {
        xVec3 offset;
        S32 bone;
        xVec3 lockPos;
    };

    class StepFX
    {
        friend struct zCommonPlayer;

        struct zFootstepDetect
        {
            xVec3 last_emit_position;
            bool was_lifted;
        };

        class zDecalEmitterList;

        zSurfAssetIN* currentSurface;
        zSurfAssetIN* lastSurface;
        F32 lastSurfaceTime;
        zFootstepDetect footsteps[2];
        zDecalEmitterList* decals;

    public:
        struct zDecalEmitterWithID;

        void Init_StepFX();
        void Update_StepFXLeaveCurrentSurface();
        zSurfAssetIN* Update_StepFXGetNewSurface(zCommonPlayer* player);
        void Update_StepFXUpdateLastSurface(F32 dt);
        void Update_StepFXSurfaces(F32 dt, zCommonPlayer* player);
        void Update_StepFX(F32 dt, U32 leftAnkleIndex, U32 leftToeIndex, U32 rightAnkleIndex, U32 rightToeIndex, zCommonPlayer* player);
        bool Update_StepFXDetect(F32 dt, zFootstepDetect& footstep, const xVec3& anklePos, const xVec3& toePos, zCommonPlayer* player);
        void Update_StepFXEmit(F32 dt, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& plane, xSndGroupHandle sound, zParEmitter* emitter, zDecalEmitterWithID* decal, zCommonPlayer* player);
    };

    struct Point
    {
        F32 value;
        F32 time;
    };

    struct MoveSupressParams
    {
        Point points[3];
        bool pointsInitialized[3];
        bool verified_init;
        U32 num_segments;
        F32 cur_time;
        F32 cur_supression;
    };

    enum AutoMoveMode
    {
        eAutoMoveOff,
        eAutoMoveMoving,
        eAutoMoveInterp
    };

    bool has_picked_up_incredimeter;
#if IN_JUL19
    bool has_grabbed_ledge;
#else
    bool has_picked_up_health;
#endif
    bool has_grabbed_zipline;
    zTurret* turret;
    zKaboomMinigame* kaboomMinigame;
    F32 upSpeed;
    F32 upDist;
    xVec3 targUp;
    xVec3 currUp;
    xVec3 lastAxis;
    xMat4x3 rootMat;
    F32 stickFlickMinTimer;
    F32 stickFlickMaxTimer;
    F32 stickFlickAngle;
    F32 stickFlickUnit[2];
#if IN_JUL19
    F32 ledge_dirt_wait_time;
    F32 ledge_dirt_wait;
    F32 ledge_dirt_time;
    F32 ledge_dirt_drop_time;
    F32 ledge_dirt_emit_remaining1;
    F32 ledge_dirt_emit_remaining2;
    F32 ledge_dirt_offset;
#endif

protected:
    F32 collisionMasterRadius;

public:
    jump normal_jump;
    jump slide_jump;
    jump swing_jump;
#if IN_JUL19
    // GUESSED NAMES
    jump_ledge ledge_up_jump;
    jump_ledge ledge_away_jump;
#endif

protected:
    F32 surfAccelWalk;
    F32 surfAccelRun;
    F32 surfDecelIdle;
    F32 surfDecelSkid;
    F32 surfSlickRatio;
    F32 surfSlickTimer;
    F32 surfPeakRatio;
    F32 surfMaxSpeed;
    F32 surfSlipTimer;
    xRumble::effect** damageRumbles;
    xRumble::effect** attackRumbles;
    F32 dust_emit_time;
    F32 dust_time;
    F32 dust_emit_remaining;
    F32 smoke_emit_increment;
    F32 max_smoke_emit_time;
    F32 smoke_emit_timer;
    F32 smoke_emit_remaining;
    F32 smoke_offset;
    FootLockInfo leftFoot;
    FootLockInfo rightFoot;

public:
    StepFX stepfx;
    zAttackTableEntry* comboEntries;
    zAttackTableInput comboWorkingInput;
    zAttackTableEntry* comboWaitAnimation;
    zAttackTableTransition* comboTransitions;
    zAttackTableTransition* comboWaitTransition;
    xAnimState* comboCurrentState;
    F32 powerToTake;
    S16 incrediPower;
    U16 comboSectionStart;
    U16 comboSectionCount;
    U16 attackTableStateCount;
#if IN_JUL19
    F32 comboRunDelayTimer;
    F32 jumpAttackDelayTimer;
#endif
    zAttackTableState* attackTableStates;
    zAttackTableSection* comboSections[8];
    S32 comboCount;

private:
    F32 hangTimer;
    F32 last_dt;
#if !IN_JUL19
    F32 comboRunDelayTimer;

protected:
    F32 jumpAttackDelayTimer;
#endif

public:
    HitType currentHitType;
    xVec3 damageVec;
    F32 hitTimer;
    S32 hitJuggleCount;
#if IN_JUL19
    // GUESSED NAMES
    xVec3 ledgeIdleTran;
    F32 ledgeUpForward;
    xVec3 ledgeUpTran[120];
    S32 ledgeUpTranCount;
    F32 ledgeTimer;

    struct
    {
        // GUESSED NAMES, except playerToLedge
        F32 characterHeight;
        F32 characterForward;
        xVec3 playerToLedge;
        S32 shimmyDir;
        F32 shimmySpeed;
        xVec3 flipUpStart;
        F32 turnTime;
        F32 flipUpTime;

        // GUESSED NAMES, except delay, grab_position
        F32 delay;
        F32 flipUpForward;
        xVec3 startPos;
        xVec3 grab_position;
        xVec3 landPos;
        F32 startYaw;
        F32 endYaw;
        xVec3 animPos;

        U16 allowedToMove;
        bool inLedgeAnim;
        bool landingValid; // GUESSED NAME
        bool foundValidLedge;
    } ledge;
    F32 ledgeAwayJumpHorizontalSpeed; // GUESSED NAME
    xEnt* ledge_grab_entity;
#endif

private:
    MoveSupressParams move_supress;

public:
    zInteraction* currAction;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    F32 walkToActionTimer;
#endif
    F32 autoMoveSpeed;
    AutoMoveMode autoMoveMode;
    F32 autoMoveDist;
    pointer_asset* autoMovePointer;
    xBase* autoMoveSender;
    F32 lockTurnTimer;
    xEnt* attackAimTarget;
    F32 extraAttackVel;
    F32 extraIdleTimer;
#if IN_JUL19
    F32 idleAnimationTimer;
#endif
    F32 walkLerp;
    S16 defaultMaxHitpoints;

private:
    U8 speed;
    static const S32 numTriggeredAnims = 4;
    xAnimState* triggeredAnims[numTriggeredAnims];
    U8 triggeredAnimIndex;
    xBase* triggeredAnimSender;

public:
    U32 uCommonPlayerFlags;

private:
    xMat4x3 playerAbsMat;
    xVec3 lastFloorNorm;
    F32 maxVelmag;
    F32 leanLerp;
    F32 moveSpeedNormal[6];
    F32 moveSpeedJump[6];
    F32 moveSpeedCrouch[6];
    F32 moveSpeedCrouchJump[6];
    F32 moveSpeedSwim[6];
    F32 moveSpeedSlideStop[6];
    F32 moveSpeedSneak[6];
    F32 normalTurnFactor;
    F32 attackTurnFactor;
    F32 crouchTurnFactor;
    F32 swimTurnFactor;
    F32 airTurnFactor;
    F32 stoppedTurnSpeedUp;
    F32 animWalk[3];
    F32 animRun[3];
    F32 animCrouch[3];
    F32 animSwim[3];
    U32 landHint;
    struct
    {
        S16 incrediPower;
    } checkpoint;
    bool shouldTurnToFace;
    bool allowTurnToFaceAbort;
    F32 turnToFaceAngle;
    F32 turnToFaceSpeed;
    F32 lastMag;
    F32 lastAngle;
    F32 moveAcceleration;
    F32 moveDeceleration;
    F32 runTimer;
    F32 minimumRunTime;
    F32 turnInPlaceTimer;
    F32 stickMagnitude;
    F32 stickAngle;
    mutable F32 facingAngle;
    mutable bool facingAngleValid;
    bool useThrowTarget;
    xVec3 throwTarget;
    F32 skidStopDeceleration;
    F32 skidStopDecelTime;
    F32 skidStopLerpTime;
#if IN_JUL19
protected:
    S32 left_hand_bone_index;
    xEnt* npc_to_grab;
#endif

public:
    xModelInstance* GetAtomic(S32 atomic);
    void GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray);
    void GetBoneDir(xVec3* result, S32 index, const xVec3* dir, xMat4x3* matArray);
    bool IsStaticCarry(xEnt* carried);

    void setThrowTarget(const xVec3* target)
    {
        useThrowTarget = (target != NULL);
        if (useThrowTarget) {
            throwTarget = *target;
        }
    }

#if IN_JUL19
    void Init_Ledge();
    bool LedgeMove(F32 dt);
    void LedgeTestEnemyAboveNone();
    void LedgeTestEnemyAbove(xEnt* enemy);
    void Update_LedgeTestEnemyAbove(F32 dt);
    bool LedgeTestLandingPosition(F32 dt);
    void Update_Ledge(F32 dt);
    void Update_LedgeFlipUp(F32 dt);
    bool Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3& horizontalDirection);
    void Update_MiscDamage(F32 dt);
    void LedgeMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeJumpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeGrabMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeDownMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void LedgeUpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    U32 LedgeUpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpAwayCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpAwayCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeLeftDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeRightDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpUpCheck(xAnimTransition* tran, xAnimSingle* anim);

    static void anLedgeMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeJumpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeJumpMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeGrabMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeGrabMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeDownMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeDownMatrixManipulator(play, quat, tran, bone); }
    static void anLedgeUpMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone) { ((zCommonPlayer*)play->Object)->LedgeUpMatrixManipulator(play, quat, tran, bone); }
    ANIM_CALLBACK(zCommonPlayer, LedgeUpCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpAwayCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeDownCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowGrabCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeDownCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpUpCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpAwayCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeThrowDoneCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeGrabUpCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeLeftCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeLeftDoneCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeRightCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeRightDoneCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpUpCheck)

    void LedgeThrowHandPos(xVec3& pos);
    xEnt* GetLedgeThrownNPC() { return npc_to_grab; }
    void NPCLedgeThrown() { npc_to_grab = NULL; }
    U32 LedgeGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeFinishCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeJumpAwayDoneCB(xAnimTransition* tran, xAnimSingle* anim);
#endif

    virtual void Init(xEntAsset* asset);
    virtual void SceneSetup();
    virtual void Reset();
    void RumbleForDamage(S32 damage);
#if IN_JUL19
    virtual void AttackHit();
#else
    virtual void AttackHit(bool);
#endif
    virtual void Update(F32 dt);
    void SurfDamageCheck(F32 dt);
    void Update_UpVector(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Render();
    virtual void RenderCustomUI();
    virtual void PostRenderCleanup();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    bool GotoInteraction(zInteraction* action, pointer_asset* pointer);
#if !IN_JUL19
    void StopInteraction(zInteraction* action);
#endif
    void FindAttackAimTarget();
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void StoreCheckPoint();
    virtual void LoadCheckPoint();
#if IN_JUL19
    virtual void SetTakeDamage(bool takeDamage);
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    virtual F32 get_invincibility_time();
#endif
#if IN_JUL19
    virtual bool CanTakeDamage() const;
#else
    virtual bool CanTakeDamage() const { return globals.player.g.TakeDamage != 0; }
#endif
    virtual S16 GetCurrentIncrediPower() const { return incrediPower; }
    virtual S16 GetMaximumIncrediPower() const { return 100; }
    virtual void TakeIncrediPower(F32 points) { powerToTake -= points; }
    virtual S32 EnvCollision(xSweptSphere* sphere, xEnv*);
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    bool IsBadlyHurt() const { return GetCombat()->currentHitPoints <= GetCombat()->maximumHitPoints / 4; }
#if IN_JUL19
    virtual bool GiveHealth(S32 hitPoints);
#else
    virtual void GiveHealth(S32 hitPoints, bool from_pickup);
#endif
    virtual void ResetHealth();
    virtual bool NeedsHealth() const;
    virtual bool NeedsIncrediPower() const;
    F32 GetCurrentCharge();
    virtual void GiveIncrediPower(S16 amount, bool from_pickup);
    virtual bool IsVisible() const { return true; }
    virtual void BreakGrab() {}
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    virtual xEnt* Carrying() { return NULL; }
#endif
    virtual zTurret* GetTurret() const { return turret; }
    S32 GetSpeed() const { return speed; }
    void DisableGravity(bool gravityDisabled) { if (gravityDisabled) Set_gravityDisabled(); else Clear_gravityDisabled(); }

    U32 HitFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LaunchFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LaunchBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitEitherFrontCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitEitherBackCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitRunCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitLandCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 DeathCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 InfiniteFallDeathCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 DeathCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ControlOffCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpFallCheck(xAnimTransition* tran, xAnimSingle* anim);
    void IdleBeforeHandler12(xAnimPlay* play, xAnimState* state);
    void IdleBeforeHandler3(xAnimPlay* play, xAnimState* state);
    void IdleBeforeHandler4(xAnimPlay* play, xAnimState* state);
    void IdleBeforeHandler(xAnimPlay* play, xAnimState* state, xAnimFile** extras, U32 extraCount);
    U32 IdleAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleNormalStopCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleEnemyStopCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 IdleStopCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 InactiveCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 InactiveCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MoveAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WalkAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 RunAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 RunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 RunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 SlipCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AnyMoveCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AnyStopCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandWalkCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandRunCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandDeadCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandCheck(xAnimTransition* tran, xAnimSingle* anim);
    void LandBeforeEnter(xAnimPlay* play, xAnimState* state);
    U32 FallCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 JumpSpringCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 TriggeredAnimCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 TriggeredAnimDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LandCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 TurretStartCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 TurretEndCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AttackTableCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 AttackTableCB(xAnimTransition* tran, xAnimSingle* anim);

    ANIM_CALLBACK(zCommonPlayer, HitFrontCheck)
    ANIM_CALLBACK(zCommonPlayer, HitBackCheck)
    ANIM_CALLBACK(zCommonPlayer, LaunchFrontCheck)
    ANIM_CALLBACK(zCommonPlayer, LaunchBackCheck)
    ANIM_CALLBACK(zCommonPlayer, HitEitherFrontCheck)
    ANIM_CALLBACK(zCommonPlayer, HitEitherBackCheck)
    ANIM_CALLBACK(zCommonPlayer, HitAnyCheck)
    ANIM_CALLBACK(zCommonPlayer, HitRunCheck)
    ANIM_CALLBACK(zCommonPlayer, HitDoneCheck)
    ANIM_CALLBACK(zCommonPlayer, HitLandCB)
    ANIM_CALLBACK(zCommonPlayer, HitCB)
    ANIM_CALLBACK(zCommonPlayer, DeathCheck)
#if !IN_JUL19
    ANIM_CALLBACK(zCommonPlayer, InfiniteFallDeathCheck)
#endif
    ANIM_CALLBACK(zCommonPlayer, DeathCB)
    ANIM_CALLBACK(zCommonPlayer, ControlOffCheck)
    ANIM_CALLBACK(zCommonPlayer, JumpFallCheck)
    ANIM_BEFORE_ENTER(zCommonPlayer, IdleBeforeHandler12)
    ANIM_BEFORE_ENTER(zCommonPlayer, IdleBeforeHandler3)
    ANIM_BEFORE_ENTER(zCommonPlayer, IdleBeforeHandler4)
    ANIM_CALLBACK(zCommonPlayer, IdleAnyCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleNormalCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleEnemyCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleNormalStopCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleEnemyStopCheck)
    ANIM_CALLBACK(zCommonPlayer, IdleCB)
    ANIM_CALLBACK(zCommonPlayer, IdleStopCB)
    ANIM_CALLBACK(zCommonPlayer, InactiveCheck)
    ANIM_CALLBACK(zCommonPlayer, InactiveCB)
    ANIM_CALLBACK(zCommonPlayer, MoveAnyCheck)
    ANIM_CALLBACK(zCommonPlayer, WalkNormalCheck)
    ANIM_CALLBACK(zCommonPlayer, WalkEnemyCheck)
    ANIM_CALLBACK(zCommonPlayer, RunNormalCheck)
    ANIM_CALLBACK(zCommonPlayer, RunEnemyCheck)
    ANIM_CALLBACK(zCommonPlayer, SlipCheck)
    ANIM_CALLBACK(zCommonPlayer, AnyMoveCheck)
    ANIM_CALLBACK(zCommonPlayer, AnyStopCheck)
    ANIM_CALLBACK(zCommonPlayer, JumpCheck)
    ANIM_CALLBACK(zCommonPlayer, JumpCB)
    ANIM_CALLBACK(zCommonPlayer, LandWalkCheck)
    ANIM_CALLBACK(zCommonPlayer, LandRunCheck)
    ANIM_CALLBACK(zCommonPlayer, LandDeadCheck)
    ANIM_CALLBACK(zCommonPlayer, LandCheck)
    ANIM_BEFORE_ENTER(zCommonPlayer, LandBeforeEnter)
    ANIM_CALLBACK(zCommonPlayer, FallCheck)
    ANIM_CALLBACK(zCommonPlayer, JumpSpringCheck)
#if IN_JUL19
    ANIM_CALLBACK(zCommonPlayer, LedgeGrabCheck)
    ANIM_CALLBACK(zCommonPlayer, LedgeGrabCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeFinishCB)
    ANIM_CALLBACK(zCommonPlayer, LedgeJumpAwayDoneCB)
#endif
    ANIM_CALLBACK(zCommonPlayer, TriggeredAnimCheck)
    ANIM_CALLBACK(zCommonPlayer, TriggeredAnimDoneCB)
    ANIM_CALLBACK(zCommonPlayer, LandCB)
    ANIM_CALLBACK(zCommonPlayer, TurretStartCheck)
    ANIM_CALLBACK(zCommonPlayer, TurretEndCheck)
    ANIM_CALLBACK(zCommonPlayer, AttackTableCheck)
    ANIM_CALLBACK(zCommonPlayer, AttackTableCB)

    virtual void ParseIni();
    bool IsSneaking() const;
    U32 MoveInfo() const;
    void Update_Motion(F32 dt);
    bool AdjustIncredimeter(F32 dt);
    void Update_Combo(F32 dt);
    void Update_CriticalCollisionCheck(F32 dt);
    void Update_CommonTimers(F32);
    void EGenUpdate(F32);
    virtual void BeginUpdate(F32 dt);
    void Update_Camera(F32);
    void Update_TurretState(F32 dt);
    virtual xVec3 get_target();
    void ApplyAnimPhysics(F32 dt);
    void RemoveEntryADEFs(zAttackTableEntry* entry, zAttackTableEntry* entryTable, xAnimState* fromState);
    void RemoveSectionADEFs(zAttackTableSection* section, zAttackTableEntry* entryTable);
    void Init_AttackTable();
    void Init_Combat();
    virtual bool DoCriticalCollisionCheck() const;
    virtual const char* GetComboSection(S32 section) const;
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const { return NULL; }
    virtual F32 GetHierarchyMasterRadius() const { return 0.0f; }
    bool TryDispatchAttack(zAttackTableInput input);
    void RunAttack(zAttackTableEntry* entry, const zAttackTableTransition* transitionInfo);
    void SetTurnToFace(F32 angle, F32 speed, bool allowAbort)
    {
        shouldTurnToFace = true;
        turnToFaceAngle = angle;
        turnToFaceSpeed = speed;
        allowTurnToFaceAbort = allowAbort;
    }
    U16 GetAttackFlags() const;
    void Update_Velocity(F32 dt);
    virtual bool StayOnGround();
    virtual void RegisterCollision(const SphereCollisionResults& scene_collide);
    void Update_FlyCheatMode(F32);
    F32 GetFacingAngle() const;
    F32 GetStickCameraAngle() const { return lastAngle; }
    F32 GetStickMagnitude() const { return stickMagnitude; }
    virtual void AbsControl(F32 x, F32 z, F32 dt);
    virtual S32 SwingUpdate(F32, F32, F32);
    F32 LerpTableEval(F32 phase, const F32* lerpTable, S32 numLerp);
    void HandleArrive(xBase* sender);
    virtual xEnt* get_floor_entity();
    bool AutoDampenControls(F32* angle, F32* mag, F32);
    bool DampenControls(F32* angle, F32* mag, F32 x, F32 y, F32);
    void InitMoveSupression(U32 num_segments);
    void InitMoveSupression(U32 point_num, F32 time, F32 value);
    void Update_MoveSupression(F32 dt);
    F32 ProcessMovementSupression(F32 unsupressed_magnitude);
    void LeanUpdate(F32 diffAngle, F32 dt);
    void Update_Control();
    virtual void HandleFootstepCustom(zSurfAssetIN*) {}
    virtual bool AcceptInput(zAttackTableInput) { return true; }
#if IN_JUL19 || IN_AUG05
    void RunAttackFinish(zAttackTableEntry* entry);
#else
    virtual void RunAttackFinish(zAttackTableEntry* entry);
#endif
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);
    virtual void SetJump(jump* new_jump);
#if IN_JUL19
    virtual void SetEnemyIsNear(bool isNear);
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    virtual bool IsInteractioning() { return currAction != NULL; }
#endif
    virtual bool AllowInteraction(zInteraction*) { return true; }
    bool IsEnemyNear() const { return Get_nearEnemy(); }

#if IN_JUL19
    void Set_upCloseAndPersonal(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 0)) : (uCommonPlayerFlags &= ~(1 << 0)); }
    void Set_turning(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 1)) : (uCommonPlayerFlags &= ~(1 << 1)); }
    void Set_nearEnemy(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 2)) : (uCommonPlayerFlags &= ~(1 << 2)); }
    void Set_nearEnemyPrevious(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 3)) : (uCommonPlayerFlags &= ~(1 << 3)); }
    void Set_comboDispatched(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 4)) : (uCommonPlayerFlags &= ~(1 << 4)); }
    void Set_comboFirst(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 5)) : (uCommonPlayerFlags &= ~(1 << 5)); }
    void Set_stopping(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 6)) : (uCommonPlayerFlags &= ~(1 << 6)); }
    void Set_stopAiming(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 7)) : (uCommonPlayerFlags &= ~(1 << 7)); }
    void Set_buttonHolding(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 8)) : (uCommonPlayerFlags &= ~(1 << 8)); }
    void Set_chargeStarted(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 9)) : (uCommonPlayerFlags &= ~(1 << 9)); }
    void Set_usingPower(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 10)) : (uCommonPlayerFlags &= ~(1 << 10)); }
    void Set_turretTime(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 11)) : (uCommonPlayerFlags &= ~(1 << 11)); }
    void Set_needStandUpSpeed(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 12)) : (uCommonPlayerFlags &= ~(1 << 12)); }
#else
    void Set_upCloseAndPersonal() { uCommonPlayerFlags |= (1 << 0); }
    void Set_turning() { uCommonPlayerFlags |= (1 << 1); }
    void Set_comboFirst() { uCommonPlayerFlags |= (1 << 3); }
    void Set_stopping() { uCommonPlayerFlags |= (1 << 4); }
#if IN_AUG05 || IN_AUG10
    void Set_stopping(bool bSet) { bSet ? (uCommonPlayerFlags |= (1 << 4)) : (uCommonPlayerFlags &= ~(1 << 4)); }
#endif
    void Set_stopAiming() { uCommonPlayerFlags |= (1 << 5); }
    void Set_buttonHolding() { uCommonPlayerFlags |= (1 << 6); }
    void Set_chargeStarted() { uCommonPlayerFlags |= (1 << 7); }
    void Set_usingPower() { uCommonPlayerFlags |= (1 << 8); }
    void Set_turretTime() { uCommonPlayerFlags |= (1 << 9); }
    void Set_needStandUpSpeed() { uCommonPlayerFlags |= (1 << 10); }
    void Set_ForceDeltaPos() { uCommonPlayerFlags |= (1 << 11); }

    void Clear_upCloseAndPersonal() { uCommonPlayerFlags &= ~(1 << 0); }
    void Clear_turning() { uCommonPlayerFlags &= ~(1 << 1); }
    void Clear_comboDispatched() { uCommonPlayerFlags &= ~(1 << 2); }
    void Clear_comboFirst() { uCommonPlayerFlags &= ~(1 << 3); }
    void Clear_stopping() { uCommonPlayerFlags &= ~(1 << 4); }
    void Clear_stopAiming() { uCommonPlayerFlags &= ~(1 << 5); }
    void Clear_buttonHolding() { uCommonPlayerFlags &= ~(1 << 6); }
    void Clear_chargeStarted() { uCommonPlayerFlags &= ~(1 << 7); }
    void Clear_usingPower() { uCommonPlayerFlags &= ~(1 << 8); }
    void Clear_turretTime() { uCommonPlayerFlags &= ~(1 << 9); }
    void Clear_needStandUpSpeed() { uCommonPlayerFlags &= ~(1 << 10); }
    void Clear_ForceDeltaPos() { uCommonPlayerFlags &= ~(1 << 11); }
#endif

    bool Get_upCloseAndPersonal() const { return (uCommonPlayerFlags & (1 << 0)) != NULL; }
    bool Get_turning() const { return (uCommonPlayerFlags & (1 << 1)) != NULL; }
#if IN_JUL19
    bool Get_nearEnemy() const { return (uCommonPlayerFlags & (1 << 2)) != NULL; }
    bool Get_nearEnemyPrevious() const { return (uCommonPlayerFlags & (1 << 3)) != NULL; }
    bool Get_comboFirst() const { return (uCommonPlayerFlags & (1 << 5)) != NULL; }
    bool Get_stopping() const { return (uCommonPlayerFlags & (1 << 6)) != NULL; }
    bool Get_stopAiming() const { return (uCommonPlayerFlags & (1 << 7)) != NULL; }
    bool Get_buttonHolding() const { return (uCommonPlayerFlags & (1 << 8)) != NULL; }
    bool Get_chargeStarted() const { return (uCommonPlayerFlags & (1 << 9)) != NULL; }
    bool Get_usingPower() const { return (uCommonPlayerFlags & (1 << 10)) != NULL; }
    bool Get_turretTime() const { return (uCommonPlayerFlags & (1 << 11)) != NULL; }
    bool Get_needStandUpSpeed() const { return (uCommonPlayerFlags & (1 << 12)) != NULL; }
#else
    bool Get_comboFirst() const { return (uCommonPlayerFlags & (1 << 3)) != NULL; }
    bool Get_stopping() const { return (uCommonPlayerFlags & (1 << 4)) != NULL; }
    bool Get_stopAiming() const { return (uCommonPlayerFlags & (1 << 5)) != NULL; }
    bool Get_buttonHolding() const { return (uCommonPlayerFlags & (1 << 6)) != NULL; }
    bool Get_chargeStarted() const { return (uCommonPlayerFlags & (1 << 7)) != NULL; }
    bool Get_usingPower() const { return (uCommonPlayerFlags & (1 << 8)) != NULL; }
    bool Get_turretTime() const { return (uCommonPlayerFlags & (1 << 9)) != NULL; }
    bool Get_needStandUpSpeed() const { return (uCommonPlayerFlags & (1 << 10)) != NULL; }
    bool Get_ForceDeltaPos() const { return (uCommonPlayerFlags & (1 << 11)) != NULL; }
#endif
};

// zCommonPlayer::speed
// GUESSED NAMES
#define k_ZPLAYER_SPEED_IDLE 0
#define k_ZPLAYER_SPEED_WALK 1
#define k_ZPLAYER_SPEED_RUN 2

extern F32 CENTER_OF_MASS_HEIGHT;
#if IN_JUL19
extern bool gInfinitePower;
#endif

#endif
