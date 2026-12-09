#ifndef ZCOMMONPLAYER_H
#define ZCOMMONPLAYER_H

#include "zPlayer.h"
#include "zCombat.h"

struct pointer_asset;
struct zSurfAssetIN;
class zKaboomMinigame;

namespace xRumble
{
    struct effect;
} // namespace xRumble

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
    bool has_picked_up_health;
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

protected:
    F32 collisionMasterRadius;

public:
    jump normal_jump;
    jump slide_jump;
    jump swing_jump;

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
    zAttackTableState* attackTableStates;
    zAttackTableSection* comboSections[8];
    S32 comboCount;

private:
    F32 hangTimer;
    F32 last_dt;
    F32 comboRunDelayTimer;
    F32 jumpAttackDelayTimer;

public:
    HitType currentHitType;
    xVec3 damageVec;
    F32 hitTimer;
    S32 hitJuggleCount;

private:
    MoveSupressParams move_supress;

public:
    zInteraction* currAction;
    F32 walkToActionTimer;
    F32 autoMoveSpeed;
    AutoMoveMode autoMoveMode;
    F32 autoMoveDist;
    pointer_asset* autoMovePointer;
    xBase* autoMoveSender;
    F32 lockTurnTimer;
    xEnt* attackAimTarget;
    F32 extraAttackVel;
    F32 extraIdleTimer;
    F32 walkLerp;
    S16 defaultMaxHitpoints;

private:
    U8 speed;
    xAnimState* triggeredAnims[4];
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

public:
    zCommonPlayer();
    void GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray);
    bool GotoInteraction(zInteraction* action, pointer_asset* pointer);
    void StopInteraction(zInteraction* action);
    void DisableGravity(bool gravityDisabled) { if (gravityDisabled) Set_gravityDisabled(); else Clear_gravityDisabled(); }
    bool Get_usingPower() const { return (uCommonPlayerFlags >> 8) & 0x1; }
};

extern F32 CENTER_OF_MASS_HEIGHT;

#endif
