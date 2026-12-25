#include "xCommon.h"
#include "zCommonPlayer.h"

#include "xSurface.h"
#include "zAnimCache.h"
#include "zCam.h"
#include "zCheat.h"
#include "zCombatSystem.h"
#include "zCombo.h"
#include "zEGenerator.h"
#include "zEntButton.h"
#include "zEvent.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zHudIncredimeter.h"
#include "zMain.h"
#include "zNPCBotLeap.h"
#include "zNPCBossOmnidroid.h"
#include "zNPCBossOmnidroid10.h"
#include "zNPCCommon.h"
#include "zOtherAsset.h"
#include "zPickup.h"
#if IN_JUL19
#include "zReticle.h"
#endif
#include "zRocket.h"
#include "zScene.h"
#include "zSurface.h"
#include "zTurret.h"
#if IN_JUL19
#include "zTransient.h"
#endif
#include "zUIIncredibles.h"
#if IN_JUL19
#include "iAnim.h"
#include "iAnimSKB.h"
#endif
#include "xCM.h"
#include "xCollideSweptSphere.h"
#include "xDecal.h"
#include "xDraw.h"
#include "xEntBoulder.h"
#include "xOneLinerManager.h"
#include "xRumbleManager.h"
#include "xSpacePartitionTree.h"
#include "xTRC.h"

#include "decomp.h"

struct zCommonPlayer::StepFX::zDecalEmitterWithID
{
    U32 textureID;
    xDecal::emit_context ec;

    void Set(const zFootstepsData& foot);
};

class zCommonPlayer::StepFX::zDecalEmitterList
{
    static const U32 NUM_FOOTSTEP_EMITTERS = 3;

    zDecalEmitterWithID decal_emitters[NUM_FOOTSTEP_EMITTERS];
    U32 currentIndex;
    xResponseCurve curve;

public:
    zDecalEmitterWithID* Get(const zFootstepsData& foot);
    void Init();
};

static xTWEAKABLE bool DRAW_ANIM_PHYSICS = false;
F32 CENTER_OF_MASS_HEIGHT = 1.0f;

namespace {
struct RumbleParams
{
    U32 effectID;
    S32 startDamage;
};

const RumbleParams damageRumbleParameters[] = {
    { HASH_LIGHT_PLAYER_DAMAGE, 5 },
    { HASH_MEDIUM_PLAYER_DAMAGE, 10 },
    { HASH_HEAVY_PLAYER_DAMAGE, 15 },
};
const RumbleParams attackRumbleParameters[] = {
    { HASH_LIGHT_PLAYER_ATTACK, 10 },
    { HASH_MEDIUM_PLAYER_ATTACK, 20 },
    { HASH_HEAVY_PLAYER_ATTACK, 30 },
};

static char* INPUT_NAMES[10] = { "NONE", "T1", "T2", "T3", "T4", "R1", "R2", "R3", "R4", "END" };

xTWEAKABLE S16 INSTANT_KILL_DAMAGE = 1000;
xTWEAKABLE F32 LEAN_MIN_ANGLE = M_PI * 5.0f / 180.0f;
xTWEAKABLE F32 LEAN_MAX_ANGLE = M_PI * 40.0f / 180.0f;
xTWEAKABLE F32 LEAN_SMOOTH_CONSTANT = 20.0f;
xTWEAKABLE F32 LEAN_SMOOTH_MINRATE = 1.0f;
xTWEAKABLE F32 LEAN_MOVE_MAXDEFLECT = 0.5f;
xTWEAKABLE F32 THROW_TURN_SPEED = 15.0f;
xTWEAKABLE F32 sAutoMoveMaxParam = 4.0f;
xTWEAKABLE F32 MIN_MOVEMENT_ANGLE = M_PI * 60.0f / 180.0f;
xTWEAKABLE F32 MIN_ANIMATE_MOVEMENT_ANGLE = M_PI * 5.0f / 180.0f;
xTWEAKABLE F32 MAX_TURN_INPLACE_TIME = 0.3f;
xTWEAKABLE F32 KNOCKBACK_HORIZ = 10.0f;
xTWEAKABLE F32 KNOCKBACK_VERT = 7.0f;
xTWEAKABLE S32 MAX_JUGGLE_COUNT = 2;
xTWEAKABLE F32 SLIDE_AIR_FADE_TIME = 2.15f;
xTWEAKABLE F32 SLIDE_GROUND_FADE_TIME = 0.4f;
xTWEAKABLE F32 MAX_VEL_DOT_NORM = 0.965926f; // 0.965926f = cos(15 degrees)

xTWEAKABLE F32 LEVITATE_RATE = 1.56f;
xTWEAKABLE F32 SOME_MOVE_CONSTANT = 7.0f;

struct zDamageResponse
{
    F32 impulse_power;
    xVec3 impulse_dir;
};

zDamageResponse damageResponseMelee = { 20.0f, { 0.0f, 1.0f, 0.0f } };
zDamageResponse damageResponseEnergy = { 10.0f, { 0.0f, 1.0f, 0.0f } };
zDamageResponse damageResponseFire = { 20.0f, { 0.0f, 1.0f, 0.0f } };
zDamageResponse damageResponseSurface = { 25.0f, { 0.0f, 1.0f, 0.0f } };

xRumble::effect** SetupRumbleEffects(const RumbleParams* params, S32 count)
{
    xRumble::effect** effects = (xRumble::effect**)xMEMALLOC(count * sizeof(xRumble::effect*), 0);
    for (S32 i = 0; i < count; i++) {
        effects[i] = (xRumble::effect*)zSceneFindObject(params[i].effectID);
    }
    return effects;
}

#if IN_JUL19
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
#endif

bool lowHealth(void* context, zHud::TextureFlasher* pFlasher)
{
    zCommonPlayer* pPlayer = (zCommonPlayer*)context;
    F32 healthFraction = (F32)pPlayer->GetCurrentHitPoints() / pPlayer->GetMaximumHitPoints();
    if (healthFraction <= 0.3f) {
        pFlasher->setFlashingParams(0.9f - 0.89f * ((0.3f - healthFraction) / 0.3f), 0.1f);
        return true;
    }
    return false;
}

DECOMP_FORCEBLOCK((zCommonPlayer* pPlayer) {
    (F32)pPlayer->GetCurrentIncrediPower() / pPlayer->GetMaximumIncrediPower();
})

S32 envCollisionCB(xEnt* ent, xSweptSphere* sphere, xEnv* env)
{
    zCommonPlayer* player = (zCommonPlayer*)ent;
    return player->EnvCollision(sphere, env);
}
} // namespace

#if IN_JUL19
void jump_ledge::Init(zCommonPlayer* p, const char* n)
{
    jump::Init(p, n);

    char temp[100];
    sprintf(temp, "%sJumpCheckDelay", name);
    player->GetParameter(temp, &check_delay, 0.25f);
}

bool jump_ledge::Check()
{
    return (xEntGetAnimFlags(player) & 0x400) && jump::Check();
}

bool jump_ledge::ShouldCheckLedge()
{
    return time > check_delay;
}

bool gInfinitePower;
static zNPC::light_dust::config ledge_dirt_config;
#endif
static zNPC::light_dust::config dust_config;
static z::smoke_trail::smoke_config smoke_settings;

xModelInstance* zCommonPlayer::GetAtomic(S32 atomic)
{
    xModelInstance* result = model;
    for (S32 curr = 0; curr < atomic && result != NULL; curr++) {
        result = result->Next;
    }
    return result;
}

void zCommonPlayer::GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray)
{
    if (index == 0) {
        xMat3x3RMulVec(result, matArray, offset);
        xVec3AddTo(result, &matArray->pos);
    } else {
        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, &matArray[index], matArray);
        xMat3x3RMulVec(result, &tmpMat, offset);
        xVec3AddTo(result, &tmpMat.pos);
    }
}

void zCommonPlayer::GetBoneDir(xVec3* result, S32 index, const xVec3* dir, xMat4x3* matArray)
{
    if (index == 0) {
        xMat3x3RMulVec(result, matArray, dir);
    } else {
        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, &matArray[index], matArray);
        xMat3x3RMulVec(result, &tmpMat, dir);
    }
}

bool zCommonPlayer::IsStaticCarry(xEnt* carried)
{
    if (carried->baseType != eBaseTypeNPC) {
        return true;
    }
    return ((zNPC::common*)carried)->static_object_carry();
}

void zCommonPlayer::Init(xEntAsset* asset)
{
    zPlayer::Init(asset);

    smoke_settings = z::smoke_trail::default_config;
    smoke_settings.SMOKE_ALPHA_DELTA = -0.2f;
    smoke_settings.SMOKE_EMIT_RATE = 20.0f;
    smoke_settings.SMOKE_SIZE_DELTA = 0.0f;
    smoke_settings.SMOKE_START_SIZE = 1.3f;
    smoke_settings.SMOKE_VELOCITY.y = 1.0f;
    smoke_settings.START_ALPHA = 0.2f;
    smoke_settings.VELOCITY_RANDOM = 2.0f;

#if IN_JUL19
    zNPC::light_dust::setup();
#endif
    dust_config = zNPC::light_dust::default_config;
    dust_config.emit_rate = 300.0f;
    dust_config.fade_start = 0.2f;
    dust_config.glow = 0.06f;
    dust_config.max_life = 0.4f;
    dust_config.min_life = 0.4f;
    dust_config.max_size = 0.25f;
    dust_config.min_size = 0.25f;
    dust_config.size_delta = 1.5f;
    dust_config.slow = 40.0f;
    dust_config.slow = 40.0f;
    dust_config.velocity_min = 9.0f;
    dust_config.velocity_max = 7.0f;

#if IN_JUL19
    ledge_dirt_config = zNPC::light_dust::default_config;
    ledge_dirt_config.emit_rate = 100.0f;
    ledge_dirt_config.glow = 1.0f;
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

    pIncredimeter->m_DotFlasher.setCallback(lowHealth, this);
    pIncredimeter->m_HealthFlasher.setCallback(lowHealth, this);
    turret = NULL;
    uCommonPlayerFlags = 0;

    normal_jump.Init(this, "Normal");
    slide_jump.Init(this, "Slide");
    swing_jump.Init(this, "Swing");
#if IN_JUL19
    ledge_up_jump.Init(this, "LedgeUp");
    ledge_away_jump.Init(this, "LedgeAway");
    ledge_away_jump.SetButton(k_XPAD_B);
#endif
    SetJump(NULL);

    Init_AttackTable();
    if (attackTableStates)
        zAnimCacheCreateData(attackTableStates, attackTableStateCount, model->Anim);
    Init_Combat();
#if IN_JUL19
    Init_Ledge();
#endif
    stepfx.Init_StepFX();

    collisionMasterRadius = 0.55f;
#if IN_JUL19
    left_hand_bone_index = 0;
    npc_to_grab = NULL;
    gInfinitePower = false;
#endif
}

void zCommonPlayer::SceneSetup()
{
    zPlayer::SceneSetup();
    zThrowableSystemAddBasicTypes();
    damageRumbles = SetupRumbleEffects(damageRumbleParameters, ARRAY_LENGTH(damageRumbleParameters));
    attackRumbles = SetupRumbleEffects(attackRumbleParameters, ARRAY_LENGTH(attackRumbleParameters));
}

void zCommonPlayer::Reset()
{
#if IN_JUL19
    ledge_dirt_time = 0.0f;
    ledge_dirt_wait = 0.0f;
#endif
    dust_emit_time = 0.1f;
    dust_time = 0.0f;
    dust_emit_remaining = 0.0f;
    smoke_emit_timer = 0.0f;
    smoke_emit_remaining = 0.0f;
    max_smoke_emit_time = 2.0f;
    smoke_emit_increment = 0.5f;
    smoke_offset = 1.6f;

    zPlayer::Reset();
    if (turret) {
        zTurret_Dismount(turret);
    }

    zCombat* combat = GetCombat();
    combat->currentHitPoints = combat->maximumHitPoints;

    incrediPower = 0;
    powerToTake = 0.0f;
    comboWorkingInput = zATI_NONE;
#if IN_JUL19
    Set_comboDispatched(false);
    Set_comboFirst(true);
#else
    Clear_comboDispatched();
    Set_comboFirst();
#endif
    comboWaitAnimation = NULL;
    comboCurrentState = NULL;
    comboSectionStart = 0;
    comboSectionCount = 0;
    comboRunDelayTimer = 0.0f;
    comboCount = 0;

    currentHitType = eHitType_None;
    hitTimer = 0.0f;
    hitJuggleCount = 0;

    speed = k_ZPLAYER_SPEED_IDLE;
    Set_nearEnemy(false);
    extraIdleTimer = 0.0f;
#if IN_JUL19
    idleAnimationTimer = 0.0f;
#endif
    walkLerp = 0.0f;
    runTimer = 0.0f;
    turnInPlaceTimer = 0.0f;
    lastMag = 0.0f;
    lastAngle = 0.0f;
#if IN_JUL19
    Set_stopping(false);
#else
    Clear_stopping();
#endif

    numExtraSpheres = 0;

    xMat4x3Copy(&playerAbsMat, &globals.cam->mat);

    surfSlickRatio = 0.0f;
    surfSlickTimer = 0.0f;
    surfPeakRatio = 1.25f;
    maxVelmag = 10.0f;
    leanLerp = 0.0f;
    autoMoveSpeed = 0.0f;
    autoMoveMode = eAutoMoveOff;

    shouldTurnToFace = false;
    allowTurnToFaceAbort = false;
    landHint = 0;

    Clear_gravityDisabled();

    move_supress.num_segments = 0;

    xVec3Init(lastAxis, 0.0f, 0.0f, 1.0f);
    xVec3Init(targUp, 0.0f, 1.0f, 0.0f);
    xVec3Init(currUp, 0.0f, 1.0f, 0.0f);
    upSpeed = 1.0f;
    upDist = 0.0f;

    stickMagnitude = 0.0f;
    stickAngle = 0.0f;
    facingAngleValid = false;

    BoundUpdate(&frame->mat.pos);

#if IN_JUL19
    Set_upCloseAndPersonal(true);
#else
    Set_upCloseAndPersonal();
#endif
    zCamGetDefault()->set_rest_dist(3.5f, false, 0.0f);

    lockTurnTimer = 0.0f;
    attackAimTarget = NULL;
    extraAttackVel = 0.0f;
#if IN_JUL19
    Set_stopAiming(false);
#else
    Clear_stopAiming();
#endif
    triggeredAnimIndex = numTriggeredAnims;

    currAction = NULL;

    has_picked_up_incredimeter = false;
#if IN_JUL19
    has_grabbed_ledge = false;
#else
    has_picked_up_health = false;
#endif
    has_grabbed_zipline = false;
}
#if IN_JUL19
void zCommonPlayer::AttackHit()
{
    RumbleForDamage(GetCombat()->runningAttack->damage);
}
#endif
void zCommonPlayer::RumbleForDamage(S32 damage)
{
    for (S32 i = ARRAY_LENGTH(attackRumbleParameters) - 1; i >= 0; i--) {
        if (damage >= attackRumbleParameters[i].startDamage) {
            xRumble::Manager::Get().Add(globals.pad0, attackRumbles[i]);
            break;
        }
    }
}
#if !IN_JUL19
void zCommonPlayer::AttackHit(bool)
{
    RumbleForDamage(GetCombat()->runningAttack->damage);
}
#endif

void zCommonPlayer::Update(F32 dt)
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (incrediPower < 0) {
        incrediPower = 0;
    }
#endif

    if ((globals.player.ControlOff & ~CONTROL_OWNER_INTERACTION) || globals.cmgr)
        globals.player.ControlOffTimer = 1.0f;

    dust_time -= dt;
    if (dust_time > 0.0f)
        zNPC::light_dust::emit(frame->mat.pos, frame->mat.up, dust_emit_remaining, g_O3, dt, &dust_config);

    smoke_emit_timer -= dt;
    if (smoke_emit_timer > 0.0f) {
        z::smoke_trail::emit(smoke_emit_remaining, frame->mat.pos + frame->mat.up * smoke_offset, g_O3, dt, &smoke_settings);
    } else {
        smoke_emit_remaining = 0.0f;
    }

    last_dt = dt;
#if IN_JUL19
    bool nearEnemy = Get_nearEnemy();
    bool nearEnemyPrevious = Get_nearEnemyPrevious();
    if (nearEnemy != nearEnemyPrevious) {
        if (nearEnemy) {
            pOneLinerSys->Inform(eOL_ENEMY_IN_RANGE, (void*)NULL, -1.0f);
        } else {
            pOneLinerSys->Inform(eOL_ENEMY_OUT_OF_RANGE, (void*)NULL, -1.0f);
        }
        Set_nearEnemyPrevious(nearEnemy);
    }
#endif
    Update_CommonTimers(dt);

    zPickup::TryBeGrabbedAll();

    Update_MoveSupression(dt);

    zPlayer::Update(dt);
#if IN_JUL19
    Update_MiscDamage(dt);
#endif

    if (!turret) {
        pIncredimeter->set((F32)GetCurrentHitPoints() / GetMaximumHitPoints(),
                           (F32)GetCurrentIncrediPower() / GetMaximumIncrediPower(), GetCurrentCharge(), false);
    }

    Update_TurretState(dt);
    Update_Combo(dt);

    zCombat* combat = GetCombat();
    zAttackTableState* attack = combat->FindAttackState(model->Anim->Single->State->ID);
    if (!combat->runningAttack && !attack) {
#if IN_JUL19
        Set_usingPower(false);
#else
        Clear_usingPower();
#endif
    } else if ((combat->runningAttack &&
                (combat->runningAttack->drainRate > EPSILON || (combat->runningAttack->flags & 0x40))) ||
               (attack && (attack->drainRate > EPSILON || (attack->flags & 0x40)))) {
#if IN_JUL19
        Set_usingPower(true);
#else
        Set_usingPower();
#endif
    }

#if IN_JUL19
    if ((&ledge_up_jump != GetJump() || ledge_up_jump.ShouldCheckLedge()) &&
        (&ledge_away_jump != GetJump() || ledge_away_jump.ShouldCheckLedge())) {
        Update_Ledge(dt);
    }
#endif

    if (!IsBadlyHurt())
        extraIdleTimer += dt;

#if IN_JUL19
    if (xEntGetAnimFlags(this) & PLAYERANIM_IDLE) {
        idleAnimationTimer += dt;
    } else {
        idleAnimationTimer = 0.0f;
    }

    pOneLinerSys->Inform(eOL_IDLE, idleAnimationTimer > 0.0f, -1.0f);
#endif

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool running = (MoveInfo() & k_MOVEINFO_RUN) != 0;
    static F32 run_timer = 0.0f;
    if (model->Anim->Single->State->ID == xStrHash("Idle05") || model->Anim->Single->State->ID == xStrHash("Idle06")) {
        if (run_timer > 0.0f) {
            pOneLinerSys->Inform(eOL_STOP_RUNNING, (S32)run_timer, -1.0f);
        }
    }

    if (running) {
        run_timer += xglobals->update_dt;
    } else {
        run_timer = 0.0f;
    }

    pOneLinerSys->Inform(eOL_RUNNING, running, -1.0f);
#else
    pOneLinerSys->Inform(eOL_RUNNING, (MoveInfo() & k_MOVEINFO_RUN) != NULL, -1.0f);
#endif
    pOneLinerSys->Inform(eOL_WALKING, model->Anim->Single->State->ID == xStrHash("Move01"), -1.0f);

    U32 playerMove = xEntGetAnimFlags(this) & 0xF;
    pOneLinerSys->Inform(eOL_FALLING, playerMove == 4 || playerMove == 7, -1.0f);

    if (surfSlickRatio)
        lastFloorNorm = floorNorm;
    EGenUpdate(dt);

    CollideTrigger(sc);

    if (IsFloorColliding()) {
        xEnt* test = GetFloorEntity();
        if (test && test->baseType == eBaseTypeButton)
            zEntButton_Hold((zEntButton*)test, 0x400);
    }

    Update_Camera(dt);

    SurfDamageCheck(dt);
}

