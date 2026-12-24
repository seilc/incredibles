#include "xCommon.h"
#include "zPlayer.h"

#include "xOneLinerManager.h"
#include "xSurface.h"
#include "zPlayerBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zCheat.h"
#include "zMain.h"
#include "zFXFireTrail.h"
#include "zScene.h"
#include "zHashes.h"
#include "zDashPlayer.h"
#include "zHud.h"
#include "zHudIncredimeter.h"
#include "zHudBossMeter.h"
#include "zHudFamilyMeter.h"
#include "xJaw.h"
#include "zEntTrigger.h"
#include "zTransient.h"
#include "zCam.h"
#include "iDraw.h"
#include "xScrFx.h"
#include "zGameState.h"
#include "zPlatform.h"
#include "xPlatformAsset.h"
#include "zSurface.h"
#include "zIncrediSlam.h"
#include "zTalkBox.h"
#include "zReactiveAnimation.h"
#include "xModelAsset.h"
#include "xCollideSweptSphere.h"
#include "xMemory.h"
#include "zGrid.h"
#if IN_JUL19
#include "zSlideTrack.h"
#else
#include "xSpacePartitionTree.h"
#endif

#define MAX_COLLISION_DEPTH 8 // GUESSED NAME

TalkData zPlayer::playerTalkData;

xTWEAKABLE F32 PREDICT_SMOOTH = 0.1f;

namespace
{
    xTWEAKABLE F32 LEDGE_UP_BIAS = 0.5f;
    xTWEAKABLE F32 LEDGE_DOWN_BIAS = 1.5f;
    xTWEAKABLE F32 LEDGE_FORWARD_BIAS = 0.5f;

    namespace tweak
    {
        namespace blur
        {
            xTWEAKABLE F32 radius = 1.0f;
            xTWEAKABLE S32 max_card_renders = 20;
            xTWEAKABLE F32 color_red = 1.5f;
            xTWEAKABLE F32 color_green = 1.5f;
            xTWEAKABLE F32 color_blue = 1.5f;
            xTWEAKABLE F32 color_alpha = 1.0f;
            xTWEAKABLE F32 card_dist = 0.05f;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            xTWEAKABLE F32 zbias = 500.0f;
#else
            xTWEAKABLE F32 zbias = 50.0f;
#endif
        } // namespace blur
    } // namespace tweak

    void bound_update_wrapper(xEnt* ent, xVec3* pos)
    {
        ((zPlayer*)ent)->BoundUpdate(pos);
    }

    bool drawLorez;

    F32 normalize(xVec3& v)
    {
        F32 len2 = v.length2();

        if (len2 < 1e-6f)
            return 0.0f;

        F32 length = xsqrt(len2);
        xVec3ScaleC(v, 1.0f / length);
        return length;
    }

#if !IN_JUL19
    void ScaleHeadAnimMatrices(xAnimPlay*, xQuat*, xVec3* tran, S32)
    {
        const S32* bones = ZPLAYER->GetHeadBones();
        if (gCheats.scaleHead && bones) {
            F32 scale = zCheatGetHeadScale();
            for (S32 i = 1; bones[i] != -1; i++) {
                xVec3ScaleC(tran[bones[i]], scale);
            }
        }
    }
#endif
} // namespace

struct xEntPlayerAsset
{
    U32 lightKitID;
};

fire_trail::config chronos_effect_config;

void zPlayer::Init(xEntAsset* asset)
{
#if IN_JUL19
    wasRendered = false;
    wasUpdated = false;
#else
    Set_wasRendered(false);
    Set_wasUpdated(false);
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    Clear_cutsceneReady();
#endif

    zEntInit(this, asset, 'PLYR');

    chkby |= k_XENT_COLLTYPE_DYN;

#if IN_JUL19
    reflect = false;
    refract = false;

    chronosTimer = 0.0f;
#else
    Set_refract(false);
    Set_reflect(false);

    idleAnimationTimer = 0.0f;
    DASH_LEVEL = 0;
#endif

    fire_trail::setup();
    chronos_effect_config = fire_trail::default_config;

    parameters = zEntGetModelParams(asset->modelInfoID, &parametersSize);

    zPlayerFlags = 0;

    ParseIni();

    entShadow = &entShadow_embedded;
    simpShadow = &simpShadow_embedded;

    xShadowSimple_CacheInit(simpShadow, this);
    xVec3Copy(&entShadow->pos, &asset->pos);
    xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);
    entShadow->shadowModel = NULL;

    xEntPlayerAsset* plyrAsset = (xEntPlayerAsset*)((xLinkAsset*)(asset + 1) + linkCount);
    if (plyrAsset->lightKitID) {
        xLightKit* pLightKit = (xLightKit*)xSTFindAsset(plyrAsset->lightKitID);
        if (pLightKit && pLightKit->tagID != IDTAG('T','I','K','L'))
            pLightKit = NULL;

        if (pLightKit) {
            xModelInstance* pModel = model;
            while (pModel) {
                pModel->LightKit = pLightKit;
                pModel = pModel->Next;
            }
        }

        lightKit = pLightKit;
    }

    for (xModelInstance* m = model; m; m = m->Next)
        m->Flags |= ModelInstance_Render | ModelInstance_Eval;

    hirezModel = model;
    if (!lorezModelID)
        lorezModel = hirezModel;
    else {
        RpAtomic* file = (RpAtomic*)xSTFindAsset(lorezModelID);
        lorezModel = xEntLoadModel(NULL, file);

        if (lorezModel) {
            lorezModel->Anim = hirezModel->Anim;
            lorezModel->modelID = lorezModelID;
            lorezModel->LightKit = hirezModel->LightKit;
            lorezModel->Flags |= ModelInstance_UpdateAnim | ModelInstance_ChooseTransition;
            for (xModelInstance* m = lorezModel; m; m = m->Next) {
                m->Mat = hirezModel->Mat;
                m->Flags |= ModelInstance_Render | ModelInstance_Eval;
                m->Scale = hirezModel->Scale;
            }

            entShadow->shadowModel = lorezModel->Data;
        }
    }

    Set_collisionOn();

    xEntEnable(this);
    xEntShow(this);
#if IN_JUL19
    visible = TRUE;
#else
    Set_visible(true);
#endif

    pflags &= (U8)~k_XENT_HAS_GRAVITY;
    collis->chk &= (U8)~k_XENT_COLLTYPE_TRIG;
    collis->chk &= k_XENT_COLLTYPE_DYN;
    render = (xEntRenderCallback)zPlayerRender;
    update = zPlayerUpdate;
    eventFunc = zPlayerEventCB;
    bupdate = bound_update_wrapper;

    move = zPlayerMove;
    idleSoundTimer = 5.0f * xurand() + 5.0f;
    Clear_switch_to_slide();

    if (linkCount)
        link = (xLinkAsset*)(asset + 1);
    else
        link = NULL;

    Clear_switch_to_slide();
    idleSoundTimer = 5.0f * xurand() + 5.0f;

    update_dt = SECS_PER_VBLANK;
    last_update_dt = SECS_PER_VBLANK;

    InitHitSoundsMap();

    pIncredimeter = new (eMemStaticType_0, 0) zHud::Incredimeter;

    reticleTarget = NULL;
    reticleRot = 0.0f;
    reticleAlpha = 0.0f;
    reticleModel = (RpAtomic*)xSTFindAsset(HASH_target_reticle);

    pOneLinerSys = new (eMemStaticType_0, 0) xOneLinerManager;
    pOneLinerSys->Init(eOL_EVENT_SIZE);

    zHud::hud_system::instance().add(pIncredimeter);

    if (zSceneFindObject(xStrHash("BossHealth"))) {
        pBossMeter = new (eMemStaticType_0, 0) zHud::BossMeter;
        zHud::hud_system::instance().add(pBossMeter);
    }

    if (zSceneFindObject(xStrHash("FamilyHealth"))) {
        pFamilyMeter = new (eMemStaticType_0, 0) zHud::FamilyMeter;
        zHud::hud_system::instance().add(pFamilyMeter);
    }

    mblur_setup();
#if !IN_JUL19
    model->Anim->BeforeAnimMatrices = ScaleHeadAnimMatrices;
#endif
}

void zPlayer::SpeakStart(xSndGroupHandle hSoundGroup, S32 anim)
{
    SpeakStop();

    playerTalkData.data = xJaw_FindData(xSndMgrGetSoundId(hSoundGroup, 0));
    if (playerTalkData.data) {
        playerTalkData.anim = (anim == -1) ? (xrand_RandomInt32() >> 13) & 0x3 : anim;
        playerTalkData.sndid = hSoundGroup;
        playerTalkData.time = 0.0f;
    }
}

#if !IN_JUL19
void zPlayer::SetEnemyIsNear(bool isit)
{
    Set_nearEnemy(isit);
}
#endif

void zPlayer::SpeakStop()
{
    playerTalkData.anim = -1;
    model->Anim->Single->BilinearLerp[0] = 0.0f;
}

void zPlayer::SpeakUpdate(F32 dt)
{
    if (playerTalkData.anim != -1) {
        if (playerTalkData.time < 0.2f || xSndMgrIsPlaying(playerTalkData.sndid)) {
            playerTalkData.time += dt;
            model->Anim->Single->BilinearLerp[0] = xJaw_EvalData(playerTalkData.data, playerTalkData.time);
        } else {
            SpeakStop();
        }
    }
}

void zPlayer::UseLorezModel(bool useLorez)
{
    xModelInstance* target = useLorez ? lorezModel : hirezModel;
    if (model != target) {
        target->LightKit = model->LightKit;
        model = target;
        target->Anim->ModelInst = target;
        target->Scale = model->Scale;
        iModelAnimBoundWorld(&target->animBound, &target->combinedAnimBound, target->Data, target->Mat, &target->Mat[1]);
    }
}

