#include "xCommon.h"
#include "zCombat.h"

#include "xCollideSweptSphere.h"
#include "xFX.h"
#include "xGrid.h"
#include "xRumbleManager.h"
#include "xSndMgr.h"
#include "xSurface.h"
#if !IN_JUL19
#include "zBulletTime.h"
#endif
#include "zCheat.h"
#include "zCombatCombo.h"
#include "zCombo.h"
#include "zCommonPlayer.h"
#include "zDestructible.h"
#include "zEntButton.h"
#include "zEvent.h"
#include "zGrid.h"
#include "zMain.h"
#include "zNPCBossOmnidroid.h"
#include "zNPCCommon.h"
#include "zReactiveAnimation.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zSurface.h"
#include "zUIIncredibles.h"

namespace {

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
bool hasAddedToCount;
#endif

inline void GetBonePos(xVec3& pos, S32 boneNumber, const xMat4x3* mats)
{
    pos = mats[boneNumber + 1].pos;

    if (boneNumber != -1) {
        xMat3x3RMulVec(&pos, mats, &pos);
        xVec3Add(&pos, &pos, &mats->pos);
    }
}

} // namespace

void zCombatInit()
{
    zCombatEffects::init_emitters();
    zCombatEffects::init_slam_drop_ribbon();
    zCombatEffects::init_slam_land_ribbon();
    zCombatEffects::PunchEffect::Init();
}

bool zCombat::CheckForCollisionWrapper::operator()(xEnt& ent) const
{
    if (attacker != &ent) {
        xSweptSphereResetCollision(sphere);
        combat->CheckForCollision(attacker, &ent, sphere, move_dir);
    }
    return true;
}

void zCombat::Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zAttackTableState* stateTable,
                   U16 stateTableSize, S32 hitPoints, const char*, const char**, S32, F32 scale)
{
    if (initHierarchy) {
        xHierarchyBoundInit(&bounds, initHierarchy, masterRadius, 0, scale);
    } else {
        xHierarchyBoundClear(&bounds);
    }

    this->stateTable = stateTable;
    this->stateTableSize = stateTableSize;
    currentHitPoints = hitPoints;
    maximumHitPoints = hitPoints;
    animationState = NULL;
    runningAttack = NULL;
    moveState = MS_NONE;
}

void zCombat::PreUpdate(xEnt* ent, F32)
{
    switch (moveState) {
    case MS_NONE:
        break;
    case MS_HOLD:
        ent->frame->mode |= 0x10000;
        break;
    case MS_SETVEL:
        if (ent != ZPLAYER || !ZPLAYER->IsNearLedge()) {
            ent->frame->mode |= k_XENT_SET_VEL;
            xVec3Copy(&ent->frame->vel, &moveStateVelocity);
        }
        break;
    }
}

bool zCombat::ShouldRunEffect()
{
    return runningAttack->effectStart != runningAttack->effectEnd && runningAttackTimer >= runningAttack->effectStart &&
           (runningAttack->effectEnd <= runningAttack->effectStart || runningAttackTimer <= runningAttack->effectEnd);
}

zAttackTableState* zCombat::FindAttackState(U32 id)
{
    const zAttackTableState* result = NULL;
    S32 low = 0;
    S32 high = stateTableSize;
    while (low < high) {
        S32 mid = (low + high) / 2;
        if (id == stateTable[mid].state) {
            result = &stateTable[mid];
        }

        if (id < stateTable[mid].state)
            high = mid;
        else
            low = mid + 1;
    }

    return (zAttackTableState*)result;
}

