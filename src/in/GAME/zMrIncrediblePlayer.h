#ifndef ZMRINCREDIBLEPLAYER_H
#define ZMRINCREDIBLEPLAYER_H

#include "zCommonPlayer.h"
#include "zCamSwing.h"
#include "zSplash.h"
#if IN_JUL19
#include "zSlide.h"
#endif

struct zHangableObject;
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

struct zMrIncrediblePlayer : zCommonPlayer
{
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
    virtual void BreakGrab() { carry.grabbed = NULL; }
#else
    virtual void BreakGrab();
#endif
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    virtual xEnt* Carrying() { return carry.grabbed; }
    xEnt* GetGrabbedObject() const { return carry.grabbed; }
#endif
#if !IN_JUL19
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
    virtual bool DoCriticalCollisionCheck() const;
    virtual const char* GetComboSection(S32 section) const;
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual F32 GetHierarchyMasterRadius() const;
    virtual void AbsControl(F32 x, F32 z, F32 dt);
    virtual S32 SwingUpdate(F32 mag, F32 angle, F32 dt);
    virtual bool AcceptInput(zAttackTableInput input);

    ANIM_CALLBACK(zMrIncrediblePlayer, HandHurtCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, NoSwimCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimReachCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, BeachedWalkNormalCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, BeachedRunNormalCheck)
#if IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, WasSlidingJumpCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, WasSlidingJumpCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, NoSlideCheck)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, MrIJumpCombatCheck)
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, MrICrouchJumpCombatCheck)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, MrICrouchCombatCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchFrontCombatCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchLeftCombatCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchBackCombatCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchRightCombatCheck)
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, MrIJumpCarryCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, MrICrouchJumpCarryCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, MrICrouchCarryCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchFrontCarryCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchLeftCarryCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchBackCarryCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchRightCarryCheck)
#endif

    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDownCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchUpCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchRunCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchRunNormalCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchRunEnemyCheck)
    ANIM_STATE_CALLBACK(zMrIncrediblePlayer, CrouchRunCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchJumpCheck)
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchJumpFromAttackCheck)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchJumpCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchLandCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipBuddyCheck)
#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipBuddyHitCB)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeFrontCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeLeftCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeBackCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeRightCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeEndCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeDelayedFrontCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeDelayedLeftCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeDelayedBackCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeDelayedRightCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeDelayedCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeJumpCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CrouchDodgeJumpCB)
#if IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, StopBlurCB)
#endif

    ANIM_CALLBACK(zMrIncrediblePlayer, GrabThrowCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ThrowNPCLoopCheck)
    ANIM_STATE_CALLBACK(zMrIncrediblePlayer, ThrowNPCLoopState)
    ANIM_CALLBACK(zMrIncrediblePlayer, ThrowNPCLoopCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ThrowNPCEndCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ThrowNPCEndCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabDoneCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, WhifHitCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabThrowLight)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabThrowFierce)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabThrowNPCFierce)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, PickedUpCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CarryHitCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, HandHurtCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CarryDropCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, CarryDeathCB)
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, CarriedObjectDestroyed)
    ANIM_CALLBACK(zMrIncrediblePlayer, CarryHitAnyCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, CarryHitRunCheck)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabKillWalkNormalCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabKillWalkEnemyCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabKillRunNormalCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabKillRunEnemyCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabKillIdleNormalCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabKillIdleEnemyCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabKillCB)
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabDestroyCB)
    ANIM_BEFORE_ENTER(zMrIncrediblePlayer, GrabBeforeEnter)
#else
    ANIM_BEFORE_ENTER(zMrIncrediblePlayer, GrabCarryBeforeEnter)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabUnconsciousCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, GrabUnconsciousCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, GroundTossCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, GroundTossEndCB)
