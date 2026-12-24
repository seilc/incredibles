#ifndef ZUI_H
#define ZUI_H

#include "xBase.h"
#include "xColor.h"
#include "zUIAsset.h"
#include "zUICustom.h"
#include "zUIMotion.h"

struct zUIMotionAsset;

class zUI : public xBase
{
public:
    struct State
    {
        F32 x;
        F32 y;
        F32 width;
        F32 height;
        xColor color;
        U8 brightness;
        U8 pad[3];
    };

    const zUIAsset* asset;
    State current;
    State startMovement;
    F32 z;
    zUIMotionAsset* selectedMotion;
    zUIMotionAsset* unselectedMotion;
    zUICustom* custom;
    bool visible;
    bool focus;
    bool lastFocus;
    bool selected;
    bool brighten;
    bool hdrPass;
    bool locked;
#if !IN_AUG05 && !IN_AUG10
    bool forcepreupdate;
#endif

    zUIAsset* GetAsset() const { return (zUIAsset*)asset; }

    virtual U32 GetSortKey() const = 0;
    virtual bool Blends() const;
#if !IN_JUL19 && !IN_AUG05
    virtual bool IsUIText() { return false; }
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    virtual bool IsForcePreUpdate() { return forcepreupdate; }
#endif
    virtual void DoInit();
    virtual void DoSetup();
    virtual void DoReset();
    virtual void DoResetMotion();
    virtual void DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void DoRender() const = 0;
    virtual void DoUpdate(F32 dt);
    virtual void DoExit();
    virtual void DoInitMotion();
    virtual void DoApplyMotionFrame(const zUIMotionFrame* frame);

    void Init()
    {
        DoInit();
        if (custom)
            custom->Init();
    }

    void Setup()
    {
        DoSetup();
        if (custom) {
            custom->Setup();
        }
    }

    void Reset()
    {
        DoReset();
        if (custom)
            custom->Reset();
    }

    void ResetMotion()
    {
        DoResetMotion();
        if (custom)
            custom->ResetMotion();
    }

    void HandleEvent(xBase* from, U32 toEvent, const F32* toParam = NULL, xBase* toParamWidget = NULL, U32 toParamWidgetID = 0)
    {
        if (!custom || custom->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID)) {
            DoHandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        }
    }

    void Render() const
    {
        if (custom) {
            if (!custom->PreRender()) {
                return;
            }
        }
        DoRender();
        if (custom) {
            custom->PostRender();
        }
    }

    void Update(F32 dt)
    {
        if (custom) {
            custom->PreUpdate(dt);
        }
        DoUpdate(dt);
        if (custom) {
            custom->PostUpdate(dt);
        }
    }

    void Exit()
    {
        if (custom) {
            custom->Exit();
        }
        DoExit();
    }

#if IN_JUL19
    void Signal(zUI* from, U32 event);
#else
    void Signal(xBase* from, U32 event);
#endif
    void Signal(U32 event)
    {
        Signal(this, event);
    }

    void InitMotion()
    {
        if (custom)
            custom->PreInitMotion();
        DoInitMotion();
        if (custom)
            custom->PostInitMotion();
    }

    void ApplyMotionFrame(const zUIMotionFrame* frame)
    {
        if (custom) {
            zUIMotionFrame newFrame = *frame;
            custom->PreApplyMotionFrame(&newFrame);
            DoApplyMotionFrame(&newFrame);
            custom->PostApplyMotionFrame(&newFrame);
        } else
            DoApplyMotionFrame(frame);
    }

    void StopMotion();
    void RunMotion(zUIMotionAsset* asset, bool loop, bool reset);
    F32 CalcAcceleratedDistance(F32, F32 totalDistance, F32 startTime, F32 endTime, F32 accelTime, F32 decelTime);
    void ApplyMotion();
    void AutoMenu(U32 zUIAsset::*item, U32 event);
    virtual void FocusOn();
    virtual void FocusOff();
    virtual void Select();
    virtual void Unselect();
    virtual void Visible();
    virtual void Invisible();

    static bool bAllowInput;

private:
    zUIMotionAsset* motion;
    F32 motionTime;
    bool motionFiredEvent;
    bool motionLoop;
};

void zUI_Init(zUI* text, zUIAsset* asset);
void* zUIAllocStaticMemory(U32 size);

// GUESSED NAMES
typedef void* (*zUICustomStaticAllocator)(U32, void*);
typedef void (*zUICustomSignalHandler)(zUI*, U32, U32, const F32*, xBase*, U32, void*);

void zUISetCustomStaticAllocator(zUICustomStaticAllocator allocator, void* user);
void zUISetCustomSignalHandler(zUICustomSignalHandler handler, void* user);

#endif
