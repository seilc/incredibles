#ifndef ZUIBOX_H
#define ZUIBOX_H

#include "zUI.h"
#include "zUIBoxAsset.h"
#include "xTextureManager.h"

class zUIBox : public zUI
{
public:
    zUIBoxAsset* GetAsset() const { return (zUIBoxAsset*)zUI::GetAsset(); }

    virtual U32 GetSortKey() const { return GetAsset()->id; }

    void SetTexture(S32 part, U32 id, bool clearPrev = false) { textures[part].Reference(id, clearPrev); }

    virtual void DoInit();
    virtual void DoReset();
    virtual void DoResetMotion();
    virtual void DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void DoApplyMotionFrame(const zUIMotionFrame* frame);
    virtual void DoRender() const;

    void RenderPart(S32 p, F32 x1, F32 y1, F32 x2, F32 y2, F32 uScale, F32 vScale, F32 rotation, F32 xPivot, F32 yPivot) const;
    void RefreshTextures();

private:
    mutable xTextureHandle textures[9];
    F32 curRotation;
};

void zUIBox_Init(xBase& data, xDynAsset& asset, size_t);
void zUIBox_Init(zUIBox* uibox, zUIBoxAsset* asset);

#endif
