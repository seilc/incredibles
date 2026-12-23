#include "xCommon.h"
#include "zInteraction.h"

#include "xEvent.h"
#include "xFXHighDynamicRange.h"
#include "xMath.h"
#include "xOneLinerManager.h"
#include "xRand.h"
#include "xstransvc.h"
#include "zCommonPlayer.h"
#include "zEntSimpleObj.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zOtherAsset.h"
#include "zParticleSystemHelper.h"
#include "zProgressScript.h"
#include "zReticle.h"
#include "zScene.h"

#include "decomp.h"

static pointer_asset sGotoPointer;
static F32 sAlphaUpRate = 1.0f;
static F32 sAlphaDownRate = 2.0f;
static F32 sMaxDrawDist2 = xsqr(10.0f);
static F32 sMinDrawAlpha = 0.5f;
#if IN_JUL19
static F32 sMaxDrawAlpha = 0.75f;
#else
static F32 sMaxDrawAlpha = 0.6f;
#endif
static F32 sLogoAngle;
static F32 sTurnStandDist = 1.6f;
static F32 sTurnMinDot = 0.2f;
static F32 sLaunchMaxDist2 = xsqr(1.5f);
static F32 sLaunchHalfYawRange = 1.1f * M_PI;
static F32 sLaunchFlipLength = 0.5f;
#if IN_JUL19
static F32 sLaunchReelInBegin = 1.0f;
#else
static F32 sLaunchReelInBeginPull = 1.0f;
static F32 sLaunchReelInBeginBounce;
#endif
static S32 sLiftBoneIndex = 32;
static xVec3 sLiftBoneOffset = { 0.0f, 0.0f, 0.0f };

S32 zTurn_IntFloor(F32 x)
{
    if (x < 0.0f) {
        return x - 1.0f;
    }

    return x;
}

DECOMP_FORCEFLOAT(0.5f)

void zInteraction_SceneInit(zScene* zsc)
{
    zTurn_SceneInit(zsc);
    zLaunch_SceneInit(zsc);
    zLift_SceneInit(zsc);
}

void zInteraction_SceneReset(zScene* zsc)
{
    zTurn_SceneReset(zsc);
    zLaunch_SceneReset(zsc);
    zLift_SceneReset(zsc);
}

void zInteraction_Update(F32 dt)
{
    bool bInteractionOnScreen = false, bPlayerIsTurning = false;
    S32 count;

    sLogoAngle = zReticle_RotateSwirl(sLogoAngle, dt);

    zScene* zsc = globals.sceneCur;

    count = zsc->baseCount[eBaseTypeTurn];
    zTurn* turnList = (zTurn*)zsc->baseList[eBaseTypeTurn];
    for (S32 i = 0; i < count; i++) {
        bPlayerIsTurning |= zTurn_Update(&turnList[i], dt);
    }

    if (bPlayerIsTurning) {
        ZPLAYER->pOneLinerSys->Inform(eOL_TURNING, true, -1.0f);
    } else {
        ZPLAYER->pOneLinerSys->Inform(eOL_TURNING, false, -1.0f);
    }

    count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        bInteractionOnScreen |= zLaunch_Update(&launchList[i], dt);
    }

    count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        bInteractionOnScreen |= zLift_Update(&liftList[i], dt);
    }
}

void zInteraction_Render()
{
    S32 count;
    zScene* zsc = globals.sceneCur;

    bool wasBright = xFXHighDynamicRangeIsBright();
    xFXHighDynamicRangeBrighten(true);

    count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        zLaunch_Render(&launchList[i]);
    }

    xFXHighDynamicRangeBrighten(wasBright);

    count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        zLift_Render(&liftList[i]);
    }
}

void zInteraction_Ready(zInteraction* action)
{
    switch (action->baseType) {
    case eBaseTypeTurn:
        zTurn_Ready((zTurn*)action);
        break;

    case eBaseTypeLift:
        zLift_Ready((zLift*)action);
        break;
    }
}

namespace {
    class TurnSmokeParticle
    {
    public:
        typedef ptank_pool__pos_color_size_rot pool_type;

        struct EmitState
        {
            xVec3 start;
            // GUESSED NAMES
            F32 time;
            F32 time_step;
        };

        xVec3 position;
        F32 radius;
        xVec3 start;
        F32 time_elapsed;
        xVec3 horz_dir;
        F32 rotation_mult;

        void emit(EmitState& emit_state)
        {
            time_elapsed = 0.0f;
            start = emit_state.start;
            start.y += 1.0f;
            xVec3Init(horz_dir, 2.0f * (xurand() - 0.5f), 0.0f, 2.0f * (xurand() - 0.5f));
            rotation_mult = (0.4f * xurand() + 0.6f) * (xurand() > 0.5f ? 1.0f : -1.0f);
            update_position(emit_state.time);
            emit_state.time += emit_state.time_step;
        }

        void emit_uv(EmitState&)
        {
        }

        bool update_position(F32 dt)
        {
            time_elapsed += dt;
            if (time_elapsed > 2.0f) {
                return true;
            }

            if (time_elapsed >= 0.5f) {
                xVec3AddScaled(position, start, horz_dir, 1.0f);
            } else {
                xVec3AddScaled(position, start, horz_dir, time_elapsed * (-4.0f * time_elapsed + 4.0f));
            }

            position.y += time_elapsed;
            radius = 0.2f * time_elapsed + 0.6f;
            return false;
        }

        void update_render(pool_type* pool)
        {
            *pool->pos = position;
            pool->color->r = 0xFF;
            pool->color->g = 0xFF;
            pool->color->b = 0xFF;

            if (time_elapsed < 0.2f) {
                pool->color->a = 255.0f * time_elapsed / 0.2f;
            } else if (time_elapsed < 1.5f) {
                pool->color->a = 0xFF;
            } else {
                pool->color->a = 255.0f * (2.0f - time_elapsed) / 0.5f;
            }

            pool->size->assign(radius);
            pool->SetRot(xDangleClamp(time_elapsed * rotation_mult));
        }

        void update_uv(F32, pool_type*)
        {
        }
    };

    class TurnSmokeParticleSystem : public zParticleSystemHelper<TurnSmokeParticle, TurnSmokeParticle>
    {
    public:
        F32 num_particles;
        RwTexture* texture;

        void LevelInit()
        {
            Reset();
            num_particles = 0.0f;

            xParticleBatchSystem params;
            params.rs.texture = texture = (RwTexture*)xSTFindAsset(HASH_ExplosionFlash_Smoke_tan_64);
            params.rs.src_blend = rwBLENDSRCALPHA;
            params.rs.dst_blend = rwBLENDINVSRCALPHA;
            params.rs.flags = 0;
            params.context = NULL;
            Init(params);
        }

        void Emit(const xVec3& pos, F32 deltaYaw)
        {
            TurnSmokeParticle::EmitState emit_state;
            emit_state.start = pos;

            F32 count = xabs(45.0f * deltaYaw);
            num_particles += count;
            emit_state.time = 0.0f;
            emit_state.time_step = globals.update_dt / count;
            zParticleSystemHelper<TurnSmokeParticle, TurnSmokeParticle>::Emit(num_particles, emit_state);
        }
    };