void zPlayer::zPlayerEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    ((zPlayer*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

bool zPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
    stats::add("Damage Taken", damageInfo.damage);

    if (IsDead()) {
        if (driver) {
            if (driver)
                driver->driving_count--;
            driver = NULL;
            xVec3Copy(&frame->vel, &g_O3);
            xVec3Copy(&frame->oldvel, &g_O3);
        }

        zEntEvent(NULL, this, eEventPlayerDeath, NULL, NULL, 0);
    }
#if !IN_JUL19
    else {
        zHitSource hitSource = damageInfo.source;
        S32 damage = damageInfo.damage;

        switch (hitSource) {
        case zHS_GENERAL:
#if IN_AUG05 || IN_AUG10
            break;
#else
        case zHS_KNOCKBACK:
            pOneLinerSys->Inform(eOL_HIT, damage, -1.0f);
            break;
#endif
        case zHS_MELEE_HIGH:
        case zHS_MELEE_MID:
        case zHS_MELEE_LOW:
#if IN_AUG05 || IN_AUG10
            pOneLinerSys->Inform(eOL_HIT, damage, -1.0f);
#endif
            pOneLinerSys->Inform(eOL_HIT_BY_ENEMIES, damageInfo.from, -1.0f);
            break;
        case zHS_LASER:
        case zHS_LASERBEAM:
            pOneLinerSys->Inform(eOL_ZAPPED, damage, -1.0f);
            break;
        case zHS_EXPLOSION:
            pOneLinerSys->Inform(eOL_BOOMED, damage, -1.0f);
            break;
        case zHS_FIRE:
            pOneLinerSys->Inform(eOL_BURNT, damage, -1.0f);
            break;
        case zHS_EVENT:
#if IN_AUG05 || IN_AUG10
        case zHS_KNOCKBACK:
#endif
            break;
        }
    }
#endif

    return true;
}

static inline bool xRayHitsPlaneX(const xVec3& start, const xVec3& end, F32 plane, F32& y, F32& z)
{
    F32 x_total = end.x - start.x;
    if (x_total < EPSILON && x_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.x) / x_total;
    y = percent * (end.y - start.y) + start.y;
    z = percent * (end.z - start.z) + start.z;
    return true;
}

static inline bool xRayHitsPlaneY(const xVec3& start, const xVec3& end, F32 plane, F32& x, F32& z)
{
    F32 y_total = end.y - start.y;
    if (y_total < EPSILON && y_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.y) / y_total;
    x = percent * (end.x - start.x) + start.x;
    z = percent * (end.z - start.z) + start.z;
    return true;
}

static inline bool xRayHitsPlaneZ(const xVec3& start, const xVec3& end, F32 plane, F32& x, F32& y)
{
    F32 z_total = end.z - start.z;
    if (z_total < EPSILON && z_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.z) / z_total;
    x = percent * (end.x - start.x) + start.x;
    y = percent * (end.y - start.y) + start.y;
    return true;
}

static bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xBox& b, bool& end_inside)
{
    end_inside = end.x <= b.upper.x && end.x >= b.lower.x && end.y <= b.upper.y && end.y >= b.lower.y && end.z <= b.upper.z && end.z >= b.lower.z;

    if (end_inside == true) {
        return true;
    }

    if (start.x <= b.upper.x && start.x >= b.lower.x && start.y <= b.upper.y && start.y >= b.lower.y && start.z <= b.upper.z && start.z >= b.lower.z) {
        return true;
    }

    if ((start.x < b.lower.x && end.x < b.lower.x) || (start.x > b.upper.x && end.x > b.upper.x) ||
        (start.y < b.lower.y && end.y < b.lower.y) || (start.y > b.upper.y && end.y > b.upper.y) ||
        (start.z < b.lower.z && end.z < b.lower.z) || (start.z > b.upper.z && end.z > b.upper.z)) {
        return false;
    }

    F32 hit_x, hit_y, hit_z;

    if (start.x < b.lower.x && xRayHitsPlaneX(start, end, b.lower.x, hit_y, hit_z) && hit_y >= b.lower.y && hit_y <= b.upper.y && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.x > b.upper.x && xRayHitsPlaneX(start, end, b.upper.x, hit_y, hit_z) && hit_y >= b.lower.y && hit_y <= b.upper.y && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.y < b.lower.y && xRayHitsPlaneY(start, end, b.lower.y, hit_x, hit_z) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.y > b.upper.y && xRayHitsPlaneY(start, end, b.upper.y, hit_x, hit_z) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.z < b.lower.z && xRayHitsPlaneZ(start, end, b.lower.z, hit_x, hit_y) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_y >= b.lower.y && hit_y <= b.upper.y) {
        return true;
    }

    if (start.z > b.upper.z && xRayHitsPlaneZ(start, end, b.upper.z, hit_x, hit_y) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_y >= b.lower.y && hit_y <= b.upper.y) {
        return true;
    }

    return false;
}

static bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xVec3& dir, F32, const xSphere& s, bool& end_inside)
{
    F32 radius_squ = s.r * s.r;

    xVec3 end_to_sphere;
    xVec3Sub(end_to_sphere, s.center, end);

    end_inside = end_to_sphere.length2() <= radius_squ;

    if (end_inside == true) {
        return true;
    }

    xVec3 start_to_sphere;
    xVec3Sub(start_to_sphere, s.center, start);

    if (start_to_sphere.length2() <= radius_squ) {
        return true;
    }

    if (start_to_sphere.dot(dir) < 0.0f || end_to_sphere.dot(dir) > 0.0f) {
        return false;
    }

    xVec3 out_vec;
    xVec3AddScaled(out_vec, start_to_sphere, dir, -start_to_sphere.dot(dir));

    return out_vec.length2() <= radius_squ;
}

#if !IN_JUL19
namespace
{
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

void zPlayer::Update_MiscDamage(F32)
{
    xSphere* spheres[MAX_EXTRA_SPHERES + 1];
    S32 spheres_size = GetCollisionSpheres((const xSphere**)spheres);

    xBox box;
    box_from_spheres(box, (const xSphere**)spheres, spheres_size);

    zTransient::damage_result hits[32];
    S32 hits_found = zTransient::check_damage(hits, box, 32, k_XENT_COLLTYPE_PC,
                                              k_ZTRANSIENT_TYPE_ALL);

    zTransient::damage_result* hit = hits, *end_hit = hit + hits_found;
    for (; hit != end_hit; ++hit) {
        const xSphere** o = (const xSphere**)spheres, **endo = o + spheres_size;
        for (; o != endo; ++o) {
            if (xSphereHitsBound((*o)->center, (*o)->r, hit->bound))
                break;
        }
        if (o == endo)
            continue;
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

void zPlayer::CollideTrigger(xScene* sc)
{
    xVec3 end_pos;
    xVec3Add(end_pos, frame->mat.pos, frame->getDpos());

    if (HUGE == trigLastFramePos.x)
        trigLastFramePos = end_pos;

    xVec3 start_pos = trigLastFramePos;
    xVec3 frame_disp;
    xVec3Sub(frame_disp, end_pos, start_pos);
    if (frame_disp.length2() > xsqr(20.0f)) {
        start_pos = frame->mat.pos;
        xVec3Sub(frame_disp, end_pos, start_pos);
    }
    xVec3 frame_dir;
    F32 frame_dist = xVec3NormalizeSafe(frame_dir, frame_disp);
    if (0.0f == frame_dist)
        frame_dir = frame->mat.at;

    trigLastFramePos = end_pos;

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (IsDead() == true)
        return;
#endif

    for (S32 i = 0; i < sc->num_trigs; i++) {
        zEntTrigger* trig = (zEntTrigger*)sc->trigs[i];

        if (!xBaseIsEnabled(trig))
            continue;

        xTriggerAsset* tasset = (xTriggerAsset*)(trig->asset + 1);

        xRay3 ray;
        ray.origin = start_pos;
        ray.dir = frame_dir;
        ray.min_t = 0.0f;
        ray.max_t = frame_dist;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        bool start_inside = (trig->entered & 0x1) ? true : false;
        bool end_inside = false;
        bool collide = false;

        switch (trig->subType) {
        case eEntTriggerTypeBox:
            xVec3 start, end;
            xMat4x3Tolocal(&end, &trig->frame->mat, &end_pos);
            xMat4x3Tolocal(&start, &trig->frame->mat, &start_pos);
            collide = xRayHitsTrigger(start, end, trig->triggerBox, end_inside);
            break;
        case eEntTriggerTypeSphere:
            xSphere sphere;
            sphere.center = tasset->p[0];
            sphere.r = tasset->p[1].x;
            collide = xRayHitsTrigger(start_pos, end_pos, frame_dir, frame_dist, sphere,
                                      end_inside);
            break;
        }

        if ((collide && !start_inside && !end_inside) || (!start_inside && end_inside)) {
            if (tasset->flags & eDirectionalTrigger) {
                if (xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                    zEntEvent(trig, eEventEnterPlayer);
                }
            } else {
                zEntEvent(trig, eEventEnterPlayer);
            }

            trig->entered |= 0x1;
        }

        if ((collide && !start_inside && !end_inside) || (!end_inside && start_inside)) {
            if (tasset->flags & eDirectionalTrigger) {
                if (xVec3Dot(&tasset->direction, &((xMat4x3*)model->Mat)->at) <= 0.0f) {
                    zEntEvent(trig, eEventExitPlayer);
                }
            } else {
                zEntEvent(trig, eEventExitPlayer);
            }

            trig->entered &= ~0x1;
        }

        if (start_inside || end_inside || collide) {
            if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_B)) {
                zEntEvent(trig, eEventButtonPressAction);
            }
        }
    }
}

void jump::Init(zPlayer* p, const char* n)
{
    char temp[100];

    name = (char*)n;
    player = p;
    kButtonJump = k_XPAD_A;

    sprintf(temp, "%sJumpHeight", name);
    player->GetParameter(temp, &height, 4.0f);
    sprintf(temp, "%sJumpTimeToApex", name);
    player->GetParameter(temp, &time_to_apex, 0.25f);
    sprintf(temp, "%sJumpNeedButton", name);
    player->GetParameter(temp, &need_button, true);
    sprintf(temp, "%sJumpFallStartTime", name);
    player->GetParameter(temp, &fall_start_time, 0.35f);
    sprintf(temp, "%sJumpFallGravity", name);
    player->GetParameter(temp, &fall_gravity, 70.0f);
    sprintf(temp, "%sJumpFallGravityBlendTime", name);
    player->GetParameter(temp, &fall_gravity_blend_time, 0.4f);
    sprintf(temp, "%sJumpFallGravityFinal", name);
    player->GetParameter(temp, &fall_gravity_final, 10.0f);
    sprintf(temp, "%sJumpAccelUpTime", name);
    player->GetParameter(temp, &accelerate_up_time, 0.1f);
    sprintf(temp, "%sJumpAccelSlowTime", name);
    player->GetParameter(temp, &slow_time, 0.1f);
    sprintf(temp, "%sJumpMinimumTime", name);
    player->GetParameter(temp, &minimum_time, 0.0f);
    sprintf(temp, "%sJumpCameraTrack", name);
    player->GetParameter(temp, &camera_track, false);
    sprintf(temp, "%sJumpBlurLife", name);
    player->GetParameter(temp, &blurLife, 0.0f);
    sprintf(temp, "%sJumpBlurAlpha", name);
    player->GetParameter(temp, &blurAlpha, 0.0f);
    sprintf(temp, "%sJumpBlurFadeInTime", name);
    player->GetParameter(temp, &blurFadeInTime, 0.1f);
    sprintf(temp, "%sJumpBlurFadeOutTime", name);
    player->GetParameter(temp, &blurFadeOutTime, 0.1f);
}

#if IN_JUL19
void jump::SetButton(U32 button)
{
    kButtonJump = button;
}
#endif

void jump::StopInfluence()
{
    stop_button = true;
}

void jump::Update(F32 dt)
{
    stats::add("AirTime", dt);

    time += dt;
    last_y = y;

    if (State() == FALL || State() == FALL_START) {
        if (time > time_to_apex + fall_gravity_blend_time) {
            gravity_velocity.y -= dt * fall_gravity_final;
        } else {
            gravity_velocity.y -= dt * ((time - time_to_apex) * ((fall_gravity_final - fall_gravity) / fall_gravity_blend_time) + fall_gravity);
        }

        gravity_velocity.y = MAX(-19.0f, gravity_velocity.y);

        player->frame->setDpos() += gravity_velocity * dt;
        player->frame->mode |= k_XENT_SET_DPOS;
    } else {
        bool can_stop = time >= minimum_time && need_button;
        bool finish_after_this_frame = false;

        if ((can_stop && !(!globals.player.ControlOff && (globals.pad0->on & kButtonJump)) && time < time_to_apex) || stop_button) {
            stop_button = false;
            finish_after_this_frame = true;
        }

        F32 up_velocity = height / (time_to_apex - 0.5f * (accelerate_up_time + slow_time));

        if (time < accelerate_up_time && time > 0.0f) {
            velocity = time * (up_velocity / accelerate_up_time);
        } else if (time > time_to_apex - slow_time) {
            velocity = up_velocity - (up_velocity / slow_time) * (slow_time + (time - time_to_apex));
        } else if (time > 0.0f) {
            velocity = up_velocity;
        } else {
            velocity = 0.0f;
        }

        y += velocity * dt;

        if (player->frame->mode & k_XENT_SET_DPOS) {
            player->frame->setDpos() += direction * (y - last_y);
        } else {
            player->frame->setDpos() = direction * (y - last_y);
            player->frame->mode |= k_XENT_SET_DPOS;
        }

        player->frame->vel.y = 0.0f;
        player->frame->mode |= k_XENT_SET_VEL;

        if (finish_after_this_frame) {
            time = MAX(time, 0.0001f + time_to_apex - slow_time);
        }
    }
}

jump_state jump::State()
{
    if (time < time_to_apex) {
        return UP;
    }

    if (time < time_to_apex) {
        return HOLD;
    }

    if (time < time_to_apex + fall_start_time) {
        return FALL_START;
    }

    return FALL;
}

bool jump::Check()
{
    if (!globals.player.ControlOff && (globals.pad0->pressed & kButtonJump)) {
        return true;
    }

    return false;
}

void jump::Begin()
{
    direction = player->frame->mat.up;
    time = 0.0f;
    y = 0.0f;
    velocity = 0.0f;
    gravity_velocity = 0.0f;
    stop_button = false;
}

void jump::StartBlur()
{
    if (blurLife <= 0.0f || blurAlpha <= 0.0f) {
        return;
    }

    if (player->mblur_active() || player->mblur_activate(0.0f, 0.0f)) {
        player->mblur_set_lifetime(blurLife, blurFadeInTime);
        player->mblur_set_alpha(blurAlpha, blurFadeInTime);
    }
}

void jump::StopBlur()
{
    if (player->mblur_active()) {
        player->mblur_set_lifetime(0.0f, blurFadeOutTime);
        player->mblur_set_alpha(0.0f, blurFadeOutTime);
    }
}

zPlayer::zPlayer()
{
    loaded_assetid = 0;

    lorezModelID = 0;
    depenetration_velocity = -1.0f;
    fallingTime = 0.0f;
}

xVec3 zPlayer::get_bone_world_position(S32 bone)
{
    xVec3 position = *(xVec3*)&model->Mat[bone + 1].pos;
    xMat3x3RMulVec(&position, (xMat3x3*)model->Mat, &position);
    xVec3 model_position = *(xVec3*)&model->Mat->pos;
    xVec3Add(&position, &position, &model_position);

    return position;
}

void zPlayer::SetJump(jump* new_jump)
{
    if (!new_jump || !new_jump->camera_track) {
        zCamGetDefault()->track_ground();
    } else {
        zCamGetDefault()->track_target();
    }

    if (currentJump) {
        currentJump->StopBlur();
    }

    if (new_jump) {
        new_jump->StartBlur();
    }

    if (new_jump && new_jump != currentJump) {
        new_jump->Begin();
    }

    currentJump = new_jump;
}

jump* zPlayer::GetJump() const
{
    return currentJump;
}

void zPlayer::GetParameter(const char* name, U8* value, U8 default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, S32* value, S32 default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, S16* value, S16 default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, bool* value, bool default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value) != 0;
}