#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeUpCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeThrowCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeThrowGrabCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeDownCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeGrabCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeGrabCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeThrowCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeGrabUpCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeFinishCB)
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeDownFinishCB)
#endif
#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeLeftCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeRightCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeLeftCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeRightCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeLeftDoneCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeRightDoneCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeJumpUpCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeGoToIdleCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeThrowGrabCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeThrowDoneCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeJumpUpCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, LedgeDownCB)
#endif

    ANIM_BEFORE_ENTER(zMrIncrediblePlayer, ChargeBefore)
    ANIM_STATE_CALLBACK(zMrIncrediblePlayer, ChargeStandCB)
    ANIM_STATE_CALLBACK(zMrIncrediblePlayer, ChargeCrouchCB)

    ANIM_CALLBACK(zMrIncrediblePlayer, StartSlamEffectCB)
    ANIM_BEFORE_ENTER(zMrIncrediblePlayer, SlamFallBefore)

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimEnterCB)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimFallEnterCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimExitCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimReachCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimPullCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimPullDoneCB)
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, SwimGrabDestroyCB)
#endif

    static void anZipLineMatrixManipulator(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount) { ((zMrIncrediblePlayer*)play->Object)->ZipLineMatrixManipulator(play, quat, tran, boneCount); }
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipLineGrabCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipLineCycleCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipLineHitDoneCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipLineExitFlipCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipLineExitDropCheck)
#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipLineLaunchCheck)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipSwitchLeft)
#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipSwitchLeftCB)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipSwitchRight)
#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipSwitchRightCB)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipSwitchLand)
#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipSwitchLandedCB)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipDeathCheck)
#if IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipDeathPauseCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ZipDuckCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, NotZipDuckCheck)
#endif

    ANIM_CALLBACK(zMrIncrediblePlayer, HangCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, HangCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, HangDoneCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, HangDoneCB)

    ANIM_BEFORE_ENTER(zMrIncrediblePlayer, BulletTimeBefore)

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionIsNullCheck)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionTurnGrabCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionTurnReadyCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionTurnIdleCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionTurnLeftCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionTurnRightCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionTurnReleaseCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionTurnReleaseCB)

    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchIntroCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchGrabCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchQuitCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchQuitCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchFlingCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchLiftCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchApexCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchLandCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLaunchDoneCB)
    ANIM_BEFORE_ENTER(zMrIncrediblePlayer, LaunchBeforeEnter)

    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLiftGrabCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLiftStruggleCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLiftTossCheck)
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLiftDropCheck)
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLiftSuccessCB)
#endif
    ANIM_CALLBACK(zMrIncrediblePlayer, ActionLiftDoneCB)

    ANIM_CALLBACK(zMrIncrediblePlayer, MrITakeDamageCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, MrILaunchDamageCB)
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ANIM_CALLBACK(zMrIncrediblePlayer, MrIDeathCB)
    ANIM_CALLBACK(zMrIncrediblePlayer, MrILandCB)
#endif

#if !IN_JUL19
    ANIM_CALLBACK(zMrIncrediblePlayer, TurretStartCB)
#endif

#if !IN_JUL19 && !IN_AUG05
    virtual void RunAttackFinish(zAttackTableEntry* entry);
#endif

#if !IN_JUL19
    void Init_Ledge();
#endif
    void InitAtomicRenderOrder();
#if !IN_JUL19
    bool LedgeMove(F32 dt);
    void LedgeTestEnemyAboveNone();
    void LedgeTestEnemyAbove(xEnt* ent);
    void Update_LedgeTestEnemyAbove(F32 dt);
    bool LedgeTestLandingPosition();
    void LedgeThrowHandPos(xVec3& pos);
#endif
    void HangEndUpdate(F32 dt);
    void Update_Particles(F32 dt);
    void Update_FX(F32 dt);
    void Update_Crouch(F32 dt);
    void Update_PlayerColors();
    void Update_SwimAdjust(F32 dt);
#if !IN_JUL19
    bool SuperSlamming() const;
#endif
    void Update_Swim(F32 dt);