    TurnSmokeParticleSystem turn_smoke_particle;
} // namespace

void zTurn_SceneInit(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeTurn];
    zTurn* turnList = (zTurn*)zsc->baseList[eBaseTypeTurn];
    for (S32 i = 0; i < count; i++) {
        zTurn* turn = &turnList[i];
        if (turn->object->baseType == eBaseTypeStatic) {
            zEntSimpleObj* simp = (zEntSimpleObj*)turn->object;
            simp->sflags |= 0x8;
            simp->move = zEntSimpleObj_CustomMove;
        }

        turn->initObjYaw = xatan2(turn->object->model->Mat->at.x, turn->object->model->Mat->at.z);
    }

    turn_smoke_particle.LevelInit();
}

void zTurn_SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeTurn];
    zTurn* turnList = (zTurn*)zsc->baseList[eBaseTypeTurn];
    for (S32 i = 0; i < count; i++) {
        zTurn_Reset(&turnList[i]);
    }
}

void zTurn_Init(xBase& data, xDynAsset& asset, size_t)
{
    zTurn_Init((zTurn*)&data, (zTurnAsset*)&asset);
}

void zTurn_Init(zTurn* turn, zTurnAsset* asset)
{
    xBaseInit(turn, asset);
    turn->turnAsset = asset;
    turn->eventFunc = zTurn_EventCB;
    turn->type = eInteractionTypeTurn;

    if (turn->linkCount) {
        turn->link = (xLinkAsset*)(asset + 1);
    } else {
        turn->link = NULL;
    }

    if (asset->forwardScript) {
        turn->forward = (zProgressScript*)zSceneFindObject(asset->forwardScript);
    } else {
        turn->forward = NULL;
    }

    if (asset->backwardScript) {
        turn->backward = (zProgressScript*)zSceneFindObject(asset->backwardScript);
    } else {
        turn->backward = NULL;
    }

    turn->object = (xEnt*)zSceneFindObject(asset->turnObject);
    zTurn_Reset(turn);
}

void zTurn_Reset(zTurn* turn)
{
    turn->runFlags = turn->turnAsset->turnFlags;
    turn->currIncrement = 0.0f;
    turn->turnState = eTurnStateReleased;
}

void zTurn_SetPointer(zTurn* turn)
{
    xVec3 dir;
    xVec3Sub(&dir, (xVec3*)&turn->object->model->Mat->pos, (xVec3*)&ZPLAYER->model->Mat->pos);
    dir.y = 0.0f;
    xVec3SMulBy(&dir, 1.0f / xVec3Length(&dir));

    xVec3Copy(&sGotoPointer.loc, (xVec3*)&turn->object->model->Mat->pos);
    xVec3AddScaled(&sGotoPointer.loc, &dir, -sTurnStandDist);
    sGotoPointer.yaw = RAD2DEG(xatan2(dir.x, dir.z));
    sGotoPointer.pitch = 0.0f;
    sGotoPointer.roll = 0.0f;
}

void zTurn_Start(zTurn* turn)
{
    zTurn_SetPointer(turn);
    ((zCommonPlayer*)ZPLAYER)->GotoInteraction(turn, &sGotoPointer);
}

void zTurn_Stop(zTurn* turn)
{
    turn->turnState = eTurnStateReleased;
    turn->object->chkby |= k_XENT_COLLTYPE_PC;
#if !IN_JUL19
    ((zCommonPlayer*)ZPLAYER)->StopInteraction(turn);
#endif
}

void zTurn_Ready(zTurn* turn)
{
    zEntEvent(turn, eEventStart);
    turn->turnState = eTurnStateIdle;

    xVec3 dir;
    xVec3Sub(&dir, (xVec3*)&ZPLAYER->model->Mat->pos, (xVec3*)&turn->object->model->Mat->pos);
    turn->playerYaw = xatan2(dir.x, dir.z);
    zTurn_UpdateOrientation(turn, 0.0f);
}

void zTurn_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zTurn* turn = (zTurn*)to;

    switch (toEvent) {
    case eEventRequestStart:
        zTurn_Start(turn);
        break;

    case eEventStop:
        zTurn_Stop(turn);
        break;

    case eEventEnableRestore:
        turn->runFlags |= 0x1;
        break;

    case eEventDisableRestore:
        turn->runFlags &= ~0x1;
        break;
    }
}

void zTurn_UpdateOrientation(zTurn* turn, F32 deltaYaw)
{
    turn->playerYaw += deltaYaw;
    xMat3x3RotY(&turn->playerMat, M_PI + turn->playerYaw);
    xVec3Copy(&turn->playerMat.pos, (xVec3*)&turn->object->model->Mat->pos);
    xVec3AddScaled(&turn->playerMat.pos, &turn->playerMat.at, -sTurnStandDist);
    F32 yaw = turn->initObjYaw;
    yaw += DEG2RAD(turn->currIncrement * turn->turnAsset->increment);
    xMat3x3RotY((xMat3x3*)turn->object->model->Mat, yaw);
}

F32 zTurn_GetTurnDirection()
{
    xVec3 dir;
    xVec3SMul(&dir, &globals.cam->mat.at, -globals.pad0->analog[0].offset.y);
    xVec3AddScaled(&dir, &globals.cam->mat.right, -globals.pad0->analog[0].offset.x);
    return xVec3Dot(&dir, (xVec3*)&ZPLAYER->model->Mat->right);
}

