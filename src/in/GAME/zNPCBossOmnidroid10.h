#ifndef ZNPCBOSSOMNIDROID10_H
#define ZNPCBOSSOMNIDROID10_H

#include "zBase.h"
#include "zCombatEffects.h"
#include "zIncrediSlam.h"
#include "zNPCBehaviorFX.h"
#include "zNPCCommon.h"
#include "zRubbleSystem.h"
#include "zScript.h"
#include "zThrowableSystem.h"

struct pointer_asset;
struct zLift;

namespace zNPC
{
    struct Om10;

    struct Collidable : xEnt
    {
        xMat4x3 collisionMat;

        Collidable()
        {
            memset(this, 0, sizeof(xEnt));
#if !IN_JUL19
            baseType = eBaseTypeNPCAdditionalObj;
#endif
            xMat4x3Identity(&collisionMat);
        }

#if IN_JUL19
        void SetupCollision(const xBox& box);
#else
        void SetupCollision(const xBox& box, bool shadow);
#endif
        void UpdateCollision(const xMat4x3* mat, const xMat4x3* parentMat);
        void RemoveCollision()
        {
            chkby = k_XENT_COLLTYPE_NONE;
            penby = k_XENT_COLLTYPE_NONE;
            xGridRemove(&gridb);
        }
    };

    struct Om10Arm : Collidable
    {
        enum eAction
        {
            // GUESSED NAMES
            eStomp = 1,
            ePierce,
            eStep,
            eGuardRemote
        };

        struct Action
        {
#if IN_JUL19
            virtual bool IsRunnable(const Om10Arm&) const { return true; }
#else
            virtual bool IsRunnable(const Om10Arm&, xEnt*) const { return true; }
#endif
            virtual void Begin(Om10Arm& arm) = 0;
            virtual bool Update(Om10Arm& arm, F32 dt) = 0;
        };

        Om10* body;
        S32 armNum;
        xMat4x3 parentOffset;
        xVec3 clawAnimPos;
        xVec3 clawRestPos;
        xVec3 clawTargetPos;
        F32 clawMaxSpeed;
        F32 clawSpinSpeedTarget;
        F32 clawGripTarget;
        F32 curvatureTarget;
        F32 curvature;
        F32 animationBlend;
        xVec3 clawPos;
        xVec3 clawVelocity;
        F32 clawDistToTarget;
        F32 clawSpinPos;
        F32 clawSpinSpeed;
        F32 clawGrip;
        xMat4x3 collisionMat;
#if !IN_JUL19
        xEntShadow entShadowEmbedded;
#endif
        Collidable claws[4];
        Action** actionTable;
        U8 actionId;
        xEnt* actionTarget;
        U8 lastActionId;
#if !IN_JUL19
        bool above;
#endif
        bool locked;
        bool isStanding;
#if !IN_JUL19
        bool clawHit; // GUESSED NAME
#endif

        static zIncrediSlam::config claw_pound_config;

        Om10Arm();
#if !IN_JUL19
        void DebugRender(); // UNUSED
#endif
        void SetChkby(U8 value);
        void Reset();
#if !IN_JUL19
        void Kill();
#endif
        void UpdateMatrices();
        xMat4x3* Bones();
        void AlgorithmicMatrices();
        void DebugDraw(xVec3, xVec3, xColor);
#if !IN_JUL19
        bool FindVelTo(const xVec3& target, F32 maxSpeed, F32& vel);
#endif
        void UpdateClawPos(F32 dt);
        void UpdateCurvature(F32 dt);
        void UpdateClawSpin(F32 dt);
        void UpdateMovement(F32 dt);
        void UpdateClawGrip(F32 dt);
        void UpdateClawAnimPos();
        xVec3 GetShoulderPos() const;
        const xMat4x3* Bones() const;
#if IN_JUL19
        bool TryAction(Om10& boss, U8 action, xEnt* target);
#else
        bool TryAction(Om10& boss, xEnt* target, U8 action);
#endif
        void Stand();
#if IN_JUL19
        bool CanRunAction(U8 action) const;
#else
        bool CanRunAction(U8 action, xEnt* target) const;
#endif
        void UpdateAction(F32 dt);
        void SetupActionTable();
        void StartAction(U8 action);
        void Init(Om10* body, S32 armNum);
        void Setup();
        void Render();
        void Update(F32 dt);
        void SetupCollision();
        void UpdateCollision(F32 dt);
        xBox CreateBoundingBox(F32 scale) const;
        void HandleClawDamage();
        void UpdateAnimBlend(F32 dt);

