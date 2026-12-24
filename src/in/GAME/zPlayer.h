#ifndef ZPLAYER_H
#define ZPLAYER_H

#include "xSndMgr.h"
#include "zEnt.h"
#include "zInteraction.h"
#include "xShadowSimple.h"
#include "xEntDrive.h"
#include "zCombat.h"
#include "xModelBlur.h"

class xOneLinerManager;
struct zPlayer;
struct zSlideCam;
struct xJSPHeader;
struct xClumpCollBSPTriangle;
struct xModelAssetParam;
struct zTurret;
struct zCombatDamageInfo;
struct xSweptSphere;
struct SphereCollisionResults;

namespace zHud
{
    class Incredimeter;
    class BossMeter;
    class FamilyMeter;
} // namespace zHud

// zPlayerGlobals::ControlOff
enum zControlOwner
{
    CONTROL_OWNER_GLOBAL = 0x1,
    CONTROL_OWNER_EVENT = 0x2,
    CONTROL_OWNER_OOB = 0x4,
    CONTROL_OWNER_INTERACTION = 0x8,
    CONTROL_OWNER_TALK_BOX = 0x10,
    CONTROL_OWNER_BLAST_DOORS = 0x20,
    CONTROL_OWNER_FLY_CAM = 0x200,
    CONTROL_OWNER_TURRET = 0x800,
    CONTROL_OWNER_REWARDANIM = 0x1000
};

enum ReticleOrder
{
    ROR_First,
    ROR_Last,
    ROR_None
};

#define ZPLAYER_CUTSCENEREADY 0x8000 // GUESSED NAME

enum jump_state
{
    UP,
    HOLD,
    FALL_START,
    FALL
};

struct jump
{
    virtual bool Check();
    virtual void Begin();
    virtual void Update(F32 dt);
    virtual jump_state State();

    void Init(zPlayer* p, const char* n);
#if IN_JUL19
    void SetButton(U32 button);
#endif
    void StopInfluence();
    void StartBlur();
    void StopBlur();

    zPlayer* player;
    xVec3 direction;
    xVec3 gravity_velocity;
    F32 time;
    F32 y;
    F32 last_y;
    F32 velocity;
    F32 fall_gravity;
    F32 fall_gravity_blend_time;
    F32 fall_gravity_final;
    F32 accelerate_up_time;
    F32 slow_time;
    F32 height;
    F32 time_to_apex;
    F32 fall_start_time;
    F32 minimum_time;
    F32 blurLife;
    F32 blurAlpha;
    F32 blurFadeInTime;
    F32 blurFadeOutTime;
    U32 kButtonJump;
    bool need_button;
    bool stop_button;
    bool camera_track;
    char* name;
};

struct TalkData
{
    S32 anim;
    xSndGroupHandle sndid;
    void* data;
    F32 time;
};

// zPlayer::collisionFlags
static const U32 zPLAYER_COLLISION_ENV = 0x1;
static const U32 zPLAYER_COLLISION_NPC = 0x2;
static const U32 zPLAYER_COLLISION_STATDYN = 0x4; // GUESSED NAME
static const U32 zPLAYER_COLLISION_DASH_TRACK = 0x10;

struct zPlayer : zEnt
{
    static TalkData playerTalkData;
    static const S32 MAX_EXTRA_SPHERES = 5;

#if IN_JUL19
    // GUESSED NAMES
    bool refract;
    bool reflect;
    bool wasRendered;
    bool wasUpdated;
#endif

    bool Get_cutsceneReady() const { return (zPlayerFlags >> 15) & 0x1; }

    void Set_gravityDisabled() { zPlayerFlags |= (1 << 5); }

    void Set_cutsceneReady()
    {
        zPlayerFlags |= ZPLAYER_CUTSCENEREADY;
    }

    void Clear_gravityDisabled() { zPlayerFlags &= ~(1 << 5); }

    bool Get_gravityDisabled() const { return (zPlayerFlags >> 5) & 0x1; }