bool zTurn_Update(zTurn* turn, F32 dt)
{
    bool bPlayerTurning = false;
    zTurnAsset* asset = turn->turnAsset;
    F32 prevIncrement = turn->currIncrement;
    F32 deltaYaw = DEG2RAD(prevIncrement * asset->increment);
    S32 result = 0;

    if (turn->turnState == eTurnStateReleased) {
        if (((zCommonPlayer*)ZPLAYER)->currAction == turn) {
            zTurn_SetPointer(turn);
        }

        if (turn->currIncrement == 0.0f || !(turn->runFlags & 0x1)) {
            zTurn_UpdateOrientation(turn, 0.0f);
            return false;
        }

        F32 incrRate = asset->restoreRate / asset->increment;
        if (turn->runFlags & 0x2) {
            if (turn->currIncrement * asset->increment <= 180.0f) {
                turn->currIncrement -= incrRate * dt;
                if (turn->currIncrement <= 0.0f) {
                    turn->currIncrement = 0.0f;
                    result = -1;
                }

                F32 percent = 100.0f * (turn->currIncrement * asset->increment) / 360.0f;
                if (turn->forward) {
                    zProgressScript_JumpTo(turn->forward, percent);
                }
                if (turn->backward) {
                    zProgressScript_MoveTo(turn->backward, percent);
                }
            } else {
                turn->currIncrement += incrRate * dt;
                if (turn->currIncrement * asset->increment >= 360.0f) {
                    turn->currIncrement = 0.0f;
                    result = -1;
                    if (turn->forward) {
                        zProgressScript_MoveTo(turn->forward, 100.0f);
                        zProgressScript_JumpTo(turn->forward, 0.0f);
                    }
                }

                F32 percent = 100.0f * (turn->currIncrement * asset->increment) / 360.0f;
                if (turn->forward) {
                    zProgressScript_MoveTo(turn->forward, percent);
                }
                if (turn->backward) {
                    zProgressScript_JumpTo(turn->backward, percent);
                }
            }
        } else if (turn->currIncrement > 0.0f) {
            turn->currIncrement -= incrRate * dt;
            if (turn->currIncrement <= 0.0f) {
                turn->currIncrement = 0.0f;
                result = -1;
            }

            F32 percent = 100.0f * turn->currIncrement / asset->goalIncrement;
            if (turn->forward) {
                zProgressScript_JumpTo(turn->forward, percent);
            }
            // BUG: tests forward, not backward
            if (turn->forward) {
                zProgressScript_MoveTo(turn->backward, percent);
            }
        } else {
            turn->currIncrement += incrRate * dt;
            if (turn->currIncrement >= 0.0f) {
                turn->currIncrement = 0.0f;
                result = -1;
            }

            F32 percent = 100.0f * turn->currIncrement / asset->goalIncrement;
            if (turn->forward) {
                zProgressScript_MoveTo(turn->forward, percent);
            }
            // BUG: tests forward, not backward
            if (turn->forward) {
                zProgressScript_JumpTo(turn->backward, percent);
            }
        }
    } else {
        if (turn->turnState == eTurnStateIdle) {
            F32 turnDir = zTurn_GetTurnDirection();
            if (turnDir > sTurnMinDot && (!(asset->turnFlags & 0x4) || asset->goalIncrement < 0)) {
                turn->turnState = eTurnStateTurnLeft;
            } else if (turnDir < -sTurnMinDot && (!(asset->turnFlags & 0x4) || asset->goalIncrement > 0)) {
                turn->turnState = eTurnStateTurnRight;
            } else {
                zTurn_UpdateOrientation(turn, 0.0f);
                return false;
            }
        }

        F32 turnRate = asset->turnRate / asset->increment;
        if (turn->turnState == eTurnStateTurnRight) {
            bPlayerTurning = true;
            turn->currIncrement += turnRate * dt;
        } else {
            bPlayerTurning = true;
            turn->currIncrement -= turnRate * dt;
        }

        if ((prevIncrement < asset->goalIncrement && turn->currIncrement >= asset->goalIncrement) ||
            (prevIncrement > asset->goalIncrement && turn->currIncrement <= asset->goalIncrement)) {
            result = 1;
        }

        if (zTurn_IntFloor(prevIncrement) != zTurn_IntFloor(turn->currIncrement)) {
            F32 turnDir = zTurn_GetTurnDirection();
            if (turnDir > sTurnMinDot && (!(asset->turnFlags & 0x4) || asset->goalIncrement < 0)) {
                turn->turnState = eTurnStateTurnLeft;
            } else if (turnDir < -sTurnMinDot && (!(asset->turnFlags & 0x4) || asset->goalIncrement > 0)) {
                turn->turnState = eTurnStateTurnRight;
            } else {
                turn->turnState = eTurnStateIdle;
                turn->currIncrement = zTurn_IntFloor(0.5f + turn->currIncrement);
            }
        }

        if (turn->runFlags & 0x2) {
            F32 angle = turn->currIncrement * asset->increment;
            bool singularity = false;
            while (angle >= 360.0f) {
                angle -= 360.0f;
                singularity = true;
            }
            while (angle < 0.0f) {
                angle += 360.0f;
                singularity = true;
            }

            turn->currIncrement = angle / asset->increment;
            if (turn->forward) {
                F32 percent = 100.0f * angle / 360.0f;
                if (turn->turnState == eTurnStateTurnRight) {
                    if (singularity) {
                        zProgressScript_MoveTo(turn->forward, 100.0f);
                        zProgressScript_JumpTo(turn->forward, 0.0f);
                    }

                    zProgressScript_MoveTo(turn->forward, percent);
                    if (turn->backward) {
                        zProgressScript_JumpTo(turn->backward, percent);
                    }
                } else {
                    zProgressScript_JumpTo(turn->forward, percent);
                    if (turn->backward) {
                        if (singularity) {
                            zProgressScript_MoveTo(turn->backward, 0.0f);
                            zProgressScript_JumpTo(turn->backward, 100.0f);
                        }

                        zProgressScript_MoveTo(turn->backward, percent);
                    }
                }
            }
        } else {
            if (turn->currIncrement > asset->maxIncrement) {
                turn->currIncrement = asset->maxIncrement;
                turn->turnState = eTurnStateIdle;
            }
            if (turn->currIncrement < asset->minIncrement) {
                turn->currIncrement = asset->minIncrement;
                turn->turnState = eTurnStateIdle;
            }

            if (turn->forward) {
#if !IN_JUL19
                if (asset->goalIncrement == 0) {
                    asset->goalIncrement = 1;
                }
#endif

                F32 percent = 100.0f * turn->currIncrement / asset->goalIncrement;
                if (percent > turn->forward->percent) {
                    zProgressScript_MoveTo(turn->forward, percent);
                    if (turn->backward) {
                        zProgressScript_JumpTo(turn->backward, percent);
                    }
                } else {
                    zProgressScript_JumpTo(turn->forward, percent);
                    if (turn->backward) {
                        zProgressScript_MoveTo(turn->backward, percent);
                    }
                }
            }
        }
    }

    if (result == -1) {
        zEntEvent(turn, eEventFailure);
    } else if (result == 1) {
        zEntEvent(turn, eEventSuccess);
    }

    deltaYaw = DEG2RAD(turn->currIncrement * asset->increment) - deltaYaw;
    while (deltaYaw > M_PI) {
        deltaYaw -= 2.0f * M_PI;
    }
    while (deltaYaw < -M_PI) {
        deltaYaw += 2.0f * M_PI;
    }

    zTurn_UpdateOrientation(turn, deltaYaw);

    if (turn->object && turn->object->model && deltaYaw != 0.0f && bPlayerTurning == true) {
        turn_smoke_particle.Emit(*(xVec3*)&turn->object->model->Mat->pos, deltaYaw);
    }

    return bPlayerTurning;
}

namespace {
    class LaunchLeavesParticle
    {
    public:
        typedef ptank_pool__pos_color_size_rot pool_type;

        struct EmitState
        {
            // GUESSED NAMES, except start
            F32 floor_height;
            xVec3 start;
            xVec3 path;
        };

        xVec3 position;
        F32 radius;
        xVec3 base_pos;
        F32 floor_height;
        xVec3 path;
        xVec3 sway_dir;
        F32 sway_time;
        F32 rotation;

