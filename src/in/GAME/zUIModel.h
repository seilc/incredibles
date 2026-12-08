#ifndef ZUIMODEL_H
#define ZUIMODEL_H

#include "zUI.h"
#include "zUIModelAsset.h"

struct xModelInstance;
struct xAnimTable;
struct xSurface;

class zUIModel : public zUI
{
public:
    virtual U32 GetSortKey() const { return GetAsset()->model; }

    zUIModelAsset* GetAsset() const { return (zUIModelAsset*)zUI::GetAsset(); }

    virtual void DoInit();
    virtual void DoReset();
    virtual void DoRender() const;
    virtual void DoUpdate(F32 dt);
    virtual void DoExit();
    virtual void DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

private:
    void InitModel();

    xModelInstance* model;
    xAnimTable* atbl;
    xSurface* surf;
};

void zUIModel_Init(xBase& data, xDynAsset& asset, size_t);
void zUIModel_Init(zUIModel* model, zUIModelAsset* asset);

#endif