    zPlayer();
    virtual void Init(xEntAsset* asset);
    virtual void SceneSetup() {}
    virtual void BoundUpdate(xVec3* pos) = 0;
    virtual bool AllowInteraction(zInteraction*) { return true; }
#if IN_JUL19
    virtual void AttackHit() {}
#else
    virtual void AttackHit(bool) {}
#endif
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    virtual xEnt* GetGrabbed() { return NULL; }
#endif
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Render();
#if IN_JUL19
    virtual bool WasRendered() const { return wasRendered; }
#else
    virtual bool WasRendered() const { return Get_wasRendered(); }
#endif
    virtual void HandleEvent(xBase* from, U32 thisEvent, const F32* toParam,
                             xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();
    virtual bool IsDead() const;
    virtual zTurret* GetTurret() const { return NULL; }
    virtual void Exit();
    virtual bool Damage(const zCombatDamageInfo& damageInfo);

    void SetLorezModelID(U32 id) { lorezModelID = id; }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    virtual xEnt* GetCarriedEntity() { return NULL; }
#endif
#if !IN_JUL19
    virtual S32* GetHeadBones() { return NULL; }
#endif
    virtual void PostRenderCleanup() {}
    virtual void RenderCustomUI() {}
    virtual bool CanTakeDamage() const { return false; }
    virtual void LoadCheckPoint() {}
    virtual void StoreCheckPoint() {}

    virtual void SetCamera()
    {
    }

    virtual void RenderEffects() {}
    virtual void SetJump(jump* new_jump);
#if IN_JUL19
    virtual bool GiveHealth(S32) { return false; }
#else
    virtual void GiveHealth(S32, bool) {}
#endif
    virtual void ResetHealth() {}
    virtual bool NeedsHealth() const { return false; }
    virtual const xVec3& GetFloorNormal() const { return floor_normal; }

    bool IsFloorColliding() const { return Get_floor_collision() && CollisionOn(); }
    F32 GetFloorCollideDistance() const { return floor_distance; }

    virtual const xVec3* GetFloorPosition() const { return &floor_pos; }
    virtual const char** GetBoneNames() const { return NULL; }
#if IN_JUL19
    virtual void SetEnemyIsNear(bool) {}
#endif
    virtual bool IsVisible() const { return true; }
    virtual void RenderTransparent(F32 alpha);
    virtual bool NeedsIncrediPower() const { return false; }
    virtual void GiveIncrediPower(S16, bool) {}
    virtual void TakeIncrediPower(F32) {}
    virtual bool IsSwimming() const { return false; }
    virtual void ParseIni();
    virtual void AddStates(xAnimTable*) {}
    virtual void AddTransitions(xAnimTable*) {}

    bool CollisionOn() const { return Get_collisionOn(); }

    virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby);
    virtual void FindStaticCollisions(const xSphere& sphere);
    virtual bool CollisionResponse(const xVec3& current_dir,
                                   const SphereCollisionResults& scene_collide,
                                   xVec3& response_dpos);
    virtual void RegisterCollision(const SphereCollisionResults&)
    {
    }

    virtual bool StayOnGround();
    virtual F32 InitialDepenetrationVelocity();
    virtual void ReactiveAnimationCollided() {}
    virtual xEnt* get_floor_entity() { return NULL; }
    virtual xVec3 get_target();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    virtual F32 GetScreenFadeTime() { return 0.5f; }
    virtual F32 StartScreenFadeAt() { return 0.0f; }
#endif

    S32 GetCollisionSpheres(const xSphere** sphereArray);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    virtual bool IsInteractioning() { return false; }
#endif

    bool Get_floor_collision() const { return (zPlayerFlags >> 2) & 0x1; }
    bool Get_floor_interior() const { return (zPlayerFlags >> 3) & 0x1; }
    bool Get_floor_is_npc() const { return (zPlayerFlags >> 14) & 0x1; }

    bool Get_collisionOn() const { return (zPlayerFlags >> 4) & 0x1; }
    bool Get_wasRendered() const { return (zPlayerFlags >> 10) & 0x1; }

    bool Get_started_death_screen_fade() const { return (zPlayerFlags >> 0) & 0x1; }

#if !IN_JUL19
    virtual void SetEnemyIsNear(bool isit);
#endif

    xEntDrive* GetDrive()
    {
        return &drv;
    }

    void SpeakStart(xSndGroupHandle hSoundGroup, S32 anim);
    void SpeakStop();
    void SpeakUpdate(F32 dt);
    void UseLorezModel(bool useLorez);
    static void zPlayerEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    void Set_started_death_screen_fade() { zPlayerFlags |= (1 << 0); }
    void Set_floor_collision() { zPlayerFlags |= (1 << 2); }
    void Set_floor_interior() { zPlayerFlags |= (1 << 3); }
    void Set_collisionOn() { zPlayerFlags |= (1 << 4); }
    void Set_collision_underneath() { zPlayerFlags |= (1 << 6); }
    void Set_floor_is_npc() { zPlayerFlags |= (1 << 14); }