        void emit(EmitState& emit_state)
        {
            base_pos = position = emit_state.start;
            radius = 0.5f;
            floor_height = emit_state.floor_height;

            F32 z = 0.8f * xurand() + -0.4f;
            xVec3Init(path, 0.8f * xurand() + -0.4f, -1.0f, z);

            F32 ang = 2.0f * M_PI * xurand() - M_PI;
            xVec3Init(sway_dir, isin(ang), 0.0f, icos(ang));

            sway_time = 2.0f * M_PI * xurand();
            xVec3Add(emit_state.start, emit_state.path);
        }

        void emit_uv(EmitState&)
        {
        }

        bool update_position(F32 dt)
        {
            if (base_pos.y <= floor_height) {
                return true;
            }

            xVec3AddScaled(base_pos, path, dt);
            sway_time += dt;
            sway_time = xDangleClampFast(sway_time);
            rotation = M_PI_4 * isin(sway_time);

            position = base_pos;
            position.y += 1.0f;
            position.y -= icos(rotation);
            xVec3AddScaled(position, sway_dir, isin(rotation));
            return false;
        }

        void update_render(pool_type* pool)
        {
            *pool->pos = position;
            pool->color->r = 0xFF;
            pool->color->g = 0xFF;
            pool->color->b = 0xFF;

            F32 alpha = base_pos.y - floor_height;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
            pool->color->a = alpha > 1.0f ? 0xFF : (S32)(255.0f * alpha);

            pool->size->assign(radius);
            pool->SetRot(rotation);
        }

        void update_uv(F32, pool_type*)
        {
        }
    };

    class LeavesSystem : public zParticleSystemHelper<LaunchLeavesParticle, LaunchLeavesParticle>
    {
    public:
        RwTexture* leaf_texture;

        void SceneInit()
        {
            Reset();

            xParticleBatchSystem params;
            params.rs.texture = leaf_texture = (RwTexture*)xSTFindAsset(HASH_leaf_palm_NJ);
            params.rs.src_blend = rwBLENDSRCALPHA;
            params.rs.dst_blend = rwBLENDINVSRCALPHA;
            params.rs.flags = 0;
            params.context = NULL;
            Init(params);
        }

        void Emit(const xVec3& start, const xVec3& end, F32, F32& num_leaves, F32 floor_height)
        {
            xVec3 delta;
            xVec3Sub(delta, end, start);

            xVec3 dir;

            F32 len = xVec3NormalizeSafe(dir, delta);
            if (len != 0.0f) {
                num_leaves += 2.0f * len;

                LaunchLeavesParticle::EmitState emit_state;
                emit_state.start = start;
                emit_state.floor_height = floor_height;
                xVec3SMul(emit_state.path, dir, 0.5f);
                zParticleSystemHelper<LaunchLeavesParticle, LaunchLeavesParticle>::Emit(num_leaves, emit_state);
            }
        }
    };

    LeavesSystem leaves_particle_system;

    bool GetEmitBone(zLaunch* ent, xVec3& cur_pos)
    {
        if (!ent || !ent->object) {
            return false;
        }

        if (!ent->object->model) {
            return false;
        }

        if (!ent->leaves.have_bone_pos) {
            if (ent->launchAsset->leaves_bone > ent->object->model->BoneCount) {
                ent->launchAsset->leaves_bone = ent->object->model->BoneCount;
            }

            xModelGetBoneLocation(ent->leaves.last_bone_pos, *ent->object->model, ent->launchAsset->leaves_bone);
            ent->leaves.have_bone_pos = true;
            return false;
        }

        xModelGetBoneLocation(cur_pos, *ent->object->model, ent->launchAsset->leaves_bone);
        return true;
    }

    void zLaunch_UpdateLeaves(zLaunch* launch, F32 dt)
    {
        if (launch->launchAsset->launchFlags & 0x2) {
            xVec3 cur_pos;
            if (GetEmitBone(launch, cur_pos)) {
                leaves_particle_system.Emit(launch->leaves.last_bone_pos, cur_pos, dt, launch->leaves.num_leaves,
                                            launch->object->model->Mat->pos.y);
                launch->leaves.last_bone_pos = cur_pos;
            }
        }
    }
} // namespace

void zLaunch_SceneInit(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        zLaunch* launch = &launchList[i];
        xEnt* ent = launch->object;
        if (ent->baseType == eBaseTypeStatic) {
            zEntSimpleObj* simp = (zEntSimpleObj*)ent;
            simp->sflags |= 0x8;
            simp->move = zEntSimpleObj_CustomMove;
        }

        xVec3 disp;
        xVec3Sub(&disp, launch->target, (xVec3*)&ent->model->Mat->pos);
        launch->jumpYaw = xatan2(disp.x, disp.z);
    }

    leaves_particle_system.SceneInit();
}

void zLaunch_SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        zLaunch_Reset(&launchList[i]);
    }
}

void zLaunch_Init(xBase& data, xDynAsset& asset, size_t)
{
    zLaunch_Init((zLaunch*)&data, (zLaunchAsset*)&asset);
}

void zLaunch_Init(zLaunch* launch, zLaunchAsset* asset)
{
    xBaseInit(launch, asset);
    launch->launchAsset = asset;
    launch->eventFunc = zLaunch_EventCB;
    launch->type = eInteractionTypeLaunch;
    launch->leaves.num_leaves = 0.0f;
    launch->leaves.have_bone_pos = false;

    if (launch->linkCount)
        launch->link = (xLinkAsset*)(asset + 1);
    else
        launch->link = NULL;

    launch->object = (xEnt*)zSceneFindObject(asset->launchObject);

    launch->target = NULL;
    U32 size;
    void* obj = xSTFindAsset(asset->targetAsset, &size);
    if (obj) {
        PKRAssetTOCInfo assetInfo;
        xSTGetAssetInfo(asset->targetAsset, &assetInfo);
        if (assetInfo.typeref->typetag == 'MRKR') {
            launch->target = (xVec3*)obj;
        }
        xDynAsset* da = (xDynAsset*)obj;
        if (da->type == xStrHash(location_asset::type_name())) {
            launch->target = &((location_asset*)obj)->loc;
        }
    }

    zLaunch_Reset(launch);
}

void zLaunch_Reset(zLaunch* launch)
{
    launch->runFlags = launch->launchAsset->launchFlags;
    launch->launchState = eLaunchStateReleased;
    launch->leaves.num_leaves = 0.0f;
    launch->leaves.have_bone_pos = false;
}

static void zLaunch_StartBlur(zLaunch*)
{
    if (!((zPlayer*)ZPLAYER)->mblur_active()) {
        if (!((zPlayer*)ZPLAYER)->mblur_activate(0.0f, 0.0f))
            return;
    }

#if IN_JUL19
    ((zPlayer*)ZPLAYER)->mblur_set_config(1.0f, 1.5f, 1.5f, 1.5f, 1.0f, 0.1f, 500.0f, 32);
    ((zPlayer*)ZPLAYER)->mblur_set_lifetime(0.15f, 0.1f);
#else
    ((zPlayer*)ZPLAYER)->mblur_set_config(1.0f, 1.5f, 1.5f, 1.5f, 1.0f, 0.075f, 500.0f, 32);
    ((zPlayer*)ZPLAYER)->mblur_set_lifetime(0.05f, 0.1f);
#endif
    ((zPlayer*)ZPLAYER)->mblur_set_alpha(0.2f, 0.1f);
}