namespace {
#if !IN_JUL19 && !IN_AUG05
bool HackSurfDamageCheck(const xSurface& surface, const zCombatDamageInfo& info)
{
    if (globals.sceneCur->sceneID == IDTAG('N','J','0','3') && surface.id == HASH_RIPPLES_SURF) {
        hack_nj03_lava_damage_player(surface, info);
        return true;
    }
    return false;
}
#endif

#if IN_JUL19
inline void SurfDamageCheckSurface(zCommonPlayer* player, xSurface* surface, S32& max_damage, zHitSource& max_damage_type,
                                   S32& max_damage_entity, S32 entity)
#else
inline bool SurfDamageCheckSurface(zCommonPlayer* player, xSurface* surface, S32& max_damage, zHitSource& max_damage_type,
                                   S32& max_damage_entity, S32 entity)
#endif
{
#if IN_JUL19
    if (surface->moprops) {
#else
    if (surface && surface->moprops) {
#endif
        zSurfAssetIN* surface_asset = ((zSurfaceProps*)surface->moprops)->asset;
        if (surface_asset && surface_asset->damage_amount > max_damage) {
            max_damage = surface_asset->damage_amount;
            max_damage_type = surface_asset->damage_type;
            max_damage_entity = entity;
#if !IN_JUL19
            return true;
#endif
        }
    }

    if (player->IsSwimming() == true && zSurfaceOutOfBounds(*surface) == true) {
        max_damage = INSTANT_KILL_DAMAGE;
        max_damage_type = zHS_GENERAL;
        max_damage_entity = entity;
#if !IN_JUL19
        return true;
#endif
    }

#if !IN_JUL19
    return false;
#endif
}
} // namespace

void zCommonPlayer::SurfDamageCheck(F32)
{
    if (!CanTakeDamage()) {
        return;
    }

    S32 max_damage = 0;
    zHitSource max_damage_type = zHS_GENERAL;
    S32 max_damage_entity = 0;

    SurfDamageCheckSurface(this, floor_surface, max_damage, max_damage_type, max_damage_entity, 0);
    if (max_damage > 0) {
#if IN_JUL19
        zCombatDamage(this,
                      zCombatDamageInfo(floor_surface, max_damage, max_damage_type, zHT_GENERAL, xVec3::m_Null, frame->mat.pos, xVec3::m_Null));
        hitTimer = 0.0f;
#else
        zCombatDamageInfo dam(floor_surface, max_damage, max_damage_type, zHT_GENERAL, xVec3::m_Null, frame->mat.pos, xVec3::m_Null);
#if IN_AUG05
        zCombatDamage(this, dam);
        hitTimer = 0.0f;
#else
        if (!HackSurfDamageCheck(*floor_surface, dam)) {
            zCombatDamage(this, dam);
            hitTimer = 0.0f;
        }
#endif
#endif
        return;
    }

#if !IN_JUL19
    xSurface* surface;
    xSurface* best_surface = NULL;
#endif

    for (S32 i = collis->dyn_sidx; i < collis->dyn_eidx; i++) {
#if IN_JUL19
        SurfDamageCheckSurface(this, zSurfaceGetSurface(&collis->colls[i]), max_damage,
                               max_damage_type, max_damage_entity, i);
#else
        surface = zSurfaceGetSurface(&collis->colls[i]);
        if (SurfDamageCheckSurface(this, surface, max_damage, max_damage_type, max_damage_entity, i))
            best_surface = surface;
#endif
    }

    for (S32 i = collis->stat_sidx; i < collis->stat_eidx; i++) {
#if IN_JUL19
        SurfDamageCheckSurface(this, zSurfaceGetSurface(&collis->colls[i]), max_damage,
                               max_damage_type, max_damage_entity, i);
#else
        surface = zSurfaceGetSurface(&collis->colls[i]);
        if (SurfDamageCheckSurface(this, surface, max_damage, max_damage_type, max_damage_entity, i))
            best_surface = surface;
#endif
    }

    for (S32 i = collis->env_sidx; i < collis->env_eidx; i++) {
#if IN_JUL19
        SurfDamageCheckSurface(this, zSurfaceGetSurface(&collis->colls[i]), max_damage,
                               max_damage_type, max_damage_entity, i);
#else
        surface = zSurfaceGetSurface(&collis->colls[i]);
        if (SurfDamageCheckSurface(this, surface, max_damage, max_damage_type, max_damage_entity, i))
            best_surface = surface;
#endif
    }

    if (max_damage > 0) {
        xVec3 knockback = collis->colls[max_damage_entity].depen;
        knockback.normalize();
        knockback *= 4.0f;
#if IN_JUL19
        Damage(zCombatDamageInfo((xBase*)collis->colls[max_damage_entity].optr, max_damage,
                                 max_damage_type, zHT_GENERAL, knockback, frame->mat.pos, xVec3::m_Null));
#else
        zCombatDamageInfo dam((xBase*)collis->colls[max_damage_entity].optr, max_damage, max_damage_type, zHT_GENERAL, knockback, frame->mat.pos, xVec3::m_Null);
#if IN_AUG05
        Damage(dam);
#else
        if (!HackSurfDamageCheck(*best_surface, dam)) {
            Damage(dam);
        }
#endif
#endif
    }
}
void zCommonPlayer::Update_UpVector(F32 dt)
{
    xVec3 delta;
    xVec3Cross(&delta, &currUp, &targUp);
    F32 delLen = xVec3Length(&delta);
    upDist = xasin(delLen);
    F32 dot = xVec3Dot(&targUp, &currUp);
    if (dot < 0.0f)
        upDist = M_PI - upDist;
    if (upDist > M_PI)
        upDist -= 2.0f * M_PI;

    if (upDist < upSpeed * dt && upDist > -upSpeed * dt) {
        xVec3Copy(&currUp, &targUp);
    } else {
        if (delLen > EPSILON) {
            xVec3SMulBy(&delta, 1.0f / delLen);
        } else {
            delta.x = currUp.y - currUp.z;
            delta.y = currUp.z - currUp.x;
            delta.z = currUp.x - currUp.y;
            xVec3Normalize(&delta, &delta);
        }
        xMat3x3 rotCurr;
        if (upDist > 0.0f)
            xMat3x3Rot(&rotCurr, &delta, upSpeed * dt);
        else
            xMat3x3Rot(&rotCurr, &delta, -upSpeed * dt);
        xMat3x3RMulVec(&currUp, &rotCurr, &currUp);
    }

    F32 lastAng;
    if (currUp.y < -0.999f) {
        lastAng = M_PI;
    } else {
        xVec3 cross;
        xVec3Cross(&cross, &rootMat.up, &currUp);
        F32 len, dot = xVec3Dot(&rootMat.up, &currUp);
        len = xVec3Normalize(&cross, &cross);
        lastAng = xasin(len);
        if (dot < 0.0f) lastAng = M_PI - lastAng;
        xVec3Copy(&lastAxis, &cross);
    }
    xMat3x3 trans;
    xMat3x3Rot(&trans, &lastAxis, lastAng);
    xMat3x3Mul((xMat3x3*)model->Mat, &rootMat, &trans);
    model->Mat->pos.y += CENTER_OF_MASS_HEIGHT;
    xVec3AddScaled((xVec3*)&model->Mat->pos, (xVec3*)&model->Mat->up, -CENTER_OF_MASS_HEIGHT);

    xModelInstance* minst = model;
    while (minst) {
        xMat4x3Copy((xMat4x3*)minst->Mat, (xMat4x3*)model->Mat);
        minst = minst->Next;
    }
}

void zCommonPlayer::EndUpdate(F32 dt)
{
    Update_Velocity(dt);
    zCombatSystemUpdateEntity(this, dt);

    zPlayer::EndUpdate(dt);

    xMat4x3Copy(&rootMat, (xMat4x3*)model->Mat);
    xVec3Normalize(&targUp, &targUp);
    Update_UpVector(dt);
}

void zCommonPlayer::Render()
{
    zPlayer::Render();

    zCombat* combat = GetCombat();
    if (combat)
        combat->RenderEffectModel(this);
}
void zCommonPlayer::RenderCustomUI()
{
#if IN_JUL19
    if (turret) {
#else
    if (turret && !globals.cmgr) {
#endif
        zTurret_RenderTarget(turret);
    }
}

void zCommonPlayer::PostRenderCleanup()
{
    xMat4x3Copy((xMat4x3*)model->Mat, &rootMat);
}

namespace {
inline xEnt* GetEnemyStandingOn(xEnt* ent)
{
    if (ent == NULL) {
        return NULL;
    }

    if (ent->baseType == eBaseTypeNPC) {
        return ent;
    }

    return NULL;
}

inline void AddDposOffStandingOn(F32 dt, const xVec3& enemy_pos, const xVec3& player_pos, const xVec3& player_facing, xVec3& dpos)
{
    xVec3 separation;
    xVec3Sub(separation, player_pos, enemy_pos);
    separation.y = 0.0f;

    if (0.0f == xVec3NormalizeSafe(separation))
        separation = player_facing;

    xVec3AddScaled(dpos, separation, 5.0f * dt);
}
} // namespace

void zCommonPlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (!(flags & k_XENT_IS_VISIBLE))
        return;

    zPlayer::Move(s, dt, frame);

    if (globals.player.bCheatMode) {
        if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_C)) {
            frame->setDpos().y += LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        } else if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_D)) {
            frame->setDpos().y -= LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        }
    }

    if (shouldTurnToFace) {
        F32 curAngle = xClampAngle0_2PI(xatan2(frame->mat.at.z, frame->mat.at.x));
        F32 diffAngle = xClampAnglePI_PI(turnToFaceAngle - curAngle);

        if (diffAngle < -0.0001f) {
            F32 max = -turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle < max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        } else if (diffAngle > 0.0001f) {
            F32 max = turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle > max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        } else {
            shouldTurnToFace = false;
        }
    }