#if IN_JUL19
    void Update_Slide(F32 dt);
#endif
    void Start_DrippingWaterEffect(F32);
    void Update_DrippingWaterEffect(F32 dt);
    bool FindPotentialLedgeOutDist(F32& dist, const xVec3& start, const xVec3& dir, F32 radius);
    bool FindLowestColumnPoint(xVec3& point, F32& normal_y, const xVec3& pos, F32 radius);
    bool CheckSwimJumpEnv(xVec3& water_exit_grab_point);
    void RemoveCarriedObject();
    void Update_GrabObject(F32 dt);
    void Update_GrabUnconsciousObject(F32 dt);
    void Update_ZipLine(F32 dt);
    void ZipLineCheckForSwitch();
    bool SwitchZipLine(const xVec3&, const xVec3& direction);
    zZipLine* ZipLineCheck();
    void ZipLineAttach(bool use_frame_direction);
    void ZipLineAdvance(F32 dist);
    void SetupZipline();
    void Update_ZipLineStateNone(F32);
    void Update_ZipLineStateInitial(F32 dt);
    void Update_ZipLineStateDeath(F32 dt);
    void Update_ZipLineStateInitDeath(F32 dt);
    void Update_ZipLinePosition(F32 dt, bool movePlayer, bool leanAllowed);
    void Update_ZipLineStateGrabbing(F32 dt);
    void Update_ZipLineCollisions();
    void Update_ZipLineStateMoving(F32 dt);
    bool Update_ZipLineBlendToCharacter(F32 dt);
    void Update_ZipLineStateExiting(F32 dt);
    void CheckForHangables(F32 blendSpeed);
    F32 CalcSwingLerp(F32 mag);
#if !IN_JUL19
    void Update_Ledge(F32 dt);
    bool Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3& horizontalDirection);
#endif
    bool IsCollisionSwimmable() const;
    void TryWhifGrab();
    void TryGrab();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    void UpdateCarryAnimCode();
#endif
    void DoDrop();
    void DoThrow();
    void DoDestroyGrab();
    void GetThrowTargets();
    void SurfDamageUpdate(F32);
    void StartDodgeBlur();
    void StopDodgeBlur();
    void Move_Crouch(F32 dt);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    virtual xEnt* GetGrabbed() { return carry.grabbed; }
#else
    virtual xEnt* GetCarriedEntity() { return carry.grabbed; }