static void zLaunch_StopBlur(zLaunch*)
{
    if (((zPlayer*)ZPLAYER)->mblur_active()) {
        ((zPlayer*)ZPLAYER)->mblur_set_lifetime(0.0f, 0.1f);
        ((zPlayer*)ZPLAYER)->mblur_set_alpha(0.0f, 0.1f);
    }

    ((zPlayer*)ZPLAYER)->mblur_set_default_config();
}

bool zLaunch_Update(zLaunch* launch, F32 dt)
{
    xAnimSingle* playerSingle = ZPLAYER->model->Anim->Single;
    F32 newAlpha = 0.0f;

    if (!(launch->runFlags & 0x1)) {
        launch->currAlpha = 0.0f;
        launch->launchState = eLaunchStateReleased;
    }
    else if (launch->launchState == eLaunchStateReleased) {
        xVec3 disp;
        xVec3Sub(&disp, (xVec3*)&ZPLAYER->model->Mat->pos, (xVec3*)&launch->object->model->Mat->pos);

        F32 len2 = xVec3Length2(&disp);
        F32 yaw = xatan2(ZPLAYER->model->Mat->at.x, ZPLAYER->model->Mat->at.z);

        F32 yawDiff = launch->jumpYaw - yaw;
        if (yawDiff > M_PI)
            yawDiff -= 2.0f * M_PI;
        else if (yawDiff < -M_PI)
            yawDiff += 2.0f * M_PI;
        bool inRange = false;
        if (len2 < sLaunchMaxDist2) {
            if (yawDiff > -sLaunchHalfYawRange && yawDiff < sLaunchHalfYawRange) {
                newAlpha = sMaxDrawAlpha;
                inRange = true;
            } else {
                newAlpha = sMinDrawAlpha;
            }
        } else {
            newAlpha = sMinDrawAlpha * (len2 - sMaxDrawDist2) / (sLaunchMaxDist2 - sMaxDrawDist2);
        }

        if (inRange && (globals.pad0->pressed & k_XPAD_A) &&
            ((zCommonPlayer*)ZPLAYER)->AllowInteraction(launch)) {
            launch->launchState = eLaunchStateIntro;
            ((zCommonPlayer*)ZPLAYER)->currAction = launch;
            launch->initYaw = yaw;
            launch->deltaYaw = yawDiff;
            xVec3Copy(&launch->initPos, (xVec3*)&ZPLAYER->model->Mat->pos);
            xMat4x3Copy(&launch->playerMat, (xMat4x3*)ZPLAYER->model->Mat);

            zEntEvent(launch, eEventStart);
        }
    }
    else if (launch->launchState == eLaunchStateIntro) {
        F32 factor = playerSingle->Time / playerSingle->State->Data->Duration;
        F32 currYaw = launch->initYaw + launch->deltaYaw * factor;
        xVec3Sub(&launch->playerMat.pos, (xVec3*)&launch->object->model->Mat->pos, &launch->initPos);
        xVec3SMulBy(&launch->playerMat.pos, factor);
        xVec3AddTo(&launch->playerMat.pos, &launch->initPos);
        xMat3x3RotY(&launch->playerMat, currYaw);
    }
    else if (launch->launchState == eLaunchStateWindupGrab) {
#if IN_JUL19
        if (playerSingle->Time > sLaunchReelInBegin) {
#else
        F32 reelInBegin;
        if (launch->launchAsset->launchType == xStrHash("pull")) {
            reelInBegin = sLaunchReelInBeginPull;
        } else {
            reelInBegin = sLaunchReelInBeginBounce;
        }
        if (playerSingle->Time > reelInBegin) {
#endif
            launch->launchState = eLaunchStateWindupReelIn;
        }
    }
    else if (launch->launchState == eLaunchStateWindupReelIn) {
        if (strcmp(playerSingle->State->Name, "ActionLaunchIdle01") == 0) {
            if (!(globals.pad0->on & k_XPAD_A)) {
                launch->launchState = eLaunchStateFlingBegin;
                zEntEvent(launch, eEventSuccess);
                zEntEvent(launch, eEventStartMoving);
            } else {
                launch->launchState = eLaunchStateWindupFlingWait;
                zEntEvent(launch, eEventSuccess);
            }
        } else {
            if (!(globals.pad0->on & k_XPAD_A)) {
                launch->launchState = eLaunchStateReleased;
            }
        }

        if (globals.pad0->on & (k_XPAD_B | k_XPAD_C | k_XPAD_D)) {
            launch->launchState = eLaunchStateReleased;
        }
    } else if (launch->launchState == eLaunchStateWindupFlingWait) {
        if (globals.pad0->on & (k_XPAD_B | k_XPAD_C | k_XPAD_D)) {
            launch->launchState = eLaunchStateReleased;
        } else if (!(globals.pad0->on & k_XPAD_A)) {
            launch->launchState = eLaunchStateFlingBegin;
            zEntEvent(launch, eEventStartMoving);
            zLaunch_StartBlur(launch);
        }
    }
    else if (launch->launchState == eLaunchStateFlingBegin) {
    }
    else if (launch->launchState == eLaunchStateFlungLift) {
        launch->param += dt;
        if (launch->param > launch->path.minTime) {
            launch->launchState = eLaunchStateFlungFall;
            zEntEvent(launch, eEventArriveHalfway);
        }
    }
    else if (launch->launchState == eLaunchStateFlungFall) {
        launch->param += dt;
        if (launch->param > launch->path.maxTime) {
            launch->launchState = eLaunchStateFlungLand;
            xVec3Copy(&launch->playerMat.pos, launch->target);
            zEntEvent(launch, eEventStopMoving);
            zLaunch_StopBlur(launch);
        }
    }

    F32 alphaDiff = newAlpha - launch->currAlpha;
    F32 maxUp = sAlphaUpRate * dt;
    F32 maxDown = -sAlphaDownRate * dt;
    if (alphaDiff > maxUp) {
        alphaDiff = maxUp;
    } else if (alphaDiff < maxDown) {
        alphaDiff = maxDown;
    }
    launch->currAlpha += alphaDiff;
    if (launch->currAlpha < 0.0f)
        launch->currAlpha = 0.0f;
    else if (launch->currAlpha > 1.0f)
        launch->currAlpha = 1.0f;

    if (launch->launchState == eLaunchStateFlungLift || launch->launchState == eLaunchStateFlungFall) {
        xParabolaEvalPos(&launch->path, &launch->playerMat.pos, launch->param);
    }

    zLaunch_UpdateLeaves(launch, dt);
    return launch->currAlpha > EPSILON;
}

void zLaunch_Render(zLaunch* launch)
{
    if (launch->currAlpha > EPSILON) {
        xMat4x3 mat;
        xVec3Copy(&mat.pos, (xVec3*)&launch->object->model->Mat->pos);
        xVec3Copy(&mat.right, (xVec3*)&launch->object->model->Mat->right);
        xVec3Copy(&mat.up, (xVec3*)&launch->object->model->Mat->at);
        xVec3Inv(&mat.at, (xVec3*)&launch->object->model->Mat->up);
        mat.pos.y += 0.01f;

#if IN_JUL19
        zReticle_RenderSwirl(&mat, sLogoAngle, launch->currAlpha);
        mat.pos.y += 0.01f;
        zReticle_RenderLetter(&mat, launch->currAlpha);
#else
        xColor color;
        color.a = 255.0f * launch->currAlpha;
        zReticle_GetSwirlColor(&color);
        zReticle_RenderSwirl(&mat, sLogoAngle, color);
        mat.pos.y += 0.01f;
        zReticle_GetLetterColor(&color);
        zReticle_RenderLetter(&mat, color);
#endif
    }
}

void zLaunch_EarlyQuit(zLaunch* launch)
{
    switch (launch->launchState) {
    case eLaunchStateReleased:
        break;

    case eLaunchStateIntro:
    case eLaunchStateWindupGrab:
    case eLaunchStateWindupReelIn:
    case eLaunchStateWindupFlingWait:
    case eLaunchStateFlingBegin:
    case eLaunchStateFlungLand:
        launch->launchState = eLaunchStateReleased;
        break;

    case eLaunchStateFlungLift:
    case eLaunchStateFlungFall:
        launch->launchState = eLaunchStateReleased;
        xParabolaEvalVel(&launch->path, &ZPLAYER->frame->vel, launch->param);
        break;
    }

#if !IN_JUL19
    zLaunch_StopBlur(launch);
#endif
}

void zLaunch_GotoLiftState(zLaunch* launch)
{
    zLaunchAsset* asset = launch->launchAsset;
    launch->launchState = eLaunchStateFlungLift;

    xVec3Copy(&launch->path.initPos, (xVec3*)&ZPLAYER->model->Mat->pos);

    F32 peak = launch->path.initPos.y;
    if (peak < launch->target->y)
        peak = launch->target->y;
    peak += asset->height;
    F32 peakTime = xsqrt(2.0f * (peak - launch->path.initPos.y) / asset->gravity);
    F32 fallTime = xsqrt(2.0f * (peak - launch->target->y) / asset->gravity);

    launch->path.initVel.y = asset->gravity * peakTime;
    F32 airTime = peakTime + fallTime;
    launch->path.initVel.x = (launch->target->x - launch->path.initPos.x) / airTime;
    launch->path.initVel.z = (launch->target->z - launch->path.initPos.z) / airTime;
    launch->path.gravity = asset->gravity;
    launch->path.minTime = peakTime - 0.5f * sLaunchFlipLength;
    launch->path.maxTime = airTime;

    launch->param = globals.update_dt;
    xParabolaEvalPos(&launch->path, &launch->playerMat.pos, launch->param);
}

void zLaunch_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zLaunch* launch = (zLaunch*)to;

    switch (toEvent) {
    case eEventOn:
        launch->runFlags |= 0x1;
        break;

    case eEventOff:
        launch->runFlags &= ~0x1;
        break;

    case eEventStop:
        zLaunch_EarlyQuit(launch);
        break;
    }
}