void zPlayer::GetParameter(const char* name, F32* value, F32 default_value)
{
    *value = default_value;
    *value = zParamGetFloat(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, xVec3* value, xVec3 default_value)
{
    *value = default_value;
    zParamGetVector(parameters, parametersSize, name, *value, value);
}

void zPlayer::GetParameterList(const char* name, F32* value, S32 count, const F32* default_value)
{
    for (S32 i = 0; i < count; i++)
        value[i] = default_value[i];

    const char* strValue = zParamGetString(parameters, parametersSize, name);
    if (strValue)
        xStrParseFloatList(value, strValue, count);
}

#if !IN_JUL19
void zPlayer::HeadScaleBeforeRender()
{
    const S32* bones = GetHeadBones();
    F32 scale = zCheatGetHeadScale();
    xMat3x3 scaleMat;
    xMat3x3ScaleC(&scaleMat, scale, scale, scale);
    if (bones) {
        for (xModelInstance* atomic = model; atomic; atomic = atomic->Next) {
            for (S32 i = 0; bones[i] != -1; i++) {
                xMat3x3* headMat = (xMat3x3*)(atomic->Mat + bones[i] + 1);
                xMat3x3Mul(headMat, &scaleMat, headMat);
            }
        }
    }
}
#endif

void zPlayer::Render()
{
#if IN_JUL19
    if (!visible || !wasUpdated) {
        return;
    }

    wasRendered = true;
    wasUpdated = false;
#elif IN_AUG05 || IN_AUG10
    if (!Get_visible() || !Get_wasUpdated())
        return;

    if (gCheats.scaleHead)
        HeadScaleBeforeRender();

    Set_wasRendered(true);
    Set_wasUpdated(false);
#else
    flags |= k_XENT_NO_SHADOW;

    if (!Get_visible() || !Get_wasUpdated())
        return;

    flags &= (U8)~k_XENT_NO_SHADOW;

    Set_wasRendered(true);
    Set_wasUpdated(false);
#endif

    zEnt* ent = this;

    ReticleOrder order = GetReticleOrder(ent);
    if (order == ROR_First)
        Render_Reticle(ent);

    xEntRender(this);

    if (order == ROR_Last)
        Render_Reticle(ent);
}

void zPlayer::RenderTransparent(F32 alpha)
{
    UseLorezModel(drawLorez);

    if (xModelCullGroup(model))
        return;

    S32 int_alpha = 255.0f * alpha;
    if (int_alpha < 0) int_alpha = 0; else if (int_alpha > 255) int_alpha = 255;

    U8 player_trans = int_alpha;

    iDrawSetFBMSK(0xFFFFFFFF, 0xFFFFFF);
    xModelRender(model);
    iDrawSetFBMSK(0, 0xFFFFFF);

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLFRONT);
    xModelInstance* minst = model;
    while (minst) {
        if (minst->Flags & ModelInstance_Render) {
            iModelSetMaterialAlpha(minst->Data, player_trans);
            iModelRender(minst->Data, minst->Mat);
        }
        minst = minst->Next;
    }

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
    minst = model;
    while (minst) {
        if (minst->Flags & ModelInstance_Render) {
            iModelSetMaterialAlpha(minst->Data, player_trans);
            iModelRender(minst->Data, minst->Mat);
            iModelResetMaterial(minst->Data);
        }
        minst = minst->Next;
    }
}

void zPlayer::Reset()
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    Clear_cutsceneReady();
#endif
#if IN_JUL19
    chronosTimer = 0.0f;
    wasRendered = false;
    wasUpdated = false;
#else
    Set_wasRendered(false);
    Set_wasUpdated(false);
#endif
    deathTimer = 0.0f;
#if IN_JUL19
    visible = TRUE;
#else
    Set_visible(true);
#endif
    oldSlidePen = 0;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    Clear_floor_collision();
#endif

    trigLastFramePos.x = HUGE;
    trigLastFramePos.y = 0.0f;
    trigLastFramePos.z = 0.0f;

    Set_collisionOn();
    Clear_started_death_screen_fade();
    SetJump(NULL);

    xVec3Init(&predictCurrDir, 0.0f, 1.0f, 0.0f);
    predictCurrVel = 0.0f;

    update = zPlayerUpdate;
    move = zPlayerMove;
    render = (xEntRenderCallback)zPlayerRender;

    playerTalkData.anim = -1;

    if (zGameModeGet() == eGameMode_Game && (zGameStateGet() == eGameState_SceneSwitch || zGameStateGet() == eGameState_Play || zGameStateGet() == eGameState_GameStats)) {
    }
    else if (zGameModeGet() == eGameMode_Game && zGameStateGet() == eGameState_LoseChance) {
        ResetHealth();
    } else {
        ResetHealth();
    }

    globals.player.ControlOff = 0;
    globals.player.ControlOnEvent = 0;
    globals.player.Teeter = 0;
    globals.player.Slide = 0;
    globals.player.SlideTimer = 0.0f;
    globals.player.Stepping = 0;
    globals.player.ControlOffTimer = 0.0f;
#if !IN_JUL19
    globals.player.ControlOnTime = 0.0f;