#if IN_JUL19
    if (!globals.player.bCheatMode && !Get_gravityDisabled() && (Get_floor_collision() == false || floor_normal.y < 0.85f) &&
        !(globals.player.SlideTrackSliding & 0x2) && !(xEntGetAnimFlags(this) & 0x400) && !GetJump() &&
#else
    if (!globals.player.bCheatMode && !Get_gravityDisabled() && (Get_floor_collision() == false || floor_normal.y < 0.85f) &&
        !(xEntGetAnimFlags(this) & 0x400) && !GetJump() &&
#endif
        !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) {
        frame->mode |= k_XENT_SET_VEL;
        frame->vel.y += globals.sceneCur->gravity * dt;
    }

    if (!(model->Anim->Single->State->UserFlags & COMBATANIM_ATTACK) || !IsNearLedge())
        ApplyAnimPhysics(dt);

#if IN_JUL19
    if (!(globals.player.SlideTrackSliding & 0x2)) {
        xEntApplyPhysics(this, sc, dt);
    }
#else
    xEntApplyPhysics(this, sc, dt);
#endif

    xEnt* enemy = GetEnemyStandingOn(get_floor_entity());
    static bool pushed_player_last_frame = false;
    static xVec3 pushed_player_enemy_pos;

    bool shouldPushThisFrame = Get_floor_collision() == true && enemy;

    if (shouldPushThisFrame == true)
        pushed_player_enemy_pos = *xEntGetPos(enemy);

    if (shouldPushThisFrame == true || pushed_player_last_frame == true)
        AddDposOffStandingOn(dt, pushed_player_enemy_pos, *xEntGetPos(this), *xEntGetFacingDirection(this), frame->setDpos());

    pushed_player_last_frame = shouldPushThisFrame;

#if IN_JUL19
    bool isHanging = xEntGetAnimFlags(this) & 0x400;
    bool bLedgeMoving = false;
    if (isHanging) {
        bLedgeMoving = LedgeMove(dt);
    }

    if (bLedgeMoving) {
        pOneLinerSys->Inform(eOL_LEDGE_MOVE, true, -1.0f);
    } else {
        pOneLinerSys->Inform(eOL_LEDGE_MOVE, 0, -1.0f);
    }

    if (!(xEntGetAnimFlags(this) & 0x400) && !(globals.player.SlideTrackSliding & 0x2)) {
#else
    if (!(xEntGetAnimFlags(this) & 0x400)) {
#endif
        Collide(sc, dt, 10.0f, 1.0f, 0.9f);
    }
}

bool zCommonPlayer::GotoInteraction(zInteraction* action, pointer_asset* pointer)
{
    if (!AllowInteraction(action))
        return false;

    zPlayerControlOff(CONTROL_OWNER_INTERACTION);

    currAction = action;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    F32 toParam[4] = { 2.0f, 0.2f, 0.0f, 0.0f };
#else
    F32 toParam[4] = { 2.0f, 0.5f, 0.0f, 0.0f };
#endif
    zEntEvent(NULL, 0, this, eEventMoveToTarget, toParam, (xBase*)pointer);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    walkToActionTimer = 3.0f;
#endif

    return true;
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
void zCommonPlayer::StopInteraction(zInteraction* action)
{
    if (action == currAction) {
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        zPlayerControlOn(CONTROL_OWNER_INTERACTION);
        currAction = NULL;
    }
}
#endif

struct AttackAimCheckCB
{
    xVec3* pos;
    xVec3* dir;
    xEnt* result;
    F32 maxDist, bestUtil;

    AttackAimCheckCB(xVec3* pos, xVec3* dir, F32 maxDist)
    {
        this->pos = pos;
        this->dir = dir;
        this->maxDist = maxDist;
        result = NULL;
        bestUtil = 0.0f;
    }

    F32 AimUtility(xVec3* target)
    {
        xVec3 delta;
        xVec3Sub(&delta, target, pos);
        if (delta.y > 1.0f || delta.y < -1.0f) {
            return -1.0f;
        }

        delta.y = 0.0f;
        F32 dist = xVec3Length(&delta);
        if (dist < EPSILON) {
            return -1.0f;
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (xVec3Dot(&delta, dir) / dist < 0.8f) {
#else
        if (xVec3Dot(&delta, dir) / dist < 0.75f) {
#endif
            return -1.0f;
        }

        if (dist > maxDist) {
            return -1.0f;
        }

        return (maxDist - dist) / maxDist;
    }

    bool operator()(xEnt& ent)
    {
        if (!xEntIsVisible(&ent)) {
            return true;
        }

        if (ent.baseType == eBaseTypeNPC) {
            if (!((zNPC::common*)&ent)->punchable()) {
                return true;
            }
#if IN_JUL19 || IN_AUG05
        }
#else
        } else if (ent.baseType != eBaseTypeOmnidroidal) {
            return true;
        }
#endif

        F32 util = AimUtility((xVec3*)&ent.model->Mat->pos);
        if (util < bestUtil) {
            return true;
        }

        bestUtil = util;
        result = &ent;
        return true;
    }
};

void zCommonPlayer::FindAttackAimTarget()
{
    const zAttackTableState* attack = GetCombat()->runningAttack;
    xAnimSingle* single = model->Anim->Single;
    F32 currTime = single->Time;
    F32 endAttack = attack->attackEnd;
    F32 timeToClimax = attack->climaxTime - currTime;
    if (timeToClimax < 0.0f) timeToClimax = 0.0f;

    F32 distLeft = attack->climaxOffset.z + 5.0f * timeToClimax;

    if (single->State->Data->PhysicsData) {
        F32 interp = 30.0f * endAttack;
        S32 index = (S32)interp;
        if (index >= single->State->Data->PhysicsData->tranCount - 1 || endAttack < 0.0f) {
            index = single->State->Data->PhysicsData->tranCount - 1;
            distLeft += single->State->Data->PhysicsData->tranTable[index].z;
        } else {
            interp -= index;
            distLeft += interp * single->State->Data->PhysicsData->tranTable[index + 1].z;
            distLeft += (1.0f - interp) * single->State->Data->PhysicsData->tranTable[index].z;
        }

        interp = 30.0f * currTime;
        index = (S32)interp;
        if (index >= single->State->Data->PhysicsData->tranCount - 1) {
            index = single->State->Data->PhysicsData->tranCount - 1;
            distLeft -= single->State->Data->PhysicsData->tranTable[index].z;
        } else {
            interp -= index;
            distLeft -= interp * single->State->Data->PhysicsData->tranTable[index + 1].z;
            distLeft -= (1.0f - interp) * single->State->Data->PhysicsData->tranTable[index].z;
        }
    }

    if (attack->moveDistanceZ > EPSILON && attack->moveTime > EPSILON) {
        F32 startMove = attack->holdTime;
        F32 endMove = attack->moveTime;
        if (currTime >= startMove && currTime <= endMove) {
            F32 velZ = attack->moveDistanceZ / (endMove - startMove);

            if (endAttack >= 0.0f && endMove > endAttack) {
                distLeft += velZ * (endAttack - currTime);
            } else {
                distLeft += velZ * (endMove - currTime);
            }
        }
    }

    AttackAimCheckCB checkCB((xVec3*)&model->Mat->pos, (xVec3*)&model->Mat->at, distLeft);

    xBound bound;
    xBoundFromSphere(bound, *(xVec3*)&model->Mat->pos, distLeft);
#if !IN_AUG05 && !IN_AUG10
    // FAKEMATCH: unused reference
    if (0) {
        checkCB.AimUtility(NULL);
    }
#endif
    xGridCheckBound(npcs_grid, bound, bound.qcd, checkCB);
#if !IN_JUL19 && !IN_AUG05
    xGridCheckBound(colls_grid, bound, bound.qcd, checkCB);
#endif

    if (checkCB.result) {
        attackAimTarget = checkCB.result;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        xVec3 delta;
        xVec3Sub(&delta, (xVec3*)&attackAimTarget->model->Mat->pos, (xVec3*)&model->Mat->pos);
#else
        xVec3 delta, climaxPos;
        xMat3x3RMulVec(&climaxPos, &frame->mat, &attack->climaxOffset);
        xVec3AddTo(&climaxPos, &frame->mat.pos);

        xVec3Sub(&delta, &climaxPos, (xVec3*)&attackAimTarget->model->Mat->pos);
        delta.y = 0.0f;
#endif

        F32 leftOver = xVec3Length(&delta) - distLeft;
        leftOver += 5.0f * timeToClimax;
        if (leftOver > 0.0f && !xfeq0(timeToClimax)) {
            extraAttackVel = leftOver / timeToClimax;
        } else {
            extraAttackVel = 0.0f;
        }
    }
}

DECOMP_FORCEBLOCK((U32 u) {
    *(F32*)0 = u;
})

void zCommonPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventControlOff:
    case eEventControlOn:
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        break;

    case eEventMoveToTarget:
        if (globals.player.ControlOff && toParamWidget) {
            autoMoveSpeed = 1.0f + toParam[0];
            autoMoveDist = toParam[1];
            autoMovePointer = (pointer_asset*)toParamWidget;
            autoMoveSender = from;

            if (autoMoveSpeed > 3.0f)
                autoMoveSpeed = 3.0f;
            if (autoMoveSpeed < 1.0f)
                autoMoveSpeed = 1.0f;
            autoMoveMode = eAutoMoveMoving;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            walkToActionTimer = -1.0f;
#endif
        }
        return;

    case eEventTurretDestroyed:
    {
        globals.player.ControlOffTimer = 0.0f;
        hitTimer = 0.0f;
        hitJuggleCount = 0;

        xVec3 throwVelocity = { 0.0f, 30.0f, 0.0f };
        xVec3AddScaled(&throwVelocity, (xVec3*)&model->Mat->at, -3.0f);
        frame->mat.pos.y += 0.5f;
        Damage(zCombatDamageInfo(this, GetCurrentHitPoints(), zHS_GENERAL, zHT_GENERAL, throwVelocity, xVec3::m_Null, xVec3::m_Null));
        return;
    }
    case eEventNPCPatrolOff:
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        return;

    case eEventTriggerAnim:
        triggeredAnimIndex = toParam[0];
        triggeredAnimSender = from;
        break;

    case eEventFirstIncredimeterPickup:
        has_picked_up_incredimeter = true;
        return;

#if !IN_JUL19
    case eEventFirstHealthPickup:
        has_picked_up_health = true;
        return;
#endif

    case eEventFirstZipLine:
        has_grabbed_zipline = true;
        return;
#if IN_JUL19
    case eEventFirstLedgeGrab:
        has_grabbed_ledge = true;
        return;
#endif
    }

    zPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zCommonPlayer::StoreCheckPoint()
{
    zPlayer::StoreCheckPoint();
    checkpoint.incrediPower = incrediPower;
}

void zCommonPlayer::LoadCheckPoint()
{
    zPlayer::LoadCheckPoint();
    incrediPower = checkpoint.incrediPower;
    powerToTake = 0.0f;
}
S32 zCommonPlayer::EnvCollision(xSweptSphere* sphere, xEnv*)
{
    if (IsEnemyNear())
        return FALSE;
    xSweptSphereGetResults(sphere);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    static xTWEAKABLE F32 up_thresh = 0.707f;

    if (xabs(sphere->worldNormal.y) > up_thresh)
        return FALSE;
#endif
    if (floor_oid)
        return sphere->oid != floor_oid;
    if (get_floor_entity())
        return sphere->optr != get_floor_entity();

    return TRUE;
}

bool zCommonPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
#if IN_JUL19
    if (GetCurrentHitPoints() <= 0 || globals.player.bCheatMode || !globals.player.g.TakeDamage || globals.cmgr) {
#elif IN_AUG05 || IN_AUG10
    if (GetCurrentHitPoints() <= 0 || globals.player.bCheatMode || !globals.player.g.TakeDamage || Get_turretTime() ||
        globals.cmgr) {
#else
    if (GetCurrentHitPoints() <= 0 || globals.player.bCheatMode || !globals.player.g.TakeDamage || Get_turretTime()) {
#endif
        return false;
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (globals.sceneCur->sceneID == IDTAG('H','S','0','1') && zNPC::curHp <= 0 && damageInfo.damage < 100) {
        return false;
    }
#endif

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    if (globals.player.ControlOffTimer > 0.0f) {
#else
    if (globals.player.ControlOffTimer > 0.0f && damageInfo.source != zHS_INFINITE_FALL) {
#endif
        return false;
    }

    zHitSource hitSource = damageInfo.source;
#if !IN_JUL19
    bool force_knockback = (damageInfo.flags & k_ZCOMBATDAMAGEINFO_FORCE_KNOCKBACK) || hitSource == zHS_KNOCKBACK;
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool noJuggleDamage = true;
#endif
    if (hitSource == zHS_LASERBEAM) {
        hitJuggleCount = 0;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (currentHitType == eHitType_None)
            noJuggleDamage = false;
#endif
    }

    S32 damage = damageInfo.damage;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (damageInfo.source != zHS_INFINITE_FALL) {
#endif
        for (S32 i = ARRAY_LENGTH(damageRumbleParameters) - 1; i >= 0; i--) {
            if (damage >= damageRumbleParameters[i].startDamage) {
                xRumble::Manager::Get().Add(globals.pad0, damageRumbles[i]);
                break;
            }
        }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    }

    if (xCMisRunning()) {
        damage = 0;
    } else if (damage >= GetMaximumHitPoints()) {
#elif IN_AUG05 || IN_AUG10
    if (damage >= GetMaximumHitPoints()) {
#endif
#if !IN_JUL19
        hitTimer = -1.0f;
    } else if (gCheats.halfDamage) {
#if IN_AUG05
        damage = damage / 2.0f;
#else
        damage = 0.5f * damage;
#endif
    }
#endif

    if (hitTimer > 0.0f) {
        if (hitJuggleCount >= MAX_JUGGLE_COUNT)
            return false;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (noJuggleDamage)
#endif
            damage = 0;
        hitJuggleCount++;
    } else {
        hitJuggleCount = 0;
    }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    currentJump = NULL;
    hitTimer = globals.player.g.DamageInvincibility;
#else
    if (hitSource != zHS_INFINITE_FALL) {
        SetJump(NULL);
    }

    hitTimer = get_invincibility_time();
#endif

    zCombat* combat = GetCombat();
    combat->lastHitDamage = damage;
    combat->lastHitSource = damageInfo.source;
    combat->lastHitTarget = damageInfo.target;
    combat->currentHitPoints -= (S16)damage;
    if (combat->currentHitPoints < 0)
        combat->currentHitPoints = 0;

    bool isLightHit = IsFloorColliding();

    const U32* hitSoundsMap = GetHitSoundsMap();
    if (hitSoundsMap[damageInfo.source])
        xSndMgrPlay(xSndMgrGetSoundGroup(hitSoundsMap[damageInfo.source]), 0, NULL);

    switch (hitSource) {
#if IN_JUL19
    case zHS_MELEE_HIGH:
    case zHS_MELEE_MID:
    case zHS_MELEE_LOW:
        pOneLinerSys->Inform(eOL_HIT, damage, -1.0f);
        pOneLinerSys->Inform(eOL_HIT_BY_ENEMIES, damageInfo.from, -1.0f);
        break;
#elif IN_AUG05 || IN_AUG10
    case zHS_GENERAL:
    case zHS_MELEE_HIGH:
    case zHS_MELEE_MID:
    case zHS_MELEE_LOW:
        break;
#endif
    case zHS_PROJECTILE:
        isLightHit = false;
        break;

    case zHS_SURFACE:
        frame->vel.y = damageResponseSurface.impulse_power;
        break;

    case zHS_LASER:
    case zHS_LASERBEAM:
        smoke_emit_timer = MIN(MAX(smoke_emit_increment, smoke_emit_timer + smoke_emit_increment), max_smoke_emit_time);
#if IN_JUL19
        pOneLinerSys->Inform(eOL_ZAPPED, damage, -1.0f);
#endif
        break;

    case zHS_EXPLOSION:
#if IN_JUL19
        pOneLinerSys->Inform(eOL_BOOMED, damage, -1.0f);
#endif
        isLightHit = false;
        break;

    case zHS_FIRE:
#if IN_JUL19
        pOneLinerSys->Inform(eOL_BURNT, damage, -1.0f);
#else
        smoke_emit_timer = MIN(MAX(smoke_emit_increment, smoke_emit_timer + smoke_emit_increment), max_smoke_emit_time);
#endif
        break;
#if IN_JUL19
    case zHS_KNOCKBACK:
        isLightHit = false;
        break;
#elif IN_AUG05 || IN_AUG10
    case zHS_EVENT:
        break;
#endif
    }

#if !IN_JUL19
    if (force_knockback) {
        isLightHit = false;
    }
#endif

    if (globals.player.ControlOffTimer <= 0.0f) {
#if IN_JUL19
        if (!turret) {
            if (damageInfo.source != zHS_KNOCKBACK && damageInfo.from && xBaseIsEntity(damageInfo.from)) {
#else
        if (!turret && hitSource != zHS_INFINITE_FALL) {
            if (!force_knockback && damageInfo.from && xBaseIsEntity(damageInfo.from)) {
#endif
                xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, (xVec3*)&((xEnt*)damageInfo.from)->model->Mat->pos);
            } else {
                xVec3Copy(&damageVec, &damageInfo.knockback);
            }
            if (isLightHit) {
                if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                    currentHitType = eHitType_FrontGround;
                } else {
                    currentHitType = eHitType_BackGround;
                }
            } else {
                if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                    currentHitType = eHitType_FrontAir;
                } else {
                    currentHitType = eHitType_BackAir;
                }
                xVec3Copy(&frame->vel, &damageVec);
#if IN_JUL19
                if (damageInfo.source != zHS_KNOCKBACK) {
#else
                if (!force_knockback) {
#endif
                    frame->vel.y = 0.0f;
                    F32 horiz = xVec3Length(&frame->vel);
                    if (horiz > EPSILON) {
                        xVec3SMulBy(&frame->vel, KNOCKBACK_HORIZ / horiz);
                    } else {
                        xVec3SMul(&frame->vel, (xVec3*)&model->Mat->at, -KNOCKBACK_HORIZ);
                    }
                    frame->vel.y = KNOCKBACK_VERT;
                }
            }
        }
    }

    extraIdleTimer = 0.0f;
    return zPlayer::Damage(damageInfo);
}

#if IN_JUL19
bool zCommonPlayer::GiveHealth(S32 hitPoints)
#else
void zCommonPlayer::GiveHealth(S32 hitPoints, bool from_pickup)
#endif
{
    if (IsDead()) {
#if IN_JUL19
        return false;
#else
        return;
#endif
    }

    zCombat* combat = GetCombat();
    if (combat->currentHitPoints + hitPoints < combat->maximumHitPoints) {
        combat->currentHitPoints = combat->currentHitPoints + (S16)hitPoints;
#if IN_JUL19
        return true;
#endif
    } else if (combat->currentHitPoints < combat->maximumHitPoints) {
        combat->currentHitPoints = combat->maximumHitPoints;
#if IN_JUL19
        return true;
#endif
    }

#if IN_JUL19
    return false;
#else
    if (from_pickup == true && !has_picked_up_health && hitPoints > 0)
        zEntEvent(this, eEventFirstHealthPickup);
#endif
}

void zCommonPlayer::ResetHealth()
{
    zCombat* combat = GetCombat();
    combat->currentHitPoints = combat->maximumHitPoints;
}

bool zCommonPlayer::NeedsHealth() const
{
    const zCombat* combat = GetCombat();
    return combat->currentHitPoints < combat->maximumHitPoints;
}

#if IN_JUL19
void zCommonPlayer::SetTakeDamage(bool takeDamage)
{
    globals.player.g.TakeDamage = takeDamage;
}

bool zCommonPlayer::CanTakeDamage() const
{
    return hitTimer <= 0.0f && globals.player.ControlOffTimer <= 0.0f && globals.player.g.TakeDamage;
}
#endif

bool zCommonPlayer::NeedsIncrediPower() const
{
    return incrediPower < 100;
}

F32 zCommonPlayer::GetCurrentCharge()
{
    xAnimSingle* single = model->Anim->Single;
    xAnimState* state = single->State;

    if (currAction && currAction->type == eInteractionTypeLift) {
        if (((zLift*)currAction)->liftState == eLiftStateStruggle) {
            return single->Time / state->Data->Duration;
        }

        return 0.0f;
    }

    const zAttackTableState* attack = GetCombat()->runningAttack;
    if (attack && (attack->drainRate > EPSILON || attack->drainRate < -EPSILON) && (state->Flags & AnimState_EndTransition))
        return single->Time / state->Data->Duration;
    else
        return 0.0f;
}

void zCommonPlayer::GiveIncrediPower(S16 amount, bool from_pickup)
{
    stats::add("IncrediPoints", MIN(amount, 100 - incrediPower));

    incrediPower = incrediPower + amount;
    if (incrediPower > 100)
        incrediPower = 100;
    if (incrediPower < 0)
        incrediPower = 0;

    if (from_pickup == true && !has_picked_up_incredimeter && amount > 0) {
        zEntEvent(this, eEventFirstIncredimeterPickup);
    }
}

void zCommonPlayer::ParseIni()
{
    zPlayer::ParseIni();
#if IN_JUL19
    GetParameter("Ledge.characterHeight", &ledge.characterHeight, 0.0f);
    GetParameter("Ledge.characterForward", &ledge.characterForward, 0.9f);
    ledge.characterForward = 0.55f;
    GetParameter("Ledge.shimmySpeed", &ledge.shimmySpeed, 1.0f);
#endif

    GetParameter("SurfAccelWalk", &surfAccelWalk, 4.0f);
    GetParameter("SurfAccelRun", &surfAccelRun, 8.0f);
    GetParameter("SurfDecelIdle", &surfDecelIdle, 2.0f);
    GetParameter("SurfDecelSkid", &surfDecelSkid, 8.0f);

    GetParameter("HitPoints", &defaultMaxHitpoints, 100);

    GetParameter("NormalTurnFactor", &normalTurnFactor, 7.0f);
    GetParameter("StoppedTurnSpeedUp", &stoppedTurnSpeedUp, 1.0f);
    GetParameter("AttackTurnFactor", &attackTurnFactor, 2.0f);
    GetParameter("CrouchTurnFactor", &crouchTurnFactor, 2.0f);
    GetParameter("AirTurnFactor", &airTurnFactor, 4.0f);
    GetParameter("SwimTurnFactor", &swimTurnFactor, 3.0f);

    F32 DEFAULT_SPEED[6] = { 0.6f, 3.0f, 7.0f, 0.1f, 0.5f, 1.0f };
    GetParameterList("MoveSpeedNormal", moveSpeedNormal, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedCrouch", moveSpeedCrouch, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedCrouchJump", moveSpeedCrouchJump, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedJump", moveSpeedJump, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedSwim", moveSpeedSwim, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedSneak", moveSpeedSneak, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);

    F32 DEFAULT_ANIM[3] = { 3.0f, 0.5f, 2.5f };
    GetParameterList("AnimWalk", animWalk, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
    GetParameterList("AnimRun", animRun, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
    GetParameterList("AnimCrouch", animCrouch, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
    GetParameterList("AnimSwim", animSwim, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
#if IN_JUL19
    GetParameter("LedgeAwayJumpHorizontalSpeed", &ledgeAwayJumpHorizontalSpeed, 5.0f);
#endif

    GetParameter("MoveAcceleration", &moveAcceleration, 10000.0f);
    GetParameter("MoveDeceleration", &moveDeceleration, 10000.0f);

    GetParameter("SkidStopDeceleration", &skidStopDeceleration, 10000.0f);
    GetParameter("SkidStopDecelTime", &skidStopDecelTime, 0.0f);
    GetParameter("SkidStopLerpTime", &skidStopLerpTime, 0.0f);

    GetParameter("MinimumRunTime", &minimumRunTime, -1.0f);
}

#if IN_JUL19
void zCommonPlayer::SetEnemyIsNear(bool isNear)
{
    Set_nearEnemy(isNear);
}
#endif

bool zCommonPlayer::IsSneaking() const
{
    xAnimState* astate = model->Anim->Single->State;
    if ((astate->UserFlags & PLAYERANIM_IDLE) || (astate->UserFlags & 0xF) == 1 || (astate->UserFlags & 0xF) == 2)
        return true;
    return false;
}

U32 zCommonPlayer::MoveInfo() const
{
    U32 animflags, infoflags = 0;
    animflags = model->Anim->Single->State->UserFlags;

    if (!(animflags & 0xF) || (animflags & PLAYERANIM_IDLE))
        infoflags |= k_MOVEINFO_IDLE;
    if ((animflags & 0xF) == 2 || (animflags & 0xF) == 11)
        infoflags |= k_MOVEINFO_WALK;
    if ((animflags & 0xF) == 3 || (animflags & 0xF) == 12)
        infoflags |= k_MOVEINFO_RUN;

    if ((animflags & 0xF) == 1 || (infoflags & k_MOVEINFO_WALK))
        infoflags |= k_MOVEINFO_SNEAK;

    return infoflags;
}

void zCommonPlayer::Update_Motion(F32 dt)
{
    xEntMove(this, sc, dt);

    xEntBoulder_ApplyForces(collis);
}

bool zCommonPlayer::AdjustIncredimeter(F32 dt)
{
    const zAttackTableState* attack = GetCombat()->runningAttack;
    xAnimState* state = model->Anim->Single->State;
    bool continuous = true;
    if (attack && (state->Flags & AnimState_EndTransition))
        continuous = false;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    if (!zCombo_GetPowerMult()) {
        powerToTake = 0.0f;
        incrediPower = 100;
        return false;
    }
#endif

    if (!zCombo_GetPowerMult()) {
        powerToTake = 0.0f;
        incrediPower = 100;
        return false;
    }

#if IN_JUL19
    if ((attack && (attack->drainRate > EPSILON || attack->drainRate < -EPSILON) && !(attack->flags & zASF_DRAIN_POWER)) ||
        gInfinitePower) {
        if (gInfinitePower) {
#else
    if ((attack && (attack->drainRate > EPSILON || attack->drainRate < -EPSILON) && !(attack->flags & zASF_DRAIN_POWER)) ||
        gCheats.incredipower) {
        if (gCheats.incredipower) {
#endif
            if (powerToTake < 0.0f)
                powerToTake = 0.0f;
            powerToTake += 15.0f * dt;
            continuous = true;
        } else {
            powerToTake -= attack->drainRate * dt;
        }

        if (-powerToTake > incrediPower) {
            incrediPower = 0;
            powerToTake = 0.0f;
            return true;
        }

        if (!continuous) {
            return false;
        }
    }

    if (powerToTake > 0.5f || powerToTake < -0.5f) {
        S32 toChange = (S16)std::floorf(0.5f + powerToTake);
        S32 newPower = incrediPower + toChange;
        if (continuous)
            powerToTake -= toChange;
        else
            powerToTake = 0.0f;

        if (newPower < 0) {
            incrediPower = 0;
            return true;
        }

        if (newPower > 100) {
            incrediPower = 100;
            return false;
        }

        incrediPower = newPower;
        return false;
    }

    if (!continuous)
        powerToTake = 0.0f;

    return false;
}

void zCommonPlayer::Update_Combo(F32 dt)
{
    if (globals.player.ControlOff) {
        comboWorkingInput = zATI_NONE;
#if IN_JUL19
        Set_comboDispatched(false);
        Set_comboFirst(true);
#else
        Clear_comboDispatched();
        Set_comboFirst();
#endif
        comboWaitAnimation = NULL;
        comboCurrentState = NULL;
        comboSectionStart = 0;
        comboSectionCount = 0;
        comboRunDelayTimer = 0.0f;
        comboCount = 0;
        attackAimTarget = NULL;
        extraAttackVel = 0.0f;
#if IN_JUL19
        Set_stopAiming(false);
#else
        Clear_stopAiming();
#endif
        return;
    }

    xAnimState* astate = model->Anim->Single->State;
    U32 sectionID = (astate->UserFlags & 0x1C000) >> 14;
    bool comboRunDelayFinished = false;
    if (sectionID == 2) {
        if (comboRunDelayTimer > 0.0f) {
            xprintf("comboRunDelayTimer = %f\n", comboRunDelayTimer);
            comboRunDelayTimer -= dt;
            if (comboRunDelayTimer <= 0.0f) {
                comboRunDelayTimer = 0.0f;
                comboRunDelayFinished = true;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            }
#else
            } else {
                sectionID = 1;
            }
#endif
        }
    }
    if (sectionID == 3 || sectionID == 6) {
        if (jumpAttackDelayTimer > 0.0f) {
            jumpAttackDelayTimer -= dt;
            if (jumpAttackDelayTimer <= 0.0f) {
                jumpAttackDelayTimer = 0.0f;
            }
        }
    }

    if (comboCurrentState != astate || comboRunDelayFinished || (!comboSectionStart && !comboSectionCount)) {
        comboCurrentState = astate;
        attackAimTarget = NULL;
        extraAttackVel = 0.0f;
#if IN_JUL19
        Set_stopAiming(false);
#else
        Clear_stopAiming();
#endif

        if ((comboCurrentState->UserFlags & 0x20000) && comboCurrentState->CallbackData &&
            *(F32*)comboCurrentState->CallbackData > model->Anim->Single->Time) {
            sectionID = 0;
        }

        if (sectionID != 2) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            if (sectionID != 0 && sectionID != 3 && sectionID != 6) {
#else
            if (sectionID != 3 && sectionID != 6) {
#endif
                comboRunDelayTimer = 0.25f;
            } else {
                comboRunDelayTimer = 0.0f;
            }
        }
        if (sectionID != 3 && sectionID != 6) {
            jumpAttackDelayTimer = 0.25f;
        }
        if (sectionID != 2 || comboRunDelayTimer <= 0.0f) {
            zAttackTableSection* section = comboSections[sectionID];
            if (!section)
                comboSectionStart = comboSectionCount = 0;
            else {
                comboSectionStart = section->start;
                comboSectionCount = section->count;
            }

#if IN_JUL19
            Set_comboFirst(true);
            Set_comboDispatched(false);
#else
            Set_comboFirst();
            Clear_comboDispatched();
#endif
            comboCount = 0;
            comboWaitAnimation = NULL;
        }
    }

    if (!comboWaitAnimation) {
        comboWorkingInput = zATI_NONE;
        bool shouldExit = AdjustIncredimeter(dt);
        if (shouldExit) {
            TryDispatchAttack(zATI_NOPOWER);
        }

        if ((globals.pad0->pressed & k_XPAD_D) && AcceptInput(zATI_TAP1)) {
            comboWorkingInput = zATI_TAP1;
            TryDispatchAttack(comboWorkingInput);
        }
        if ((globals.pad0->pressed & k_XPAD_C) && AcceptInput(zATI_TAP2)) {
            comboWorkingInput = zATI_TAP2;
            TryDispatchAttack(comboWorkingInput);
        }
        if ((globals.pad0->pressed & k_XPAD_B) && AcceptInput(zATI_TAP3)) {
            comboWorkingInput = zATI_TAP3;
            TryDispatchAttack(comboWorkingInput);
        }
        if ((globals.pad0->pressed & k_XPAD_R1) && AcceptInput(zATI_TAP4)) {
            comboWorkingInput = zATI_TAP4;
            TryDispatchAttack(comboWorkingInput);
        }
        if (comboWorkingInput == zATI_NONE) {
#if IN_JUL19
            Set_comboFirst(false);
#else
            Clear_comboFirst();
#endif
        }

        if (!(globals.pad0->on & k_XPAD_D)) {
            TryDispatchAttack(zATI_REL1);
        }
        if (!(globals.pad0->on & k_XPAD_C)) {
            TryDispatchAttack(zATI_REL2);
        }
        if (!(globals.pad0->on & k_XPAD_B)) {
            TryDispatchAttack(zATI_REL3);
        }
        if (!(globals.pad0->on & k_XPAD_R1)) {
            TryDispatchAttack(zATI_REL4);
        }
    }
    else if (comboWaitTransition) {
        if (model->Anim->Single->Time >= comboWaitTransition->sourceTime) {
            RunAttack(comboWaitAnimation, comboWaitTransition);
            comboWaitAnimation = NULL;
        }
    }
    else if (jumpAttackDelayTimer <= 0.0f) {
        RunAttack(comboWaitAnimation, NULL);
        comboWaitAnimation = NULL;
    }

    if (hitTimer > 0.0f && currentHitType == eHitType_None) {
        hitTimer -= dt;
        if (hitTimer < 0.0f) {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
        }
    }
}

void zCommonPlayer::Update_CriticalCollisionCheck(F32)
{
    if (!globals.player.bCheatMode) {
        xCollis bbc;
        bbc.flags = 0;

        xBox bbox = *xEnvGetBBox(globals.sceneCur->env);
        bbox.upper.y += globals.sceneCur->zen->easset->loldHeight;
        xSphereHitsBox(&bound.sph, &bbox, &bbc);
        if (!(bbc.flags & 0x11)) {
            zEntEvent(this, eEventOutOfBounds);
        }
    }

    if (!globals.player.bCheatMode && DoCriticalCollisionCheck()) {
        xRay3 ctr;
        ctr.origin = frame->oldmat.pos;
        ctr.origin.y += collisionMasterRadius;
        ctr.max_t = xVec3Normalize(&ctr.dir, &update_motion);
        ctr.min_t = 0.0f;
        ctr.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis ctc;
        ctc.flags = 0;
        xRayHitsEnv(&ctr, globals.sceneCur->env, &ctc);
        if (!(ctc.flags & k_HIT_IT)) {
            xCollis* c = &collis->colls[6];
            xCollis* cend = &collis->colls[collis->idx];
            for (; c < cend; c++) {
                if (c->optr) {
                    xEnt* cent = (xEnt*)c->optr;
                    if (cent && (cent->id == HASH_SLIPDECK01 || cent->id == HASH_SLIPDECK02 ||
                                 cent->id == HASH_SLIPDECK03 || cent->id == HASH_SLIPDECK04)) {
                        xRayHitsModel(&ctr, cent->model, &ctc);
                        if (ctc.flags & k_HIT_IT) {
                            frame->mat.pos = frame->oldmat.pos;
                            break;
                        }
                    }
                }
            }
        }
    }
}

#if IN_JUL19
void zCommonPlayer::Update_Ledge(F32 dt)
{
    if (globals.player.bCheatMode) {
        return;
    }

    Update_LedgeTestEnemyAbove(dt);

    bool on_ledge_now = (xEntGetAnimFlags(this) & 0x400) != 0;
    if (ledge.inLedgeAnim != on_ledge_now) {
        if (on_ledge_now == true) {
            zCamGetDefault()->track_target();
        } else {
            zCamGetDefault()->track_ground();
        }

        ledge.inLedgeAnim = on_ledge_now;
    }

    if (ledge.delay > 0.0f) {
        Update_LedgeFlipUp(dt);
        return;
    }

    if (ledgeTimer > 0.0f) {
        ledgeTimer -= dt;
        return;
    }

    U32 animFlags = xEntGetAnimFlags(this);
    U32 animType = animFlags & 0xF;
    if (animType != 4 && animType != 7 && !(animFlags & 0x400)) {
        return;
    }

    if (animFlags & 0x2000) {
        return;
    }

    ledge.shimmyDir = 0;
    if (xEntGetAnimFlags(this) & 0x400) {
        if (globals.pad0->analog1.x < -64) {
            ledge.shimmyDir = 1;
        } else if (globals.pad0->analog1.x > 64) {
            ledge.shimmyDir = 2;
        }
    }

    ledge.allowedToMove = 0;
    ledge.landingValid = false;
    if (xEntGetAnimFlags(this) & 0x400) {
        ledge.landingValid = LedgeTestLandingPosition(dt);
        if (!ledge.shimmyDir) {
            return;
        }
    }

    bool shimmying = ledge.shimmyDir != 0;
    xVec3 centerPos = frame->mat.pos - frame->mat.at * ledge.characterForward;
    if (shimmying) {
        centerPos -= frame->mat.up * ledge.characterHeight * 0.5f;
    }

    xVec3 horizontalDirection;
    xVec3 oldPos = frame->mat.pos;
    if (ledge.shimmyDir) {
        xVec3Copy(&horizontalDirection, &frame->mat.right);
        xVec3SMul(&horizontalDirection, &horizontalDirection,
                  dt * (ledge.shimmyDir == 1 ? ledge.shimmySpeed : -ledge.shimmySpeed));

        xVec3 up = frame->mat.up;
        xVec3SMul(&up, &up, 0.6f);
        xVec3Add(&up, &horizontalDirection, &up);
        xVec3Add(&centerPos, &centerPos, &up);
    }

    xNearFloorPoly nfpoly;
    nfpoly.box.upper.x = centerPos.x + 2.0f;
    nfpoly.box.upper.y = centerPos.y + 2.8f;
    nfpoly.box.upper.z = centerPos.z + 2.0f;
    nfpoly.box.lower.x = centerPos.x - 2.0f;
    nfpoly.box.lower.y = centerPos.y + 1.0f;
    nfpoly.box.lower.z = centerPos.z - 2.0f;
    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

    if (xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV)) {
        if (!Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection)) {
            nfpoly.box.upper.x += 0.2f * frame->mat.at.x - 0.2f;
            nfpoly.box.upper.z += 0.2f * frame->mat.at.z - 0.2f;
            nfpoly.box.lower.x += 0.2f * frame->mat.at.x + 0.2f;
            nfpoly.box.lower.z += 0.2f * frame->mat.at.z + 0.2f;
            nfpoly.center.x += 0.2f * frame->mat.at.x;
            nfpoly.center.z += 0.2f * frame->mat.at.z;

            if (xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV)) {
                Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection);
            }
        }
    }

    if (ledge_dirt_time > 0.0f) {
        if (ledge_dirt_time - dt <= 0.0f && ledge_dirt_wait < 0.0f) {
            ledge_dirt_wait = ledge_dirt_wait_time;
        }

        ledge_dirt_wait -= dt;
        if (ledge_dirt_wait < 0.0f) {
            xVec3 velocity = (frame->mat.pos - frame->oldmat.pos) / dt;
            xVec3 position = frame->mat.pos;
            position.y += ledge.characterHeight;
            position += frame->mat.at * ledge.characterForward;
            position += frame->mat.right * ledge_dirt_offset;
            zNPC::light_dust::emit(position, g_Y3, ledge_dirt_emit_remaining1, velocity, dt, &ledge_dirt_config);

            position -= frame->mat.right * ledge_dirt_offset * 2.0f;
            zNPC::light_dust::emit(position, g_Y3, ledge_dirt_emit_remaining2, velocity, dt, &ledge_dirt_config);
        }
    }

    ledge_dirt_time -= dt;
    if (!ledge.allowedToMove) {
        frame->mat.pos = oldPos;
    }
}

void zCommonPlayer::Update_LedgeFlipUp(F32 dt)
{
    F32 time = ledge.delay + dt;
    if (dt > ledge.flipUpTime - ledge.delay) {
        ledge.delay = 0.0f;
    } else {
        ledge.delay = time;
    }

    F32 t = MIN(time, ledge.flipUpTime) / ledge.flipUpTime;
    F32 forward = ledge.characterForward * t;
    ledge.flipUpForward = ledge.characterForward - forward;

    if (ledgeUpTranCount) {
        xStricmp(model->Anim->Single->State->Name, "LedgeUp01");

        xVec3 dir;
        xVec3Sub(dir, ledge.grab_position, ledge.startPos);
        F32 len = xsqrt(xsqr(dir.x) + xsqr(dir.z));
        dir.x /= len;
        dir.z /= len;

        t *= ledgeUpTranCount - 1;
        F32 frac = std::floorf(t);
        S32 i = frac;
        frac = t - frac;
        if (i >= ledgeUpTranCount - 1) {
            frac = 1.0f;
            i--;
        }

        xVec3 tran;
        xVec3Lerp(&tran, &ledgeUpTran[i], &ledgeUpTran[i + 1], frac);
        tran.z += forward;
        tran -= ledgeIdleTran;

        xVec3 offset;
        xMat3x3RotateVec(offset, ledge.playerToLedge, tran);
        xVec3Add(frame->mat.pos, ledge.flipUpStart, offset);
    } else {
        xVec3Lerp(&frame->mat.pos, &ledge.startPos, &ledge.landPos, t);
        frame->mat.pos.y += isin(M_PI * t);
    }

    frame->vel.x = 0.0f;
    frame->vel.y = 0.0f;
    frame->vel.z = 0.0f;

    F32 turn = MIN(time / ledge.turnTime, 1.0f);
    frame->rot.angle = ledge.startYaw + turn * (ledge.endYaw - ledge.startYaw);
    xMat3x3Rot(&frame->mat, &frame->rot.axis, frame->rot.angle);
}

bool zCommonPlayer::Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3& horizontalDirection)
{
    xSurface* surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
    if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
        return false;
    }

    S32 firstPoint = nfpoly.nearedge % 3;
    S32 secondPoint = (firstPoint + 1) % 3;
    S32 thirdPoint = (secondPoint + 1) % 3;

    xVec3 closestEdge;
    xVec3Sub(&closestEdge, &nfpoly.vert[firstPoint], &nfpoly.vert[secondPoint]);
    xVec3Normalize(&closestEdge, &closestEdge);

    xVec3 up = { 0.0f, 1.0f, 0.0f };
    xVec3Cross(&ledge.playerToLedge, &closestEdge, &up);

    F32 neardx = nfpoly.nearpt.x - centerPos.x, neardz = nfpoly.nearpt.z - centerPos.z;
    F32 nearmag = xsqrt(xsqr(neardx) + xsqr(neardz));
    if (nearmag > 0.0000001f && (neardx * nfpoly.facingVec.x + neardz * nfpoly.facingVec.z) / nearmag > 0.2588f) {
        S32 start = 0, end = 3;
        if (ledge.shimmyDir == 1) {
            start = 1;
        } else if (ledge.shimmyDir == 2) {
            end = 2;
        }

        xVec3 right_offset = up.cross(ledge.playerToLedge);
        right_offset.safe_normalize(frame->mat.right);

        bool failed = false;
        for (S32 i = start; !failed && i < end; i++) {
            xRay3 groundray;
            xCollis groundcoll;
            groundray.origin.x = centerPos.x;
            groundray.origin.y = centerPos.y + ledge.characterHeight;
            groundray.origin.z = centerPos.z;
            groundray.origin += ledge.playerToLedge * ledge.characterForward;
            right_offset *= (i - 1) * bound.sph.r;
            groundray.origin += right_offset;
            groundray.dir.x = 0.0f;
            groundray.dir.y = -1.0f;
            groundray.dir.z = 0.0f;
            groundray.min_t = 0.0f;
            groundray.max_t = 0.1f + 2.6f;
            groundray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            groundcoll.flags = 0;
            groundcoll.dist = HUGE;
            groundcoll.optr = NULL;
            groundcoll.mptr = NULL;

            xRayHitsSceneFlags(sc, &groundray, &groundcoll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);

            if (groundcoll.dist < HUGE) {
                failed = true;
            }
        }

        if (failed) {
            return true;
        }

        xVec3 point = nfpoly.nearpt;
        right_offset = nfpoly.vert[secondPoint] - nfpoly.vert[firstPoint];
        right_offset.safe_normalize(frame->mat.right);
        right_offset *= 0.4f;

        xVec3 box_width = { 0.1f, 0.1f, 0.1f };
        nfpoly.box.upper = point + right_offset + box_width;
        nfpoly.box.lower = point + right_offset - box_width;
        nfpoly.floorDot = 0.866f;
        nfpoly.facingDot = -1.0f;
        nfpoly.facingVec = frame->mat.at;
        xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

        if (!xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV)) {
            return true;
        }

        surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
        if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
            return true;
        }

        nfpoly.box.upper = point - right_offset + box_width;
        nfpoly.box.lower = point - right_offset - box_width;
        nfpoly.floorDot = 0.866f;
        nfpoly.facingDot = -1.0f;
        nfpoly.facingVec = frame->mat.at;
        xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

        if (!xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV)) {
            return true;
        }

        surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
        if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
            return true;
        }

        xVec3AddScaled(ledge.landPos, nfpoly.nearpt, ledge.playerToLedge, ledgeUpForward);
        ledge.startPos = *xEntGetPos(this);
        ledge.grab_position = point;
        ledge.endYaw = xatan2(ledge.playerToLedge.x, ledge.playerToLedge.z);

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

        ledge.foundValidLedge = true;
        ledge.allowedToMove = ledge.shimmyDir != 0;
        if (ledge.shimmyDir) {
            frame->mode |= k_XENT_SET_POS;
            frame->mat.pos += horizontalDirection;
            if (ledge_dirt_time <= 0.0f) {
                ledge_dirt_time = ledge_dirt_drop_time;
            }
        }

        return true;
    }

    return false;
}
#endif

#if IN_JUL19
void zCommonPlayer::Update_CommonTimers(F32 dt)
#else
void zCommonPlayer::Update_CommonTimers(F32)
#endif
{
#if IN_JUL19
    if (globals.player.ControlOffTimer > 0.0f) {
        globals.player.ControlOffTimer -= dt;
        if (globals.player.ControlOffTimer < 0.0f)
            globals.player.ControlOffTimer = 0.0f;
    }
#endif
}

void zCommonPlayer::EGenUpdate(F32)
{
    zScene* sc = globals.sceneCur;
    for (S32 i = 0; i < sc->baseCount[eBaseTypeEGenerator]; i++) {
        zEGenerator* eg = &((zEGenerator*)sc->baseList[eBaseTypeEGenerator])[i];
        if (eg->flags & 0x1) {
            xIsect isx;
            xLine3VecDist2(&eg->src_pos, &eg->dst_pos, &bound.sph.center, &isx);
            F32 ra = bound.sph.r;
            if (isx.dist < xsqr(ra) + 2.0f * ra * 0.1f + xsqr(0.1f))
                Damage(zCombatDamageInfo(eg, 1, zHS_EXPLOSION, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
        }
    }
}

void zCommonPlayer::BeginUpdate(F32 dt)
{
    Update_FlyCheatMode(dt);
    zPlayer::BeginUpdate(dt);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xEntDriveUpdate(GetDrive(), sc, dt);

    BoundUpdate((xVec3*)&model->Mat->pos);
#endif

    Update_Motion(dt);

    xVec3Sub(&update_motion, &frame->mat.pos, &frame->oldmat.pos);
    UpdatePlayerDrive(dt);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xEntDriveUpdate(GetDrive(), sc, dt);
#endif

#if IN_JUL19
    if (!(globals.player.SlideTrackSliding & 0x2)) {
        Update_CriticalCollisionCheck(dt);
    }
#else
    Update_CriticalCollisionCheck(dt);
#endif
}

void zCommonPlayer::Update_Camera(F32)
{
    F32 offset = 0.0f;
    if (Get_nearEnemy()) {
        offset = 1.5f;
    }
    zCamGetDefault()->set_rest_distance_offset(offset);

    zCamPlayer* cam = zCamGetDefault();
    if (Get_upCloseAndPersonal()) {
        if (idleAnimationTimer < 2.0f) {
            cam->set_rest_dist(cam->get_rest_dist_default(), true, 0.0f);
#if IN_JUL19
            Set_upCloseAndPersonal(false);
#else
            Clear_upCloseAndPersonal();
#endif
        }
    } else if (idleAnimationTimer >= 2.0f) {
        cam->set_rest_dist(3.5f, false, 5.0f);
#if IN_JUL19
        Set_upCloseAndPersonal(true);
#else
        Set_upCloseAndPersonal();
#endif
    }
}

void zCommonPlayer::Update_TurretState(F32 dt)
{
    if (turret) {
        if (!zTurret_Update(turret, dt)) {
            return;
        }
    }
}

#if IN_JUL19
namespace {
void box_from_spheres(xBox& box, const xSphere** spheres, S32 spheres_size)
{
    const xSphere** end_spheres = spheres + spheres_size;

    box.lower.x = spheres[0]->center.x - spheres[0]->r;
    box.lower.y = spheres[0]->center.y - spheres[0]->r;
    box.lower.z = spheres[0]->center.z - spheres[0]->r;
    box.upper.x = spheres[0]->center.x + spheres[0]->r;
    box.upper.y = spheres[0]->center.y + spheres[0]->r;
    box.upper.z = spheres[0]->center.z + spheres[0]->r;

    for (++spheres; spheres != end_spheres; ++spheres) {
        if (box.lower.x > (*spheres)->center.x - (*spheres)->r)
            box.lower.x = (*spheres)->center.x - (*spheres)->r;
        else if (box.upper.x < (*spheres)->center.x + (*spheres)->r)
            box.upper.x = (*spheres)->center.x + (*spheres)->r;
        if (box.lower.y > (*spheres)->center.y - (*spheres)->r)
            box.lower.y = (*spheres)->center.y - (*spheres)->r;
        else if (box.upper.y < (*spheres)->center.y + (*spheres)->r)
            box.upper.y = (*spheres)->center.y + (*spheres)->r;
        if (box.lower.z > (*spheres)->center.z - (*spheres)->r)
            box.lower.z = (*spheres)->center.z - (*spheres)->r;
        else if (box.upper.z < (*spheres)->center.z + (*spheres)->r)
            box.upper.z = (*spheres)->center.z + (*spheres)->r;
    }
}
} // namespace
#endif

xVec3 zCommonPlayer::get_target()
{
    if (turret) {
        return *xEntGetCenter(turret->gunEnt);
    }

    if (numExtraSpheres > 0) {
        xVec3 target = extraSpheres[0].center;
#if IN_JUL19
        if (xEntGetAnimFlags(this) & 0x400) {
            target += frame->mat.at * ledge.characterForward;
        }
#endif
        return target;
    }

    return *xEntGetCenter(this);
}

#if IN_JUL19
void zCommonPlayer::Update_MiscDamage(F32)
{
    xSphere* spheres[MAX_EXTRA_SPHERES + 1];
    S32 spheres_size = GetCollisionSpheres((const xSphere**)spheres);

    xBox box;
    box_from_spheres(box, (const xSphere**)spheres, spheres_size);

    zTransient::damage_result hits[32];
    S32 hits_found = zTransient::check_damage(hits, box, 32, k_XENT_COLLTYPE_PC, k_ZTRANSIENT_TYPE_ALL);

    zTransient::damage_result* hit = hits;
    zTransient::damage_result* end_hit = hit + hits_found;
    for (; hit != end_hit; ++hit) {
        const xSphere** o = (const xSphere**)spheres;
        const xSphere** endo = o + spheres_size;
        for (; o != endo; ++o) {
            if (xSphereHitsBound((*o)->center, (*o)->r, hit->bound))
                break;
        }
        if (o == endo) {
            continue;
        }

        const xVec3& hitcenter = *xBoundCenter(&hit->bound);
        xVec3 hitdir = { 0.0f, 0.0f, 0.0f };
        xVec3SubMacro(&hitdir, &(*o)->center, &hitcenter);
        hitdir.up_normalize();

        zCombatDamageInfo info;
        info.from = NULL;
        info.damage = hit->damage;
        info.source = hit->source;
        info.target = zHT_GENERAL;
        info.knockback.x = hitdir.x * hit->knockback;
        info.knockback.y = hitdir.y * hit->knockback;
        info.knockback.z = hitdir.z * hit->knockback;
        info.hitLocation.x = (*o)->center.x - hitdir.x * (*o)->r;
        info.hitLocation.y = (*o)->center.y - hitdir.y * (*o)->r;
        info.hitLocation.z = (*o)->center.z - hitdir.z * (*o)->r;
        Damage(info);
    }
}
#endif

void zCommonPlayer::ApplyAnimPhysics(F32 dt)
{
    xVec3 newLeftFoot, newRightFoot, disp;
    GetBonePos(&newLeftFoot, leftFoot.bone, &leftFoot.offset, (xMat4x3*)model->Mat);
    GetBonePos(&newRightFoot, rightFoot.bone, &rightFoot.offset, (xMat4x3*)model->Mat);

    xAnimSingle* single = model->Anim->Single;
    if (single->Tran) {
        bool lockLeft = (single->Tran->Flags & 0x100) != 0;
        bool lockRight = (single->Tran->Flags & 0x200) != 0;
        if (lockLeft) {
            xVec3Sub(&disp, &leftFoot.lockPos, &newLeftFoot);
            xVec3AddTo(frame->setDpos(), disp);
        } else if (lockRight) {
            xVec3Sub(&disp, &rightFoot.lockPos, &newRightFoot);
            xVec3AddTo(frame->setDpos(), disp);
        } else {
            xVec3Copy(&leftFoot.lockPos, &newLeftFoot);
            xVec3Copy(&rightFoot.lockPos, &newRightFoot);
        }
    } else {
        xVec3Copy(&leftFoot.lockPos, &newLeftFoot);
        xVec3Copy(&rightFoot.lockPos, &newRightFoot);
    }

    if (model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY) {
#if IN_JUL19
        SetJump(NULL);
#else
        if (GetJump())
            SetJump(NULL);
#endif
        frame->vel.y = 0.0f;
    }

    if (model->Anim->Single->SingleFlags & AnimSingle_PhysDisp) {
        F32 yawDisp = model->Anim->Single->YawDisp;
        if (yawDisp != 0.0f) {
            xMat3x3 rot;
            xMat3x3RotY(&rot, yawDisp);
            xMat3x3Mul(&frame->mat, &rot, &frame->mat);
        }

        xVec3 disp;
        xMat3x3RMulVec(&disp, &frame->mat, &model->Anim->Single->PhysDisp);
        xVec3AddTo(frame->setDpos(), disp);

        xVec3Init(&model->Anim->Single->PhysDisp, 0.0f, 0.0f, 0.0f);
        model->Anim->Single->YawDisp = 0.0f;
        model->Anim->Single->SingleFlags &= ~AnimSingle_PhysDisp;

        if (DRAW_ANIM_PHYSICS) {
            xAnimState* state = single->State;
            F32 time = 0.0f;
            xVec3 initPos, currPos, lastPos;
            F32 yaw;
            xMat3x3 rot;

            if (state->Data->PhysicsData) {
                xAnimPhysicsEval(state->Data->PhysicsData, single->Time, &initPos, &yaw);

                if (yaw != 0.0f) {
                    xMat3x3RotY(&rot, -yaw);
                    xMat3x3Mul(&rot, &rot, &frame->mat);
                } else {
                    xMat3x3Copy(&rot, &frame->mat);
                }

                xMat3x3RMulVec(&initPos, &rot, &initPos);
                xVec3Inv(&initPos, &initPos);
                xVec3AddTo(initPos, frame->mat.pos);
                xVec3AddTo(initPos, frame->getDpos());
                lastPos = initPos;

                xDrawSetColor(g_RED);
                while (time < state->Data->Duration) {
                    time += 0.008f;
                    xAnimPhysicsEval(state->Data->PhysicsData, time, &currPos, &yaw);
                    xMat3x3RMulVec(&currPos, &rot, &currPos);
                    xVec3AddTo(&currPos, &initPos);
                    xDrawLine(&lastPos, &currPos);
                    xVec3Copy(&lastPos, &currPos);
                }

                xVec3* table = state->Data->PhysicsData->tranTable;
                S32 count = state->Data->PhysicsData->tranCount;
                xVec3* finalPos = &table[count - 1];
                xprintf("AnimPhysics -> (%4.2f, %4.2f, %4.2f)\n", finalPos->x, finalPos->y, finalPos->z);
            }
        }
    }

    if (extraAttackVel > EPSILON) {
        xVec3AddScaled(&frame->dpos, &frame->mat.at, extraAttackVel * dt);
    }
}

void zCommonPlayer::RemoveEntryADEFs(zAttackTableEntry* entry, zAttackTableEntry* entryTable, xAnimState* fromState)
{
    if (entry->count == 0) {
        return;
    }

    U16 entryCount = entry->count;
    entry->count = 0;
    S32 startEntry = entry->start;
    S32 i = startEntry + entryCount - 1;
    U16 priority = 2000;
    while (i >= startEntry) {
        zAttackTableEntry* currEntry = &entryTable[i];
        xAnimState* toState = currEntry->animationState;
        if (currEntry->input != zATI_ADEF) {
            RemoveEntryADEFs(currEntry, entryTable, toState);
            i--;
            continue;
        }

        entryCount = i - startEntry;

        U32 tFlags = AnimTransition_HoldSpeed | AnimTransition_Default;
        U32 userFlags = (startEntry << 16) | i;
        F32 destTime = 0.0f, blendTime;

        zAttackTableTransition* transition = NULL;
        for (S32 j = 0; j < currEntry->animationCount; j++) {
            zAttackTableTransition* tranCurr = &comboTransitions[currEntry->animationStart + j];
            if (tranCurr->sourceState == fromState->ID) {
                transition = tranCurr;
                break;
            }
        }

        if (transition) {
            blendTime = transition->blendTime;
            destTime = transition->destinationTime;
        } else {
            blendTime = 0.05f;
        }

        if (transition) {
            if (transition->flags & 0x2) {
                tFlags |= 0x100;
            } else if (transition->flags & 0x4) {
                tFlags |= 0x200;
            }

            if (transition->flags & 0x8)
                tFlags |= AnimTransition_TimeKeep;
            else if (transition->flags & 0x10)
                tFlags |= AnimTransition_TimeScale;
            else if (transition->flags & 0x20)
                tFlags |= AnimTransition_TimeReverse;
        }

        xAnimTableNewTransition(model->Anim->Table, fromState->Name, toState->Name,
                                anAttackTableCheck, anAttackTableCB, tFlags, userFlags, 0.0f, destTime, priority, 0, blendTime);
        RemoveEntryADEFs(currEntry, entryTable, toState);
        priority++;
        i--;
    }

    entry->count = entryCount;
}

void zCommonPlayer::RemoveSectionADEFs(zAttackTableSection* section, zAttackTableEntry* entryTable)
{
    S32 end = section->start + section->count;
    for (S32 i = section->start; i < end; i++) {
        RemoveEntryADEFs(&entryTable[i], entryTable, entryTable[i].animationState);
    }
}

void zCommonPlayer::Init_AttackTable()
{
    U16 entryCount = 0, sectionCount = 0;
    zAttackTableSection* sections = NULL;

#if IN_JUL19
    ledge_dirt_drop_time = 0.1f;
    ledge_dirt_offset = 0.5f;
    ledge_dirt_wait_time = 0.5f;
#endif
    comboEntries = NULL;
    comboTransitions = NULL;
    attackTableStates = NULL;
    attackTableStateCount = 0;
    zAttackTableAsset* attackAsset = (zAttackTableAsset*)xSTFindAsset(HASH_player_attack_table);
    if (attackAsset) {
        sectionCount = attackAsset->sectionCount;
        entryCount = attackAsset->entryCount;
        attackTableStateCount = attackAsset->stateCount;
        sections = (zAttackTableSection*)(attackAsset + 1);
        comboEntries = (zAttackTableEntry*)(sections + sectionCount);
        comboTransitions = (zAttackTableTransition*)(comboEntries + entryCount);
        attackTableStates = (zAttackTableState*)(comboTransitions + attackAsset->transitionCount);
    } else {
        printf("WARNING: COMMON PLAYER HAS NO ATTACK TABLE. THIS WILL BE AN ASSERTION SOON\n");
    }

    for (S32 i = 0; i < entryCount; i++) {
        comboEntries[i].animationState = xAnimTableGetStateID(model->Anim->Table, comboEntries[i].animationStateID);
    }

    for (S32 i = 0; i < attackTableStateCount; i++) {
        zAttackTableState* attackState = &attackTableStates[i];
        xAnimState* animState = xAnimTableGetStateID(model->Anim->Table, attackState->state);
        if (attackState->climaxOffset.x == 0.0f && attackState->climaxOffset.y == 0.0f &&
            attackState->climaxOffset.z == 0.0f && attackState->climaxTime > 0.0f && animState) {
            xVec3 tempPositions[64];
            xQuat tempQuats[64];
            xMat4x3 tempMats[64];
            xAnimFileEval(animState->Data, attackState->climaxTime, NULL, 0, tempPositions, tempQuats);
            iModelAnimMatrices(model->Data, tempQuats, tempPositions, (RwMatrix*)tempMats);

            U32 bone = attackState->hitBone[0].bone;
            xMat3x3RMulVec(&attackState->climaxOffset, &tempMats[bone], &attackState->hitBone[0].boneOffset);
            xVec3AddTo(&attackState->climaxOffset, &tempMats[bone].pos);
            attackState->flags |= 0x8;
        } else if (attackState->climaxOffset.x != 0.0f || attackState->climaxOffset.y != 0.0f ||
                   attackState->climaxOffset.z != 0.0f) {
            attackState->flags |= 0x8;
        }
    }

    comboSections[0] = NULL;
    for (S32 i = 1; i < 8; i++) {
        comboSections[i] = NULL;
        const char* sectionName = GetComboSection(i);
        if (sectionName) {
            U32 sectionID = xStrHash(sectionName);
            bool found = false;
            for (S32 j = 0; j < sectionCount; j++) {
                if (sectionID == sections[j].section) {
                    comboSections[i] = &sections[j];
                    found = true;
                    break;
                }
            }
            if (!found)
                printf("WARNING: combo section %s not found in file\n", sectionName);
        }
    }

    for (S32 i = 0; i < sectionCount; i++) {
        RemoveSectionADEFs(&sections[i], comboEntries);
    }
}

void zCommonPlayer::Init_Combat()
{
    user_data = xMEMALLOC(sizeof(zCombat), 0);
    zCombat* combat = GetCombat();

    combat->Init(GetHierarchyBoundInitData(), GetHierarchyMasterRadius(), attackTableStates,
                 attackTableStateCount, defaultMaxHitpoints, "Player", GetBoneNames(), -1, 1.0f);

    combat->envCollisionCB = envCollisionCB;
}

#if IN_JUL19
void zCommonPlayer::Init_Ledge()
{
    xAnimState* idle = xAnimTableGetState(model->Anim->Table, "Idle01");
    xAnimState* state = xAnimTableGetState(model->Anim->Table, "LedgeUp01");

    xVec3 tran[64];
    xQuat quat[64];
    iAnimEval(idle->Data->RawData[0], 0.0f, 0, tran, quat);
    ledgeIdleTran = tran[1];

    if (state && !(state->UserFlags & 0x40000000)) {
        if (!((iAnimSKBHeader*)state->Data->RawData[0])->ExtractedData) {
            ledgeUpTranCount = _iAnimSKBExtractTranslate((iAnimSKBHeader*)state->Data->RawData[0], 1, ledgeUpTran, 120);
            ledgeUpForward = ledgeUpTran[ledgeUpTranCount - 1].z;
            _iAnimSKBAdjustTranslate((iAnimSKBHeader*)state->Data->RawData[0], 1, (F32*)&tran[1], (F32*)&tran[1]);
            ((iAnimSKBHeader*)state->Data->RawData[0])->ExtractedData = &ledgeIdleTran;
        }
        state->Data->FileFlags &= ~0x777;
        xAnimFileSetTime(state->Data, state->Data->Duration, state->Data->TimeOffset);
        ledge.flipUpTime = state->Data->Duration / state->Speed;
    } else {
        ledge.flipUpTime = 0.5f;
        ledgeUpTranCount = 0;
        ledgeUpForward = 0.1f;
    }

    ledgeTimer = 0.0f;
    ledge.turnTime = 0.2f;
    ledge.delay = 0.0f;
    ledge.foundValidLedge = false;
    xVec3Init(ledge.startPos, 0.0f, 0.0f, 0.0f);
    xVec3Init(ledge.landPos, 0.0f, 0.0f, 0.0f);
    ledge.shimmyDir = 0;
    ledge.allowedToMove = 0;
    ledge.inLedgeAnim = false;
}
#endif

const char* zCommonPlayer::GetComboSection(S32 section) const
{
    const char* SECTIONS[5] = { NULL, "Basic", "Run", "Jump", NULL };
    return section < (S32)ARRAY_LENGTH(SECTIONS) ? SECTIONS[section] : NULL;
}

bool zCommonPlayer::TryDispatchAttack(zAttackTableInput input)
{
    U16 flags = GetAttackFlags();
    xAnimSingle* single = model->Anim->Single;
    U32 sectionID = (single->State->UserFlags & 0x1C000) >> 14;

    for (S32 i = 0; i < comboSectionCount; i++) {
        zAttackTableEntry* entry = comboEntries + comboSectionStart + i;
        if (entry->input == input && incrediPower >= entry->power && single->Time >= entry->startTime &&
            (entry->onFlags & flags) == entry->onFlags && (entry->offFlags & ~flags) == entry->offFlags) {
            comboWaitTransition = NULL;
            for (S32 i = 0; i < entry->animationCount; i++) {
                zAttackTableTransition* transition = &comboTransitions[entry->animationStart + i];
                if (transition->sourceState == model->Anim->Single->State->ID) {
                    comboWaitTransition = transition;
                    break;
                }
            }

            if (sectionID == 3 || sectionID == 6) {
                jump* jumpToStop = GetJump();
                if (jumpToStop) {
                    jumpToStop->StopInfluence();
                }
            }

            if (comboWaitTransition) {
                if (single->Time < comboWaitTransition->sourceTime || single->Time < comboWaitTransition->throughTime) {
                    comboWaitAnimation = entry;
                    return true;
                }

                if (input >= zATI_TAP1 && input <= zATI_TAP4) {
                    continue;
                }
            } else if (jumpAttackDelayTimer > 0.0f && (sectionID == 3 || sectionID == 6)) {
                comboWaitAnimation = entry;
                return true;
            }

            comboWaitAnimation = NULL;
            RunAttack(entry, comboWaitTransition);
            return true;
        }
    }

    return false;
}

void zCommonPlayer::RunAttack(zAttackTableEntry* entry, const zAttackTableTransition* transitionInfo)
{
#if IN_JUL19
    if (!gInfinitePower) {
        incrediPower = incrediPower - entry->power;
    }

    if (entry->power > 0) {
        Set_usingPower(true);
    } else {
        Set_usingPower(false);
    }
#elif IN_AUG05 || IN_AUG10
    if (!gCheats.incredipower) {
        incrediPower = incrediPower - entry->power;
    }

    if (entry->power > 0) {
        Set_usingPower();
    } else {
        Clear_usingPower();
    }
#endif

    xAnimTransition* transition = xAnimTempTransitionAlloc();
    transition->Dest = entry->animationState;
    if (transitionInfo && transitionInfo->blendTime != 0.0f)
        transition->BlendRecip = 1.0f / transitionInfo->blendTime;
    else if (!transitionInfo)
        transition->BlendRecip = 20.0f;
    if (transitionInfo)
        transition->DestTime = transitionInfo->destinationTime;

    transition->Flags |= AnimTransition_HoldSpeed;

    if (transitionInfo) {
        if (transitionInfo->flags & 0x2) {
            transition->Flags |= 0x100;
        } else if (transitionInfo->flags & 0x4) {
            transition->Flags |= 0x200;
        }
        if (transitionInfo->flags & 0x8) {
            transition->Flags |= AnimTransition_TimeKeep;
        } else if (transitionInfo->flags & 0x10) {
            transition->Flags |= AnimTransition_TimeScale;
        } else if (transitionInfo->flags & 0x20) {
            transition->Flags |= AnimTransition_TimeReverse;
        }
    }

    if (transitionInfo) {
        if (transitionInfo->flags & 0x2) {
            transition->Flags |= 0x100;
        } else if (transitionInfo->flags & 0x4) {
            transition->Flags |= 0x200;
        }
        if (transitionInfo->flags & 0x8) {
            transition->Flags |= AnimTransition_TimeKeep;
        } else if (transitionInfo->flags & 0x10) {
            transition->Flags |= AnimTransition_TimeScale;
        } else if (transitionInfo->flags & 0x20) {
            transition->Flags |= AnimTransition_TimeReverse;
        }
    }

    xAnimPlayStartTransition(model->Anim, transition);
    RunAttackFinish(entry);
}
void zCommonPlayer::RunAttackFinish(zAttackTableEntry* entry)
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (!gCheats.incredipower) {
        incrediPower = incrediPower - entry->power;
    }

    if (entry->power > 0) {
        Set_usingPower();
    } else {
        Clear_usingPower();
    }

    stats::add("Calories", 3.0f + entry->power);
#endif
    comboSectionStart = entry->start;
    comboSectionCount = entry->count;
    comboCurrentState = entry->animationState;

    const PadAnalog* pad = &globals.pad0->analog1;
    if (!(entry->animationState->UserFlags & 0x2000) && !Get_comboFirst() &&
        (pad->x < -globals.player.g.AnalogMin || pad->x > globals.player.g.AnalogMin ||
         pad->y < -globals.player.g.AnalogMin || pad->y > globals.player.g.AnalogMin)) {
        F32 angle = xatan2(-globals.pad0->analog1.x, -globals.pad0->analog1.y);
        SetTurnToFace(xClampAngle0_2PI(xatan2(zCamGetMatrix().right.x, -zCamGetMatrix().right.z) - angle), 15.0f, false);
    }

    comboCount++;
    attackAimTarget = NULL;
    extraAttackVel = 0.0f;
#if IN_JUL19
    Set_stopAiming(false);
#else
    Clear_stopAiming();
#endif
}

DECOMP_FORCEACTIVE("%s|%d", "|Power Required", "|Minimum Time Offset", "|Input", "|On Flags", "|Off Flags",
                   (void(*)(const char*, const U8*, U8, U8, const tweak_callback*, void*, U32))xDebugAddTweak)

U16 zCommonPlayer::GetAttackFlags() const
{
    return GetCombat()->hitObjectCount > 0 ? 1 : 0;
}

#if IN_JUL19
bool zCommonPlayer::LedgeMove(F32 dt)
{
    xEntTurnToFace(this, &ledge.playerToLedge, 10.0f, dt);
    frame->setDpos().assign(0.0f);
    frame->dvel.assign(0.0f);
    frame->vel.assign(0.0f);

    if (ledge.delay > 0.0f) {
        return false;
    }

    xVec3 dest = ledge.grab_position;
    dest.y -= ledge.characterHeight;
    xVec3 diff = ledge.playerToLedge * ledge.characterForward;
    dest -= diff;

    xVec3 working = dest - frame->mat.pos;
    F32 len = xsqrt(working.length2());
    F32 maxSpeed = 15.0f * dt;
    if (len > maxSpeed) {
        working *= maxSpeed / len;
        frame->mat.pos += working;
    } else {
        frame->mat.pos = dest;
    }
    frame->mode |= k_XENT_SET_POS;
    return len > EPSILON;
}

void zCommonPlayer::LedgeTestEnemyAboveNone()
{
    if (ledge_grab_entity) {
        ledge_grab_entity = NULL;
        zReticle_ActiveOff();
    }
}

void zCommonPlayer::LedgeTestEnemyAbove(xEnt* enemy)
{
    if (ledge_grab_entity) {
        if (enemy == ledge_grab_entity) {
            xVec3 pos = enemy->frame->mat.pos;
            pos.y += 1.0f;
            zReticle_MoveActive(&pos);
            return;
        }
        LedgeTestEnemyAboveNone();
    }

    ledge_grab_entity = enemy;
    xVec3 pos = ledge_grab_entity->frame->mat.pos;
    pos.y += 1.0f;
    zReticle_NewActive(&pos, 1.0f);
}

void zCommonPlayer::Update_LedgeTestEnemyAbove(F32)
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

bool zCommonPlayer::LedgeTestLandingPosition(F32)
{
    F32 radius = 1.2f * collisionMasterRadius;

    xSphere sph;
    sph.center = ledge.landPos;
    sph.r = radius;
    sph.center.y += 0.25f + radius;

    return !SphereCollideCheck(&sph);
}
#endif

void zCommonPlayer::Update_Velocity(F32 dt)
{
#if IN_JUL19
    if (globals.player.SlideTrackSliding) {
        return;
    }
#endif

    xVec3* v = &frame->vel;
    if (globals.player.bCheatMode == 1) {
        xVec3Init(v, 0.0f, 0.0f, 0.0f);
        return;
    }

#if !IN_JUL19
    bool knocked = currentHitType == eHitType_FrontAir || currentHitType == eHitType_BackAir;
#endif

    if (!(globals.player.SlideTimer > 0.0f || surfSlickRatio || globals.player.SlipFadeTimer > 0.0f)) {
#if IN_JUL19
        if (Get_floor_collision()) {
#else
        if (!knocked && Get_floor_collision()) {
#endif
            v->x = 0.0f;
            v->y = 0.0f;
            v->z = 0.0f;
        }
        return;
    }

    if (globals.player.Slide == 0 && globals.player.SlideTimer > 0.0f) {
        F32 mft = MAX(SLIDE_AIR_FADE_TIME, SLIDE_GROUND_FADE_TIME);
        F32 rft = mft - globals.player.SlideTimer;

        if (!GetJump()) {
            v->y = 0.0f;

            if (rft < SLIDE_GROUND_FADE_TIME) {
                F32 gft = SLIDE_GROUND_FADE_TIME - rft;
                F32 s = gft / (gft + dt);
                v->x *= s;
                v->z *= s;
            } else {
                v->x = 0.0f;
                v->z = 0.0f;
                return;
            }
        } else {
            if (rft < SLIDE_AIR_FADE_TIME) {
                F32 aft = SLIDE_AIR_FADE_TIME - rft;
                F32 s = aft / (aft + dt);
                v->x *= s;
                v->z *= s;
            } else {
                v->x = 0.0f;
                v->z = 0.0f;
                return;
            }
        }
    }
    F32 velen2 = xVec3Length2(v);
    if (xabs(velen2) < 0.0001f) {
        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
        return;
    }
    xCollis* colls = collis->colls;
    xCollis* coll = colls;
    S32 i = 0;

    if (surfSlickRatio) {
        if (colls->optr) {
            F32 dh = frame->mat.pos.y - frame->oldmat.pos.y;
            if (dh > 0.0f) {
                v->x *= 0.97f;
                v->z *= 0.97f;
            }
        } else {
            v->y = 0.0f;
        }

        coll = &colls[2];
        i = 2;
    } else if (!(globals.player.SlideTimer > 0.0f)) {
        F32 sft = globals.player.SlipFadeTimer;
        if (sft > 0.0f) {
            F32 s = sft / (sft + dt);
            v->x *= s;
            v->z *= s;
        } else {
            v->x = 0.0f;
            v->z = 0.0f;
            return;
        }
    }

    for (; i < 6; i++, coll++) {
        if ((coll->flags & k_HIT_IT) && coll->dist < bound.sph.r) {
            if (coll->optr && ((xBase*)coll->optr)->baseType == eBaseTypeVillain)
                continue;

            F32 h_dot_v = xVec3Dot(v, &coll->hdng);
            if (h_dot_v < 0.0f)
                continue;

            F32 v_dot_n = xVec3Dot(v, &coll->norm);
            if (v_dot_n > 0.0f) {
                continue;
            }

            if (-v_dot_n >= MAX_VEL_DOT_NORM * velen2) {
                v->x = 0.0f;
                v->y = 0.0f;
                v->z = 0.0f;
                return;
            }

            F32 s = 0.5f * -v_dot_n;

            xVec3 boost;
            xVec3SMul(&boost, &coll->norm, s);

            xVec3AddTo(v, &boost);
            velen2 = xVec3Length2(v);
        }
    }
}
bool zCommonPlayer::StayOnGround()
{
    return (GetJump() == NULL && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) &&
           (currentHitType != eHitType_FrontAir && currentHitType != eHitType_BackAir);
}
void zCommonPlayer::RegisterCollision(const SphereCollisionResults& scene_collide)
{
    if (scene_collide.collisionFlags & zPLAYER_COLLISION_STATDYN) {
        xEnt* ent = (xEnt*)scene_collide.optr;
        if (ent->baseType == eBaseTypeBoulder) {
            xEntBoulder* boul = (xEntBoulder*)ent;
            xVec3 force;
            xVec3SMul(&force, &scene_collide.normal, -5.0f);
            xEntDrive* drive = ZPLAYER->GetDrive();
            if ((boul == drive->old_driver || boul == drive->driver) && scene_collide.normal.y > 0.5f) {
                force.x = -force.x;
                force.z = -force.z;
            }
            xEntBoulder_AddForce(boul, &force);
            if (boul->basset->flags & 0x2) {
                ZPLAYER->Damage(zCombatDamageInfo(boul, 1, zHS_PROJECTILE, zHT_GENERAL, force,
                                                  xVec3::m_Null, xVec3::m_Null));
            }
        }
    }
}

void zCommonPlayer::Update_FlyCheatMode(F32)
{
#if GAMECUBE
    if ((((globals.pad0->on & k_XPAD_L2) && (globals.pad0->pressed & k_XPAD_R2)) ||
         ((globals.pad0->on & k_XPAD_R2) && (globals.pad0->pressed & k_XPAD_L2))) && globals.bAllowMasterCheats) {
#elif PS2
    if ((globals.pad0->pressed & k_XPAD_SELECT) && globals.bAllowMasterCheats) {
#endif
        xAnimTransition* transition = xAnimTempTransitionAlloc();
        transition->BlendRecip = 0.0f;
        if (globals.player.bCheatMode) {
            collis->chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;
            globals.player.bCheatMode = 0;
            transition->Dest = xAnimTableGetState(model->Anim->Table, "Idle01");
        } else {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
            currentHitType = eHitType_None;

            xVec3Copy(&frame->vel, &g_O3);

            collis->chk = k_XENT_COLLTYPE_NONE;
            globals.player.bCheatMode = 1;

            if (currAction) {
                zEntEvent(currAction, eEventStop);
                currAction = NULL;
            }

            SetJump(NULL);
            transition->Dest = xAnimTableGetState(model->Anim->Table, "Cheat01");
        }

        xAnimPlayStartTransition(model->Anim, transition);
    }
}

F32 zCommonPlayer::GetFacingAngle() const
{
    if (!facingAngleValid) {
        facingAngle = xatan2(frame->mat.at.x, frame->mat.at.z);
        facingAngleValid = true;
    }
    return facingAngle;
}

void zCommonPlayer::AbsControl(F32 x, F32 z, F32 dt)
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (Get_ForceDeltaPos()) {
        Clear_ForceDeltaPos();
        return;
    }
#endif

    F32 autodist2d = 0.0f, scalemag = 0.0f, dir_dp = 0.0f;
    facingAngleValid = false;

    maxVelmag = 0.0f;

    if (gTrcPad[0].state != TRC_PadInserted) {
        x = 0.0f;
        z = 0.0f;
    }

    if (globals.player.ControlOff) {
        x = 0.0f;
        z = 0.0f;
    }

    surfMaxSpeed = 0.0f;

    U32 animUserFlag = model->Anim->Single->State ? model->Anim->Single->State->UserFlags : 0;

    U32 blendUserFlag = (model->Anim->Single->Blend && model->Anim->Single->Blend->State) ?
                            (model->Anim->Single->Blend->State->UserFlags | 0x80000000) : 0;

    F32 turnfactor = normalTurnFactor;

    if ((x < -0.15f || x > 0.15f) && allowTurnToFaceAbort)
        shouldTurnToFace = false;

    if (lockTurnTimer > 0.0f) {
        lockTurnTimer -= dt;
        if (lockTurnTimer < 0.0f) {
            lockTurnTimer = 0.0f;
        }
    }

    bool allowFastTurn = false;
    if ((animUserFlag & 0xF) == 6) {
        turnfactor = 3.0f;
    } else if ((animUserFlag & 0xF) == 8 || (animUserFlag & 0xF) == 9) {
        turnfactor = lockTurnTimer / 0.5f * (15.0f - attackTurnFactor) + attackTurnFactor;
    } else if ((animUserFlag & 0xF) == 4) {
        turnfactor = airTurnFactor;
    } else if ((animUserFlag & 0xF) == 5) {
        turnfactor = swimTurnFactor;
    } else {
        allowFastTurn = true;
    }

    xVec3Init(frame->setDpos(), 0.0f, 0.0f, 0.0f);

    F32 angle, mag, absmag;
    bool move = false;

    if (!globals.player.ControlOff)
        autoMoveMode = eAutoMoveOff;

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (autoMoveMode != eAutoMoveOff && currAction && walkToActionTimer > 0.0f) {
        walkToActionTimer -= dt;
        if (walkToActionTimer <= 0.0f) {
            zEntEvent(currAction, eEventStop);
            currAction = NULL;
            walkToActionTimer = -1.0f;
        }
    }
#endif

    if (autoMoveMode != eAutoMoveOff) {
        move = AutoDampenControls(&angle, &mag, dt);
    } else {
        move = DampenControls(&angle, &mag, x, z, dt);
    }

    if (mag < 0.1f) {
        stats::add("Idle Time", dt);
    }

    stickMagnitude = mag;
    stickAngle = angle;
    absmag = mag;
    mag = ProcessMovementSupression(mag);
    xMat4x3Copy(&playerAbsMat, &zCamGetMatrix());

    if (autoMoveMode == eAutoMoveOff) {
        xMat4x3* m = &playerAbsMat;
        F32 camAngle = xatan2(m->right.z, m->right.x);
        angle -= camAngle;
        angle = xClampAngle0_2PI(angle);
    }

    if ((animUserFlag & 0xF) == 10 && model->Anim->Single->Time < skidStopDecelTime + skidStopLerpTime)
        lastAngle = angle = xatan2(frame->mat.at.x, frame->mat.at.z);

#if IN_JUL19
    Set_stopping(false);
#else
    Clear_stopping();
#endif
    if (!globals.player.bCheatMode && autoMoveMode != eAutoMoveInterp) {
        if (lastMag != mag) {
            if (lastMag > mag) {
                F32 maxDecel, decellerp;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                Set_stopping(mag <= 0.001f);
#else
                if (mag <= 0.001f)
                    Set_stopping();
                else
                    Clear_stopping();
#endif
                if ((animUserFlag & 0xF) == 10) {
                    F32 animTime = model->Anim->Single->Time;
                    if (animTime < skidStopDecelTime) {
                        decellerp = 0.0f;
                    } else if (animTime < skidStopDecelTime + skidStopLerpTime && skidStopLerpTime > 0.000001f) {
                        decellerp = (animTime - skidStopDecelTime) / skidStopLerpTime;
                    } else {
                        decellerp = 1.0f;
                    }
                    maxDecel = dt * ((1.0f - decellerp) * skidStopDeceleration + decellerp * moveDeceleration);
                } else {
                    maxDecel = moveDeceleration * dt;
                }
                F32 diff = lastMag - mag;
                if (diff > maxDecel && !IsNearLedge()) {
                    mag = lastMag - maxDecel;
                    move = true;
                }

                if (Get_stopping())
                    angle = lastAngle;
            } else {
                F32 MAX_ACCEL = moveAcceleration * dt;
                F32 diff = mag - lastMag;
                if (diff > MAX_ACCEL)
                    mag = lastMag + MAX_ACCEL;
            }
        }
    }

    if (0.0f == mag && 0.0f != lastMag && IsNearLedge()) {
        pOneLinerSys->Inform(eOL_NEAR_LEDGE, (void*)NULL, -1.0f);
    }

    lastMag = mag;
    lastAngle = angle;

    F32 diffAngle = 0.0f;
    S32 lastSpeed = speed;
    bool largeTurn = false;
    dir_dp = 0.0f;
    speed = k_ZPLAYER_SPEED_IDLE;
#if IN_JUL19
    Set_turning(false);
#else
    Clear_turning();
#endif

    if (absmag < 0.2f) {
        stickFlickMinTimer = 0.0f;
        stickFlickMaxTimer += dt;
    } else if (absmag > 0.8f) {
        if (0.0f != stickFlickMaxTimer) {
            stickFlickAngle = angle;
            stickFlickUnit[0] = isin(stickFlickAngle);
            stickFlickUnit[1] = icos(stickFlickAngle);
        }
        stickFlickMinTimer += dt;
        stickFlickMaxTimer = 0.0f;
    } else {
        stickFlickMinTimer += dt;
        stickFlickMaxTimer += dt;
    }

    maxVelmag = moveSpeedNormal[1];
    scalemag = mag * moveSpeedNormal[1] / moveSpeedNormal[4];

    zCombat* combat = GetCombat();
    const zAttackTableState* attack = combat->runningAttack;
    bool turnForAiming = false;
    bool disableTurning = (animUserFlag & 0x540) != 0;
    xVec3 climaxPos;

    if (attack) {
        if (combat->runningAttackTimer > attack->turnLockStart && combat->runningAttackTimer < attack->turnLockStop) {
            disableTurning = true;
            lockTurnTimer = 0.5f;
            if ((attack->flags & 0x8) &&
                (attack->attackEnd < 0.0f || combat->runningAttackTimer < attack->attackEnd)) {
                turnForAiming = true;
                move = true;
            }
        }
        if (attack->flags & 0x8) {
            xMat3x3RMulVec(&climaxPos, &frame->mat, &attack->climaxOffset);
            xVec3AddTo(&climaxPos, &frame->mat.pos);
        }
    }

    if ((model->Anim->Single->State->UserFlags & 0x80000) && useThrowTarget) {
        xVec3 toTarget;
        xVec3Sub(&toTarget, &throwTarget, (xVec3*)&model->Mat->pos);
        F32 yaw = xatan2(model->Mat->at.x, model->Mat->at.z);
        F32 targYaw = xatan2(toTarget.x, toTarget.z);
        yaw = targYaw - yaw;
        if (yaw < -M_PI)
            yaw += 2.0f * M_PI;
        else if (yaw > M_PI)
            yaw -= 2.0f * M_PI;
        if (yaw > 0.0f) {
            frame->drot.angle = THROW_TURN_SPEED * dt;
            if (frame->drot.angle > yaw)
                frame->drot.angle = yaw;
        } else {
            frame->drot.angle = -THROW_TURN_SPEED * dt;
            if (frame->drot.angle < yaw)
                frame->drot.angle = yaw;
        }
        frame->mode |= k_XENT_SET_DROT;
    }

    if (currentHitType != eHitType_None) {
        F32 yaw = xatan2(frame->mat.at.x, frame->mat.at.z);
        F32 targYaw;
        if (currentHitType & 0x1) {
            targYaw = xatan2(-damageVec.x, -damageVec.z);
        } else {
            targYaw = xatan2(damageVec.x, damageVec.z);
        }
        yaw = targYaw - yaw;
        if (yaw < -M_PI)
            yaw += 2.0f * M_PI;
        else if (yaw > M_PI)
            yaw -= 2.0f * M_PI;
        frame->drot.angle = yaw;
        frame->mode |= k_XENT_SET_DROT;
    }

    if (move) {
        if (attack) {
            if (attack->flags & 0x8) {
                xMat3x3RMulVec(&climaxPos, &frame->mat, &attack->climaxOffset);
                xVec3AddTo(&climaxPos, &frame->mat.pos);
            }
        }

        if (autoMoveMode == eAutoMoveInterp) {
            bool doneMoving = true;
            diffAngle = xClampAnglePI_PI(angle - frame->rot.angle);
            frame->mode |= k_XENT_SET_DROT;
            if (diffAngle > 0.0f) {
                frame->drot.angle = turnfactor * dt;
                if (frame->drot.angle > diffAngle) {
                    frame->drot.angle = diffAngle;
                } else {
                    doneMoving = false;
                }
            } else {
                frame->drot.angle = -turnfactor * dt;
                if (frame->drot.angle < diffAngle) {
                    frame->drot.angle = diffAngle;
                } else {
                    doneMoving = false;
                }
            }

            xVec3 diffPos;
            xVec3Sub(&diffPos, &autoMovePointer->loc, &frame->mat.pos);
            diffPos.y = 0.0f;
            F32 dist = xVec3Length(&diffPos);
            frame->mode |= k_XENT_SET_DPOS;
            if (dist < 5.0f * dt) {
                frame->setDpos() = diffPos;
            } else {
                doneMoving = false;
                xVec3SMulBy(&diffPos, 5.0f * dt / dist);
                frame->setDpos() = diffPos;
            }

            if (doneMoving)
                HandleArrive(autoMoveSender);

            return;
        } else if (!disableTurning) {
            diffAngle = xClampAnglePI_PI(angle - frame->rot.angle);

            if (diffAngle < -MIN_MOVEMENT_ANGLE || diffAngle > MIN_MOVEMENT_ANGLE) {
                turnInPlaceTimer += dt;
                if (turnInPlaceTimer < MAX_TURN_INPLACE_TIME)
                    largeTurn = true;
            }
            if (diffAngle <= -MIN_ANIMATE_MOVEMENT_ANGLE || diffAngle >= MIN_ANIMATE_MOVEMENT_ANGLE) {
#if IN_JUL19
                Set_turning(true);
#else
                Set_turning();
#endif
            }

            dir_dp = icos(diffAngle);

            if (animUserFlag & 0x1000) {
                frame->drot.angle = dt * (diffAngle * turnfactor) * xsqrt(absmag);
            } else {
                frame->drot.angle = absmag * (dt * (diffAngle * turnfactor));
            }

            if (lastSpeed == k_ZPLAYER_SPEED_IDLE && largeTurn && allowFastTurn)
                frame->drot.angle *= stoppedTurnSpeedUp;
            frame->mode |= k_XENT_SET_DROT;

            if (Get_turning())
                extraIdleTimer = 0.0f;
        } else if (turnForAiming) {
            if (!attackAimTarget && !Get_stopAiming()) {
                FindAttackAimTarget();
            }
            if (attackAimTarget && combat->lastNPCDamaged == attackAimTarget) {
                attackAimTarget = NULL;
#if IN_JUL19
                Set_stopAiming(true);
#else
                Set_stopAiming();
#endif
            }
            if (attackAimTarget) {
                xVec3 toClimax, toTarget;
                xVec3Sub(&toClimax, &climaxPos, (xVec3*)&model->Mat->pos);
                xVec3Sub(&toTarget, (xVec3*)&attackAimTarget->model->Mat->pos, (xVec3*)&model->Mat->pos);
                F32 yaw = xatan2(toClimax.x, toClimax.z);
                F32 targYaw = xatan2(toTarget.x, toTarget.z);
                yaw = targYaw - yaw;
                if (yaw < -M_PI)
                    yaw += 2.0f * M_PI;
                else if (yaw > M_PI)
                    yaw -= 2.0f * M_PI;
                if (yaw > 0.0f) {
                    frame->drot.angle = THROW_TURN_SPEED * dt;
                    if (frame->drot.angle > yaw)
                        frame->drot.angle = yaw;
                } else {
                    frame->drot.angle = -THROW_TURN_SPEED * dt;
                    if (frame->drot.angle < yaw)
                        frame->drot.angle = yaw;
                }
                frame->mode |= k_XENT_SET_DROT;
            }
        }

        if (animUserFlag & 0x100) {
            dir_dp = 1.0f;
        }
        static F32 noMove[6] = { 0.0f, 0.0f, 0.0f, 0.1f, 0.5f, 1.0f };
        F32* moveSpeed = moveSpeedNormal;
        switch (model->Anim->Single->State->UserFlags & 0xF) {
        case 8:
            moveSpeed = noMove;
            break;
        case 4:
        case 9:
            moveSpeed = moveSpeedJump;
            break;
        case 5:
            moveSpeed = moveSpeedSwim;
            break;
        case 7:
            moveSpeed = moveSpeedCrouchJump;
            break;
        case 6:
            moveSpeed = moveSpeedCrouch;
            break;
        case 1:
            moveSpeed = moveSpeedSneak;
            break;
        }

        if (mag > moveSpeed[3] && (!largeTurn || lastSpeed != k_ZPLAYER_SPEED_IDLE)) {
            F32 desiredWalkLerp;

            if (mag <= moveSpeed[4]) {
                extraIdleTimer = 0.0f;
                speed = k_ZPLAYER_SPEED_WALK;

                maxVelmag = moveSpeed[1];
                scalemag = mag * moveSpeed[1] / moveSpeed[4];
                desiredWalkLerp = 0.5f * (mag - moveSpeed[3]) / (moveSpeed[4] - moveSpeed[3]);
            } else {
                extraIdleTimer = 0.0f;
                speed = k_ZPLAYER_SPEED_RUN;
                maxVelmag = moveSpeed[2];

                if ((1.0f - moveSpeed[4]) && (moveSpeed[5] - moveSpeed[4])) {
                    scalemag = (mag - moveSpeed[4]) / (moveSpeed[5] - moveSpeed[4]);
                    if (scalemag > 1.0f)
                        scalemag = 1.0f;
                    scalemag = scalemag * (moveSpeed[2] - moveSpeed[1]) + moveSpeed[1];
                    desiredWalkLerp = 0.5f + 0.5f * (mag - moveSpeed[4]) / (1.0f - moveSpeed[4]);
                } else {
                    desiredWalkLerp = 0.5f * (mag - moveSpeed[4]) + 0.5f;
                    scalemag = 1.0f;
                }
            }

            F32 diffWalkLerp = 20.0f * dt * (desiredWalkLerp - walkLerp);
            if (diffWalkLerp < 0.0f) {
                diffWalkLerp = MIN(diffWalkLerp, -0.05f);
                walkLerp += diffWalkLerp;
                if (walkLerp < desiredWalkLerp)
                    walkLerp = desiredWalkLerp;
            } else {
                diffWalkLerp = MAX(diffWalkLerp, 0.05f);
                walkLerp += diffWalkLerp;
                if (walkLerp > desiredWalkLerp)
                    walkLerp = desiredWalkLerp;
            }
        }
    }

    if (!largeTurn)
        turnInPlaceTimer = 0.0f;

    if (speed >= k_ZPLAYER_SPEED_RUN)
        runTimer += dt;
    else if (!Get_stopping())
        runTimer = 0.0f;
    if (animUserFlag & 0x1000)
        runTimer = 0.0f;
    if (Get_stopping()) {
        speed = k_ZPLAYER_SPEED_IDLE;
        dir_dp = 1.0f;
    }

    frame->mode &= ~k_XENT_SET_DPOS;

    if (SwingUpdate(mag, angle, dt)) {
        Set_gravityDisabled();
        return;
    }
    Clear_gravityDisabled();

    if ((animUserFlag & 0xF) || (blendUserFlag & 0xF)) {
        U32 moveFlag = animUserFlag & 0xF;
        if (!moveFlag)
            moveFlag = blendUserFlag & 0xF;
        switch (moveFlag) {
        case 6:
            mag = 0.0f;
            break;
        case 1:
        case 2:
        case 5:
        case 8:
        case 10:
        case 11:
            if (dir_dp <= 0.0f) goto lean;
            mag = scalemag * dir_dp;
            break;
        case 3:
        case 12:
            if (mag) {
                if (xabs(diffAngle) >= DEG2RAD(30.0f)) {
                    if (diffAngle > 0.0f)
                        angle = DEG2RAD(30.0f) + frame->rot.angle;
                    else
                        angle = frame->rot.angle - DEG2RAD(30.0f);
                }
            } else {
                angle = frame->rot.angle;
            }

            if (!mag) goto lean;
            mag = scalemag;
            break;
        case 4:
        case 9:
            if (dir_dp <= 0.0f && !globals.player.bCheatMode) goto lean;
            mag = scalemag * dir_dp;
            break;
        }

        switch (animUserFlag & 0xF) {
        case 1:
        case 2:
            CalcAnimSpeed(mag, animWalk);
            break;
        case 3:
            CalcAnimSpeed(mag, animRun);
            break;
        case 6:
        case 7:
            break;
        case 5:
            CalcAnimSpeed(mag, animSwim);
            break;
        }

        if (surfSlickRatio && !globals.player.ControlOff) {
            if (mag) {
                F32 accelMag, peakLerp;
                F32 slickLerp = 1.3333334f * surfSlipTimer;
                slickLerp = (1.0f - slickLerp) * surfSlickRatio + 20.0f * slickLerp * surfSlickRatio;
                if (moveFlag == 2 || moveFlag == 11 || moveFlag == 1) {
                    accelMag = surfAccelWalk * slickLerp;
                    surfMaxSpeed = maxVelmag * surfPeakRatio;
                } else {
                    accelMag = surfAccelRun * slickLerp;
                    surfMaxSpeed = maxVelmag * surfPeakRatio;
                }
                F32 sinAngle = isin(angle);
                frame->vel.x += dt * (sinAngle * accelMag);
                F32 cosAngle = icos(angle);
                frame->vel.z += dt * (cosAngle * accelMag);

                peakLerp = 2.5f * surfSlipTimer;
                if (peakLerp >= 1.0f) surfMaxSpeed = mag;
                else surfMaxSpeed = (1.0f - peakLerp) * surfMaxSpeed + peakLerp * mag;
            }
        } else {
            mag *= dt;

            if (globals.player.bCheatMode) {
                mag *= 3.0f;
                if (globals.pad0->on & (k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2))
                    mag *= 4.0f;
            }

            F32 sinAngle = isin(angle);
            frame->setDpos().x = sinAngle * mag;
            F32 cosAngle = icos(angle);
            frame->setDpos().z = cosAngle * mag;

            frame->mode |= k_XENT_SET_DPOS;

            if (autoMoveMode == eAutoMoveMoving) {
                F32 tryDist2 = xsqr(frame->getDpos().x) + xsqr(frame->getDpos().z);
                xVec3 actualDisp;
                xVec3Sub(&actualDisp, &autoMovePointer->loc, (xVec3*)&model->Mat->pos);
                actualDisp.y = 0.0f;
                F32 actualDist2 = xVec3Length2(&actualDisp);
                if (actualDist2 < tryDist2) {
                    frame->setDpos().x = actualDisp.x;
                    frame->setDpos().z = actualDisp.z;
                    autoMoveSpeed = 0.0f;
                    autoMoveMode = eAutoMoveInterp;
                } else if (actualDist2 < xsqr(autoMoveDist)) {
                    autoMoveSpeed = 0.0f;
                    autoMoveMode = eAutoMoveInterp;
                }
            }
        }
    }

lean:
    LeanUpdate(diffAngle * absmag, dt);

    if (animUserFlag & 0x20) {
        if (model->Anim->Single->State->Data->NumAnims[1] == 2)
            model->Anim->Single->BilinearLerp[1] = walkLerp;
        if (animUserFlag & PLAYERANIM_IDLE)
            model->Anim->Single->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->BilinearLerp[0] = leanLerp;
    }

    if (blendUserFlag & 0x20) {
        if (model->Anim->Single->Blend->State->Data->NumAnims[1] == 2)
            model->Anim->Single->Blend->BilinearLerp[1] = walkLerp;
        if (blendUserFlag & PLAYERANIM_IDLE)
            model->Anim->Single->Blend->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->Blend->BilinearLerp[0] = leanLerp;
    }
}

S32 zCommonPlayer::SwingUpdate(F32, F32, F32)
{
    return 0;
}

F32 zCommonPlayer::LerpTableEval(F32 phase, const F32* lerpTable, S32 numLerp)
{
    S32 i = 0;
    while (i + 4 < numLerp && lerpTable[i + 2] < phase) {
        i += 2;
    }

    F32 ti = lerpTable[i];
    F32 vi = lerpTable[i + 1];

    ti = (phase - ti) / (lerpTable[i + 2] - ti);
    return vi + ti * (lerpTable[i + 3] - vi);
}

void zCommonPlayer::HandleArrive(xBase* sender)
{
    autoMoveSpeed = 0.0f;
    autoMoveMode = eAutoMoveOff;
    if (!currAction)
        zEntEvent(sender, this, eEventArrive);
}

xEnt* zCommonPlayer::get_floor_entity()
{
    return floor_entity;
}

bool zCommonPlayer::AutoDampenControls(F32* angle, F32* mag, F32)
{
    F32 radYaw = DEG2RAD(autoMovePointer->yaw);
    if (autoMoveMode == eAutoMoveInterp) {
        *mag = 0.0f;
        *angle = radYaw;
        return true;
    }

    xVec3 disp;
    xVec3Sub(&disp, &autoMovePointer->loc, (xVec3*)&model->Mat->pos);
    disp.y = 0.0f;
    F32 dist = xVec3Length(&disp);
    if (dist < EPSILON) {
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveInterp;
        *mag = 0.0f;
        *angle = radYaw;
        return true;
    }
    F32 maxParam = dist;
    if (maxParam > sAutoMoveMaxParam)
        maxParam = sAutoMoveMaxParam;
    xVec3 finalAim;
    finalAim.x = isin(radYaw);
    finalAim.y = 0.0f;
    finalAim.z = icos(radYaw);

    F32 dot = xVec3Dot(&finalAim, &disp);
    if (dot < EPSILON) {
        xVec3AddScaled(&disp, &finalAim, -dot);
        disp.y = 0.0f;
        F32 len = xVec3Length(&disp);
        if (len < EPSILON) {
            if (dot > -EPSILON) {
                autoMoveSpeed = 0.0f;
                autoMoveMode = eAutoMoveInterp;
                *mag = 0.0f;
                *angle = radYaw;
                return true;
            }
            disp.x = -finalAim.z;
            disp.z = finalAim.x;
        } else {
            xVec3SMulBy(&disp, 1.0f / len);
        }
        xVec3Copy(&finalAim, &disp);
    }

    xFuncPiece pathX, pathZ;
    pathX.next = NULL;
    pathZ.next = NULL;
    xFuncPiece_EndPointsAllInitial(&pathX, 0.0f, maxParam, autoMovePointer->loc.x,
                                   model->Mat->pos.x, -finalAim.x, 0.0f);
    xFuncPiece_EndPointsAllInitial(&pathZ, 0.0f, maxParam, autoMovePointer->loc.z,
                                   model->Mat->pos.z, -finalAim.z, 0.0f);

    xFuncPiece_Derivative(&pathX, &pathX);
    xFuncPiece_Derivative(&pathZ, &pathZ);

    F32 x = -xFuncPiece_Eval(&pathX, maxParam);
    F32 z = -xFuncPiece_Eval(&pathZ, maxParam);
    *angle = xatan2(x, z);

    if (autoMoveSpeed < 2.0f) {
        F32 interp = autoMoveSpeed - 1.0f;
        *mag = interp * (moveSpeedNormal[4] - moveSpeedNormal[3]) + moveSpeedNormal[3];
    } else {
        F32 interp = autoMoveSpeed - 2.0f;
        *mag = interp * (moveSpeedNormal[5] - moveSpeedNormal[4]) + moveSpeedNormal[4];
    }

    return true;
}

bool zCommonPlayer::DampenControls(F32* angle, F32* mag, F32 x, F32 y, F32)
{
    *angle = xatan2(x, y);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    if (globals.pad0->on & k_XPAD_R2) {
        x = y = 0.0f;
    } else {
#endif
    if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
        x = 0.0f;
    }
    if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
        y = 0.0f;
    }
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    }
#endif
    if (!x && !y) {
        *angle = 0.0f;
        *mag = 0.0f;
        return false;
    }

    if (xabs(x) > xabs(y))
        *mag = xabs(x);
    else
        *mag = xabs(y);

    *mag = (*mag - globals.player.g.AnalogMin) / (globals.player.g.AnalogMax - globals.player.g.AnalogMin);
    if (*mag < 0.0f) {
        *mag = 0.0f;
        *angle = 0.0f;
        return false;
    }
    if (*mag > 1.0f) {
        *mag = 1.0f;
    }
    return true;
}

void zCommonPlayer::InitMoveSupression(U32 num_segments)
{
    if (num_segments > 2) num_segments = 2;

    move_supress.num_segments = num_segments;
    for (U32 i = 0; i < num_segments; i++) {
        move_supress.pointsInitialized[i] = false;
    }

    move_supress.cur_time = 0.0f;
}
void zCommonPlayer::InitMoveSupression(U32 point_num, F32 time, F32 value)
{
    if (point_num > move_supress.num_segments) {
        return;
    }

    if (point_num != 0) {
        if (time < move_supress.points[point_num - 1].time) time = move_supress.points[point_num - 1].time;
    }

    if (value < 0.0f) value = 0.0f; else if (value > 1.0f) value = 1.0f;

    move_supress.points[point_num].time = time;
    move_supress.points[point_num].value = value;
    move_supress.pointsInitialized[point_num] = true;
}

void zCommonPlayer::Update_MoveSupression(F32 dt)
{
    if (move_supress.num_segments < 1)
        return;

    move_supress.cur_time += dt;

    U32 seg_first_point = 0;
    while (seg_first_point < move_supress.num_segments &&
           move_supress.cur_time >= move_supress.points[seg_first_point + 1].time) {
        seg_first_point++;
    }

    if (seg_first_point >= move_supress.num_segments) {
        move_supress.num_segments = 0;
        return;
    }

    F32 percent = (move_supress.cur_time - move_supress.points[seg_first_point].time) /
                  (move_supress.points[seg_first_point + 1].time - move_supress.points[seg_first_point].time);
    move_supress.cur_supression =
        move_supress.points[seg_first_point].value +
        percent * (move_supress.points[seg_first_point + 1].value - move_supress.points[seg_first_point].value);
}

F32 zCommonPlayer::ProcessMovementSupression(F32 unsupressed_magnitude)
{
    if (move_supress.num_segments < 1)
        return unsupressed_magnitude;

    if (!move_supress.verified_init) {
        for (U32 i = 0; i <= move_supress.num_segments; i++) {
            if (!move_supress.pointsInitialized[i]) {
                return unsupressed_magnitude;
            }
        }

        move_supress.verified_init = true;
    }

    return unsupressed_magnitude * move_supress.cur_supression;
}

void zCommonPlayer::LeanUpdate(F32 diffAngle, F32 dt)
{
    F32 desiredLean, diffLerp, diffAbs = xabs(diffAngle);

    if (diffAbs < LEAN_MIN_ANGLE)
        desiredLean = 0.0f;
    else if (diffAbs > LEAN_MAX_ANGLE)
        desiredLean = 1.0f;
    else
        desiredLean = (diffAbs - LEAN_MIN_ANGLE) * (1.0f / (LEAN_MAX_ANGLE - LEAN_MIN_ANGLE));

    if (diffAngle > 0.0f)
        desiredLean = -desiredLean;

    if ((model->Anim->Single->State->UserFlags & 0xF) == 2 || (model->Anim->Single->State->UserFlags & 0xF) == 11 ||
        (model->Anim->Single->State->UserFlags & 0xF) == 3 || (model->Anim->Single->State->UserFlags & 0xF) == 12) {
        desiredLean *= LEAN_MOVE_MAXDEFLECT;
    }

    desiredLean += 1.0f;

    diffLerp = dt * (LEAN_SMOOTH_CONSTANT * (desiredLean - leanLerp));
    if (diffLerp > 0.0f) {
        if (diffLerp < LEAN_SMOOTH_MINRATE * dt)
            diffLerp = LEAN_SMOOTH_MINRATE * dt;
        leanLerp += diffLerp;
        if (leanLerp > desiredLean)
            leanLerp = desiredLean;
    }
    else if (diffLerp < 0.0f) {
        if (diffLerp > -LEAN_SMOOTH_MINRATE * dt)
            diffLerp = -LEAN_SMOOTH_MINRATE * dt;
        leanLerp += diffLerp;
        if (leanLerp < desiredLean)
            leanLerp = desiredLean;
    }
}

bool zCommonPlayer::DoCriticalCollisionCheck() const
{
    return true;
}

void zCommonPlayer::StepFX::Init_StepFX()
{
    decals = new (eMemStaticType_0, 0) zDecalEmitterList;
    decals->Init();

    currentSurface = NULL;
    lastSurface = NULL;
}

void zCommonPlayer::StepFX::zDecalEmitterWithID::Set(const zFootstepsData& foot)
{
    textureID = foot.texture;
    ec.texture = (RwTexture*)xSTFindAsset(foot.texture);
    ec.life = foot.duration;
}

zCommonPlayer::StepFX::zDecalEmitterWithID* zCommonPlayer::StepFX::zDecalEmitterList::Get(const zFootstepsData& foot)
{
    if (xfeq0(foot.duration) || foot.texture == 0) {
        return NULL;
    }
    for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
        if (foot.texture == decal_emitters[i].textureID && foot.duration == decal_emitters[i].ec.life) {
            return &decal_emitters[i];
        }
    }

    decal_emitters[currentIndex].Set(foot);
    zDecalEmitterWithID* emitter = &decal_emitters[currentIndex];
    currentIndex = (currentIndex + 1) % NUM_FOOTSTEP_EMITTERS;
    return emitter;
}

void zCommonPlayer::StepFX::zDecalEmitterList::Init()
{
    currentIndex = 0;

    static const xDecal::curve_node footstep_curve[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };

    curve.reset(6, footstep_curve, ARRAY_LENGTH(footstep_curve));

    for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
        xDecal::emit_context& ec = decal_emitters[i].ec;
        memset(&ec, 0, sizeof(ec));
        ec.owner = IDTAG('F','O','O','T');
        ec.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
        ec.priority = 0;
        ec.life = 10.0f;
        ec.max_dist = 0.2f;
        ec.size.assign(0.3f, 0.3f);
        ec.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        ec.texture = NULL;
        ec.uv[0].assign(0.0f, 0.0f);
        ec.uv[1].assign(1.0f, 1.0f);
        ec.curve = &curve;
    }
}

