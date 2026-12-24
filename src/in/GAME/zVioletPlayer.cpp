#include "xCommon.h"
#include "zVioletPlayer.h"

#include "xOneLinerManager.h"
#include "zCheat.h"
#include "zCombatSystem.h"
#include "zDuplicator.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zLight.h"
#include "zScene.h"
#include "xHierarchyBound.h"
#include "xRand.h"
#include "xShadow.h"
#include "xSndMgr.h"
#include "iDraw.h"

namespace {

F32 INVIS_POWER_REQUIRED = 0.3f;
F32 INVIS_POWER_INITIAL = 0.1f;
F32 INVIS_POWER_ONGOING = 0.01f;
F32 INCREDIPOWER_RECOVERY = 0.2f;
#if !IN_JUL19
F32 DEFAULT_INVISIBILITY_POWER = 1.0f;

const S32 headBones[] = {
    6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, -1
};
#endif

} // namespace

#if !IN_JUL19
S32* zVioletPlayer::GetHeadBones()
{
    return (S32*)headBones;
}
#endif

void zVioletPlayer::Init(xEntAsset* asset)
{
    zCommonPlayer::Init(asset);
    turnInvisTime = 0.1f;
}

void zVioletPlayer::SceneSetup()
{
    zCommonPlayer::SceneSetup();
    SetupInvisibility();
}

void zVioletPlayer::ParseIni()
{
    zCommonPlayer::ParseIni();

    GetParameter("INVIS_POWER_REQUIRED", &INVIS_POWER_REQUIRED, INVIS_POWER_REQUIRED);
    GetParameter("INVIS_POWER_INITIAL", &INVIS_POWER_INITIAL, INVIS_POWER_INITIAL);
    GetParameter("INVIS_POWER_ONGOING", &INVIS_POWER_ONGOING, INVIS_POWER_ONGOING);
    GetParameter("INCREDIPOWER_RECOVERY", &INCREDIPOWER_RECOVERY, INCREDIPOWER_RECOVERY);
}

void zVioletPlayer::Exit()
{
    DestroyInvisibility();
    zCommonPlayer::Exit();
}

xHierarchyBoundInitData* zVioletPlayer::GetHierarchyBoundInitData() const
{
    static xHierarchyBoundInitData bounds[] = {
#if IN_JUL19
        { 8, 0.2f, zHT_FRONT },
        { 5, 0.3f, zHT_FRONT },
        { 2, 0.3f, zHT_FRONT },
        { 53, 0.3f, zHT_FRONT },
        { 57, 0.3f, zHT_FRONT },
#else
        { 7, 0.2f, zHT_FRONT },
        { 4, 0.3f, zHT_FRONT },
        { 1, 0.3f, zHT_FRONT },
        { 52, 0.3f, zHT_FRONT },
        { 56, 0.3f, zHT_FRONT },
#endif
        { -2, 0.0f, 0 },
    };

    return bounds;
}

F32 zVioletPlayer::GetHierarchyMasterRadius() const
{
    return 1.0f;
}

void zVioletPlayer::Reset()
{
    zCommonPlayer::Reset();

#if IN_JUL19
    invisPower = 1.0f;
#else
    stats::add("Enemies Avoided", -stats::get("Enemies Avoided"));

    invisPower = DEFAULT_INVISIBILITY_POWER;
#endif
    invisState = eVisible;
    alpha = 1.0f;
    isDead = false;

#if !IN_JUL19
    Set_nearEnemyPrevious(false);
    Set_nearEnemy(false);
#endif
}

void zVioletPlayer::BoundUpdate(xVec3* pos)
{
    xEntDefaultBoundUpdate(this, pos);

    bound.sph.r = 0.5f;
    bound.sph.center.y -= bound.sph.r;
    xVec3AddScaled(&bound.sph.center, (xVec3*)&model->Mat->up, bound.sph.r - 0.2f);

    xSphere* midSphere = &extraSpheres[0];
#if IN_JUL19
    midSphere->center = get_bone_world_position(5);
#else
    midSphere->center = get_bone_world_position(4);
#endif
    midSphere->r = 0.5f;
    numExtraSpheres = 1;
}