void zCombat::PostUpdate(xEnt* ent, F32 dt)
{
    zCombatEffects::update_hit_effects(dt);

    moveState = MS_NONE;
    for (S32 i = 0; i < bounds.count; i++) {
        xHierarchyNode& node = bounds.nodes[i];
        GetBonePos(node.sphere.center, node.bone, (xMat4x3*)ent->model->Mat);
    }
    bounds.master.center = *xEntGetCenter(ent);

    hitting = false;

    dt *= ent->model->Anim->Single->CurrentSpeed;

    if (runningAttack) {
        if (runningAttack->rumbleEmitterID && runningAttackTimer < runningAttack->rumbleStartTime &&
            runningAttackTimer + dt >= runningAttack->rumbleStartTime) {
            xRumble::effect* rumble = (xRumble::effect*)zSceneFindObject(runningAttack->rumbleEmitterID);
            xRumble::Manager::Get().Add(xglobals->pad0, rumble);
        }
        if (runningAttack->shrapID && runningAttackTimer < runningAttack->shrapStartTime &&
            runningAttackTimer + dt >= runningAttack->shrapStartTime) {
            if (!runningAttack->shrapAsset)
                ((zAttackTableState*)runningAttack)->shrapAsset = (zShrapnelAsset*)xSTFindAsset(runningAttack->shrapID);

            if (runningAttack->shrapAsset && runningAttack->shrapAsset->initCB) {
                runningAttack->shrapAsset->initCB(runningAttack->shrapAsset, ent->model, NULL,
                                                  NULL);
            }
        }
    }

    bool needToContinue = false;
    bool resetSphere = false;
    const xAnimState* curState = ent->model->Anim->Single->State;
    if (animationState != curState) {
        animationState = curState;
        if (animationState->UserFlags & COMBATANIM_ATTACK_CONTINUE) {
#if IN_JUL19
            const zAttackTableState* temp = FindAttackState(animationState->ID);
            if (temp) {
#else
            if (!runningAttack)
                resetSphere = true;

            const zAttackTableState* temp = FindAttackState(animationState->ID);
            if (!runningAttack || temp) {
#endif
                runningAttackTimer = ent->model->Anim->Single->Time;
                runningAttack = temp;
                needToContinue = true;
                currentDamage = runningAttack->damage;
            } else {
                runningAttackTimer += dt;
            }
        } else {
            if (runningEffect)
                StopEffect(ent);
            if (runningBlur)
                StopBlur(ent);
            runningAttackTimer = 0.0f;
            hitObjectCount = 0;
            hitEnv = false;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            hitObject = false;
            if (ent == ZPLAYER)
                hasAddedToCount = false;
#endif
            runningAttack = NULL;
            disableMovement = false;
            runningEffect = false;
            runningBlur = false;
            lastNPCDamaged = NULL;

            if (animationState->UserFlags & COMBATANIM_ATTACK) {
                runningAttackTimer = ent->model->Anim->Single->Time;
                runningAttack = FindAttackState(animationState->ID);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                if (runningAttack && runningAttack->drainRate > 0.0f) {
                    stats::add("Incredi Moves", 1.0f);
                } else {
                    stats::add("Normal Attacks", 1.0f);
                }
#endif

                if (!runningAttack) {
                } else {
                    currentDamage = runningAttack->damage;
                }
            }

            resetSphere = true;
        }
    } else {
        if ((animationState->UserFlags & COMBATANIM_ATTACK_CONTINUE) && runningAttack && animationState->ID != runningAttack->state) {
            runningAttackTimer += dt;
        } else {
            F32 newTime = ent->model->Anim->Single->Time;
            if (runningAttackTimer > newTime)
                needToContinue = true;
            runningAttackTimer = ent->model->Anim->Single->Time;
        }
    }

    if (!runningAttack)
        return;

    if (runningAttackTimer < runningAttack->holdTime) {
        moveState = MS_HOLD;
    }
    else if (runningAttackTimer >= runningAttack->holdTime &&
             runningAttackTimer - runningAttack->holdTime < runningAttack->moveTime &&
             (runningAttack->moveDistanceZ != 0.0f || runningAttack->moveDistanceY != 0.0f) && !disableMovement) {
        F32 moveTime = runningAttack->moveTime - runningAttack->holdTime;
        F32 velocityZ = runningAttack->moveDistanceZ / moveTime;
        F32 velocityY = runningAttack->moveDistanceY / moveTime;
        F32 timeLeft = runningAttackTimer - moveTime;
        if (timeLeft < dt && timeLeft > 0.0f) {
            F32 scale = timeLeft / dt;
            velocityZ *= scale;
            velocityY *= scale;
        }

        xVec3SMul(&moveStateVelocity, &ent->frame->mat.at, velocityZ);
        moveStateVelocity.y += velocityY;
        moveState = MS_SETVEL;
    }

    for (S32 i = 0; i < MAX_HIT_BONES; i++) {
        if (runningAttack->hitBone[i].bone == 0xffff)
            continue;
        location[i].previousSphere = location[i].sphere;
        location[i].sphere.r = runningAttack->attackRadius;
        xMat4x3* mat = (xMat4x3*)ent->model->Mat;
        if (runningAttack->hitBone[i].atomic != 0) {
            xModelInstance* model = ent->model;
            for (S32 j = 0; j < runningAttack->hitBone[i].atomic; j++) model = model->Next;
            mat = (xMat4x3*)model->Mat;
        }
        UpdateSphere(&location[i].sphere, runningAttack->hitBone[i].bone, mat,
                     &runningAttack->hitBone[i].boneOffset);

        if (resetSphere)
            location[i].previousSphere = location[i].sphere;
    }

    if (runningAttackTimer >= runningAttack->attackStart &&
        (runningAttack->attackEnd <= runningAttack->attackStart || runningAttackTimer <= runningAttack->attackEnd)) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (ent == ZPLAYER && !hasAddedToCount && ((zCommonPlayer*)ZPLAYER)->Get_usingPower()) {
            hasAddedToCount = true;
            stats::add("Incredi Moves", 1.0f);
        }
#endif

        if (runningAttack->damage >= 0)
            CheckForHit(ent);
    }

    if (ShouldRunEffect()) {
        if (!runningEffect) {
            StartEffect(ent);
            runningEffect = true;
        } else {
            if (needToContinue)
                ContinueEffect();
            UpdateEffect(ent, dt);
        }
    } else if (runningEffect) {
        StopEffect(ent);
        runningEffect = false;
    }

    UpdateBlur(ent, dt);
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
#define MAX_DAMAGE_INFO_STACK 2 // GUESSED NAME
#else
#define MAX_DAMAGE_INFO_STACK 4 // GUESSED NAME
#endif

namespace {

zCombatDamageInfo* damage_info_stack[MAX_DAMAGE_INFO_STACK];
S32 damage_info_stack_count;

void PushDamageInfo(const zCombatDamageInfo* info)
{
    if (damage_info_stack_count >= MAX_DAMAGE_INFO_STACK) {
        damage_info_stack_count++;

        return;
    }

    damage_info_stack[damage_info_stack_count] = (zCombatDamageInfo*)info;

    damage_info_stack_count++;
}

void PopDamageInfo()
{
    damage_info_stack_count--;
}

} // namespace

zCombatDamageInfo* zCombatGetActiveDamageInfo()
{
    if (damage_info_stack_count > MAX_DAMAGE_INFO_STACK) {
        return NULL;
    }

    return damage_info_stack[damage_info_stack_count - 1];
}

void zCombatDamage(xEnt* ent, const zCombatDamageInfo& damageInfo)
{
    PushDamageInfo(&damageInfo);

    switch (ent->baseType) {
    case eBaseTypePlayer:
        if (damageInfo.from)
            zEntEvent(damageInfo.from, eEventPlayerHit);
        ((zPlayer*)ent)->Damage(damageInfo);
        break;
    case eBaseTypeNPC:
        if (damageInfo.from == ZPLAYER) {
            stats::add("Damage Delt", damageInfo.damage);
        }
        ((zNPC::common*)ent)->damage(damageInfo);

        if (damageInfo.from == ZPLAYER && zccombo.getEnabled()) {
            zccombo.add(z_HIT_LIGHT);
        }
        break;
    case eBaseTypeButton:
        zEntButton_Press((zEntButton*)ent, damageInfo.source == zHS_MELEE_BACK ? 2 : 1);
        break;
    case eBaseTypeStatic:
        if (zReactiveIsReactive(*ent)) {
#if IN_JUL19
            zReactiveDamage(*(zEntSimpleObj*)ent, zHS_GENERAL, 0.0f);
#else
            zReactiveDamage(*(zEntSimpleObj*)ent, damageInfo.source, 0.0f);
#endif
        }
    default:
        F32 params[4] = { damageInfo.damage, damageInfo.source, damageInfo.knockback.x, damageInfo.knockback.z };
        zEntEvent(damageInfo.from, ent, eEventHit, params);
    }

    PopDamageInfo();
}

void zCombat::UpdateSphere(xSphere* sphere, S32 boneNumber, const xMat4x3* mats, const xVec3* boneOffset)
{
    xVec3 offset;
    xMat3x3RMulVec(&offset, &mats[boneNumber + 1], boneOffset);
    xVec3 bone = mats[boneNumber + 1].pos + offset;
    xMat3x3RMulVec(&sphere->center, mats, &bone);
    xVec3Add(&sphere->center, &sphere->center, &mats->pos);
}

void zCombat::UpdateBounds(xEnt* ent)
{
    const xVec3* pos = xEntGetPos(ent);
    const xVec3* playerCenter = xEntGetCenter(ZPLAYER);
    xVec3 objectDirection;
    xVec3Sub(&objectDirection, pos, playerCenter);
    xVec3Length2(&objectDirection);

    lastBoundUpdateTime = globals.boundUpdateTime;
}

void zCombat::SendObjectHit(xEnt* attacker, xEnt* target, xSurface* surface, zHitTarget hitTarget, const xVec3* direction,
                            const xVec3* hit_loc, const xVec3* hit_norm, const xVec3* move_dir, bool hitEffect)
{
    if (hitObjectCount >= MAX_HIT_OBJECTS)
        return;

    if (!(runningAttack->flags & zASF_MULTI_HIT)) {
        for (S32 i = 0; i < hitObjectCount; i++) {
            if (hitObjects[i] == target) return;
        }
        hitObjects[hitObjectCount++] = target;
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool connect = false;
#endif

    if (target) {
        xVec3 dir;
        if (runningAttack->velocityAway > EPSILON || runningAttack->velocityAway < -EPSILON ||
            runningAttack->velocityUp > EPSILON || runningAttack->velocityUp < -EPSILON) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            dir = *xEntGetPos(target) - *xEntGetPos(attacker);
#else
            dir = *xEntGetCenter(target) - *xEntGetCenter(attacker);
#endif
            dir.y = 0.0f;
            dir.safe_normalize(xVec3::m_Null);
            dir *= runningAttack->velocityAway;
            dir += xVec3::m_UnitAxisY * runningAttack->velocityUp;
        } else {
            xVec3SMul(&dir, direction, 7.0f);
            dir.y = 7.0f;
        }

        zCombatDamageInfo params(attacker, currentDamage, (zHitSource)runningAttack->source, hitTarget, dir, *hit_loc, *direction);

        if (attacker == ZPLAYER) {
#if IN_JUL19
            if (ZPLAYER->chronosTimer > 0.0f) {
#else
            if (gCheats.chronos) {
#endif
                params.damage = 1000;
            }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            if (target->baseType == eBaseTypeNPC) {
#else
            if (target->baseType == eBaseTypeNPC && ((zNPC::common*)target)->giveBonus()) {
#endif
                zCombo_Add(runningAttack->comboBonus, (zComboType)runningAttack->comboType);
                S32 powerMult = zCombo_GetPowerMult();
                ZPLAYER->GiveIncrediPower(runningAttack->powerBonus * powerMult, false);

#if !IN_JUL19
                if (((zCommonPlayer*)ZPLAYER)->Get_usingPower()) {
#if IN_AUG05 || IN_AUG10
                    zBulletTime_Activate(true);
#else
                    zBulletTime_Activate(true, false);
#endif
                    zBulletTime_SetTimer(zBulletTime_GetOriginalTimer());
                }
#endif
            }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            stats::add("Attack Hits", 1.0f);
#else
            if (hitEffect) {
                if (target->baseType == eBaseTypeNPC)
                    connect = !((zNPC::common*)target)->commonFlags.invincible;
                else if (zDestructibleGetFromEntity(target))
                    connect = true;
                else if (target->baseType == eBaseTypeRubbleChunk)
                    connect = true;
                else if (target->baseType == eBaseTypeOmnidroidal)
                    connect = hack_omnidroid_check_hit_connect(*target, params);
                else
                    connect = false;
            }

            if (connect) {
                stats::add("Attack Hits", 1.0f);
            }
#endif
        }

        zCombatDamage(target, params);

        if (attacker == ZPLAYER && (runningAttack->flags & zASF_DRAIN_POWER)) {
            ZPLAYER->TakeIncrediPower(runningAttack->drainRate);
        }

        if (runningAttack->flags & zASF_DAMAGE_FALLOFF)
            currentDamage -= (S16)(currentDamage / 3);
    }
    if (hitEffect) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        zCombatEffects::hit_effect(runningAttack, surface, hit_loc, hit_norm, move_dir, target);
#else
        zCombatEffects::hit_effect(runningAttack, surface, hit_loc, hit_norm, move_dir, target, connect);
#endif
    }
    hitting = true;
}

void zCombat::CheckForCollision(xEnt* attacker, xEnt* target, xSweptSphere* sphere, const xVec3* hitDirection)
{
    bool isPlayer = attacker == ZPLAYER;

    if (!xEntIsVisible(target))
        return;
    if (isPlayer && !(target->chkby & k_XENT_COLLTYPE_PC) && !zReactiveIsReactive(*target))
        return;
    if (target->baseType == eBaseTypeNPC && target == lastNPCDamaged)
        return;

    bool hitIt = false;
    zHitTarget hitTarget;
    zCombat* targetCombat = zCombatGetFrom(target);

    if (target->miscflags & 0x10) {
        hitIt = xSweptSphereToBound(sphere, &target->bound) != 0;
        if (hitIt) {
            xSweptSphereResetCollision(sphere);
            hitIt = xSweptSphereToModel(sphere, target->model->Data, target->model->Mat) != 0;
        }
        hitTarget = zHT_GENERAL;
    } else if (targetCombat && xHierarchyBoundIsValid(&targetCombat->bounds)) {
        S8 subsphere;
        U16 hitTargetU16;

        if (globals.boundUpdateTime != targetCombat->lastBoundUpdateTime)
            targetCombat->UpdateBounds(target);

        hitIt = xHierarchyBoundTest(&targetCombat->bounds, sphere, &hitTargetU16, &subsphere);
        hitTarget = (zHitTarget)hitTargetU16;

        if (hitIt) {
            if (attacker && attacker->frame && target && target->frame) {
                xVec3 attack_dir;
                xVec3SubMacro(&attack_dir, &target->frame->mat.pos, &attacker->frame->mat.pos);
                attack_dir.y = 0.0f;

                if (xfeq0(attack_dir.x) && xfeq0(attack_dir.z)) {
                    hitTarget = zHT_FRONT;
                } else {
                    attack_dir.safe_normalize(xVec3::m_Null);

                    F32 dot = attack_dir.dot(target->frame->mat.at);

                    if (dot > 0.7071f) {
                        hitTarget = zHT_BACK;
                    }
                    else if (dot < -0.7071f) {
                        hitTarget = zHT_FRONT;
                    }
                    else if (attack_dir.dot(target->frame->mat.right) > 0.0f) {
                        hitTarget = zHT_RIGHT;
                    } else {
                        hitTarget = zHT_LEFT;
                    }
                }
            }
        }
    } else {
        hitTarget = zHT_ENTITY;
        if (xSweptSphereToBound(sphere, &target->bound)) {
            hitIt = true;
            if (target->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
                if (!target->collModel)
                    target->collModel = target->model;
                xSweptSphereResetCollision(sphere);
                if (!xSweptSphereToModel(sphere, target->collModel->Data, target->model->Mat))
                    hitIt = false;
            }
        }
    }

    if (!hitIt)
        return;
    xSweptSphereGetResults(sphere);
    xVec3 direction, hitLoc, hitNorm;
    hitLoc = sphere->worldContact;
    hitNorm = sphere->worldNormal;
    xVec3Sub(direction, sphere->worldContact, sphere->worldPos);
    xVec3Normalize(&direction, &direction);

    if (target->baseType == eBaseTypeNPC || target->baseType == eBaseTypePlayer) {
        disableMovement = true;
    }
    bool hitEffect = true;
    if (target->baseType == eBaseTypeNPC) {
        lastNPCDamaged = target;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    } else if (target->baseType == eBaseTypeStatic && ((zEntSimpleObj*)target)->reactiveAnimationData) {
#else
    } else if (!(target->penby & k_XENT_COLLTYPE_PC)) {
#endif
        hitEffect = false;
#if IN_JUL19
    } else if (!zDestructibleGetFromEntity(target) && target->baseType != eBaseTypeNPCAdditionalObj) {
#elif IN_AUG05
    } else if (!zDestructibleGetFromEntity(target) && target->baseType != eBaseTypeNPCAdditionalObj &&
               target->baseType != eBaseTypeOmnidroidal) {
#else
    } else if (!zDestructibleGetFromEntity(target) && target->baseType != eBaseTypeNPCAdditionalObj &&
               target->baseType != eBaseTypeRubbleChunk && target->baseType != eBaseTypeOmnidroidal) {
#endif
        hitEnv = true;
        disableMovement = true;
    }
    if (hitEffect && isPlayer) {
#if IN_JUL19
        ZPLAYER->AttackHit();
#else
        ZPLAYER->AttackHit(false);
#endif
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    hitObject = true;
#endif

    SendObjectHit(attacker, target, target->model->Surf, hitTarget, &direction, &hitLoc, &hitNorm, hitDirection, hitEffect);
}

void zCombat::CheckForCollisionEnv(xEnt* attacker, xEnv* env, xSweptSphere* sphere, const xVec3* hitDirection)
{
    if (xSweptSphereToEnv(sphere, env)) {
        xSweptSphereGetResults(sphere);

        xVec3 hdng;
        xVec3Sub(hdng, sphere->worldContact, sphere->worldPos);
        xVec3Normalize(&hdng, &hdng);
#if IN_JUL19
        xSurface* pXSurface = zSurfaceGetSurface(sphere);
        SendObjectHit(attacker, NULL, pXSurface, zHT_ENV, &hdng, &sphere->worldContact, &sphere->worldNormal, hitDirection, true);
        zSurfaceProps* prop = (zSurfaceProps*)pXSurface->moprops;
        if (prop && prop->asset) {
            zSurfAssetIN* pZSurface = prop->asset;
            if (pZSurface->impact_sound) {
                xSndGroupHandle pSmackSound = xSndMgrGetSoundGroup(pZSurface->impact_sound);
                xSndMgrPlay(pSmackSound, 0, &sphere->worldContact);
            }
        }
#endif
        if (attacker == ZPLAYER) {
#if IN_JUL19
            ZPLAYER->AttackHit();
#else
            ZPLAYER->AttackHit(true);
#endif
        }
#if !IN_JUL19
        bool oldHitEnv = hitEnv;
#endif
        if (!(runningAttack->flags & zASF_USE_ENV_COLLISION_CB) || envCollisionCB(attacker, sphere, env))
            hitEnv = true;

#if !IN_JUL19
        bool firstContact = !oldHitEnv && hitEnv;
        if (firstContact) {
            xSurface* pXSurface = zSurfaceGetSurface(sphere);
            SendObjectHit(attacker, NULL, pXSurface, zHT_ENV, &hdng, &sphere->worldContact, &sphere->worldNormal, hitDirection, true);
            zSurfaceProps* prop = (zSurfaceProps*)pXSurface->moprops;
            if (prop && prop->asset) {
                zSurfAssetIN* pZSurface = prop->asset;
                if (pZSurface->impact_sound) {
                    xSndGroupHandle pSmackSound = xSndMgrGetSoundGroup(pZSurface->impact_sound);
                    xSndMgrPlay(pSmackSound, xSnd_UNIQUE, &sphere->worldContact);
                }
            }
        }
#endif
        xSweptSphereResetCollision(sphere);
    }
}

void zCombat::SweepSphere(xEnt* attacker, xVec3* pos1, xVec3* pos2, F32 radius)
{
    xVec3 moveDirection;
    F32 moveMagnitude2;
    xVec3* moveDirectionPtr;

    if (*pos1 == *pos2) {
        moveDirection.assign(0.0f, -1.0f, 0.0f);
        moveMagnitude2 = 1.0f;
        moveDirectionPtr = NULL;
    } else {
        moveDirection = *pos2 - *pos1;
        moveMagnitude2 = moveDirection.length2();
        moveDirectionPtr = &moveDirection;
    }

    moveDirection *= 1.0f / xsqrt(moveMagnitude2);

    xSweptSphere swept;

    xSweptSpherePrepare(&swept, pos1, pos2, radius);
#if IN_JUL19
    swept.detect_initial_penetration = true;
#else
    xSweptSphereDetectInitialPenetration(swept);
#endif

    xSphere previousSphere, sphere;
    previousSphere.center = *pos1;
    previousSphere.r = radius;
    sphere.center = *pos2;
    sphere.r = radius;

    if (attacker != ZPLAYER) {
        CheckForCollision(attacker, ZPLAYER, &swept, moveDirectionPtr);
    }

    xBound tempBound;
    xBoundFromBox(tempBound, swept.box);
    CheckForCollisionWrapper callback(attacker, &swept, this, moveDirectionPtr);

    xGridCheckBound(npcs_grid, tempBound, swept.qcd, callback);
    xGridCheckBound(colls_grid, tempBound, swept.qcd, callback);
    xGridCheckBound(colls_oso_grid, tempBound, swept.qcd, callback);

    CheckForCollisionEnv(attacker, globals.sceneCur->env, &swept, moveDirectionPtr);
}

void zCombat::CheckForHit(xEnt* attacker)
{
    for (S32 i = 0; i < MAX_HIT_BONES; i++) {
        if (runningAttack->hitBone[i].bone != 0xffff) {
            F32 radius = location[i].previousSphere.r;
            if (location[i].sphere.r > radius)
                radius = location[i].sphere.r;
            SweepSphere(attacker, &location[i].previousSphere.center, &location[i].sphere.center,
                        radius);
        }
    }
}

void zCombat::StartEffect(xEnt* attacker)
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
        punchEffect.Start(runningAttack);
    }
    if (runningAttack->effect & zAE_BODY_SLAM_RINGS) {
        zCombatEffects::start_slam_drop_ribbon();
        effectParam = 1;
    }
    if (runningAttack->effect & zAE_BODY_SLAM_DROP)
        zCombatEffects::start_slam_drop_ribbon();
    if (runningAttack->effect & zAE_BODY_SLAM_LAND)
        zCombatEffects::start_slam_land_ribbon();
}

void zCombat::StopEffect(xEnt*)
{
    if ((runningAttack->effect & zAE_SIMPLE_STREAK) || (runningAttack->effect & zAE_TWO_BONE_STREAK))
        punchEffect.Stop();
}
void zCombat::RenderEffectModel(xEnt*)
{
    if (runningAttack && ShouldRunEffect())
        punchEffect.RenderModels();
}
void zCombat::RenderAfterEffect(xEnt*)
{
    punchEffect.RenderEffects();
}

void zCombat::UpdateEffect(xEnt* attacker, F32 dt)
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
        F32 startDiff = runningAttackTimer - runningAttack->effectStart;
        punchEffect.Update(runningAttack, attacker, MIN(startDiff, dt));
    }
    if (runningAttack->effect & zAE_BODY_SLAM_RINGS) {
        static xFXRing sBodySlamRing[3] = {
            { 0xD7763300, 1.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.5f, 6.0f, M_PI_2, -M_PI_2, 0.5f, -0.25f, { 0xff, 0xff, 0xff, 0xff }, 32, 3, 1 },
            { 0xD7763300, 1.5f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.75f, 7.0f, M_PI_2, -M_PI_2, 0.375f, -0.1875f, { 0x7f, 0x7f, 0x7f, 0x7f }, 32, 2, 1 },
            { 0xD7763300, 2.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 1.0f, 8.0f, M_PI_2, -M_PI_2, 0.25f, -0.125f, { 0x3f, 0x3f, 0x3f, 0x3f }, 32, 1, 1 },
        };

        if (effectParam) {
            const xVec3* center = xEntGetPos(attacker);
            F32 radius = location[0].sphere.r;

            sBodySlamRing[0].ring_radius = 0.5f * (radius / 2.0f);
            xFXRingCreate(center, &sBodySlamRing[0]);

            sBodySlamRing[1].ring_radius = 0.75f * (radius / 2.0f);
            xFXRingCreate(center, &sBodySlamRing[1]);

            sBodySlamRing[2].ring_radius = radius / 2.0f;
            xFXRingCreate(center, &sBodySlamRing[2]);

            effectParam = 0;
        }
    }

    if (runningAttack->effect & zAE_BODY_SLAM_DROP)
        zCombatEffects::update_slam_drop_ribbon(*xEntGetPos(attacker), dt);
    if (runningAttack->effect & zAE_BODY_SLAM_LAND)
        zCombatEffects::update_slam_land_ribbon(*xEntGetPos(attacker), dt);
}

