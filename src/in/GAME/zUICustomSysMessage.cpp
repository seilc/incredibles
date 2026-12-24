#include "xCommon.h"
#include "zUICustomSysMessage.h"

#include "zScene.h"
#include "zGlobals.h"
#include "zEvent.h"
#include "xTextAsset.h"

enum enVERIFY_CONTENT
{
    VERIFY_IDLE,
    VERIFY_SCENE,
    VERIFY_PLAYER
};

enum enREMOVE_CONTENT
{
    REMOVE_IDLE,
    REMOVE_SCENE,
    REMOVE_PLAYER
};

enum enLOCAL_CONTENT
{
    LOCAL_IDLE,
    LOCAL_SCENE,
    LOCAL_PLAYER
};

bool gDontAutoMenu = false;
bool gSysMessageManager_active = false;
zUI* pSysMessageManager = NULL;
zUICustom* pSysMessageManager_Custom = NULL;
enVERIFY_CONTENT g_current_content_verify;
enREMOVE_CONTENT g_current_content_remove;
enLOCAL_CONTENT g_current_content_local;
char buff_final[256];

zUICustomSysMessageManager::zUICustomSysMessageManager(zUI* ui) : zUICustom(ui)
{
    pSysMessageManager = ui;
    pSysMessageManager_Custom = this;
    cb_function = NULL;
    toCBParams[0] = toCBParams[1] = toCBParams[2] = toCBParams[3] = 0.0f;
    toCBParamWidget = NULL;
    toCBParamWidgetID = 0;
#if !IN_JUL19
    toCBto = NULL;
#endif
}

void zUICustomSysMessageManager::Init()
{
    zSceneFindObject(ui->asset->customWidget);

    itemOk = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG OK TEXT"));
    itemNo = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG NO TEXT"));
    itemYes = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG YES TEXT"));
    itemMsg = (zUIText*)zSceneFindObject(xStrHash("UI SYS MSG TEXT"));
}

#if !IN_JUL19
bool zUICustomSysMessageManager::IsSignalAllowed(U32 toEvent)
{
    switch (toEvent) {
    case eEventPadPressTriangle:
        if (itemOk->focus)
            return false;
    }
    return true;
}
#endif

bool zUICustomSysMessageManager::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);

    switch (toEvent) {
#if !IN_JUL19
    case eEventUISignalActivateScreen:
        itemOk->visible = false;
        break;
#endif
    case eEventUISetMotion:
        break;
    case eEventUISysMessageWaitResponse:
    case eEventUISysMessageWaitConfirm:
        fromUI = (zUI*)from;
        gSysMessageManager_active = true;
        fromUI->focus = false;
        if (toParamWidgetID)
            itemMsg->SetText(xTextFindString(toParamWidgetID));
        break;
    case eEventPadPressX:
        if ((itemOk->focus || itemYes->focus) && cb_function) {
#if IN_JUL19
            cb_function(NULL, NULL, toCBEvent, toCBParams, toCBParamWidget, toCBParamWidgetID);
#else
#if !IN_AUG05 && !IN_AUG10
            fromUI->HandleEvent(ui, eEventUISysMessageActionConfirmed);
#endif
            cb_function(from, toCBto, toCBEvent, toCBParams, toCBParamWidget, toCBParamWidgetID);
#endif
        }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (!itemOk->focus && !itemYes->focus) {
            fromUI->HandleEvent(ui, eEventUISysMessageActionDeclined);
        }
#endif
    case eEventUIMotionFinishedOut:
    case eEventPadPressTriangle:
        gSysMessageManager_active = false;
        globals.pad0->pressed = 0;

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (toEvent == eEventPadPressTriangle) {
            fromUI->HandleEvent(ui, eEventUISysMessageActionDeclined);
        }
#endif

        fromUI->focus = true;
        fromUI->visible = true;
        fromUI->selected = true;
        itemYes->visible = false;
        itemNo->visible = false;
        itemMsg->visible = false;
        itemOk->visible = false;

#if IN_RETAIL
        itemYes->focus = false;
        itemNo->focus = false;
        itemMsg->focus = false;
        itemOk->focus = false;
#endif

        break;
    }
    return true;
}

#if !IN_JUL19
void zUICustomSysMessageManager::ShowSystemMessage(xBaseEventCallback cb, U32, U32 _toCBEvent, const F32* _toCBParams, xBase* _toCBto, xBase* _toCBParamWidget, U32 _toCBParamWidgetID, const char* sys_message)
{
    cb_function = cb;
    toCBEvent = _toCBEvent;
    toCBParams[0] = _toCBParams[0];
    toCBParams[1] = _toCBParams[1];
    toCBParams[2] = _toCBParams[2];
    toCBParams[3] = _toCBParams[3];
    toCBto = _toCBto;
    toCBParamWidget = _toCBParamWidget;
    toCBParamWidgetID = _toCBParamWidgetID;
    itemMsg->SetText(sys_message);
}
#endif