#endif

    U32 HandHurtCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 NoSwimCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimReachCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 BeachedWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 BeachedRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19
    U32 WasSlidingJumpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WasSlidingJumpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 NoSlideCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 MrIJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 MrICrouchJumpCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 MrICrouchCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchFrontCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchLeftCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchBackCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRightCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 MrIJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrICrouchJumpCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrICrouchCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchFrontCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchLeftCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchBackCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRightCarryCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif

    U32 CrouchDownCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchUpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRunCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    void CrouchRunCB(xAnimState* state, xAnimSingle* anim);
    U32 CrouchJumpCheck(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    U32 CrouchJumpFromAttackCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 CrouchJumpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CrouchLandCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipBuddyCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 ZipBuddyHitCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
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
#if IN_JUL19
    U32 StopBlurCB(xAnimTransition* tran, xAnimSingle* anim);
#endif

    U32 GrabThrowCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ThrowNPCLoopCheck(xAnimTransition* tran, xAnimSingle* anim);
    void ThrowNPCLoopState(xAnimState* state, xAnimSingle* anim);
    U32 ThrowNPCLoopCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ThrowNPCEndCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ThrowNPCEndCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 WhifHitCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabThrowLight(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabThrowFierce(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabThrowNPCFierce(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 PickedUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryHitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HandHurtCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryDropCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryDeathCB(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 CarriedObjectDestroyed(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryHitAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CarryHitRunCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 GrabKillWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillIdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillIdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabKillCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    void GrabBeforeEnter(xAnimPlay* play, xAnimState* state);
#else
    void GrabCarryBeforeEnter(xAnimPlay* play, xAnimState* state);
#endif
    U32 GrabUnconsciousCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabUnconsciousCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GroundTossCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GroundTossEndCB(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 LedgeUpCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeThrowCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeGrabUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeFinishCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 LedgeDownFinishCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
#if !IN_JUL19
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
    U32 LedgeJumpUpCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 LedgeDownCB(xAnimTransition* tran, xAnimSingle* anim);
#endif

    void ChargeBefore(xAnimPlay* play, xAnimState* state);
    void ChargeStandCB(xAnimState* state, xAnimSingle* anim);
    void ChargeCrouchCB(xAnimState* state, xAnimSingle* anim);

    U32 StartSlamEffectCB(xAnimTransition* tran, xAnimSingle* anim);
    void SlamFallBefore(xAnimPlay* play, xAnimState* state);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    U32 SwimEnterCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 SwimFallEnterCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimExitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimReachCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimPullCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SwimPullDoneCB(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 SwimGrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim);
#endif

    void ZipLineMatrixManipulator(xAnimPlay*, xQuat*, xVec3*, S32);
    U32 ZipLineGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineCycleCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineHitDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineExitFlipCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipLineExitDropCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 ZipLineLaunchCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 ZipSwitchLeft(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 ZipSwitchLeftCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 ZipSwitchRight(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 ZipSwitchRightCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 ZipSwitchLand(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 ZipSwitchLandedCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 ZipDeathCheck(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19
    U32 ZipDeathPauseCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 NotZipDuckCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif

    U32 HangCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HangCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 HangDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 HangDoneCB(xAnimTransition* tran, xAnimSingle* anim);

    void BulletTimeBefore(xAnimPlay* play, xAnimState* state);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 ActionIsNullCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 ActionTurnGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnReadyCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnIdleCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnReleaseCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionTurnReleaseCB(xAnimTransition* tran, xAnimSingle* anim);

    U32 ActionLaunchIntroCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchGrabCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchQuitCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchQuitCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchFlingCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchLiftCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchApexCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchLandCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLaunchDoneCB(xAnimTransition* tran, xAnimSingle* anim);
    void LaunchBeforeEnter(xAnimPlay* play, xAnimState* state);

    U32 ActionLiftGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftStruggleCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftTossCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 ActionLiftDropCheck(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 ActionLiftSuccessCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 ActionLiftDoneCB(xAnimTransition* tran, xAnimSingle* anim);

    U32 MrITakeDamageCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrILaunchDamageCB(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    U32 MrIDeathCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 MrILandCB(xAnimTransition* tran, xAnimSingle* anim);
#endif

#if !IN_JUL19
    U32 TurretStartCB(xAnimTransition* tran, xAnimSingle* anim);
#endif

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
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        U32 animCode;
#endif
        xEnt* throwTarget;
        xVec3 targetVelocity;
        U32 lerpedIn;
        xMat4x3 spin;
        xQuat startQuat;
#if !IN_JUL19
        xQuat endQuat;
#endif
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        bool orientToPlayer;
#else
        xVec3 objScale;
#endif
        xVec3 physicsTranslation;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        F32 radius;
#endif
        const xVec3* currentTarget;
        xVec3 targetLastPosition;
        bool dontTarget;
        bool lobAtMe;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool orientToPlayer;
        bool destroyed;
        bool staticCarry; // GUESSED NAME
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
#if IN_JUL19 || IN_AUG05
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
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    // GUESSED NAMES
    xSndGroupHandle swingGrabRelease;
    xSndGroupHandle swingForward;
    xSndGroupHandle swingBack;
#endif
#if !IN_JUL19
    LedgeGrabParams ledge;
    xEnt* ledge_grab_entity;
#endif
    U32 crouchMove;
    F32 crouchDRot;
    jump crouch_jump;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    // GUESSED NAMES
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
};

#endif