        Action* CurAction() { return actionTable[actionId - 1]; }
        const xMat4x3* BodyMat() const;
        xVec3 GetClawPos() const { return clawPos; }
        bool IsBusy() { return actionId != 0; }
    };

    struct Om10Anim : behavior_implementation<common>
    {
        enum eState
        {
            eIdle,
            eThrow,
            eBellySmash,
            eJumpStart,
            eJumpFly,
            eJumpLand,
            eStrafeStart,
            eStrafeShoot,
            eStrafeEnd,
            eStrafeHit,
            eWalk
        };

        eState state;
        eState prevState;

        virtual const char* getName() { return "Om10Anim"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        U32 CheckHit(xAnimTransition* tran, xAnimSingle* anim);
        U32 CheckHeadExtend(xAnimTransition* tran, xAnimSingle* anim);
        U32 Retract(xAnimTransition* tran, xAnimSingle* anim);
        U32 CheckRetract(xAnimTransition* tran, xAnimSingle* anim);
        U32 HeadExtendDone(xAnimTransition* tran, xAnimSingle* anim);
        U32 check_idle(xAnimTransition* tran, xAnimSingle* anim);
        U32 check_throw(xAnimTransition* tran, xAnimSingle* anim);
        U32 check_bellysmash(xAnimTransition* tran, xAnimSingle* anim);
        U32 check_jumpstart(xAnimTransition* tran, xAnimSingle* anim);
        U32 check_jumpfly(xAnimTransition* tran, xAnimSingle* anim);
        U32 check_jumpland(xAnimTransition* tran, xAnimSingle* anim);
        U32 flydone(xAnimTransition* tran, xAnimSingle* anim);
        U32 check_walk(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19
        U32 walkloop(xAnimTransition* tran, xAnimSingle* anim);
#endif
        U32 done(xAnimTransition* tran, xAnimSingle* anim);

        void SetState(eState newState)
        {
            prevState = state;
            state = newState;
        }
        eState GetState() { return state; }
        void ClearPrevState() { prevState = state; }
        eState GetPrevState() { return prevState; }

#if IN_JUL19
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, walkloop)
#else
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, check_idle)
#endif
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, check_walk)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, check_bellysmash)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, Retract)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, CheckHit)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, HeadExtendDone)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, CheckRetract)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, CheckHeadExtend)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, check_jumpland)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, flydone)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, check_jumpfly)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, check_jumpstart)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, done)
        BEHAVIOR_ANIM_CALLBACK(Om10Anim, common, check_throw)
    };

    struct ChildEntityBound
    {
        // GUESSED NAMES
        xEnt ent;
        xModelInstance model;
        xMat4x3 mat;
        xMat4x3 rot_mat;

        void SetupSphere(U32 owner, xBaseEventCallback eventFunc, F32 radius);
        void Reset();
        void CollisionOn();
        void UpdatePos(const xVec3& pos);
        void InitBounds();
    };

    struct Om10 : common, zThrowableSystemCollisionHandler
    {
        struct ActionBase
        {
            virtual void Begin(Om10& boss) = 0;
            virtual void Reset(Om10&) {}
            virtual bool Update(Om10& boss, F32 dt) = 0;
        };

        struct Action : ActionBase
        {
#if IN_JUL19
            virtual bool IsRunnable(const Om10&) const { return true; }
#else
            virtual bool IsRunnable(const Om10&, xEnt*) const { return true; }
#endif
            virtual U32 GetBodyPartsUsed() const = 0;
        };

        struct Stage : ActionBase
        {
            zScript* stageEndScript;

#if !IN_JUL19
            virtual void UpdateUI(Om10&, F32) {}
            virtual void Render(Om10&) {}
            virtual void RenderExtra(Om10&) {}
#endif
            virtual bool HandleEvent(Om10&, xBase*, U32, const F32*, xBase*)
            {
                return false;
            }
            virtual void End(Om10&) {}
        };

#if !IN_JUL19
        // GUESSED NAMES
        xModelInstance* eyeModel[2];
        S32 eyeBone[2];
#endif
        Om10Anim anim;
        bone_container<aim_bone> aimBones;
        bone_container<uber_laser_bone> uberLaserBone;
        bone_container<laser_bone> laserBone;
        Om10Arm arms[5];
        z::rubble_system rubbleSystems[3];
#if IN_JUL19
        z::uber_laser::config config;
#endif
        pointer_asset* currentPointer;
        pointer_asset* jumpPointer;
        xVec3 headPosition;
        xModelTag headTag;
        F32 armAttackTimer;
#if IN_JUL19
        bool hitWeakpoint;
#endif
        zLift* armLiftInteraction;
#if !IN_JUL19
        // GUESSED NAMES, except iconRaster
        xModelInstance* iconModel;
        RwRaster* iconRaster;
        zCombatEffects::SparkParticleSystem sparks;
        F32 sparkTimer;
#endif
        Action** actionTable;
#if !IN_JUL19
        ChildEntityBound headBound; // GUESSED NAME
#endif
        S32 prevAction;
        S32 action;
        xEnt* actionTarget;
        S32 actionParam;
        U32 actionBodyPartsUsed;
        S32 nextAction;
        xEnt* nextActionTarget;
        S32 nextActionParam;
        U32 nextActionBodyPartsUsed;
        xEnt* eventTarget;
        S32 eventActionId;
        S32 eventActionParam;
        S32 attackingArm;
#if !IN_JUL19
        S32 aimIndexY;
#endif
        U8 curStage;
        bool vulnerable;
        bool waitBeforeNextStage;
#if IN_JUL19
        S32 curHp;
#else
        bool stageDone; // GUESSED NAME
#endif
        S32 maxHp;
        Stage** stageTable;
#if IN_JUL19
        F32 weakpointRadius;
#else
        xSphere noAttackZone;
#endif
        common* incrediball;
        common* frozone;
        common* elastigirl;

        static zIncrediSlam::config body_pound_config;

        Om10();
        virtual void init_npc(xEntAsset* asset);
        virtual void update_npc(F32 dt);
        virtual void setup();
#if !IN_JUL19
        virtual void render_extra();
#endif
        virtual bool system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                  xBase* to_param_widget, U32 to_param_widget_id);
        virtual const char* get_type_name() const { return "boss|Om10"; }
        virtual void BehaviorUpdate(F32 dt);
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
        virtual void reset();
        virtual void render_npc();
        virtual void damage(const zCombatDamageInfo& damageInfo);