static U32 zLaunch_PlayGrab(xAnimTransition*, xAnimSingle*, void* object)
{
    zCommonPlayer* commonPlayer = (zCommonPlayer*)ZPLAYER;
    xAnimSingle* single = commonPlayer->model->Anim->Single;
    if (strcmp(single->State->Name, "ActionLaunchGrab01") == 0 && commonPlayer->currAction &&
        commonPlayer->currAction->object == object) {
        return 1;
    }

    return 0;
}

static U32 zLaunch_PlayLaunch(xAnimTransition*, xAnimSingle*, void*)
{
    zLaunch* launch = (zLaunch*)((zCommonPlayer*)ZPLAYER)->currAction;
    return launch->launchState > eLaunchStateWindupFlingWait;
}

static void zLaunch_MatchGrabCB(xAnimState*, xAnimSingle* anim, void*)
{
    xAnimSingle* playerSingle = ZPLAYER->model->Anim->Single;
    if (strcmp(playerSingle->State->Name, "ActionLaunchGrab01") == 0) {
        anim->CurrentSpeed = playerSingle->CurrentSpeed;
        anim->Time = playerSingle->Time;
    } else {
        anim->CurrentSpeed = 1.0f;
    }
}

static void zLaunch_MatchGrabIdleCB(xAnimState*, xAnimSingle* anim, void*)
{
    xAnimSingle* playerSingle = ZPLAYER->model->Anim->Single;
    if (strcmp(playerSingle->State->Name, "ActionLaunchIdle01") == 0) {
        anim->CurrentSpeed = playerSingle->CurrentSpeed;
        anim->Time = playerSingle->Time;
    } else {
        anim->CurrentSpeed = 1.0f;
    }
}

static void zLaunch_LaunchStateCB(xAnimState*, xAnimSingle* anim, void*)
{
    xAnimSingle* playerSingle = ZPLAYER->model->Anim->Single;
    if (strcmp(playerSingle->State->Name, "ActionLaunchFlingBegin01") == 0) {
        anim->CurrentSpeed = playerSingle->CurrentSpeed;
        anim->Time = playerSingle->Time;
    } else {
        anim->CurrentSpeed = 1.0f;
    }
}

static U32 zLaunch_AbortLaunch(xAnimTransition*, xAnimSingle*, void* object)
{
    zCommonPlayer* commonPlayer = (zCommonPlayer*)ZPLAYER;
    if (!commonPlayer->currAction) {
        return 1;
    }

    if (commonPlayer->currAction->object == object) {
        zLaunch* launch = (zLaunch*)commonPlayer->currAction;
        return launch->launchState == eLaunchStateReleased;
    }

    return 0;
}

static U32 zLaunch_StartCB(xAnimTransition*, xAnimSingle*, void* object)
{
    xEnt* ent = (xEnt*)object;
    ent->chkby &= (U8)~k_XENT_COLLTYPE_PC;
    return 0;
}

static U32 zLaunch_StopCB(xAnimTransition*, xAnimSingle*, void* object)
{
    xEnt* ent = (xEnt*)object;
    ent->chkby |= k_XENT_COLLTYPE_PC;
    return 0;
}

