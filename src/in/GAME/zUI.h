#ifndef ZUI_H
#define ZUI_H

#include "xDynAsset.h"
#include "xColor.h"
#include "zUIAsset.h"
#include "zUICustom.h"

struct zUIMotionAsset;

struct zUIMotionFrame
{
    F32 offsetX;
    F32 offsetY;
    F32 scaleX;
    F32 scaleY;
    F32 centerScaleX;
    F32 centerScaleY;
    F32 textScaleX;
    F32 textScaleY;
    F32 rotation;
    F32 offsetU;
    F32 offsetV;
    xColor color;
    U8 brightness;
};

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
    bool forcepreupdate;

    zUI();

    zUIAsset* GetAsset() const { return (zUIAsset*)asset; }
    void HandleEvent(xBase* from, U32 toEvent, const F32* toParam = NULL, xBase* toParamWidget = NULL, U32 toParamWidgetID = 0);
    void Signal(xBase* from, U32 event);
    void Signal(U32 event);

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

    virtual U32 GetSortKey() const = 0;
    virtual bool Blends() const;
    virtual bool IsUIText() { return false; }
    virtual bool IsForcePreUpdate() { return forcepreupdate; }
    virtual void DoInit();
    virtual void DoSetup();
    virtual void DoReset();
    virtual void DoResetMotion();
    virtual void DoHandleEvent(xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                               U32);
    virtual void DoRender() const = 0;
    virtual void DoUpdate(F32 dt);
    virtual void DoExit();
    virtual void DoInitMotion();
    virtual void DoApplyMotionFrame(const zUIMotionFrame* frame);
    void AutoMenu(U32 zUIAsset::*item, U32 event);
    virtual void FocusOn();
    virtual void FocusOff();
    virtual void Select();
    virtual void Unselect();
    virtual void Visible();
    virtual void Invisible();

private:
    zUIMotionAsset* motion;
    F32 motionTime;
    bool motionFiredEvent;
    bool motionLoop;
};

typedef void* (*zUICustomStaticAllocator)(U32 size, void* user);
typedef void (*zUICustomSignalHandler)(zUI* from, U32 dest, U32 event, const F32* param,
                                       xBase* paramWidget, U32 paramWidgetID, void* user);

void zUI_Init(zUI* text, zUIAsset* asset);
void* zUIAllocStaticMemory(U32 size);
void zUISetCustomStaticAllocator(zUICustomStaticAllocator allocator, void* user);
void zUISetCustomSignalHandler(zUICustomSignalHandler handler, void* user);

#endif