void zCommonPlayer::StepFX::Update_StepFXLeaveCurrentSurface()
{
    if (!currentSurface)
        return;

    if (lastSurface)
        return;

    if (currentSurface->off_surface_time > 0.0f) {
        lastSurface = currentSurface;
        lastSurfaceTime = currentSurface->off_surface_time;
        currentSurface = NULL;
        return;
    }

    lastSurface = NULL;
    currentSurface = NULL;
}

zSurfAssetIN* zCommonPlayer::StepFX::Update_StepFXGetNewSurface(zCommonPlayer* player)
{
    if (player->Get_floor_collision() == false)
        return NULL;

    xSurface* floor = player->GetFloorSurface();
    if (!floor) {
        return NULL;
    }

    if (floor->state)
        return NULL;

    zSurfaceProps* prop = (zSurfaceProps*)floor->moprops;
    if (!prop || !prop->asset)
        return NULL;

    return prop->asset;
}

void zCommonPlayer::StepFX::Update_StepFXUpdateLastSurface(F32 dt)
{
    if (!lastSurface)
        return;

    lastSurfaceTime -= dt;

    if (lastSurfaceTime < 0.0f)
        lastSurface = NULL;
}

void zCommonPlayer::StepFX::Update_StepFXSurfaces(F32 dt, zCommonPlayer* player)
{
    zSurfAssetIN* newSurface = Update_StepFXGetNewSurface(player);

    if (!newSurface) {
        Update_StepFXLeaveCurrentSurface();
        Update_StepFXUpdateLastSurface(dt);
        return;
    }

    if (newSurface == currentSurface) {
        Update_StepFXUpdateLastSurface(dt);
        return;
    }

    if (newSurface == lastSurface) {
        currentSurface = newSurface;
        lastSurface = NULL;
        return;
    }

    Update_StepFXLeaveCurrentSurface();
    currentSurface = newSurface;
}