#endif
    globals.player.bCheatMode = false;
    globals.player.bHasBeenHit = false;
    globals.player.Grapple = NULL;

    floorNorm = g_Y3;

    collis->chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;

    xEntReset(this);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zCamReset(*xEntGetFrame(this));
#endif

    xVec3Copy(&frame->rot.axis, &g_Y3);
    frame->rot.angle = asset->ang.x;

    xEntDriveInit(GetDrive(), this);
    GetDrive()->flags = 1;

    xEntBeginCollide(this, globals.sceneCur, 0.0f);

    xMat4x3Identity(&reticleMat);
    reticleTarget = NULL;

    model = hirezModel;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xAnimPlaySetState(model->Anim->Single, model->Anim->Table->StateList);
#else
    xAnimState* firstState = model->Anim->Table->StateList;
    xAnimSingle* single = model->Anim->Single;

    xAnimPlaySetState(single, firstState);

    if (firstState->BeforeEnter)
        firstState->BeforeEnter(single->Play, firstState, single->Play->Object);
#endif

    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
        globals.firstStartPressed = false;
        globals.pad0 = &mPad[0];
        globals.currentActivePad = 0;
        zPlayerControlOff(CONTROL_OWNER_EVENT);
        globals.player.ControlOnEvent = 0;
    }

    xScrFxFade(&g_BLACK, &g_CLEAR, 1.0f, 0);

    floorNorm = g_Y3;
    floor_bspTriangle = NULL;
    currentIsNearLedgeValid = false;

    if (lorezModel != hirezModel) {
        for (xModelInstance* m = lorezModel; m; m = m->Next)
            m->Scale = hirezModel->Scale;
    }

    mblur_reset();
#if IN_JUL19
    zSlideTrack::ResetSlideTracks();
#endif
}

bool zPlayer::IsDead() const
{
    if (!GetCombat())
        return false;

    if (GetCurrentHitPoints() <= 0)
        return true;

    return false;
}

void zPlayer::ParseIni()
{
}

void zPlayer::BeginUpdate(F32 dt)
{
    if (dt < EPSILON)
        return;

    zEnt* ent = this;
    last_update_dt = update_dt;
    update_dt = dt;
    lastmat = ent->frame->mat;

    Update_PlaySoundInIdleAnim(dt);
    Update_Prediction(dt);
    Update_PlayerDeathState(dt);

    xEntBeginUpdate(ent, globals.sceneCur, dt);
}

namespace
{
    bool InheritVelocity(zPlayer* player, xEnt* ent_jumping_off_of)
    {
        if (ent_jumping_off_of->baseType == eBaseTypePlatform)
            return true;

        if (ent_jumping_off_of->baseType == eBaseTypeTrainCar)
            return true;

        return false;
    }
} // namespace

void zPlayer::UpdatePlayerDrive(F32 dt)
{
    xEntDrive* drv = GetDrive();

    if (drv->old_driver && !(drv->old_driver->chkby & k_XENT_COLLTYPE_PC))
        drv->os = 0.0f;

    if (drv->old_driver) {
        if (drv->old_driver->baseType == eBaseTypeNPC || drv->old_driver->baseType == eBaseTypeBoulder ||
            drv->old_driver->baseType == eBaseTypeTrainCar ||
            (drv->old_driver->baseType != eBaseTypePlatform && (drv->old_driver->moreFlags & k_MORE_FLAGS_ANIM_COLL))) {
            if (!drv->os) {
                drv->old_driver = NULL;
                drv->otm = 0.0f;
            }
        } else {
            zPlatform* oplat = (zPlatform*)drv->old_driver;
            if (!drv->os) {
                drv->old_driver = NULL;
                drv->otm = 0.0f;

                if (oplat->subType == ePlatformTypeBreakaway)
                    zPlatform_Dismount(oplat);
                if (oplat->plat_asset->flags & 0x1)
                    zPlatform_Shake(oplat, dt);
            }
        }
    }

    xEnt* floor_entity = get_floor_entity();
    zPlatform* platform = (floor_entity && floor_entity->baseType == eBaseTypePlatform) ? (zPlatform*)floor_entity : NULL;

    if (!floor_entity) {
        if (drv->driver) {
            zEntEvent(drv->driver, eEventDismount);
            if (GetJump()) {
                if (InheritVelocity(this, drv->driver) == true) {
                    frame->vel += drv->driver->frame->oldvel;
                    xEntDriveDismount(drv, 0.0f);
                } else {
                    xEntDriveDismount(drv, 1.0f);
                }
            } else {
                xEntDriveDismount(drv, 0.3f);
            }
        }
    } else {
        xSurface* surf = floor_entity->model ? floor_entity->model->Surf : NULL;
        if (surf && surf->state == 0 && zSurfaceGetDamageType(surf) != 0)
            return;

        if (floor_entity != drv->driver) {
            if (drv->driver) {
                zEntEvent(drv->driver, eEventDismount);
                xEntDriveDismount(drv, 0.3f);
            }

            if (floor_entity->baseType == eBaseTypeBoulder || (floor_entity->moreFlags & k_MORE_FLAGS_ANIM_COLL) ||
                floor_entity->baseType == eBaseTypeTrainCar) {
                xEntDriveMount(drv, floor_entity, 0.15f, NULL);
                return;
            }

            if (floor_entity->baseType != eBaseTypePlatform)
                return;

            platform = (zPlatform*)floor_entity;
            if (!(platform->plat_flags & 0x1))
                return;

            if (platform->subType != ePlatformTypeSpringboard) {
                if (platform->subType == ePlatformTypeTeeter) {
                    xEntDriveMount(drv, platform, 0.5f, NULL);
                } else {
                    xEntDriveMount(drv, platform, -0.01f, NULL);
                }

                zEntEvent(platform, eEventMount);

                if (platform->subType == ePlatformTypeBreakaway)
                    zPlatform_Mount(platform);
                if (platform->plat_asset->flags & 0x1)
                    zPlatform_Shake(platform, dt);
            }
        } else {
            platform = (zPlatform*)drv->driver;
        }
    }
}

void zPlayer::Update_Entity(F32 dt)
{
    Update_Teeter(dt);
}

void zPlayer::Update_Teeter(F32 dt)
{
    if (globals.player.Teeter) {
        globals.player.Teeter--;
    }

    if (!IsFalling()) {
        for (S32 i = 0; i < 4; i++) {
            if (floorDist[i] > 0.424264f) {
                if (floorTimer[i] >= 0.2f) {
                    floorTimer[i] = 0.2f;
                    globals.player.Teeter = 1;
                    return;
                }

                floorTimer[i] += dt;
            } else {
                floorTimer[i] = 0.0f;
            }
        }
    }
}

void zPlayer::EndUpdate(F32 dt)
{
    zEnt* ent = this;

    xEntEndUpdate(ent, sc, dt);

    xVec3Sub(&lastDeltaPos, &frame->mat.pos, &ent->frame->oldmat.pos);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (gCheats.scaleHead)
        HeadScaleBeforeRender();
#endif

    mblur_update(dt);
}

void zPlayer::Update_BaseTimers(F32 dt)
{
#if !IN_JUL19
    if (globals.player.ControlOffTimer > 0.0f) {
        globals.player.ControlOffTimer -= dt;
        if (globals.player.ControlOffTimer < 0.0f)
            globals.player.ControlOffTimer = 0.0f;
    }
    if (!globals.player.ControlOff)
        globals.player.ControlOnTime += dt;
#endif
}

void zPlayer::Update_PlaySoundInIdleAnim(F32 dt)
{
    zEnt* ent = this;
    if (ent->model->Anim->Single->State && (ent->model->Anim->Single->State->UserFlags & 0x2000000)) {
        if (ent->model->Anim->Single->State->ID == HASH_Idle01) {
            idleSoundTimer -= dt;
            if (idleSoundTimer < 0.0f) {
                char idle_sound_number = '0' + (5.0f * xurand() + 0.99f);
                char idle_sound_name[10];
                strcpy(idle_sound_name, "MRI_idle");
                idle_sound_name[8] = idle_sound_number;
                idle_sound_name[9] = '\0';

                xSndGroupHandle sound_id = xSndMgrGetSoundGroup(idle_sound_name);
                xSndMgrPlay(sound_id, xSnd_UNIQUE, NULL);

                idleSoundTimer = 5.0f * xurand() + 5.0f;
            }
        }
    } else {
        idleSoundTimer = 1.0f + xurand();
    }
}

void zPlayer::Update_Prediction(F32 dt)
{
    zEnt* ent = this;
    xVec3 lastDir;
    F32 newVel, newAngV;

    F32 pow = 1.0f - xpow(PREDICT_SMOOTH, dt);

    xVec3Copy(&lastDir, &predictCurrDir);

    xVec3Sub(&predictCurrDir, &ent->frame->mat.pos, &ent->frame->oldmat.pos);
    xVec3SMulBy(&predictCurrDir, 1.0f / last_update_dt);
    predictCurrDir.y = 0.0f;
    newVel = xVec3Length(&predictCurrDir);
    if (newVel < 0.05f)
        xVec3Copy(&predictCurrDir, &lastDir);
    else
        xVec3SMulBy(&predictCurrDir, 1.0f / newVel);

    F32 velDiff = pow * (newVel - predictCurrVel);
    predictCurrVel += velDiff;

    if (predictCurrVel > 0.05f) {
        xVec3 cross;
        xVec3Cross(&cross, &lastDir, &predictCurrDir);
        newAngV = xasin(cross.y);
        F32 velDot = xVec3Dot(&lastDir, &predictCurrDir);
        if (velDot < 0.0f) {
            if (newAngV > 0.0f) {
                newAngV = M_PI - newAngV;
            } else {
                newAngV = -M_PI - newAngV;
            }
        }
        newAngV /= dt;

        F32 angDiff = pow * (newAngV - predictAngV);
        predictAngV += angDiff;
    } else {
        xVec3Copy(&predictCurrDir, (xVec3*)&model->Mat->at);
        predictAngV -= predictAngV * pow;
    }
    if (predictAngV > 0.05f || predictAngV < -0.05f) {
        F32 r = predictCurrVel / predictAngV;
        xVec3Init(&predictRotate, -predictCurrDir.z, 0.0f, predictCurrDir.x);
        xVec3SMulBy(&predictRotate, r);
        xVec3Sub(&predictTranslate, (xVec3*)&ent->model->Mat->pos, &predictRotate);
    }
}

