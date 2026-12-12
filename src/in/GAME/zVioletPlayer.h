#ifndef ZVIOLETPLAYER_H
#define ZVIOLETPLAYER_H

#include "zCommonPlayer.h"
#include "zUIIncredibles.h"

struct zVioletPlayer : zCommonPlayer
{
    enum
    {
        eVisible,
        eTurningInvisible,
        eInvisible
    } invisState;
    F32 invisPower;
    F32 invisTimer;
    F32 alpha;
    F32 destAlpha;
    F32 turnInvisTime;
    bool isDead;
    xModelInstance* invisimodel;

#if !IN_JUL19
    virtual S32* GetHeadBones();
#endif
    virtual void Init(xEntAsset* asset);
    virtual void SceneSetup();
    virtual void ParseIni();
    virtual void Exit();
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual F32 GetHierarchyMasterRadius() const;
    virtual void Reset();
    virtual void BoundUpdate(xVec3* pos);
    virtual void Update(F32 dt);
    virtual void Render();
#if IN_JUL19
    virtual bool IsVisible() const { return invisState == eVisible; }
#else
    virtual bool IsVisible() const;
#endif
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);
    virtual void ReactiveAnimationCollided();
    void SetupInvisibility();
    void DestroyInvisibility();
    void UpdateInvisibility(F32);
    void RenderInvisibility(); // UNUSED

    virtual bool IsDead() const { return isDead; }

    virtual void GiveIncrediPower(S16 amount, bool)
    {
#if !IN_JUL19
        stats::add("IncrediPoints", MIN(amount, 100 - invisPower));
#endif
        invisPower += amount / 100.0f;
    }

    virtual bool NeedsIncrediPower() const { return invisPower < 1.0f; }
    virtual S16 GetCurrentIncrediPower() const { return 100.0f * invisPower; }
};

#endif