void zCommonPlayer::StepFX::Update_StepFX(F32 dt, U32 leftAnkleIndex, U32 leftToeIndex, U32 rightAnkleIndex, U32 rightToeIndex, zCommonPlayer* player)
{
    xVec3 rightAnklePos, leftAnklePos, rightToePos, leftToePos;
    bool emit_left, emit_right;
    xSndGroupHandle walk_sound_id;
    zDecalEmitterWithID* decal_emitter;
    xPlane floor_plane;

    Update_StepFXSurfaces(dt, player);

    RwV3dTransformPoints((RwV3d*)&rightAnklePos, &player->model->Mat[rightAnkleIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&leftAnklePos, &player->model->Mat[leftAnkleIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&rightToePos, &player->model->Mat[rightToeIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&leftToePos, &player->model->Mat[leftToeIndex].pos, 1, player->model->Mat);

    emit_left = Update_StepFXDetect(dt, footsteps[0], leftAnklePos, leftToePos, player);
    emit_right = Update_StepFXDetect(dt, footsteps[1], rightAnklePos, rightToePos, player);

    if (player->Get_floor_collision() == false)
        return;

    if (emit_left == false && emit_right == false)
        return;

    player->HandleFootstepCustom(currentSurface);
    stats::add("Steps", 1.0f);

    if (player->model->Anim->Single->State->UserFlags & 0x40000)
        return;

    if (lastSurface) {
        walk_sound_id = xSndMgrGetSoundGroup(lastSurface->off_surface.sound);
        decal_emitter = decals->Get(lastSurface->off_surface);
    }
    else if (currentSurface) {
        walk_sound_id = xSndMgrGetSoundGroup(currentSurface->on_surface.sound);
        decal_emitter = decals->Get(currentSurface->on_surface);
    } else {
        return;
    }

    if (walk_sound_id == -1 && !decal_emitter)
        return;

    floor_plane.Init(player->GetFloorNormal(), *player->GetFloorPosition());

    if (emit_left == true)
        Update_StepFXEmit(dt, leftAnklePos, leftToePos, floor_plane, walk_sound_id, NULL, decal_emitter, player);

    if (emit_right == true)
        Update_StepFXEmit(dt, rightAnklePos, rightToePos, floor_plane, walk_sound_id, NULL, decal_emitter, player);
}

bool zCommonPlayer::StepFX::Update_StepFXDetect(F32, zFootstepDetect& footstep, const xVec3& anklePos, const xVec3& toePos, zCommonPlayer* player)
{
    F32 toeDist = toePos.y - player->GetFloorPosition()->y;

    if (toeDist > 0.08f) {
        footstep.was_lifted = true;
        return false;
    }

    if (!footstep.was_lifted)
        return false;

    xVec3 toOldPos;
    xVec3Sub(toOldPos, anklePos, footstep.last_emit_position);

    F32 distToOldPosSqu = toOldPos.length2();

    if (distToOldPosSqu < 1.0f)
        return false;

    footstep.was_lifted = false;
    footstep.last_emit_position = anklePos;

    return true;
}

void zCommonPlayer::StepFX::Update_StepFXEmit(F32, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& floor_plane, xSndGroupHandle walk_sound_id, zParEmitter*, zDecalEmitterWithID* decal, zCommonPlayer* player)
{
    xVec3 anklePos, toePos;
    floor_plane.Project(anklePos, unprojAnklePos);
    floor_plane.Project(toePos, unprojToePos);

    xSndMgrPlay(walk_sound_id, 0, NULL);

    if (decal) {
        xMat4x3 mat;
        mat.at = player->GetFloorNormal();
        mat.at.negate();
        mat.up = toePos - anklePos;
        mat.right = mat.up.cross(mat.at);
        mat.up.normalize();
        mat.right.normalize();
        xVec3Add(mat.pos, anklePos, toePos);
        xVec3ScaleC(mat.pos, 0.5f);
        mat.pos -= mat.at * 0.1f;
        xDecal::emit(decal->ec, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    }
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
F32 zCommonPlayer::get_invincibility_time()
{
    return globals.player.g.DamageInvincibility;
}
#endif

void zCommonPlayer::Update_Control()
{
    if (globals.player.ControlOnEvent) {
        zPlayerControlOn(CONTROL_OWNER_EVENT);
        globals.player.ControlOnEvent = 0;
    }
}

void zCommonPlayer::AddStates(xAnimTable* table)
{
    zPlayer::AddStates(table);

    xAnimTableNewStateMany(table, "Idle01", 2, AnimState_EndTranToSelf, PLAYERANIM_IDLE | 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anIdleBeforeHandler12);
    xAnimTableNewState(table, "Idle03", AnimState_EndTransition, PLAYERANIM_IDLE | 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anIdleBeforeHandler3);
    xAnimTableNewState(table, "Idle04", AnimState_EndTransition, PLAYERANIM_IDLE | 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anIdleBeforeHandler4);
    xAnimTableNewStateMany(table, "Idle05", 2, AnimState_EndTransition, 0x400A, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewStateMany(table, "Walk01", 2, AnimState_EndLoop, 0x4022, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Move01", AnimState_EndLoop, 0x4002, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewStateMany(table, "Run01", 2, AnimState_EndLoop, 0x8023, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Cheat01", AnimState_EndLoop, 0x3, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Menu01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Turret01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Land01", AnimState_EndTransition, 0x400B, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLandBeforeEnter);
    xAnimTableNewState(table, "Land02", AnimState_EndTransition, 0x800C, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLandBeforeEnter);
    xAnimTableNewState(table, "LandHigh01", AnimState_EndTransition, 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LandHigh02", AnimState_EndTransition, 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "LedgeGrab01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeGrabMatrixManipulator);
    xAnimTableNewStateMany(table, "LedgeIdle01", 2, AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeLeft01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeRight01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeThrowReach01", AnimState_EndTransition, 0x2400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeThrowAbort01", AnimState_EndTransition, 0x2400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeThrowToss01", AnimState_EndTransition, 0x2400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeDown01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeDownMatrixManipulator);
    xAnimTableNewState(table, "LedgeUp01", AnimState_EndTransition, 0x440, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeUpMatrixManipulator);
    xAnimTableNewState(table, "LedgeJumpUp01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeJumpMatrixManipulator);
    xAnimTableNewState(table, "LedgeJumpUpCycle01", AnimState_EndLoop, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeJumpUpGrab01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeJumpAway01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeJumpMatrixManipulator);
    xAnimTableNewState(table, "LedgeDeath01", AnimState_EndTransition, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeDownMatrixManipulator);
    xAnimTableNewState(table, "LedgeHit01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
#endif
    triggeredAnims[0] = xAnimTableNewState(table, "Triggered01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    triggeredAnims[1] = xAnimTableNewState(table, "Triggered02", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    triggeredAnims[2] = xAnimTableNewState(table, "Triggered03", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    triggeredAnims[3] = xAnimTableNewState(table, "Triggered04", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zCommonPlayer::AddTransitions(xAnimTable* table)
{
    zPlayer::AddTransitions(table);

    xAnimTableNewTransition(table, "Idle01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle02", "Idle02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle01", "Idle03", anInactiveCheck, anInactiveCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle04", anInactiveCheck, anInactiveCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle01", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle03 Idle05", "Idle01", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle04 Idle06", "Idle02", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Move# Run#", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Move# Run#", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Run#", "Idle05", anIdleNormalStopCheck, anIdleStopCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Run#", "Idle06", anIdleEnemyStopCheck, anIdleStopCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move01 Run# Land# LandHigh02", "Walk01", anWalkNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move01 Run# Land# LandHigh02", "Walk02", anWalkEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move01 Run# Land# LandHigh02", "Move01", anSlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move01 Land<#;02> LandHigh02", "Run01", anRunNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move01 Land<#;02> LandHigh02", "Run02", anRunEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move01 Land# LandHigh02", "Move01", anSlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Land#", "Idle01", anIdleNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land01", "Idle02", anIdleEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land02", "Idle02", anIdleEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land02", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land02", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Ledge*Grab*", "LedgeIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle01", "LedgeIdle02", anInactiveCheck, anInactiveCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle#", "LedgeUp01", anLedgeUpCheck, anLedgeGrabUpCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeGrab01 LedgeLeft01 LedgeRight01 LedgeJumpUpGrab01", "LedgeUp01", anLedgeUpCheck, anLedgeGrabUpCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.08f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle#", "LedgeDown01", anLedgeDownCheck, anLedgeDownCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeLeft01 LedgeRight01", "LedgeDown01", anLedgeDownCheck, anLedgeDownCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle#", "LedgeLeft01", anLedgeLeftCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeLeft01", "LedgeIdle01", anLedgeLeftDoneCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle#", "LedgeRight01", anLedgeRightCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeRight01", "LedgeIdle01", anLedgeRightDoneCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge*", "LedgeJumpUp01", anLedgeJumpUpCheck, anLedgeJumpUpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Ledge*", "LedgeJumpAway01", anLedgeJumpAwayCheck, anLedgeJumpAwayCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeJumpUp01", "LedgeJumpUpCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeJumpUp01", "LedgeJumpUpGrab01", anLedgeGrabCheck, anLedgeGrabCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeJumpUpCycle01", "LedgeJumpUpGrab01", anLedgeGrabCheck, anLedgeGrabCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle# LedgeLeft01 LedgeRight01 LedgeGrab01", "LedgeThrowReach01", anLedgeThrowCheck, anLedgeThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowReach01", "LedgeThrowAbort01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowReach01", "LedgeThrowToss01", anLedgeThrowGrabCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowAbort01", "LedgeIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowToss01", "LedgeIdle01", NULL, anLedgeThrowDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge<*;(Up#|Grab#)>", "LedgeHit01", anHitAnyCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeHit01", "LedgeIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge<*;(Up#|Grab#)>", "LedgeDeath01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered01", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered02", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered03", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered04", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Triggered#", "Idle01", NULL, anTriggeredAnimDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "<*;Turret01>", "Turret01", anTurretStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.0f);
    xAnimTableNewTransition(table, "Turret01", "Idle01", anTurretEndCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.0f);
}

void zCommonPlayer::SetJump(jump* new_jump)
{
    zPlayer::SetJump(new_jump);
    if (new_jump) {
        stepfx.footsteps[0].last_emit_position = xVec3::m_Null;
        stepfx.footsteps[1].last_emit_position = xVec3::m_Null;
    }
}
U32 zCommonPlayer::LandCB(xAnimTransition*, xAnimSingle*)
{
    dust_time = dust_emit_time;
    return 0;
}

U32 zCommonPlayer::HitFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_FrontGround && !IsDead();
}

U32 zCommonPlayer::HitBackCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_BackGround && !IsDead();
}

U32 zCommonPlayer::LaunchFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_FrontAir;
}

U32 zCommonPlayer::LaunchBackCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_BackAir;
}

U32 zCommonPlayer::HitEitherFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_FrontAir || currentHitType == eHitType_FrontGround;
}

U32 zCommonPlayer::HitEitherBackCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_BackAir || currentHitType == eHitType_BackGround;
}

U32 zCommonPlayer::HitAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType != eHitType_None && !IsDead();
}

U32 zCommonPlayer::JumpFallCheck(xAnimTransition*, xAnimSingle*)
{
    return GetJump() == NULL || GetJump()->State() == FALL_START || GetJump()->State() == FALL;
}

U32 zCommonPlayer::HitRunCheck(xAnimTransition*, xAnimSingle*)
{
    return speed && (currentHitType == eHitType_FrontGround || currentHitType == eHitType_BackGround) && !IsDead();
}

U32 zCommonPlayer::HitDoneCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_None;
}

U32 zCommonPlayer::HitLandCB(xAnimTransition*, xAnimSingle*)
{
    xVec3Init(&frame->vel, 0.0f, 0.0f, 0.0f);
    return 0;
}

U32 zCommonPlayer::HitCB(xAnimTransition*, xAnimSingle*)
{
    currentHitType = eHitType_None;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    hitTimer = globals.player.g.DamageInvincibility;
#else
    hitTimer = get_invincibility_time();
#endif
    return 0;
}

U32 zCommonPlayer::DeathCheck(xAnimTransition*, xAnimSingle*)
{
    return IsDead();
}

#if !IN_JUL19
U32 zCommonPlayer::InfiniteFallDeathCheck(xAnimTransition*, xAnimSingle*)
{
    zCombat* combat = GetCombat();
    if (combat == NULL) {
        return false;
    }

    return IsDead() == true && combat->lastHitSource == zHS_INFINITE_FALL;
}
#endif

U32 zCommonPlayer::DeathCB(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19 || IN_AUG05
    pOneLinerSys->Inform(eOL_DIED, true, 0.0f);
#endif
    stats::add("Deaths", 1.0f);

#if !IN_JUL19 && !IN_AUG05
    zCombat* combat = GetCombat();
    if (combat && combat->lastHitSource == zHS_INFINITE_FALL) {
        pOneLinerSys->Inform(eOL_DIED_FALLING, true, 0.0f);
    } else {
        pOneLinerSys->Inform(eOL_DIED, true, 0.0f);
    }
#endif

    return 0;
}

U32 zCommonPlayer::ControlOffCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return globals.player.ControlOff != 0;
#else
    return globals.player.ControlOff || Get_cutsceneReady();
#endif
}

U32 zCommonPlayer::TriggeredAnimCheck(xAnimTransition* tran, xAnimSingle*)
{
    return triggeredAnimIndex < numTriggeredAnims && tran->Dest == triggeredAnims[triggeredAnimIndex];
}

U32 zCommonPlayer::TriggeredAnimDoneCB(xAnimTransition*, xAnimSingle*)
{
    F32 parms[4] = { triggeredAnimIndex };
    zEntEvent(triggeredAnimSender, this, eEventTriggeredAnimDone, parms);
    triggeredAnimIndex = numTriggeredAnims;
    return 0;
}

U32 zCommonPlayer::TurretStartCheck(xAnimTransition*, xAnimSingle*)
{
    return Get_turretTime();
}

U32 zCommonPlayer::TurretEndCheck(xAnimTransition*, xAnimSingle*)
{
    return !Get_turretTime();
}

#if IN_JUL19
void zCommonPlayer::LedgeMatrixManipulator(xAnimPlay*, xQuat*, xVec3* tran, S32)
{
    tran->z += ledge.characterForward;
}

void zCommonPlayer::LedgeJumpMatrixManipulator(xAnimPlay* play, xQuat*, xVec3* tran, S32)
{
    xVec3 pos = *(xVec3*)&model->Mat->pos;
    F32 percent = xAnimGetCurrentTimePercent(play);
    xVec3 delta = ledge.animPos - pos;
    xMat3x3LMulVec(&delta, (xMat3x3*)model->Mat, &delta);
    if (percent > 0.8f) {
        F32 t = (percent - 0.8f) / (1.0f - 0.8f);
        F32 dist = MIN(20.0f * last_dt, delta.length());
        xVec3 dir = -delta;
        dir.safe_normalize(g_O3);
        dir *= dist;
        delta += dir;
        ledge.animPos += dir;
        tran->z += (1.0f - t) * ledge.characterForward;
    } else {
        tran->z += ledge.characterForward;
    }
    *tran += delta;
}

void zCommonPlayer::LedgeGrabMatrixManipulator(xAnimPlay* play, xQuat*, xVec3* tran, S32)
{
    xVec3 pos = *(xVec3*)&model->Mat->pos;
    F32 percent = xAnimGetCurrentTimePercent(play);
    xVec3 delta = frame->mat.pos - pos;
    xMat3x3LMulVec(&delta, (xMat3x3*)model->Mat, &delta);
    if (percent < 0.15f) {
        F32 t = percent / 0.15f;
        F32 y = MIN(MAX(-2.99f, delta.y), 20.0f * last_dt + delta.y);
        delta.y = y;
        ledge.animPos.y = y + pos.y;
        tran->z += t * ledge.characterForward;
    } else {
        tran->z += ledge.characterForward;
    }
    *tran += delta;
}

void zCommonPlayer::LedgeDownMatrixManipulator(xAnimPlay* play, xQuat*, xVec3* tran, S32)
{
    xVec3 pos = *(xVec3*)&model->Mat->pos;
    F32 percent = xAnimGetCurrentTimePercent(play);
    xVec3 delta = ledge.animPos - pos;
    xMat3x3LMulVec(&delta, (xMat3x3*)model->Mat, &delta);
    if (percent > 0.5f) {
        F32 t = (percent - 0.5f) / 0.5f;
        F32 y = MIN(MAX(-2.99f, delta.y), 20.0f * last_dt + delta.y);
        delta.y = y;
        ledge.animPos.y = y + pos.y;
        tran->z += (1.0f - t) * ledge.characterForward;
    } else {
        tran->z += ledge.characterForward;
    }
    *tran += delta;
}

void zCommonPlayer::LedgeUpMatrixManipulator(xAnimPlay*, xQuat*, xVec3* tran, S32)
{
    tran->z += ledge.flipUpForward;
}

U32 zCommonPlayer::LedgeUpCheck(xAnimTransition*, xAnimSingle*)
{
    if (!ledge.landingValid) {
        return 0;
    }
    if (globals.pad0->analog1.y >= -64) {
        return 0;
    }
    return (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A)) ? 1 : 0;
}

U32 zCommonPlayer::LedgeJumpAwayCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zCommonPlayer::LedgeDownCheck(xAnimTransition*, xAnimSingle*)
{
    return globals.pad0->analog1.y > 64 && !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A);
}

U32 zCommonPlayer::LedgeGrabCheck(xAnimTransition*, xAnimSingle*)
{
    return (&ledge_up_jump != GetJump() || ledge_up_jump.ShouldCheckLedge()) && ledge.foundValidLedge == true;
}

U32 zCommonPlayer::LedgeThrowCheck(xAnimTransition*, xAnimSingle*)
{
    return !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_C);
}

U32 zCommonPlayer::LedgeThrowGrabCheck(xAnimTransition*, xAnimSingle*)
{
    if (!ledge_grab_entity) {
        return 0;
    }
    npc_to_grab = ledge_grab_entity;
    return 1;
}

void zCommonPlayer::LedgeThrowHandPos(xVec3& pos)
{
    xMat4x3Toworld(&pos, (xMat4x3*)model->Mat, (xVec3*)&model->Mat[left_hand_bone_index + 1].pos);
}

U32 zCommonPlayer::LedgeDownCB(xAnimTransition*, xAnimSingle*)
{
    ledgeTimer = 0.4f;
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    ledge.animPos = frame->mat.pos;
    pOneLinerSys->Inform(eOL_LEDGE_JUMP_DOWN, (void*)NULL, -1.0f);
    return 0;
}

U32 zCommonPlayer::LedgeJumpUpCB(xAnimTransition*, xAnimSingle*)
{
    SetJump(&ledge_up_jump);
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    ledge.animPos = frame->mat.pos;
    pOneLinerSys->Inform(eOL_LEDGE_JUMP_UP, (void*)NULL, -1.0f);
    return 0;
}

U32 zCommonPlayer::LedgeJumpAwayCB(xAnimTransition*, xAnimSingle*)
{
    SetJump(&ledge_away_jump);
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    frame->vel = -frame->mat.at * ledgeAwayJumpHorizontalSpeed;
    frame->mode = k_XENT_SET_VEL;
    ledge.animPos = frame->mat.pos;
    return 0;
}

U32 zCommonPlayer::LedgeJumpAwayDoneCB(xAnimTransition*, xAnimSingle*)
{
    frame->mat.at = -frame->mat.at;
    frame->mat.right = -frame->mat.right;
    frame->mode |= 0x40;
    return 0;
}

U32 zCommonPlayer::LedgeGrabCB(xAnimTransition*, xAnimSingle*)
{
    ledge.animPos = frame->mat.pos;
    SetJump(NULL);
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    if (!has_grabbed_ledge) {
        zEntEvent(this, eEventFirstLedgeGrab);
    }
    pOneLinerSys->Inform(eOL_LEDGE_GRAB, (void*)NULL, -1.0f);
    return 0;
}

U32 zCommonPlayer::LedgeThrowCB(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zCommonPlayer::LedgeThrowDoneCB(xAnimTransition*, xAnimSingle*)
{
    npc_to_grab = NULL;
    return 0;
}

U32 zCommonPlayer::LedgeGrabUpCB(xAnimTransition*, xAnimSingle*)
{
    ledge.delay = EPSILON;
    pOneLinerSys->Inform(eOL_LEDGE_FLIP, (void*)NULL, -1.0f);
    ledge.startYaw = frame->rot.angle;
    if (ledge.startYaw > ledge.endYaw + M_PI) {
        ledge.startYaw -= 2.0f * M_PI;
    } else if (ledge.startYaw < ledge.endYaw - M_PI) {
        ledge.startYaw += 2.0f * M_PI;
    }
    ledgeTimer = 1.0f;
    xVec3Copy(&ledge.flipUpStart, xEntGetPos(this));
    return 0;
}

U32 zCommonPlayer::LedgeFinishCB(xAnimTransition*, xAnimSingle*)
{
    extraIdleTimer = 0.0f;
    return 0;
}

U32 zCommonPlayer::LedgeLeftCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir == 1 && ledge.allowedToMove;
}

U32 zCommonPlayer::LedgeLeftDoneCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir != 1 || !ledge.allowedToMove;
}