#if !IN_JUL19
        virtual void kill(bool still_collide = false);
#endif
        virtual S32 operator()(xSweptSphere& sws);

        void ResetArms();
        bool IsArmAttacking();
#if IN_JUL19
        void TryArmAttack(U8 action);
#else
        S32 TryArmAttack(xEnt* target, U8 action);
#endif
        void SetupActionTable();
#if IN_JUL19
        void ChooseRandomAction(const S32* actions, U32 count);
#else
        bool TryRandomAction(xEnt* target, const S32* actions, U32 count);
        bool TryAction(xEnt* target, S32 action);
#endif
        bool IsBusy() const;
#if IN_JUL19
        void SetNextAction(S32 action);
#else
        void SetNextAction(xEnt* target, S32 action);
#endif
        void TryStartNextAction();
        void JumpTo(pointer_asset* pointer);
        bool IsArmReserved(S32 arm) const;
        bool IsArmInUse(S32 arm) const;
#if IN_JUL19
        bool TryArmAction(S32 arm, S32 action, xEnt* target);
#else
        bool TryArmAction(xEnt* target, S32 arm, S32 action);
#endif
        void UpdateArmActions(F32 dt);
#if IN_JUL19
        xVec3 PredictTarget(xEnt* target, F32 time);
#else
        xVec3 PredictTarget(xEnt* target, F32 time) const;
#endif
        bool ProcessEventAction(F32 dt);
        void damage(F32 amount);
        void SetStageHp(S32 hp);
        void SetupStageTable();
        void NextStage();
        void SetYaw(F32 yaw);
        void TeleportTo(pointer_asset* pointer);
        void PlayerLosesStage();
        S32 FindClosestAvailableArm(const xVec3& pos) const;

        xMat4x3* BaseMat() { return &frame->mat; }
        const xMat4x3* BaseMat() const { return &frame->mat; }
        xVec3& Pos() { return BaseMat()->pos; }
        const xVec3& Pos() const { return BaseMat()->pos; }
    };

    inline const xMat4x3* Om10Arm::BodyMat() const
    {
        return (xMat4x3*)body->model->Mat;
    }

    extern bool gOm10Defeated;
    extern S32 curHp;
    extern F32 stagePauseTimer;
} // namespace zNPC

#endif