void zPlayer::Predict(xVec3* pos, F32 timeIntoFuture, F32 leadFactor, bool useTurn)
{
    F32 useVel = predictCurrVel * leadFactor;
    F32 useAngV = predictAngV;
    if (useTurn && (useAngV > 0.05f || useAngV < -0.05f)) {
        xMat3x3 rotMat;
        xMat3x3RotY(&rotMat, leadFactor * (timeIntoFuture * useAngV));
        xMat3x3RMulVec(pos, &rotMat, &predictRotate);
        xVec3AddTo(pos, &predictTranslate);
    } else {
        xVec3Copy(pos, (xVec3*)&ZPLAYER->model->Mat->pos);

        if (useVel > 0.05f)
            xVec3AddScaled(pos, &predictCurrDir, timeIntoFuture * useVel);
    }
}

void zPlayer::Update_Fall(F32 dt)
{
    if (!Get_floor_collision()) {
        fallingTime += dt;
    } else {
        fallingTime = 0.0f;
    }
}

void zPlayer::Update_PlayerDeathState(F32 dt)
{
    if (!IsDead()) {
        deathTimer = 0.0f;
        Clear_started_death_screen_fade();
        globals.draw_player_after_fx = false;
        return;
    }

#if IN_JUL19
    xAnimSingle* single = model->Anim->Single;
    if (deathTimer <= 0.0f && !(single->State->UserFlags & 0x200)) {
        return;
    }

    deathTimer += dt;
    F32 duration = single->State->Data->Duration;
    F32 remaining = duration - deathTimer;
    if (remaining < 0.0f) {
        remaining = 0.0f;
    }

    if (!Get_started_death_screen_fade() && deathTimer > 0.0f) {
        xScrFxFade(&g_CLEAR, &g_BLACK, 0.5f * duration, 1);
        globals.draw_player_after_fx = true;
        Set_started_death_screen_fade();
    }

    if (remaining <= 0.0f) {
        zGameStateSwitch(eGameState_LoseChance);
    }
#else
#if IN_AUG05 || IN_AUG10
    if (!Get_started_death_screen_fade()) {
        xScrFxFade(&g_CLEAR, &g_BLACK, 0.5f, 1);
#else
    if (model->Anim->Single->Time > ZPLAYER->StartScreenFadeAt() && !Get_started_death_screen_fade()) {
        xScrFxFade(&g_CLEAR, &g_BLACK, ZPLAYER->GetScreenFadeTime(), 1);
#endif
        globals.draw_player_after_fx = true;
        Set_started_death_screen_fade();
        deathStartedAnim = false;
    }

    xAnimSingle* single = model->Anim->Single;
    deathTimer += dt;

    if (!deathStartedAnim && (single->State->UserFlags & 0x200)) {
        deathStartedAnim = true;
        deathTimer = single->Time;
    }

    if (deathStartedAnim == true) {
        if (deathTimer >= single->State->Data->Duration) {
            zGameStateSwitch(eGameState_LoseChance);
        }
    } else if (deathTimer > 3.0f) {
        zGameStateSwitch(eGameState_LoseChance);
    }
#endif
}

void zPlayer::Move(xScene*, F32 dt, xEntFrame*)
{
#if IN_JUL19
    if (GetJump() && !(globals.player.SlideTrackSliding & 0x2)) {
#else
    if (GetJump()) {
#endif
        GetJump()->Update(dt);
    }
}

void zPlayer::Exit()
{
    zIncrediSlamMgr::Remove();
}

#if IN_JUL19
void zPlayer::CollisionOnOff(bool off)
{
    if (off) {
        oldSlidePen = collis->pen;
        collis->pen = 0;
    } else {
        collis->pen = oldSlidePen;
    }
}
#endif

xVec3 zPlayer::get_target()
{
    return *xBoundCenter(&bound);
}

void zPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventControlOff:
    {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool bPlayerControlWasOn = globals.player.ControlOff == 0 || globals.player.ControlOnEvent != 0;
#endif
        zPlayerControlOff(CONTROL_OWNER_EVENT);
        globals.player.ControlOnEvent = 0;
        globals.player.ControlOffTimer = 1.0f;
        xScrFxLetterbox(TRUE);

        S32 gamestate = zGameStateGet();
        if (gamestate != eGameState_Dead) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            zHud::hud_system::instance().hide();
#else
            if (bPlayerControlWasOn) {
                zHud::hud_system::instance().hide();
            }
#endif
        }
        break;
    }
    case eEventSetLightKit:
    {
        xLightKit* kit = (xLightKit*)toParamWidget;
        xModelSetLightKit(model, kit);
        break;
    }
    case eEventControlOn:
    {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool bPlayerControlWasOff = globals.player.ControlOff != 0 && globals.player.ControlOnEvent == 0;
#endif
        globals.player.ControlOnEvent = 1;
        xScrFxLetterbox(FALSE);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        zHud::hud_system::instance().show();
#else
        if (bPlayerControlWasOff)
            zHud::hud_system::instance().show();
#endif
        break;
    }
    case eEventKill:
        if (!IsDead()) {
            Damage(zCombatDamageInfo(from, GetCurrentHitPoints(), zHS_EXPLOSION, zHT_GENERAL,
                                     xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
        }
        break;
    case eEventHit:
    {
        S16 damage = toParam ? (0.0f != toParam[0] ? (S16)1 : (S16)toParam[0]) : (S16)1;
        xVec3 direction = { 0.0f, 1.0f, 0.0f };

        Damage(zCombatDamageInfo(from, damage, zHS_GENERAL, zHT_GENERAL, direction, xVec3::m_Null,
                                 xVec3::m_Null));
        break;
    }
#if !IN_JUL19
    case eEventDamagePlayer:
    {
        S32 amount = 1;
        zHitSource source = zHS_EVENT;
        if (toParam) {
            amount = toParam[0];
            source = (zHitSource)(S32)toParam[1];
        }

        xVec3 direction = { 0.0f, 1.0f, 0.0f };
        Damage(zCombatDamageInfo(NULL, amount, source, zHT_GENERAL, direction, xVec3::m_Null,
                                 xVec3::m_Null));
        break;
    }
#endif
    case eEventPlayerDeath:
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        ztalkbox::end_conversation_all();
#endif
        break;
    case eEventOutOfBounds:
        break;
    case eEventVisible:
    case eEventFastVisible:
#if IN_JUL19
        visible = TRUE;
#else
        Set_visible(true);
#endif
        break;
    case eEventInvisible:
    case eEventFastInvisible:
#if IN_JUL19
        visible = FALSE;
#else
        Set_visible(false);
#endif
        break;
    }
}

static F32 reactiveAnimSpeed;

void zPlayer::Update(F32 dt)
{
    stats::add("Time", dt);
    F32 distance = (frame->mat.pos - frame->oldmat.pos).length();
    stats::add("Distance", distance);
    stats::add("Calories", distance * dt);

#if IN_JUL19
    chronosTimer -= dt;
    if (chronosTimer > 0.0f) {
#else
    if (gCheats.chronos) {
#endif
        mblur_activate(1.0f, 0.05f);
    }

#if !IN_JUL19
    bool bNearEnemy = Get_nearEnemy();
    bool bNearEnemyPrevious = Get_nearEnemyPrevious();
    if (bNearEnemy != bNearEnemyPrevious) {
        if (bNearEnemy) {
            pOneLinerSys->Inform(eOL_ENEMY_IN_RANGE, (void*)NULL, -1.0f);
        } else {
            pOneLinerSys->Inform(eOL_ENEMY_OUT_OF_RANGE, (void*)NULL, -1.0f);
        }

        Set_nearEnemyPrevious(bNearEnemy);
    }

    if (xEntGetAnimFlags(this) & 0x2000000) {
        idleAnimationTimer += dt;
    } else {
        idleAnimationTimer = 0.0f;
    }

    pOneLinerSys->Inform(eOL_IDLE, idleAnimationTimer > 0.0f, -1.0f);
#endif

#if IN_JUL19
    wasRendered = false;
    wasUpdated = true;
#else
    Set_wasRendered(false);
    Set_wasUpdated(true);
#endif

    Update_Fall(dt);

    SpeakUpdate(dt);

    Update_Entity(dt);

    Update_BaseTimers(dt);

    xVec3 dpos = frame->mat.pos - frame->oldmat.pos;
    if (0.0f != dpos.x || 0.0f != dpos.y || 0.0f != dpos.z) {
        reactiveAnimSpeed = xsqrt(xsqr(dpos.x) + xsqr(dpos.y) + xsqr(dpos.z));
        reactiveAnimSpeed /= dt;
        if (reactiveAnimSpeed > 1.0f) {
            reactiveAnimSpeed = 0.7f * ((reactiveAnimSpeed - 1.0f) / 3.0f) + 0.3f;
            if (reactiveAnimSpeed > 1.0f)
                reactiveAnimSpeed = 1.0f;
            ReactiveAnimationCollision();
        }
    }

#if IN_JUL19
    if (!xSndMgrIsDialogPlaying()) {
#else
    if (!pOneLinerSys->SystemIsDisabled()) {
#endif
        pOneLinerSys->PlayAudio();
    }

    if (reticleTarget) {
        reticleRot += 8.0f * dt;
        if (reticleRot > 2 * M_PI)
            reticleRot -= 2 * M_PI;
        reticleAlpha += 3.0f * dt;
        if (reticleAlpha > 1.0f)
            reticleAlpha = 1.0f;
    }

    currentIsNearLedgeValid = false;

#if !IN_JUL19
    Update_MiscDamage(dt);
#endif
}

void zPlayer::ReactiveAnimationCollision()
{
    zEntSimpleObj* hits[8];
    xSphere sphere;
    sphere.center = bound.sph.center;
    sphere.r = 1.0f;
    S32 hits_size = zReactiveHitTestSphere(hits, 8, sphere);
    bool react = false;
    for (S32 i = 0; i < hits_size; i++) {
#if !IN_JUL19
        if (gCheats.firePlants)
            zReactiveDamage(*hits[i], zHS_FIRE, 1000.0f);
#endif

        react |= zReactiveMoveThrough(*hits[i], reactiveAnimSpeed);
    }
    if (react)
        ReactiveAnimationCollided();
}

ReticleOrder zPlayer::GetReticleOrder(xEnt* ent) const
{
    if (reticleTarget) {
        xVec3 plyr2cam;
        xVec3Sub(&plyr2cam, &globals.cam->mat.pos, (xVec3*)&ent->model->Mat->pos);

        xVec3 plyr2ret;
        xVec3Sub(&plyr2ret, (xVec3*)&reticleTarget->model->Mat->pos, (xVec3*)&ent->model->Mat->pos);

        return xVec3Dot(&plyr2cam, &plyr2ret) <= 0.0f ? ROR_First : ROR_Last;
    }
    return ROR_None;
}

void zPlayer::Render_Reticle(xEnt*)
{
    if (reticleTarget && reticleModel) {
        iModelSetMaterialAlpha(reticleModel, 255.0f * reticleAlpha);

        F32 size = 4.0f * (1.0f - reticleAlpha) + 1.0f;
        xVec3 disp;
        xVec3Sub(&disp, (xVec3*)&reticleTarget->model->Mat->pos, &globals.cam->mat.pos);

        F32 dist = xVec3Length(&disp);
        size *= 0.2f * dist;
        if (size < 1.0f) size = 1.0f;
        F32 sn = size * isin(reticleRot);
        F32 cs = size * icos(reticleRot);
        reticleMat.up.y = size;
        reticleMat.right.x = cs;
        reticleMat.right.z = -sn;
        reticleMat.at.x = sn;
        reticleMat.at.z = cs;
        xVec3Copy(&reticleMat.pos, (xVec3*)&reticleTarget->model->Mat->pos);
        reticleMat.pos.y += reticleTarget->model->Data->boundingSphere.center.y;
        reticleMat.pos.y += reticleTarget->model->Data->boundingSphere.radius;

        if (!xModelSphereCull(iModelWorldBoundSphere(reticleModel, (RwMatrix*)&reticleMat))) {
            reticleMat.pos.y += 0.25f * size;
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.pos.y -= 0.25f * size;
            reticleMat.up.y *= 1.25f;
            reticleMat.right.x *= 1.25f; reticleMat.right.z *= 1.25f;
            reticleMat.at.x *= 1.25f; reticleMat.at.z *= 1.25f;
            iModelSetMaterialAlpha(reticleModel, 127.0f * reticleAlpha);
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.up.y *= 0.8f;
            reticleMat.right.x *= 0.8f; reticleMat.right.z *= 0.8f;
            reticleMat.at.x *= 0.8f; reticleMat.at.z *= 0.8f;
            iModelSetMaterialAlpha(reticleModel, 255.0f * reticleAlpha);
        }

        reticleMat.up.y = -size;
        reticleMat.right.x = -reticleMat.right.x;
        reticleMat.at.x = -reticleMat.at.x;
        reticleMat.pos.y -= 2.0f * reticleTarget->model->Data->boundingSphere.radius;

        if (!xModelSphereCull(iModelWorldBoundSphere(reticleModel, (RwMatrix*)&reticleMat))) {
            reticleMat.pos.y -= 0.25f * size;
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.pos.y += 0.25f * size;
            reticleMat.up.y *= 1.25f;
            reticleMat.right.x *= 1.25f; reticleMat.right.z *= 1.25f;
            reticleMat.at.x *= 1.25f; reticleMat.at.z *= 1.25f;
            iModelSetMaterialAlpha(reticleModel, 127.0f * reticleAlpha);
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.up.y *= 0.8f;
        }
        reticleMat.up.y = 1.0f;
    }
}

void zPlayer::CalcAnimSpeed(F32 mag, F32* animspeeds)
{
    if (!animspeeds[0])
        return;
    mag /= animspeeds[0];
    if (mag < animspeeds[1]) mag = animspeeds[1];
    else if (mag > animspeeds[2]) mag = animspeeds[2];
    model->Anim->Single->CurrentSpeed = mag * model->Anim->Single->State->Speed;
}

void zPlayer::InitHitSoundsMap()
{
    U32 assetID = asset->modelInfoID;
    hitSoundsMap = (U32*)xMEMALLOC(zHS_COUNT * sizeof(U32), 0);

    for (S32 i = 0; i < zHS_COUNT; i++)
        hitSoundsMap[i] = 0;

    U16 size;
    xModelAssetParam* param = zEntGetModelParams(assetID, &size);
    while (param) {
        S32 idx = getSourceCCIdx(param->HashID);
        if (idx > -1)
            hitSoundsMap[idx] = xStrHash((char*)param->String);
        param = zParamGetNext(param, &size);
    }
}

xAnimTable* zPlayer::CreateAnimTable()
{
    xAnimTable* table = xAnimTableNew("Player", 3);

    AddStates(table);
    AddTransitions(table);

    return table;
}

S32 zPlayer::GetCollisionSpheres(const xSphere** sphereArray)
{
    sphereArray[0] = &bound.sph;
    if (xEntGetAnimFlags(this) & 0x200) {
        return 1;
    }

    for (S32 i = 0; i < numExtraSpheres; i++) {
        sphereArray[i + 1] = &extraSpheres[i];
    }

    return numExtraSpheres + 1;
}

void zPlayer::QuickCullMergeExtraSpheres()
{
    xQCData qcd;

    for (S32 i = 0; i < numExtraSpheres; i++) {
        xQuickCullForSphere(&qcd, &extraSpheres[i]);
        xQuickCullMerge(&bound.qcd, &bound.qcd, &qcd);
    }
}

void zPlayer::Collide(xScene*, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold)
{
    if (!CollisionOn()) {
        Clear_floor_collision();
        return;
    }

    U32 animUserFlag = xEntGetAnimFlags(this);
    if (globals.player.bCheatMode)
        return;
    collisionFlags = 0;
    floor_distance = 0.0f;
    bool last_floor_collision = Get_floor_collision();
    Clear_floor_collision();
    floor_entity = NULL;
    floor_jsp = NULL;
    floor_bspTriangle = NULL;
    floor_oid = 0;
    floor_surface = &zSurfaceGetDefault();

    xSphere* player_spheres[MAX_EXTRA_SPHERES + 1];
    S32 numCollisionSpheres = GetCollisionSpheres((const xSphere**)player_spheres);

    xVec3 initial_disp = { 0.0f, 0.0f, 0.0f };
    SweptSphereCollide((const xSphere**)player_spheres, numCollisionSpheres, initial_disp, frame->setDpos());

    if (!CollisionOn())
        return;

    xVec3 depenetration;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    ComputeDepenetration((const xSphere**)player_spheres, numCollisionSpheres, dt, frame->getDpos(), depenetration);
#else
    ComputeDepenetration((const xSphere**)player_spheres, numCollisionSpheres, frame->getDpos(), depenetration);
#endif

    AdjustDepenetration(depenetration, dt);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    static bool apply_depen = true;
#else
    static bool debug_apply_depen = true;
    bool apply_depen = debug_apply_depen;
    if (model->Anim->Single->State->ID == HASH_SwimReach01 || model->Anim->Single->State->ID == HASH_SwimPullUp01) {
        apply_depen = false;
    }
#endif

    if (apply_depen == true) {
        xVec3Add(frame->setDpos(), depenetration);
    }

    if (!CollisionOn())
        return;

    CollideSettle(last_floor_collision, dt, settle_rate, max_settle_amount, ground_threshold);

    if (Get_floor_collision()) {
        floor_collision_timer = 0.05f;
        if (GetJump() && GetJump()->State()) {
            SetJump(NULL);
        }
    } else {
        floor_normal.assign(0.0f, 1.0f, 0.0f);
    }
}

void zPlayer::CollideSettle(bool on_ground_last_frame, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold)
{
    xVec3 start = bound.sph.center + frame->getDpos();
    xVec3 end = start - frame->mat.up * settle_rate * dt;

    xSweptSphere sws(start, end, bound.sph.r);

    U32 collide_flags;
    if (!FindShortestCollision(sws, collide_flags, 0))
        return;

    xSweptSphereGetResults(&sws);
    if (sws.curdist < 0.0f) sws.curdist = 0.0f;

    if (sws.curdist < 0.001f && sws.worldNormal.y < 0.8f) {
        F32 radius_shrink = 0.5f * bound.sph.r;

        xVec3 small_start = start;
        small_start.y -= radius_shrink;
        xVec3 small_end = small_start;
        small_end.y -= 0.01f;
        xSweptSphere small_sws(small_start, small_end, bound.sph.r - radius_shrink);

        U32 small_collide_flags;
        if (FindShortestCollision(small_sws, small_collide_flags, 0) == true) {
            xSweptSphereGetResults(&small_sws);

            sws.optr = small_sws.optr;
            sws.oid = small_sws.oid;
            sws.jsp = small_sws.jsp;
            sws.mptr = small_sws.mptr;
            sws.bspTriangle = small_sws.bspTriangle;
            sws.worldNormal = small_sws.worldNormal;
            sws.worldContact = small_sws.worldContact;
            collide_flags = small_collide_flags;
        }
    }

    if (!on_ground_last_frame && sws.curdist < 0.001f) {
        if (Get_collision_underneath()) {
            collision_underneath_time += dt;

            F32 delta_height = start.y - collision_underneath_height;
            collision_underneath_height = start.y;

            F32 down_vel = delta_height / dt;
            if (collision_underneath_time > 0.7f && down_vel >= 0.0f && down_vel < 0.1f) {
                Set_floor_collision();
                Clear_floor_interior();
                floor_entity = (xEnt*)sws.optr;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
                if (floor_entity && floor_entity->baseType == eBaseTypeNPC) {
                    Set_floor_is_npc();
                } else {
                    Clear_floor_is_npc();
                }
#endif

                floor_oid = sws.oid;
                floor_surface = zSurfaceGetSurface(&sws);
                floor_jsp = sws.jsp;
                floor_bspTriangle = sws.bspTriangle;
                floor_normal = sws.worldNormal;
                floor_pos = sws.worldContact;

                floor_distance = 0.0f;
            }
        } else {
            Set_collision_underneath();
            collision_underneath_height = start.y;
            collision_underneath_time = 0.0f;
        }
    } else {
        Clear_collision_underneath();
    }

    if ((on_ground_last_frame == true || sws.curdist < 0.001f) && StayOnGround() &&
        (IsSwimming() == true || sws.worldNormal.dot(frame->mat.up) > ground_threshold) && (collide_flags & 0xd)) {
        F32 settle_amount = MIN(sws.curdist, max_settle_amount);
        frame->setDpos() -= frame->mat.up * settle_amount;
        floor_distance = sws.curdist - settle_amount;
        Set_floor_collision();
        if (sws.type == exCOLLIDESPHEREHITTYPE_INTERIOR) {
            Set_floor_interior();
        } else {
            Clear_floor_interior();
        }
        floor_entity = (xEnt*)sws.optr;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (floor_entity && floor_entity->baseType == eBaseTypeNPC) {
            Set_floor_is_npc();
        } else {
            Clear_floor_is_npc();
        }
#endif

        floor_oid = sws.oid;
        floor_surface = zSurfaceGetSurface(&sws);
        floor_jsp = sws.jsp;
        floor_bspTriangle = sws.bspTriangle;
        floor_normal = sws.worldNormal;
        floor_pos = sws.worldContact;
    }
}
bool zPlayer::StayOnGround()
{
    return !GetJump() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY);
}

F32 zPlayer::InitialDepenetrationVelocity()
{
    if (drv.driver)
        return 10.0f;

    return 2.0f;
}

void zPlayer::AdjustDepenetration(xVec3& depenetration, F32 dt)
{
    F32 wanted_depen_magnitude = normalize(depenetration);

    if (0.0f == wanted_depen_magnitude) {
        depenetration_velocity = -1.0f;
        return;
    }

    if (-1.0f == depenetration_velocity)
        depenetration_velocity = InitialDepenetrationVelocity();

#if IN_JUL19
    F32 max_depenetration = 0.5f * (dt * (0.5f * dt)) + depenetration_velocity * dt;
#else
    F32 max_depenetration = HUGE;
#endif

    if (max_depenetration >= wanted_depen_magnitude) {
        xVec3ScaleC(depenetration, wanted_depen_magnitude);
        depenetration_velocity = -1.0f;
        return;
    }

    depenetration_velocity += 0.5f * dt;
    xVec3ScaleC(depenetration, max_depenetration);
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zPlayer::ComputeDepenetration(const xSphere** spheres, S32 num_spheres, F32, const xVec3 initial_disp, xVec3& dpos)
#else
void zPlayer::ComputeDepenetration(const xSphere** spheres, S32 num_spheres, const xVec3 initial_disp, xVec3& dpos)
#endif
{
    xVec3Init(dpos, 0.0f, 0.0f, 0.0f);

    S32 depth;
    xVec3 valid_dpen = { 0.0f, 0.0f, 0.0f };
    U32 done_env_depen[5];
    void* done_obj_depen[5];

    for (depth = 0; depth < 5; depth++) {
        collis->idx = 0;
        collis->env_sidx = collis->env_eidx = 0;
        collis->npc_sidx = collis->npc_eidx = 0;
        collis->dyn_sidx = collis->dyn_eidx = 0;
        collis->stat_sidx = collis->stat_eidx = 0;

        for (S32 cur_sphere = 0; cur_sphere < num_spheres; cur_sphere++) {
            xSphere sphere;
            xVec3Add(sphere.center, spheres[cur_sphere]->center, initial_disp);
            xVec3Add(sphere.center, valid_dpen);
            sphere.r = spheres[cur_sphere]->r;
            FindStaticCollisions(sphere);
        }

        if (collis->idx == 0)
            break;

        bool tried_depenetrating = false;
        for (S32 i = 0; i < collis->idx; i++) {
            bool already_tried = false;
            for (S32 j = 0; j < depth; j++) {
                if (collis->colls[i].oid == done_env_depen[j] && done_obj_depen[j] == collis->colls[i].optr) {
                    already_tried = true;
                    break;
                }
            }

            if (already_tried == true)
                continue;

            done_env_depen[depth] = collis->colls[i].oid;
            done_obj_depen[depth] = collis->colls[i].optr;
            tried_depenetrating = true;

            xVec3 sphere_offset;
            xVec3Add(sphere_offset, initial_disp, valid_dpen);

            xVec3 new_depen = collis->colls[i].depen;
            SweptSphereCollide(spheres, num_spheres, sphere_offset, new_depen);

            xVec3Add(valid_dpen, new_depen);
            break;
        }

        if (!tried_depenetrating)
            break;
    }

    dpos = valid_dpen;
}

bool zPlayer::FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby)
{
    bool hit = false;
    F32 last_hit_dist = sws.curdist;
    collisionFlags = 0;

    if (last_hit_dist > EPSILON && xSweptSphereToStatDyn(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
        hit = true;
        if (sws.curdist < 0.0f) sws.curdist = 0.0f;
        last_hit_dist = sws.curdist;
        collisionFlags = zPLAYER_COLLISION_STATDYN;
    }

    if (last_hit_dist > EPSILON && xSweptSphereToEnv(&sws, xglobals->sceneCur->env)) {
        hit = true;
        if (sws.curdist < last_hit_dist) {
            collisionFlags = zPLAYER_COLLISION_ENV;
            last_hit_dist = sws.curdist;
        } else {
            collisionFlags |= zPLAYER_COLLISION_ENV;
        }
    }

    if (last_hit_dist > EPSILON && xSweptSphereToNPC(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
        hit = true;
        if (sws.curdist < 0.0f) sws.curdist = 0.0f;
        if (sws.curdist < last_hit_dist) {
            collisionFlags = zPLAYER_COLLISION_NPC;
        } else {
            collisionFlags |= zPLAYER_COLLISION_NPC;
        }
    }

    return hit;
}

bool zPlayer::FindShortestCollision(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, const xVec3& dir,
                                    F32 dist, SphereCollisionResults& results)
{
    results.tested_dir = dir;
    results.collisionFlags = 0;

    if (dist < 1e-6f)
        return false;

    for (S32 i = 0; i < num_spheres; i++) {
        xVec3 start;
        xVec3Add(start, spheres[i]->center, initial_disp);

        xSweptSphere best_sws;
        xSweptSpherePrepare(best_sws, start, dir, dist, spheres[i]->r);

        U32 collisionFlags;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (!FindShortestCollision(best_sws, collisionFlags, 0)) {
#else
        if (!FindShortestCollision(best_sws, collisionFlags, k_XENT_COLLTYPE_PC)) {
#endif
            continue;
        }

        results.sphere_index = i;
        results.colliding_sphere_raidus = spheres[i]->r;
        dist = best_sws.curdist;

        for (i++; i < num_spheres && dist > 1e-6f; i++) {
            xVec3Add(start, spheres[i]->center, initial_disp);

            xSweptSphere new_sws;
            xSweptSpherePrepare(new_sws, start, dir, dist, spheres[i]->r);

            U32 new_collisionFlags;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            if (!FindShortestCollision(new_sws, new_collisionFlags, 0)) {
#else
            if (!FindShortestCollision(new_sws, new_collisionFlags, k_XENT_COLLTYPE_PC)) {
#endif
                continue;
            }

            xMemoryCopyUpA32(&best_sws, &new_sws, sizeof(xSweptSphere));

            if (new_sws.curdist < dist) {
                collisionFlags = new_collisionFlags;
                xMemoryCopyUpA32(&best_sws, &new_sws, sizeof(xSweptSphere));
                results.sphere_index = i;
            } else {
                collisionFlags |= new_collisionFlags;
            }

            dist = new_sws.curdist;
        }

        results.collisionFlags = collisionFlags;
        results.dist = dist;
        results.jsp = best_sws.jsp;
        results.bspTriangle = best_sws.bspTriangle;
        results.hit_triangle_type = best_sws.type;
        results.tri_plane = best_sws.tri_plane;
        results.colliding_sphere_raidus = spheres[results.sphere_index]->r;

        xSweptSphereGetResults(&best_sws);
        results.contact = best_sws.worldContact;
        results.normal = best_sws.worldNormal;
        results.oid = best_sws.oid;
        results.optr = best_sws.optr;
        results.mptr = best_sws.mptr;

        return true;
    }

    return false;
}

void zPlayer::SweptSphereCollideCheckFloor(SphereCollisionResults& scene_collide)
{
    if (scene_collide.normal.y > 0.7f) {
        floorNorm = scene_collide.normal;
        Set_floor_collision();
        floor_jsp = scene_collide.jsp;
        floor_bspTriangle = scene_collide.bspTriangle;

        if (scene_collide.hit_triangle_type == exCOLLIDESPHEREHITTYPE_INTERIOR) {
            Set_floor_interior();
        } else {
            Clear_floor_interior();
        }

        floor_entity = (xEnt*)scene_collide.optr;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (floor_entity && floor_entity->baseType == eBaseTypeNPC) {
            Set_floor_is_npc();
        } else {
            Clear_floor_is_npc();
        }
#endif

        floor_oid = scene_collide.oid;
        floor_surface = zSurfaceGetSurface(scene_collide.oid, scene_collide.optr, scene_collide.mptr);
        floor_normal = scene_collide.normal;

        floor_pos = scene_collide.contact;
    }
}

namespace
{
    inline bool combine_two_normals(const xVec3& n1, const xVec3& n2, const xVec3& orig, xVec3& result)
    {
        xVec3 cross;
        cross.cross(n1, n2);

        if (0.0f == normalize(cross)) {
            xVec3Init(result, 0.0f, 0.0f, 0.0f);
            return false;
        }

        xVec3SMul(result, cross, cross.dot(orig));
        return true;
    }

    inline bool CheckNaiveResponseWorks(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, const xVec3& naive_response)
    {
        for (S32 i = 1; i < stuck_collisions; i++) {
            if (naive_response.dot(scene_collide[depth - i].normal) < 0.0f)
                return false;
        }

        return true;
    }

    inline bool CheckCombinationResponseWorks(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, S32 partner_offset, const xVec3& combined_response)
    {
        S32 i;
        for (i = 1; i < partner_offset; i++) {
            if (combined_response.dot(scene_collide[depth - i].normal) < 0.0f)
                return false;
        }

        for (i = partner_offset + 1; i < stuck_collisions; i++) {
            if (combined_response.dot(scene_collide[depth - i].normal) < 0.0f)
                return false;
        }

        return true;
    }
} // namespace

void zPlayer::SweptSphereCollideComputeResponse(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, const xVec3& current_dir, xVec3& remaining_dpos)
{
    xVec3 naive_response = remaining_dpos;
    S32 partner_offset;
    xVec3 combination;
    if (!CollisionResponse(current_dir, scene_collide[depth], naive_response)) {
        Clear_collisionOn();
        return;
    }

    Set_collisionOn();

    if (stuck_collisions == 1) {
        remaining_dpos = naive_response;
        return;
    }

    if (CheckNaiveResponseWorks(stuck_collisions, scene_collide, depth, naive_response) == true) {
        remaining_dpos = naive_response;
        return;
    }

    if (stuck_collisions == 2) {
        combine_two_normals(scene_collide[depth].normal, scene_collide[depth - 1].normal, remaining_dpos, remaining_dpos);
        return;
    }

    for (partner_offset = 1; partner_offset < stuck_collisions; partner_offset++)
        if (combine_two_normals(scene_collide[depth].normal, scene_collide[depth - partner_offset].normal, remaining_dpos, combination)) {
            if (CheckCombinationResponseWorks(stuck_collisions, scene_collide, depth, partner_offset, combination) == true) {
                remaining_dpos = combination;
                return;
            }
        }

    xVec3Init(remaining_dpos, 0.0f, 0.0f, 0.0f);
}

void zPlayer::SweptSphereCollide(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, xVec3& dpos)
{
    xVec3 valid_dpos = { 0.0f, 0.0f, 0.0f };

    xVec3 full_initial_disp = initial_disp;

    xVec3 originalDpos = dpos;

    xVec3 original_desired_dir = dpos;
    F32 remaining_dist = normalize(original_desired_dir);

    xVec3 current_dir = original_desired_dir;
    F32 current_dist = remaining_dist;

    SphereCollisionResults scene_collide[MAX_COLLISION_DEPTH];

    S32 stuck_collisions = 0;

    S32 depth = 0;
    while (current_dist > 0.0001f &&
           FindShortestCollision(spheres, num_spheres, full_initial_disp, current_dir, current_dist, scene_collide[depth]) == true) {
        if (scene_collide[depth].dist < 0.0f) scene_collide[depth].dist = 0.0f; else if (scene_collide[depth].dist > current_dist) scene_collide[depth].dist = current_dist;

        SweptSphereCollideCheckFloor(scene_collide[depth]);

        xVec3AddScaled(valid_dpos, current_dir, scene_collide[depth].dist);

        if (depth >= MAX_COLLISION_DEPTH - 1) {
            dpos = valid_dpos;
            return;
        }

        remaining_dist *= 1.0f - scene_collide[depth].dist / current_dist;

        xVec3 remaining_dpos;
        xVec3SMul(remaining_dpos, original_desired_dir, remaining_dist);

        if (scene_collide[depth].dist > 0.0001f) {
            stuck_collisions = 1;
        } else {
            stuck_collisions++;
        }

        SweptSphereCollideComputeResponse(stuck_collisions, scene_collide, depth, current_dir, remaining_dpos);

        current_dir = remaining_dpos;
        current_dist = normalize(current_dir);

        collisionFlags |= scene_collide[depth].collisionFlags;

        RegisterCollision(scene_collide[depth]);

        xVec3Add(full_initial_disp, initial_disp, valid_dpos);

        if (!CollisionOn())
            break;

        depth++;
    }

    xVec3AddScaled(dpos, valid_dpos, current_dir, current_dist);
}

bool zPlayer::CollisionResponse(const xVec3&, const SphereCollisionResults& scene_collide, xVec3& response_dpos)
{
    xVec3AddScaled(response_dpos, scene_collide.normal, -response_dpos.dot(scene_collide.normal));
    return true;
}

namespace
{
    class depenetrate_callback
    {
        const xSphere* sphere;
        xCollis* coll;
        U8& index;
        U8& start_index;
        U8& end_index;

    public:
        depenetrate_callback(const xSphere& sphere, xCollis* coll, U8& index, U8& start_index, U8& end_index)
            : sphere(&sphere), coll(coll), index(index), start_index(start_index), end_index(end_index) {}

        bool operator()(xEnt& ent)
        {
            if (index >= k_XENT_MAX_COLL)
                return false;
            if (ent.baseType == eBaseTypePlayer || !(ent.chkby & ent.penby & k_XENT_COLLTYPE_PC))
                return true;

            coll[index].flags = k_HIT_CALC_ALL;
            xSphereHitsBound(sphere, &ent.bound, &coll[index]);
            if (!(coll[index].flags & k_HIT_IT))
                return true;
            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                coll[index].flags = k_HIT_CALC_ALL;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
                xSphereHitsModel(sphere, ent.model, &coll[index]);
#else
                xModelInstance* collmod = ent.collModel ? ent.collModel : ent.model;

                xSphereHitsModel(sphere, collmod, &coll[index]);
#endif
                if (!(coll[index].flags & k_HIT_IT))
                    return true;
            }
            if (start_index == end_index) {
                start_index = index;
                end_index = index + 1;
            }
            else if (end_index == index) {
                end_index++;
            }

            index++;

            return true;
        }
    };
} // namespace

void zPlayer::FindStaticCollisions(const xSphere& sphere)
{
    xCollis* coll = &collis->colls[collis->idx];
    coll->flags = k_HIT_CALC_ALL;

    U8 ncolls = xSphereHitsEnv3(&sphere, xglobals->sceneCur->env, coll, k_XENT_MAX_COLL - collis->idx, M_PI_4);
    collis->env_sidx = collis->idx;
    collis->env_eidx = collis->idx = collis->idx + ncolls;

    xBound tempBound;
    tempBound.type = k_XBOUNDTYPE_SPHERE;
    xQuickCullForSphere(&tempBound.qcd, &sphere);
    tempBound.sph = sphere;

    depenetrate_callback static_callback(sphere, collis->colls, collis->idx, collis->stat_sidx, collis->stat_eidx);

    xGridCheckBound(colls_grid, tempBound, tempBound.qcd, static_callback);
    xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, static_callback);

    depenetrate_callback npc_callback(sphere, collis->colls, collis->idx, collis->npc_sidx, collis->npc_eidx);

    xGridCheckBound(npcs_grid, tempBound, tempBound.qcd, npc_callback);
}

bool zPlayer::IsNearLedgeNow() const
{
    if (!IsFloorColliding())
        return false;

    xVec3 pos = frame->mat.pos;
    pos.y += LEDGE_UP_BIAS;

    xVec3 dir = frame->mat.at;
    xVec3SMul(&dir, &dir, LEDGE_FORWARD_BIAS);
    xVec3Add(&pos, &pos, &dir);

    xRay3 ray;
    ray.origin = pos;
    ray.dir.assign(0.0f, -1.0f, 0.0f);
    ray.max_t = LEDGE_UP_BIAS + LEDGE_DOWN_BIAS;
    ray.min_t = 0.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

    xCollis ctc;
    ctc.flags = 0;
    xRayHitsScene(xglobals->sceneCur, &ray, &ctc);
    return (ctc.flags & k_HIT_IT) == 0;
}

#if IN_JUL19 || IN_AUG05
void zPlayer::TranslateMovement()
{
    if (globals.pad0->on & k_XPAD_LEFT) {
        globals.pad0->analog1.x = -globals.player.g.AnalogMax;
    } else if (globals.pad0->on & k_XPAD_RIGHT) {
        globals.pad0->analog1.x = globals.player.g.AnalogMax;
    }

    if (globals.pad0->on & k_XPAD_UP) {
        globals.pad0->analog1.y = -globals.player.g.AnalogMax;
    } else if (globals.pad0->on & k_XPAD_DOWN) {
        globals.pad0->analog1.y = globals.player.g.AnalogMax;
    }
}
#endif

void zPlayer::mblur_setup()
{
    mblur = new (eMemStaticType_0, 0) mblur_data;
    mblur->blur.create();
    mblur_set_default_config();
}

void zPlayer::mblur_reset()
{
    mblur->blur.deactivate();
}

bool zPlayer::mblur_active() const
{
    return mblur->blur.active();
}

bool zPlayer::mblur_activate(F32 lifetime, F32 alpha)
{
    xModelInstance* blur_model = GetLorezModel();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xModelSetLightKit(blur_model, GetHirezModel()->LightKit);
#endif
    if (blur_model == NULL)
        blur_model = model;
    return mblur->blur.activate(lifetime, alpha, mblur->cfg, blur_model);
}

void zPlayer::mblur_deactivate()
{
    mblur->blur.deactivate();
}

void zPlayer::mblur_update(F32)
{
    if (mblur->blur.active()) {
        if (!mblur->blur.visible()) {
            mblur->blur.deactivate();
            return;
        }

        xVec3 center;
        zCombat* combat = zCombatGetFrom(this);
        if (combat)
            center = combat->bounds.nodes[0].sphere.center;
        else
            center = *xEntGetCenter(this);

        if (lorezModel && model != lorezModel) {
            lorezModel->animBound = model->animBound;
            lorezModel->combinedAnimBound = model->combinedAnimBound;
        }

        mblur->blur.move(center);
    }
}

void zPlayer::mblur_set_default_config()
{
    mblur->cfg.flags = 0;
    mblur->cfg.radius = tweak::blur::radius;
    mblur->cfg.color_red = tweak::blur::color_red;
    mblur->cfg.color_green = tweak::blur::color_green;
    mblur->cfg.color_blue = tweak::blur::color_blue;
    mblur->cfg.color_alpha = tweak::blur::color_alpha;
    mblur->cfg.card_dist = tweak::blur::card_dist;
    mblur->cfg.zbias = tweak::blur::zbias;
    mblur->cfg.max_card_renders = tweak::blur::max_card_renders;
    if (mblur->blur.active())
        mblur->blur.set_config(mblur->cfg);
}

void zPlayer::mblur_set_config(F32 radius, F32 color_red, F32 color_green, F32 color_blue, F32 color_alpha, F32 card_dist,
                               F32 zbias, S32 max_card_renders)
{
    mblur->cfg.flags = 0;
    mblur->cfg.radius = radius;
    mblur->cfg.color_red = color_red;
    mblur->cfg.color_green = color_green;
    mblur->cfg.color_blue = color_blue;
    mblur->cfg.color_alpha = color_alpha;
    mblur->cfg.card_dist = card_dist;
    mblur->cfg.zbias = zbias;
    mblur->cfg.max_card_renders = max_card_renders;
    if (mblur->blur.active())
        mblur->blur.set_config(mblur->cfg);
}

void zPlayer::mblur_set_lifetime(F32 value, F32 time)
{
    mblur->blur.set_lifetime(value, time);
}

F32 zPlayer::mblur_get_lifetime_goal() const
{
    return mblur->blur.get_lifetime_goal();
}

void zPlayer::mblur_set_alpha(F32 value, F32 time)
{
    mblur->blur.set_alpha(value, time);
}

F32 zPlayer::mblur_get_alpha_goal() const
{
    return mblur->blur.get_alpha_goal();
}