U32 zCommonPlayer::LedgeRightCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir == 2 && ledge.allowedToMove;
}

U32 zCommonPlayer::LedgeRightDoneCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir != 2 || !ledge.allowedToMove;
}
#endif

void zCommonPlayer::IdleBeforeHandler12(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        U32 ID = IsBadlyHurt() ? HASH_HURT : HASH_NORMAL;
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == ID) {
                state->Data = state->MultiFile->Files[i].File;
                return;
            }
        }
    }
}

void zCommonPlayer::IdleBeforeHandler3(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle03Extras, globals.sceneCur->parameters->idle03ExtraCount);
}

void zCommonPlayer::IdleBeforeHandler4(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle04Extras, globals.sceneCur->parameters->idle04ExtraCount);
}

void zCommonPlayer::IdleBeforeHandler(xAnimPlay*, xAnimState* state, xAnimFile** extras, U32 extraCount)
{
    xAnimFile* idles[32];
    U32 idleCount = 0;

    for (U32 i = 0; i < extraCount; i++)
        idles[idleCount++] = extras[i];

    if (idleCount == 0 && state->MultiFile) {
        for (U32 i = 0; i < state->MultiFile->Count; i++)
            idles[idleCount++] = state->MultiFile->Files[i].File;
    }

    if (idleCount)
        state->Data = idles[xrand_RandomInt32() % idleCount];
}