    void Set_visible(bool bSet) { bSet ? (zPlayerFlags |= (1 << 7)) : (zPlayerFlags &= ~(1 << 7)); }
    void Set_refract(bool bSet) { bSet ? (zPlayerFlags |= (1 << 8)) : (zPlayerFlags &= ~(1 << 8)); }
    void Set_reflect(bool bSet) { bSet ? (zPlayerFlags |= (1 << 9)) : (zPlayerFlags &= ~(1 << 9)); }
    void Set_wasRendered(bool bSet) { bSet ? (zPlayerFlags |= (1 << 10)) : (zPlayerFlags &= ~(1 << 10)); }
    void Set_wasUpdated(bool bSet) { bSet ? (zPlayerFlags |= (1 << 11)) : (zPlayerFlags &= ~(1 << 11)); }
    void Set_nearEnemy(bool bSet) { bSet ? (zPlayerFlags |= (1 << 12)) : (zPlayerFlags &= ~(1 << 12)); }
    void Set_nearEnemyPrevious(bool bSet) { bSet ? (zPlayerFlags |= (1 << 13)) : (zPlayerFlags &= ~(1 << 13)); }

    bool Get_collision_underneath() const { return (zPlayerFlags >> 6) & 0x1; }
    bool Get_visible() const { return (zPlayerFlags >> 7) & 0x1; }
    bool Get_wasUpdated() const { return (zPlayerFlags >> 11) & 0x1; }
    bool Get_nearEnemy() const { return (zPlayerFlags >> 12) & 0x1; }
    bool Get_nearEnemyPrevious() const { return (zPlayerFlags >> 13) & 0x1; }

    void Clear_started_death_screen_fade() { zPlayerFlags &= ~(1 << 0); }
    void Clear_switch_to_slide() { zPlayerFlags &= ~(1 << 1); }
    void Clear_floor_collision() { zPlayerFlags &= ~(1 << 2); }
    void Clear_floor_interior() { zPlayerFlags &= ~(1 << 3); }
    void Clear_collisionOn() { zPlayerFlags &= ~(1 << 4); }
    void Clear_collision_underneath() { zPlayerFlags &= ~(1 << 6); }
    void Clear_floor_is_npc() { zPlayerFlags &= ~(1 << 14); }
    void Clear_cutsceneReady() { zPlayerFlags &= ~(1 << 15); }

    bool IsFalling() const
    {
        return !GetJump() && GetFloorSurface();
    }
    xModelInstance* GetLorezModel() const { return lorezModel; }
    xModelInstance* GetHirezModel() const { return hirezModel; }
    xEnt* GetFloorEntity() const { return floor_entity; }
    U32* GetHitSoundsMap() const { return hitSoundsMap; }

    xSurface* GetFloorSurface() const
    {
        return floor_surface;
    }

    zCombat* GetCombat() const
    {
        return zCombatGetFrom(this);
    }

    zCombat* GetCombat()
    {
        return zCombatGetFrom(this);
    }

    S32 GetCurrentHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->currentHitPoints;
        }
        return 0;
    }

    S32 GetMaximumHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->maximumHitPoints;
        }
        return 0;
    }

    bool IsNearLedge() const
    {
        if (!currentIsNearLedgeValid) {
            currentIsNearLedgeValid = true;
            currentIsNearLedge = IsNearLedgeNow();
        }
        return currentIsNearLedge;
    }

    jump* GetJump() const;

    void InitHitSoundsMap();
    void mblur_setup();
    xVec3 get_bone_world_position(S32 bone);
    void UpdatePlayerDrive(F32 dt);
    void Predict(xVec3* pos, F32 timeIntoFuture, F32 leadFactor, bool useTurn);
    void CollideTrigger(xScene* sc);
    void QuickCullMergeExtraSpheres();
    void GetParameterList(const char* name, F32* value, S32 count, const F32* default_value);
    void CalcAnimSpeed(F32 mag, F32* animspeeds);
    bool mblur_active() const;
    bool mblur_activate(F32 lifetime, F32 alpha);
    void mblur_set_default_config();
    void mblur_set_config(F32 radius, F32 color_red, F32 color_green, F32 color_blue, F32 color_alpha, F32 card_dist,
                          F32 zbias, S32 max_card_renders);
    void mblur_set_lifetime(F32 value, F32 time);
    void mblur_set_alpha(F32 value, F32 time);
    void mblur_deactivate();
    F32 mblur_get_lifetime_goal() const;
    F32 mblur_get_alpha_goal() const;
#if !IN_JUL19
    void Update_MiscDamage(F32);