void zCombat::ContinueEffect()
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK)
        punchEffect.Continue(runningAttack);
}

void zCombat::StartBlur(xEnt* attacker)
{
    if (!ZPLAYER->mblur_active()) {
        if (!ZPLAYER->mblur_activate(0.0f, 0.0f))
            return;
    }
    ZPLAYER->mblur_set_lifetime(runningAttack->blurLife, runningAttack->blurFadeInTime);
    ZPLAYER->mblur_set_alpha(runningAttack->blurAlpha, runningAttack->blurFadeInTime);
    runningBlur = true;
}

void zCombat::StopBlur(xEnt* attacker)
{
    if (attacker != ZPLAYER)
        return;
    if (ZPLAYER->mblur_active()) {
        ZPLAYER->mblur_set_lifetime(0.0f, runningAttack->blurFadeOutTime);
        ZPLAYER->mblur_set_alpha(0.0f, runningAttack->blurFadeOutTime);
    }
    runningBlur = false;
}

void zCombat::UpdateBlur(xEnt* attacker, F32)
{
    if (attacker != ZPLAYER)
        return;
    bool run = runningAttack->blurLife > 0.0f && runningAttack->blurStart != runningAttack->blurEnd &&
               runningAttackTimer >= runningAttack->blurStart &&
               (runningAttack->blurEnd <= runningAttack->blurStart || runningAttackTimer <= runningAttack->blurEnd);

    if (run && !runningBlur)
        StartBlur(attacker);
    else if (!run && runningBlur)
        StopBlur(attacker);
}