U32 zCommonPlayer::IdleAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return GetJump() == NULL && speed == k_ZPLAYER_SPEED_IDLE;
}

U32 zCommonPlayer::IdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return IdleAnyCheck(tran, anim) && !Get_nearEnemy() &&
           (!Get_stopping() || runTimer <= minimumRunTime || minimumRunTime < 0.0f);
}

U32 zCommonPlayer::IdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return IdleAnyCheck(tran, anim) && Get_nearEnemy() &&
           (!Get_stopping() || runTimer <= minimumRunTime || minimumRunTime < 0.0f);
}

U32 zCommonPlayer::IdleNormalStopCheck(xAnimTransition*, xAnimSingle*)
{
    return Get_stopping() && !Get_nearEnemy() && minimumRunTime >= 0.0f && runTimer > minimumRunTime;
}

U32 zCommonPlayer::IdleEnemyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return Get_stopping() && Get_nearEnemy() && minimumRunTime >= 0.0f && runTimer > minimumRunTime;
}

U32 zCommonPlayer::IdleCB(xAnimTransition*, xAnimSingle*)
{
    extraIdleTimer = 0.0f;
    return 0;
}

U32 zCommonPlayer::IdleStopCB(xAnimTransition* tran, xAnimSingle* anim)
{
    dust_time = dust_emit_time;
    return IdleCB(tran, anim);
}