#endif
    void GetParameter(const char* name, bool* value, bool default_value);
    void GetParameter(const char* name, F32* value, F32 default_value);
    void GetParameter(const char* name, U8* value, U8 default_value);
    void GetParameter(const char* name, S32* value, S32 default_value);
    void GetParameter(const char* name, S16* value, S16 default_value);
    void GetParameter(const char* name, xVec3* value, xVec3 default_value);
    void HeadScaleBeforeRender();
    void Update_Entity(F32 dt);
    void Update_Teeter(F32 dt);
    void Update_PlaySoundInIdleAnim(F32 dt);
    void Update_Prediction(F32 dt);
    void Update_BaseTimers(F32 dt);
    void Update_Fall(F32 dt);
    void Update_PlayerDeathState(F32 dt);
    void ReactiveAnimationCollision();
    void mblur_update(F32);
    ReticleOrder GetReticleOrder(xEnt* ent) const;
    void Render_Reticle(xEnt*);
    void mblur_reset();
    void Collide(xScene*, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void CollideSettle(bool on_ground_last_frame, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void AdjustDepenetration(xVec3& depenetration, F32 dt);
#if IN_JUL19
    void ComputeDepenetration(const xSphere** spheres, S32 num_spheres, F32, const xVec3 initial_disp, xVec3& dpos);
#else
    void ComputeDepenetration(const xSphere** spheres, S32 num_spheres, const xVec3 initial_disp, xVec3& dpos);
#endif
    bool FindShortestCollision(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, const xVec3& dir, F32 dist, SphereCollisionResults& results);
    void SweptSphereCollideCheckFloor(SphereCollisionResults& scene_collide);
    void SweptSphereCollideComputeResponse(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, const xVec3& current_dir, xVec3& remaining_dpos);
    void SweptSphereCollide(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, xVec3& dpos);
    bool IsNearLedgeNow() const;
#if IN_JUL19
    void CollisionOnOff(bool off);
#endif
    void TranslateMovement();
    xAnimTable* CreateAnimTable();

    struct mblur_data
    {
        xModelBlur::config_data cfg;
        xModelBlur blur;
    };

    xVec3 trigLastFramePos;
    xOneLinerManager* pOneLinerSys;
#if IN_JUL19
    F32 chronosTimer; // GUESSED NAME
    F32 unkF8;
#endif
    zHud::Incredimeter* pIncredimeter;
    zHud::BossMeter* pBossMeter;
    zHud::FamilyMeter* pFamilyMeter;
    xScene* sc;
    xLightKit* lightKit;
    xMat4x3 lastmat;
    S32 brain_id;
#if IN_JUL19
    U32 visible; // GUESSED NAME
#endif
    xVec3 lastDeltaPos;
    F32 update_dt;
    F32 last_update_dt;
    xVec3 update_motion;
    xVec3 previous_position;
    jump* currentJump;
    xVec3 predictRotate;
    xVec3 predictTranslate;
    F32 predictAngV;
    xVec3 predictCurrDir;
    F32 predictCurrVel;
    zSlideCam* slideCam;
    xJSPHeader* floor_jsp;
    xClumpCollBSPTriangle* floor_bspTriangle;
    xVec3 floorNorm;
    S32 slope;
    F32 floor_collision_timer;
    F32 floor_distance;
    xEnt* floor_entity;
    U32 floor_oid;
    xSurface* floor_surface;
    xVec3 floor_pos;
    xVec3 floor_normal;
    xSphere extraSpheres[MAX_EXTRA_SPHERES];
    S32 numExtraSpheres;
    U32 collisionFlags;
    mutable bool currentIsNearLedge;
    mutable bool currentIsNearLedgeValid;
    F32 depenetration_velocity;
    F32 fallingTime;
#if !IN_JUL19
    F32 idleAnimationTimer;
#endif
    xEntShadow entShadow_embedded;
    xShadowSimpleCache simpShadow_embedded;
    U32 loaded_assetid;
    xEntDrive drv;
    F32 floorDist[4];
    F32 floorTimer[4];
    xVec3 floorSupp[4];
    U16 parametersSize;
    xModelAssetParam* parameters;
    xEnt* reticleTarget;
    RpAtomic* reticleModel;
    F32 reticleRot;
    F32 reticleAlpha;
    xMat4x3 reticleMat;
#if IN_JUL19
    U8 unk4B0[4];
#endif
    F32 deathTimer;
#if !IN_JUL19
    bool deathStartedAnim;
#endif
    F32 idleSoundTimer;
    U32 oldSlidePen;
    S32 zPlayerFlags;
    F32 collision_underneath_height;
    F32 collision_underneath_time;
    mblur_data* mblur;
    U32* hitSoundsMap;
    U32 lorezModelID;
    xModelInstance* lorezModel;
    xModelInstance* hirezModel;
};

#endif
