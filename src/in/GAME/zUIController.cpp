#include "xCommon.h"
#include "zUIController.h"

#include <new>

void zUIController::DoInit()
{
    zUI::DoInit();
    if (linkCount > 0)
        link = (xLinkAsset*)(GetAsset() + 1);
}

void zUIController::DoRender() const
{
}

void zUIController_Init(xBase& data, xDynAsset& asset, size_t)
{
    zUIController_Init((zUIController*)&data, (zUIControllerAsset*)&asset);
}

void zUIController_Init(zUIController* ui, zUIControllerAsset* asset)
{
    new (ui) zUIController();
    zUI_Init(ui, asset);
}