U32 zCommonPlayer::InactiveCheck(xAnimTransition*, xAnimSingle*)
{
    return !IsBadlyHurt() && extraIdleTimer >= xglobals->sceneCur->parameters->extraIdleDelay;
}

U32 zCommonPlayer::InactiveCB(xAnimTransition*, xAnimSingle*)
{
    extraIdleTimer = 0.0f;
    return 0;
}

U32 zCommonPlayer::MoveAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return GetJump() == NULL && speed > k_ZPLAYER_SPEED_IDLE;
}

U32 zCommonPlayer::WalkAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return GetJump() == NULL && speed == k_ZPLAYER_SPEED_WALK;
}

U32 zCommonPlayer::WalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return WalkAnyCheck(tran, anim) && !Get_nearEnemy();
#else
    return WalkAnyCheck(tran, anim);
#endif
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
U32 zCommonPlayer::WalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return WalkAnyCheck(tran, anim) && Get_nearEnemy();
}
#else
U32 zCommonPlayer::WalkEnemyCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}
#endif

U32 zCommonPlayer::RunAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return GetJump() == NULL && speed == k_ZPLAYER_SPEED_RUN;
}

U32 zCommonPlayer::RunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return RunAnyCheck(tran, anim) && !Get_nearEnemy() && surfSlickRatio == 0.0f;
#else
    return RunAnyCheck(tran, anim) && surfSlickRatio == 0.0f;
#endif
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
U32 zCommonPlayer::RunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return RunAnyCheck(tran, anim) && Get_nearEnemy() && surfSlickRatio == 0.0f;
}
#else
U32 zCommonPlayer::RunEnemyCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}
#endif

U32 zCommonPlayer::SlipCheck(xAnimTransition*, xAnimSingle*)
{
    return GetJump() == NULL && speed > k_ZPLAYER_SPEED_IDLE && surfSlickRatio != 0.0f;
}

U32 zCommonPlayer::AnyMoveCheck(xAnimTransition*, xAnimSingle*)
{
    return speed != k_ZPLAYER_SPEED_IDLE;
}

U32 zCommonPlayer::AnyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return speed == k_ZPLAYER_SPEED_IDLE;
}

U32 zCommonPlayer::JumpCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return GetJump() == NULL && normal_jump.Check();
#else
    return GetJump() == NULL && normal_jump.Check() &&
           (Get_floor_collision() || (fallingTime < 0.2f && !Get_floor_is_npc())) &&
           (!GetFloorEntity() || GetFloorEntity()->baseType != eBaseTypeNPC);
#endif
}

#if IN_JUL19
U32 zCommonPlayer::LedgeJumpUpCheck(xAnimTransition*, xAnimSingle*)
{
    if (GetJump() || !ledge_up_jump.Check()) {
        return 0;
    }
    return !(ledge.delay > 0.0f) ? 1 : 0;
}
#endif

U32 zCommonPlayer::JumpCB(xAnimTransition*, xAnimSingle*)
{
    if (globals.player.bCheatMode) {
        return 0;
    }
    SetJump(&normal_jump);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    stats::add("Calories", 2.5f);
#endif
    return 0;
}

U32 zCommonPlayer::LandWalkCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && GetSpeed() < k_ZPLAYER_SPEED_RUN;
}

U32 zCommonPlayer::LandRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && GetSpeed() >= k_ZPLAYER_SPEED_RUN;
}

U32 zCommonPlayer::LandDeadCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && IsDead();
}

U32 zCommonPlayer::LandCheck(xAnimTransition*, xAnimSingle*)
{
    if (GetJump() != NULL && GetJump()->State() == UP)
        return 0;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return Get_floor_collision();
#else
    return Get_floor_collision() && !Get_floor_is_npc();
#endif
}

void zCommonPlayer::LandBeforeEnter(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        if (!landHint) {
            landHint = IDTAG('D','F','L','T');
        }

        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == landHint)
                state->Data = state->MultiFile->Files[i].File;
        }
    }

    landHint = 0;
}

U32 zCommonPlayer::FallCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return !Get_floor_collision() && fallingTime > 0.2f;
#else
    return (!Get_floor_collision() || Get_floor_is_npc()) && fallingTime > 0.2f;
#endif
}

U32 zCommonPlayer::JumpSpringCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zCommonPlayer::AttackTableCheck(xAnimTransition* tran, xAnimSingle*)
{
    if ((U16)(tran->UserFlags >> 16) != comboSectionStart) {
        return 0;
    }

    zAttackTableEntry* entry = &comboEntries[tran->UserFlags & 0xFFFF];
    return incrediPower >= entry->power;
}

U32 zCommonPlayer::AttackTableCB(xAnimTransition* tran, xAnimSingle*)
{
    RunAttackFinish(&comboEntries[tran->UserFlags & 0xFFFF]);
    return 0;
}