void zVioletPlayer::Update(F32 dt)
{
    zCommonPlayer::Update(dt);

#if IN_JUL19
    stepfx.Update_StepFX(dt, 55, 56, 59, 60, this);
#else
    stepfx.Update_StepFX(dt, 54, 55, 58, 59, this);

    pOneLinerSys->Inform(eOL_INVISIBLE, invisState == eInvisible, -1.0f);
#endif

    if (invisState != eVisible) {
        stats::add("Invisible Time", dt);

#if !IN_JUL19
        if (!gCheats.incredipower) {
#endif
            invisPower -= dt * INVIS_POWER_ONGOING;
#if !IN_JUL19
        }

        pOneLinerSys->Inform(eOL_INVISIBLE_LOW, (S32)(100.0f * invisPower), -1.0f);
#endif

        if (invisPower < 0.0f || globals.player.ControlOff || !(globals.pad0->on & k_XPAD_C)) {
#if !IN_JUL19
            xSndMgrPlay(xSndMgrGetSoundGroup("VIOLET_TURN_VISIBLE_SGRP"), 0, NULL);
#endif
            invisState = eVisible;
            stats::add("Luck", 5.0f * xurand());

#if !IN_JUL19
            if (!IsEnemyNear()) {
                pOneLinerSys->Inform(eOL_GO_VISIBLE, (void*)NULL, -1.0f);
            }
#endif
        }
    } else {
        invisPower += dt * INCREDIPOWER_RECOVERY;

#if IN_JUL19
        if (invisPower > 1.0f) {
            invisPower = 1.0f;
        }
#else
        if (invisPower > DEFAULT_INVISIBILITY_POWER) {
            invisPower = DEFAULT_INVISIBILITY_POWER;
        }
#endif

        if (invisPower >= INVIS_POWER_REQUIRED && alpha == 1.0f && !globals.player.ControlOff &&
            (globals.pad0->pressed & k_XPAD_C)) {
            invisState = eTurningInvisible;
#if !IN_JUL19
            xSndMgrPlay(xSndMgrGetSoundGroup("VIOLET_TURN_INVISIBLE_SGRP"), 0, NULL);
#endif
            invisTimer = 0.0f;

#if !IN_JUL19
            if (!gCheats.incredipower) {
#endif
                invisPower -= INVIS_POWER_INITIAL;
#if !IN_JUL19
            }
#endif
        }
    }

    if (invisState != eVisible) {
        invisTimer += dt;

        if (invisTimer < turnInvisTime) {
            alpha = 1.0f + (0.25f - 1.0f) * invisTimer / turnInvisTime;
            stats::add("Sneaking Time", dt);
        } else {
            invisState = eInvisible;
            alpha = 0.3f + 0.05f * std::sinf(1.5f * M_PI + 4.0f * (invisTimer - 0.2f));
        }
    } else {
        alpha += 8.0f * dt;

        if (alpha >= 1.0f) {
            alpha = 1.0f;
        }
    }

    for (xModelInstance* minst = model; minst; minst = minst->Next) {
        minst->Alpha = alpha;
        minst->RedMultiplier = alpha;
        minst->BlueMultiplier = 1.0f + 3.0f * (1.0f - alpha);
        minst->GreenMultiplier = 1.0f + 3.0f * (1.0f - alpha);
    }

    xprintf("invis=%d, power=%.3f, alpha=%.3f\n", invisState, invisPower, alpha);

    Update_Control();
    UpdateInvisibility(dt);
}

void zVioletPlayer::Render()
{
#if !IN_JUL19
    zLightAddLocal(this);
    xShadow_ListAdd(this);
#endif

    iDrawSetFBMSK(0xFFFFFFFF, 0xFFFFFF);
    for (xModelInstance* m = model; m; m = m->Next) {
        xModelRenderSingle(m);
    }

    iDrawSetFBMSK(0, 0xFFFFFF);
    for (xModelInstance* m = model; m; m = m->Next) {
        xModelRenderSingle(m);
    }
}

#if !IN_JUL19
bool zVioletPlayer::IsVisible() const
{
    return invisState == eVisible && globals.player.ControlOffTimer <= 0.0f;
}
#endif

bool zVioletPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
    if (zCommonPlayer::Damage(damageInfo)) {
        isDead = true;
#if !IN_JUL19
        zEntEvent(NULL, this, eEventPlayerDeath, NULL, NULL, 0);
#endif
        return true;
    }

    return false;
}

void zVioletPlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    AbsControl(-globals.pad0->analog1.x, -globals.pad0->analog1.y, dt);
    zCommonPlayer::Move(s, dt, frame);
}

void zVioletPlayer::AddStates(xAnimTable* table)
{
    zCommonPlayer::AddStates(table);

    xAnimTableNewStateMany(table, "JumpStart01", 2, AnimState_EndTransition, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewStateMany(table, "Fall01", 2, AnimState_EndLoop, 0xC004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Death01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
    xAnimTableNewState(table, "FallDeath01", AnimState_EndStop, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zCombatHitChooser);
}

void zVioletPlayer::AddTransitions(xAnimTable* table)
{
    zCommonPlayer::AddTransitions(table);

    xAnimTableNewTransition(table, "Idle# Walk# Move# Land01 LandHigh02", "JumpStart01", anJumpCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Run# Land02", "JumpStart02", anJumpCheck, anJumpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "JumpStart{#}", "Fall~", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Jump*# Fall#", "Land01", anLandWalkCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "Jump*# Fall#", "Land02", anLandRunCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "Land02", "Walk01", anWalkNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Land02", "Walk02", anWalkEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Land02", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.2f);
    xAnimTableNewTransition(table, "Land02", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.2f);
    xAnimTableNewTransition(table, "<*;FallDeath#>", "Death01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Fall*", "FallDeath01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 2000, 0, 0.0f);
    xAnimTableNewTransition(table, "Walk# Move#", "Fall01", anFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Run#", "Fall02", anFallCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
}

void zVioletPlayer::ReactiveAnimationCollided()
{
    zScene& s = *globals.sceneCur;

    for (S32 i = 0; i < s.baseCount[eBaseTypeNPC]; i++) {
        zEntEvent(s.npcs[i], eEventNPCAlert);
    }

    zDuplicator* dupeArray = (zDuplicator*)s.baseList[eBaseTypeDuplicator];
    for (S32 i = 0; i < s.baseCount[eBaseTypeDuplicator]; i++) {
        zEntEvent(&dupeArray[i], eEventNPCAlert);
    }
}

void zVioletPlayer::SetupInvisibility()
{
}

void zVioletPlayer::DestroyInvisibility()
{
}

void zVioletPlayer::UpdateInvisibility(F32)
{
}