xAnimTable* zLaunch_CreateAnimTable()
{
    xAnimTable* table = xAnimTableNew("Launch");

    xAnimTableNewState(table, "Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Grab01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, zLaunch_MatchGrabCB);
    xAnimTableNewState(table, "GrabIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, zLaunch_MatchGrabIdleCB);
    xAnimTableNewState(table, "Launch01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, zLaunch_LaunchStateCB);
#if !IN_JUL19
    xAnimTableNewState(table, "Fail01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif

#if IN_JUL19
    xAnimTableNewTransition(table, "Idle01", "Grab01", zLaunch_PlayGrab, zLaunch_StartCB, 0, 0, 0.0f, 0.0f, 10, 0, 0.0f);
#else
    xAnimTableNewTransition(table, "Idle01 Fail01", "Grab01", zLaunch_PlayGrab, zLaunch_StartCB, 0, 0, 0.0f, 0.0f, 10, 0, 0.15f);
#endif
    xAnimTableNewTransition(table, "Grab01", "GrabIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 10, 0, 0.0f);
    xAnimTableNewTransition(table, "GrabIdle01", "Launch01", zLaunch_PlayLaunch, NULL, 0, 0, 0.0f, 0.0f, 10, 0, 0.0f);
    xAnimTableNewTransition(table, "Launch01", "Idle01", NULL, zLaunch_StopCB, AnimTransition_Default, 0, 0.0f, 0.0f, 10, 0, 0.0f);

#if IN_JUL19
    xAnimTableNewTransition(table, "Grab01 GrabIdle01", "Idle01", zLaunch_AbortLaunch, zLaunch_StopCB, 0, 0, 0.0f, 0.0f, 20, 0, 0.15f);
#else
    xAnimTableNewTransition(table, "Grab01 GrabIdle01", "Fail01", zLaunch_AbortLaunch, zLaunch_StopCB, 0, 0, 0.0f, 0.0f, 20, 0, 0.15f);
    xAnimTableNewTransition(table, "Fail01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 10, 0, 0.0f);
#endif

    return table;
}

void zLift_SceneInit(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        xEnt* ent = liftList[i].object;
        if (ent->baseType == eBaseTypeStatic) {
            zEntSimpleObj* simp = (zEntSimpleObj*)ent;
            simp->sflags |= 0x8;
            simp->move = zEntSimpleObj_CustomMove;
        }
    }
}

void zLift_SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        zLift_Reset(&liftList[i]);
    }
}

void zLift_Init(xBase& data, xDynAsset& asset, size_t)
{
    zLift_Init((zLift*)&data, (zLiftAsset*)&asset);
}

void zLift_Init(zLift* lift, zLiftAsset* asset)
{
    xBaseInit(lift, asset);
    lift->liftAsset = asset;
    lift->eventFunc = zLift_EventCB;
    lift->type = eInteractionTypeLift;

    if (lift->linkCount) {
        lift->link = (xLinkAsset*)(asset + 1);
    } else {
        lift->link = NULL;
    }

    lift->object = (xEnt*)zSceneFindObject(asset->liftObject);

    if (asset->forwardScript) {
        lift->forward = (zProgressScript*)zSceneFindObject(asset->forwardScript);
    } else {
        lift->forward = NULL;
    }

    if (asset->backwardScript) {
        lift->backward = (zProgressScript*)zSceneFindObject(asset->backwardScript);
    } else {
        lift->backward = NULL;
    }

    lift->stand = (pointer_asset*)xSTFindAsset(asset->standPointer);

    zLift_Reset(lift);
}

void zLift_ResetLift(zLift* lift)
{
    lift->info.lift.origHeight = lift->object->model->Mat->pos.y;
    lift->runFlags = 0;
}

void zLift_ResetTilt(zLift* lift)
{
    xMat4x3* mat = (xMat4x3*)lift->object->model->Mat;
    xMat3x3Copy(&lift->info.tilt.origMat, mat);

    xVec3 dir;
    dir.y = 0.0f;
    F32 radYaw = DEG2RAD(lift->stand->yaw);
    dir.x = isin(radYaw);
    dir.z = icos(radYaw);

    F32 rightDot = xabs(xVec3Dot(&mat->right, &dir));
    F32 atDot = xabs(xVec3Dot(&mat->at, &dir));

    xVec3 offset;
    xVec3Sub(&offset, &lift->stand->loc, &mat->pos);

    if (rightDot < atDot) {
        if (xVec3Dot(&mat->at, &offset) > 0.0f) {
            xVec3Init(&lift->info.tilt.rotVec, -1.0f, 0.0f, 0.0f);
        } else {
            xVec3Init(&lift->info.tilt.rotVec, 1.0f, 0.0f, 0.0f);
        }
    } else {
        if (xVec3Dot(&mat->right, &offset) > 0.0f) {
            xVec3Init(&lift->info.tilt.rotVec, 0.0f, 0.0f, 1.0f);
        } else {
            xVec3Init(&lift->info.tilt.rotVec, 0.0f, 0.0f, -1.0f);
        }
    }
}

void zLift_Reset(zLift* lift)
{
    lift->liftState = eLiftStateIdle;

    if (lift->liftAsset->liftFlags & k_ZLIFT_TILT) {
        zLift_ResetTilt(lift);
    } else {
        zLift_ResetLift(lift);
    }
}

void zLift_Start(zLift* lift)
{
    ((zCommonPlayer*)ZPLAYER)->GotoInteraction(lift, lift->stand);
}

void zLift_Stop(zLift* lift)
{
    if (lift->liftState == eLiftStateStruggle) {
        lift->liftState = eLiftStateDrop;
    }

    lift->object->chkby |= k_XENT_COLLTYPE_PC;
#if !IN_JUL19
    ((zCommonPlayer*)ZPLAYER)->StopInteraction(lift);
#endif
}

void zLift_Ready(zLift* lift)
{
    zEntEvent(lift, eEventStart);

    zLiftAsset* asset = lift->liftAsset;
    lift->liftState = eLiftStateStruggle;
    xMat4x3Copy(&lift->playerMat, (xMat4x3*)ZPLAYER->model->Mat);

    if (lift->forward) {
        zProgressScript_JumpTo(lift->forward, 0.0f);
    }
    if (lift->backward) {
        zProgressScript_JumpTo(lift->backward, 0.0f);
    }

    lift->buttonTimer = 1.0f + 1.0f / asset->buttonFreq;
    lift->speed = 0.0f;

    xVec3 hand;
    xMat4x3 tmpMat;
    xMat4x3Mul(&tmpMat, (xMat4x3*)&ZPLAYER->model->Mat[sLiftBoneIndex], (xMat4x3*)ZPLAYER->model->Mat);
    xMat3x3RMulVec(&hand, &tmpMat, &sLiftBoneOffset);
    xVec3AddTo(&hand, &tmpMat.pos);
    xVec3SubFrom(&hand, (xVec3*)&lift->object->model->Mat->pos);

    lift->contactOffset.x = xVec3Dot(&hand, (xVec3*)&lift->object->model->Mat->right);
    lift->contactOffset.y = xVec3Dot(&hand, (xVec3*)&lift->object->model->Mat->up);
    lift->contactOffset.z = xVec3Dot(&hand, (xVec3*)&lift->object->model->Mat->at);
}

bool zLift_Update(zLift* lift, F32 dt)
{
    zLiftAsset* asset = lift->liftAsset;
    bool bAOIC_is_on = false;

    if (lift->liftState == eLiftStateIdle) {
    } else if (lift->liftState == eLiftStateStruggle) {
        if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_B)) {
            bAOIC_is_on = false;
            lift->buttonTimer = 0.0f;
        } else {
            bAOIC_is_on = true;
            lift->buttonTimer += dt;
        }

        F32* time = &ZPLAYER->model->Anim->Single->Time;
        F32 dur = ZPLAYER->model->Anim->Single->State->Data->Duration;
        if (asset->buttonFreq < EPSILON || lift->buttonTimer < 1.0f / asset->buttonFreq) {
            *time += asset->progressSpeed * dt;
            if (*time > dur) {
                *time = dur;
                lift->liftState = eLiftStateToss;
                lift->object->chkby |= k_XENT_COLLTYPE_PC;
                if (lift->forward) {
                    zProgressScript_MoveTo(lift->forward, 100.0f);
                }
                if (lift->backward) {
                    zProgressScript_JumpTo(lift->backward, 100.0f);
                }

                zEntEvent(lift, eEventThrown);
            } else {
                F32 percent = 100.0f * (*time / dur);
                if (lift->forward) {
                    zProgressScript_MoveTo(lift->forward, percent);
                }
                if (lift->backward) {
                    zProgressScript_JumpTo(lift->backward, percent);
                }
            }
        } else if (*time > EPSILON) {
            *time -= asset->slipSpeed * dt;
            if (*time < 0.0f) {
                *time = 0.0f;
                if (lift->forward) {
                    zProgressScript_JumpTo(lift->forward, 0.0f);
                }
                if (lift->backward) {
                    zProgressScript_MoveTo(lift->backward, 0.0f);
                }

                zEntEvent(lift, eEventFailure);
            } else {
                F32 percent = 100.0f * (*time / dur);
                if (lift->forward) {
                    zProgressScript_JumpTo(lift->forward, percent);
                }
                if (lift->backward) {
                    zProgressScript_MoveTo(lift->backward, percent);
                }
            }
        }

        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, (xMat4x3*)&ZPLAYER->model->Mat[sLiftBoneIndex], (xMat4x3*)ZPLAYER->model->Mat);
        xMat3x3RMulVec(&lift->contactPoint, &tmpMat, &sLiftBoneOffset);
        xVec3AddTo(&lift->contactPoint, &tmpMat.pos);

        if (asset->liftFlags & k_ZLIFT_TILT) {
            zLift_CalcTilt(lift);
            zLift_MoveTilt(lift);
        } else {
            zLift_MoveLift(lift);
        }
    } else if (lift->liftState == eLiftStateToss) {
        if (asset->liftFlags & k_ZLIFT_TILT) {
            zLiftRotate* rot = &lift->info.tilt;
            rot->currAngle += DEG2RAD(asset->tossSpeed) * dt;
            F32 rFinal = DEG2RAD(asset->finalPos);
            if (rot->currAngle > rFinal) {
                rot->currAngle = rFinal;
                zLift_MoveTilt(lift);
                lift->liftState = eLiftStateIdle;
                zEntEvent(lift, eEventSuccess);
                lift->runFlags |= k_ZLIFT_COMPLETED;
            } else {
                zLift_MoveTilt(lift);
            }
        } else {
            lift->contactPoint.y += asset->tossSpeed * dt;
            zLift_MoveLift(lift);
            if (lift->object->model->Mat->pos.y - lift->info.lift.origHeight > asset->finalPos) {
                lift->object->model->Mat->pos.y = asset->finalPos + lift->info.lift.origHeight;
                lift->liftState = eLiftStateIdle;
                zEntEvent(lift, eEventSuccess);
                lift->runFlags |= k_ZLIFT_COMPLETED;
            }
        }
    } else if (lift->liftState == eLiftStateDrop) {
        if (asset->liftFlags & k_ZLIFT_TILT) {
            zLiftRotate* rot = &lift->info.tilt;
            lift->speed -= DEG2RAD(asset->dropGravity) * dt;
            rot->currAngle += lift->speed * dt;
            if (rot->currAngle < 0.0f) {
                rot->currAngle = 0.0f;
                zLift_MoveTilt(lift);
                lift->liftState = eLiftStateIdle;
                if (lift->forward) {
                    zProgressScript_JumpTo(lift->forward, 0.0f);
                }
                if (lift->backward) {
                    zProgressScript_MoveTo(lift->backward, 0.0f);
                }

                zEntEvent(lift, eEventStopMoving);
            } else {
                zLift_MoveTilt(lift);
            }
        } else {
            lift->speed -= asset->dropGravity * dt;
            lift->contactPoint.y += lift->speed * dt;
            zLift_MoveLift(lift);
            if (lift->object->model->Mat->pos.y < lift->info.lift.origHeight) {
                lift->object->model->Mat->pos.y = lift->info.lift.origHeight;
                lift->liftState = eLiftStateIdle;
                if (lift->forward) {
                    zProgressScript_JumpTo(lift->forward, 0.0f);
                }
                if (lift->backward) {
                    zProgressScript_MoveTo(lift->backward, 0.0f);
                }

                zEntEvent(lift, eEventStopMoving);
            }
        }
    }

    return bAOIC_is_on;
}

