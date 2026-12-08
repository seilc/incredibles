#ifndef ZPLAYER_H
#define ZPLAYER_H

#include "zEnt.h"
#include "zInteraction.h"
#include "xShadowSimple.h"
#include "xEntDrive.h"
#include "xOneLinerManager.h"

struct zPlayer;
struct zSlideCam;
struct xJSPHeader;
struct xClumpCollBSPTriangle;
struct xModelAssetParam;
struct mblur_data;
struct zTurret;
struct zCombatDamageInfo;
struct xSweptSphere;
struct SphereCollisionResults;

namespace zHud
{
    struct Incredimeter;
    struct BossMeter;
    class FamilyMeter;
} // namespace zHud

#define ZPLAYER_CUTSCENEREADY 0x8000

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

struct zPlayer : zEnt
{
    bool Get_cutsceneReady() const;

    void Set_gravityDisabled() { zPlayerFlags |= (1 << 5); }

    void Set_cutsceneReady()
    {
        zPlayerFlags |= ZPLAYER_CUTSCENEREADY;
    }

    void Clear_gravityDisabled() { zPlayerFlags &= ~(1 << 5); }

    void Clear_cutsceneReady();

    virtual void Init(xEntAsset* asset);
    virtual void SceneSetup();
    virtual void BoundUpdate(xVec3* pos) = 0;
    virtual bool AllowInteraction(zInteraction*);
    virtual void AttackHit(bool hitEnv);
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Render();
    virtual bool WasRendered() const;
    virtual void HandleEvent(xBase* from, U32 thisEvent, const F32* toParam,
                             xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();
    virtual bool IsDead() const;
    virtual zTurret* GetTurret() const;
    virtual void Exit();
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    virtual xEnt* GetCarriedEntity();
    virtual S32* GetHeadBones();
    virtual void PostRenderCleanup();
    virtual void RenderCustomUI();
    virtual bool CanTakeDamage() const;
    virtual void LoadCheckPoint();
    virtual void StoreCheckPoint();

    virtual void SetCamera()
    {
    }

    virtual void RenderEffects();
    virtual void SetJump(jump* new_jump);
    virtual void GiveHealth(S32 hitPoints, bool from_pickup);
    virtual void ResetHealth();
    virtual bool NeedsHealth() const;
    virtual xVec3& GetFloorNormal() const;

    bool IsFloorColliding() const { return Get_floor_collision() && CollisionOn(); }

    virtual xVec3* GetFloorPosition() const;
    virtual const char** GetBoneNames() const;
    virtual bool IsVisible() const;
    virtual void RenderTransparent(F32 alpha);
    virtual bool NeedsIncrediPower() const;
    virtual void GiveIncrediPower(S16 amount, bool from_pickup);
    virtual void TakeIncrediPower(F32 points);
    virtual bool IsSwimming() const;
    virtual void ParseIni();
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);

    bool CollisionOn() const { return Get_collisionOn(); }

    virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby);
    virtual void FindStaticCollisions(const xSphere& sphere);
    virtual bool CollisionResponse(const xVec3& current_dir,
                                   const SphereCollisionResults& scene_collide,
                                   xVec3& response_dpos);
    virtual void RegisterCollision(const SphereCollisionResults& scene_collide);
    virtual bool StayOnGround();
    virtual F32 InitialDepenetrationVelocity();
    virtual void ReactiveAnimationCollided();
    virtual xEnt* get_floor_entity();
    virtual xVec3 get_target();
    virtual F32 GetScreenFadeTime();
    virtual F32 StartScreenFadeAt();

    S32 GetCollisionSpheres(const xSphere** sphereArray);

    virtual bool IsInteractioning();

    bool Get_floor_collision() const { return (zPlayerFlags >> 2) & 0x1; }

    bool Get_collisionOn() const { return (zPlayerFlags >> 4) & 0x1; }

    bool Get_started_death_screen_fade() const { return (zPlayerFlags >> 0) & 0x1; }

    virtual void SetEnemyIsNear(bool isit);

    xEntDrive* GetDrive()
    {
        return &drv;
    }

    static const S32 MAX_EXTRA_SPHERES = 5;

    xVec3 trigLastFramePos;
    xOneLinerManager* pOneLinerSys;
    zHud::Incredimeter* pIncredimeter;
    zHud::BossMeter* pBossMeter;
    zHud::FamilyMeter* pFamilyMeter;
    xScene* sc;
    xLightKit* lightKit;
    xMat4x3 lastmat;
    S32 brain_id;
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
    U8 currentIsNearLedge;
    U8 currentIsNearLedgeValid;
    F32 depenetration_velocity;
    F32 fallingTime;
    F32 idleAnimationTimer;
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
    F32 deathTimer;
    U8 deathStartedAnim;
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