void zLift_Render(zLift*)
{
}

void zLift_MoveLift(zLift* lift)
{
    RwMatrix* mat = lift->object->model->Mat;
    F32 offsetY = mat->right.y * lift->contactOffset.x;
    offsetY += mat->up.y * lift->contactOffset.y;
    offsetY += mat->at.y * lift->contactOffset.z;
    mat->pos.y = lift->contactPoint.y - offsetY;
}

void zLift_CalcTilt(zLift* lift)
{
    zLiftRotate* rot = &lift->info.tilt;
    xVec3 local, contact;

    xVec3Sub(&contact, &lift->contactPoint, (xVec3*)&lift->object->model->Mat->pos);

    local.x = xVec3Dot(&rot->origMat.right, &contact);
    local.y = xVec3Dot(&rot->origMat.up, &contact);
    local.z = xVec3Dot(&rot->origMat.at, &contact);
    xVec3AddScaled(&local, &rot->rotVec, -xVec3Dot(&local, &rot->rotVec));

    xVec3SMul(&contact, &rot->rotVec, -xVec3Dot(&lift->contactOffset, &rot->rotVec));
    xVec3AddTo(&contact, &lift->contactOffset);

    xVec3SMulBy(&contact, 1.0f / xVec3Length(&contact));
    xVec3SMulBy(&local, 1.0f / xVec3Length(&local));

    rot->currAngle = xacos(xVec3Dot(&contact, &local));

    xVec3 cross;
    xVec3Cross(&cross, &contact, &local);
    if (xVec3Dot(&cross, &rot->rotVec) < 0.0f) {
        rot->currAngle = -rot->currAngle;
    }
}

void zLift_MoveTilt(zLift* lift)
{
    zLiftRotate* rot = &lift->info.tilt;

    xMat3x3 mat;
    xMat3x3Rot(&mat, &rot->rotVec, rot->currAngle);
    xMat3x3Mul((xMat3x3*)lift->object->model->Mat, &mat, &rot->origMat);
}

void zLift_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zLift* lift = (zLift*)to;

    switch (toEvent) {
    case eEventRequestStart:
        zLift_Start(lift);
        break;

    case eEventStop:
        zLift_Stop(lift);
        break;
    }
}
