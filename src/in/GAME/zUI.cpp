#include "xCommon.h"
#include "zUI.h"

#include "xEvent.h"
#include "xFont.h"
#include "xMath.h"
#include "xMemory.h"
#include "xPad.h"
#include "xTRC.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zUICustomSysMessage.h"
#include "zUIMgr.h"
#include "zUIMotionAsset.h"
#include "zUIMotionCmdAsset.h"

bool zUI::bAllowInput = true;

namespace
{
    void UIEventHandler(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
    {
        ((zUI*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    zUICustomStaticAllocator staticAllocator;
    void* staticUser;
    zUICustomSignalHandler signalHandler;
    void* signalUser;
} // namespace

void zUI_Init(zUI* text, zUIAsset* asset)
{
    xBaseInit(text, asset);

    text->asset = asset;
    text->eventFunc = UIEventHandler;

    if (asset->custom) {
        text->custom = zUICustomAllocate(asset->custom, text);
    }
    text->Init();
    text->Reset();
}

bool zUI::Blends() const
{
    return true;
}

#if IN_JUL19
void zUI::Signal(zUI* from, U32 event)
#else
void zUI::Signal(xBase* from, U32 event)
#endif
{
#if IN_JUL19
    if (gSysMessageManager_active && pSysMessageManager != this) {
        return;
    }
#else
    if (gSysMessageManager_active &&
        ((pSysMessageManager != this && !pSysMessageManager_Custom->IsSystem(this)) ||
         (pSysMessageManager == this && !pSysMessageManager_Custom->IsSignalAllowed(event)))) {
        return;
    }
#endif

    if (custom && !custom->HandleEvent(from, event, NULL, NULL, 0)) {
        return;
    }
    if (!signalHandler) {
        for (S32 i = 0; i < linkCount; i++)
            if (link[i].srcEvent == (U16)event) {
                xBase* dest = zSceneFindObject(link[i].dstAssetID);
                if (dest) {
                    xBase* base = NULL;
                    if (link[i].paramWidgetAssetID) {
                        base = zSceneFindObject(link[i].paramWidgetAssetID);
                        if (!base)
                            base = (xBase*)xSTFindAsset(link[i].paramWidgetAssetID);
                    }
                    zEntEvent(from, dest, link[i].dstEvent, link[i].param, base, link[i].paramWidgetAssetID);
                }
            }
    } else {
        for (S32 i = 0; i < linkCount; i++)
            if (event == link[i].srcEvent) {
                xBase* base = NULL;
                if (link[i].paramWidgetAssetID)
                    base = (xBase*)xSTFindAsset(link[i].paramWidgetAssetID);
                zUI* uiFrom = (zUI*)from;
                signalHandler(uiFrom, link[i].dstAssetID, link[i].dstEvent, link[i].param, base, link[i].paramWidgetAssetID, signalUser);
            }
    }
}

void zUI::DoInit()
{
    selectedMotion = GetAsset()->selectedMotion == 0 ? NULL : (zUIMotionAsset*)xSTFindAsset(GetAsset()->selectedMotion);
    unselectedMotion = GetAsset()->unselectedMotion == 0 ? NULL : (zUIMotionAsset*)xSTFindAsset(GetAsset()->unselectedMotion);
    hdrPass = false;
    locked = false;
    forcepreupdate = false;
}

void zUI::DoSetup()
{
}

void zUI::DoReset()
{
    ResetMotion();
    z = asset->z;
    visible = GetAsset()->flags & k_ZUIASSET_VISIBLE;
    focus = GetAsset()->flags & k_ZUIASSET_FOCUS;
    selected = GetAsset()->flags & k_ZUIASSET_SELECTED;
    brighten = GetAsset()->flags & k_ZUIASSET_BRIGHTEN;
}

void zUI::DoResetMotion()
{
    current.x = asset->x;
    current.y = asset->y;
    current.width = asset->width;
    current.height = asset->height;
    current.color = *(xColor*)&asset->color;
    current.brightness = asset->brightness;
    motion = NULL;
    motionTime = 0.0f;
    motionFiredEvent = false;
}

void zUI::DoHandleEvent(xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventEnable:
        xBaseEnable(this);
        break;
    case eEventDisable:
        xBaseDisable(this);
        break;
    case eEventUIFocusOn:
        FocusOn();
        break;
    case eEventUIFocusOn_Select:
        FocusOn();
        Select();
        Signal(eEventUIFocusOn);
        Signal(eEventUISelect);
        break;
    case eEventUIFocusOff:
        FocusOff();
        break;
    case eEventUIFocusOff_Unselect:
        FocusOff();
        Unselect();
        Signal(eEventUIFocusOff);
        Signal(eEventUIUnselect);
        break;
    case eEventUIVisible_FocusOn_Select:
        Visible();
        FocusOn();
        Select();
        Signal(eEventVisible);
        Signal(eEventUIFocusOn);
        Signal(eEventUISelect);
        break;
    case eEventUIFocusOff_Unselect_Invisible:
        FocusOff();
        Unselect();
        Invisible();
        Signal(eEventUIFocusOff);
        Signal(eEventUIUnselect);
        Signal(eEventInvisible);
        break;
    case eEventVisible:
        Visible();
        break;
    case eEventInvisible:
        Invisible();
        break;
#if !IN_JUL19
    case eEventUIFlipVisibility:
        if (visible) {
            Invisible();
            Signal(eEventInvisible);
        } else {
            Visible();
            Signal(eEventVisible);
        }
        break;
#endif
    case eEventUIReset:
        Reset();
        break;
    case eEventUIResetMotion:
        ResetMotion();
        break;
    case eEventUISelect:
        Select();
        break;
    case eEventUIUnselect:
        Unselect();
        break;
    case eEventUISetMotion:
        if (toParamWidget)
            RunMotion((zUIMotionAsset*)toParamWidget, toParam && toParam[0] != 0.0f, toParam && toParam[1] != 0.0f);
        else
            StopMotion();
        break;
    case eEventUIBrighten:
        brighten = true;
        break;
    case eEventUIUnbrighten:
        brighten = false;
        break;
    }
}

void zUI::DoUpdate(F32 dt)
{
#if IN_JUL19
    if (bAllowInput) {
#else
    if (bAllowInput || gTrcPad[0].state != TRC_PadInserted) {
#endif
        if (lastFocus || GetAsset()->flags & k_ZUIASSET_ALWAYS_INPUT) {
            xPad* pad = globals.pad0;
            if (gTrcPad[0].state == TRC_PadInserted) {
#if !IN_JUL19
                xRegion region = xSTGetLocalizationEnum();
#endif

                bool pressedDirection = false;
                if (pad->pressed & k_XPAD_UP) {
                    Signal(eEventPadPressUp);
                    pressedDirection = true;
                }
                else if (pad->pressed & k_XPAD_DOWN) {
                    Signal(eEventPadPressDown);
                    pressedDirection = true;
                }

                if (pad->pressed & k_XPAD_LEFT) {
                    Signal(eEventPadPressLeft);
                    pressedDirection = true;
                }
                else if (pad->pressed & k_XPAD_RIGHT) {
                    Signal(eEventPadPressRight);
                    pressedDirection = true;
                }

#if IN_JUL19
                if (pad->pressed & k_XPAD_START) {
                    Signal(eEventPadPressStart);
                    xTRCClearPadMsg();
                }
                if (pad->pressed & k_XPAD_SELECT) {
                    Signal(eEventPadPressSelect);
                }
                if (pad->pressed & k_XPAD_L1) {
                    Signal(eEventPadPressL1);
                }
                if (pad->pressed & k_XPAD_L2) {
                    Signal(eEventPadPressL2);
                }
                if (pad->pressed & k_XPAD_R1) {
                    Signal(eEventPadPressR1);
                }
                if (pad->pressed & k_XPAD_R2) {
                    Signal(eEventPadPressR2);
                }
                if (pad->pressed & k_XPAD_A) {
                    Signal(eEventPadPressX);
                }
                if (pad->pressed & k_XPAD_B) {
                    Signal(eEventPadPressO);
                }
                if (pad->pressed & k_XPAD_D) {
                    Signal(eEventPadPressTriangle);
                }
                if (pad->pressed & k_XPAD_C) {
                    Signal(eEventPadPressSquare);
                }
                if (pad->pressed & k_XPAD_E) {
                    Signal(eEventPadPressE);
                }
#else
                if (!pressedDirection) {
                    if (pad->pressed & k_XPAD_START) {
                        Signal(eEventPadPressStart);
                        xTRCClearPadMsg();
                    } else if (pad->pressed & k_XPAD_A) {
                        Signal(eEventPadPressX);
                    } else if (pad->pressed & k_XPAD_B) {
                        Signal(eEventPadPressO);
                    } else if (pad->pressed & k_XPAD_D) {
                        Signal(eEventPadPressTriangle);
                    } else if (pad->pressed & k_XPAD_C) {
                        Signal(eEventPadPressSquare);
                    } else if (pad->pressed & k_XPAD_E) {
                        Signal(eEventPadPressE);
                    } else if (pad->pressed & k_XPAD_SELECT) {
                        Signal(eEventPadPressSelect);
                    } else if (pad->pressed & k_XPAD_L1) {
                        Signal(eEventPadPressL1);
                    } else if (pad->pressed & k_XPAD_L2) {
                        Signal(eEventPadPressL2);
                    } else if (pad->pressed & k_XPAD_R1) {
                        Signal(eEventPadPressR1);
                    } else if (pad->pressed & k_XPAD_R2) {
                        Signal(eEventPadPressR2);
                    }
                }
#endif

                if (GetAsset()->flags & k_ZUIASSET_AUTO_MENU) {
                    if (pad->pressed & k_XPAD_UP) {
                        AutoMenu(&zUIAsset::autoMenuUp, eEventUIAutoMenuRunUp);
                    } else if (pad->pressed & k_XPAD_DOWN) {
                        AutoMenu(&zUIAsset::autoMenuDown, eEventUIAutoMenuRunDown);
                    }

                    if (pad->pressed & k_XPAD_LEFT) {
                        AutoMenu(&zUIAsset::autoMenuLeft, eEventUIAutoMenuRunLeft);
                    } else if (pad->pressed & k_XPAD_RIGHT) {
                        AutoMenu(&zUIAsset::autoMenuRight, eEventUIAutoMenuRunRight);
                    }
                }
            }
        }
#if IN_JUL19
        if (visible && motion) {
            motionTime += dt;
            ApplyMotion();
        }
    }
#else
    }

    if (visible && motion) {
        motionTime += dt;
        ApplyMotion();
    }
#endif
}

void zUI::DoExit()
{
}

void zUI::StopMotion()
{
    if (motion) {
        motionTime = motion->totalTime;
        ApplyMotion();
    }

    motionTime = 0.0f;
    motion = NULL;
}

void zUI::RunMotion(zUIMotionAsset* asset, bool loop, bool reset)
{
    if (reset)
        ResetMotion();
    else if (motion) {
        motionLoop = false;
        motionTime = motion->totalTime;
        ApplyMotion();
    }

    InitMotion();

    motionTime = 0.0f;
    motion = asset;
    motionFiredEvent = false;
    motionLoop = loop;

    ApplyMotion();
}

F32 zUI::CalcAcceleratedDistance(F32, F32 totalDistance, F32 startTime, F32 endTime, F32 accelTime, F32 decelTime)
{
    F32 timePassed = motionTime - startTime;
    F32 timeLength = endTime - startTime;
    F32 topVelocity = totalDistance / (timeLength - 0.5f * (accelTime + decelTime));
    F32 curDistance;
    if (motionTime < startTime + accelTime) {
        curDistance = timePassed * (0.5f * topVelocity * timePassed) / accelTime;
    }
    else if (motionTime <= endTime - decelTime) {
        curDistance = topVelocity * (timePassed - 0.5f * accelTime);
    }
    else if (motionTime <= endTime) {
        F32 timeToEnd = timeLength - timePassed;
        curDistance = totalDistance - timeToEnd * (0.5f * topVelocity * timeToEnd) / decelTime;
    }

    return curDistance;
}

void zUI::ApplyMotion()
{
    zUIMotionFrame frame;
    xMemorySetV32A32(&frame, 0, sizeof(frame));
    frame.scaleX = 1.0f;
    frame.scaleY = 1.0f;
    frame.centerScaleX = 1.0f;
    frame.centerScaleY = 1.0f;
    frame.textScaleX = 1.0f;
    frame.textScaleY = 1.0f;
    frame.color = current.color;
    frame.brightness = current.brightness;

    F32 timeCompensation = 0.0f;
    bool fireEndEvent = false;
    if (motionTime > motion->totalTime) {
        if (motionLoop) {
            timeCompensation = motionTime - motion->totalTime;
            if (timeCompensation > motion->totalTime)
                timeCompensation -= motion->totalTime * (S32)(timeCompensation / motion->totalTime);
        }
        motionTime = motion->totalTime;

        fireEndEvent = true;
    }

    const char* entity = (const char*)(motion + 1);
    for (S32 i = 0; i < motion->cmdCount; i++) {
        S32 size = 0;
        switch (((const zUIMotionCmdAsset*)entity)->type) {
        case k_ZUIMOTIONCMD_MOVE:
        {
            const zUIMotionCmdMove* cmd = (const zUIMotionCmdMove*)entity;
            size = sizeof(zUIMotionCmdMove);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.offsetX += cmd->distX;
                    frame.offsetY += cmd->distY;
                } else {
                    frame.offsetX += CalcAcceleratedDistance(motionTime, cmd->distX, cmd->startTime,
                                                             cmd->endTime, cmd->accelTime, cmd->decelTime);
                    frame.offsetY += CalcAcceleratedDistance(motionTime, cmd->distY, cmd->startTime,
                                                             cmd->endTime, cmd->accelTime, cmd->decelTime);
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_SCALE:
        {
            const zUIMotionCmdScale* cmd = (const zUIMotionCmdScale*)entity;
            size = sizeof(zUIMotionCmdScale);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                F32 scaleX = 1.0f, scaleY = 1.0f;
                if (motionTime >= cmd->endTime) {
                    scaleX *= cmd->amountX;
                    scaleY *= cmd->amountY;
                } else {
                    scaleX *= 1.0f + CalcAcceleratedDistance(motionTime, cmd->amountX - 1.0f, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    scaleY *= 1.0f + CalcAcceleratedDistance(motionTime, cmd->amountY - 1.0f, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                }

                if (cmd->centerPivot) {
                    if (cmd->centerOffsetX || cmd->centerOffsetY) {
                        frame.offsetX += (scaleX - 1.0f) * cmd->centerOffsetX;
                        frame.offsetY += (scaleY - 1.0f) * cmd->centerOffsetY;
                    }
                    frame.centerScaleX = scaleX;
                    frame.centerScaleY = scaleY;
                } else {
                    frame.scaleX = scaleX;
                    frame.scaleY = scaleY;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_ROTATE:
        {
            const zUIMotionCmdRotate* cmd = (const zUIMotionCmdRotate*)entity;
            size = sizeof(zUIMotionCmdRotate);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.rotation += cmd->rotation;
                } else {
                    frame.rotation += CalcAcceleratedDistance(motionTime, cmd->rotation,
                                                              cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                }

                if (frame.rotation && (cmd->centerOffsetX || cmd->centerOffsetY)) {
                    F32 rotation = frame.rotation;

                    if (rotation > 0.0f)
                        rotation -= (S32)rotation / 360 * 360;
                    else
                        rotation += 360.0f - (S32)rotation / 360 * 360;
                    rotation = DEG2RAD(360.0f - rotation);

                    F32 sinA = isin(rotation);
                    F32 cosA = icos(rotation);

                    frame.offsetX += cmd->centerOffsetX * cosA + cmd->centerOffsetY * sinA - cmd->centerOffsetX;
                    frame.offsetY += -cmd->centerOffsetX * sinA + cmd->centerOffsetY * cosA - cmd->centerOffsetY;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_OPACITY:
        {
            const zUIMotionCmdOpacity* cmd = (const zUIMotionCmdOpacity*)entity;
            size = sizeof(zUIMotionCmdOpacity);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.color.a = cmd->endOpacity;
                } else {
                    F32 opacityChange = CalcAcceleratedDistance(motionTime, cmd->endOpacity - cmd->startOpacity, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);

                    frame.color.a = cmd->startOpacity + opacityChange;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_ABSOLUTE_SCALE:
        {
            const zUIMotionCmdAbsoluteScale* cmd = (const zUIMotionCmdAbsoluteScale*)entity;
            size = sizeof(zUIMotionCmdAbsoluteScale);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                F32 scaleX, scaleY;

                if (motionTime >= cmd->endTime) {
                    scaleX = cmd->endX;
                    scaleY = cmd->endY;
                } else {
                    F32 timePassed = motionTime - cmd->startTime;
                    F32 timeLength = cmd->endTime - cmd->startTime;
                    F32 percent = timePassed / timeLength;

                    scaleX = cmd->startX + percent * (cmd->endX - cmd->startX);
                    scaleY = cmd->startY + percent * (cmd->endY - cmd->startY);
                }

                if (cmd->textScale) {
                    frame.textScaleX = scaleX;
                    frame.textScaleY = scaleY;
                }
                else if (cmd->centerPivot) {
                    frame.centerScaleX = scaleX;
                    frame.centerScaleY = scaleY;
                } else {
                    frame.scaleX = scaleX;
                    frame.scaleY = scaleY;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_BRIGHTNESS:
        {
            const zUIMotionCmdBrightness* cmd = (const zUIMotionCmdBrightness*)entity;
            size = sizeof(zUIMotionCmdBrightness);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.brightness = cmd->endBrightness;
                } else {
                    F32 brightnessChange = CalcAcceleratedDistance(motionTime,
                                                                   cmd->endBrightness - cmd->startBrightness, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);

                    frame.brightness = cmd->startBrightness + brightnessChange;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_COLOR:
        {
            const zUIMotionCmdColor* cmd = (const zUIMotionCmdColor*)entity;
            size = sizeof(zUIMotionCmdColor);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.color.r = cmd->endRed;
                    frame.color.g = cmd->endGreen;
                    frame.color.b = cmd->endBlue;
                } else {
                    F32 redChange = CalcAcceleratedDistance(motionTime, cmd->endRed - cmd->startRed,
                                                            cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    F32 greenChange = CalcAcceleratedDistance(motionTime,
                                                              cmd->endGreen - cmd->startGreen, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    F32 blueChange = CalcAcceleratedDistance(motionTime,
                                                             cmd->endBlue - cmd->startBlue, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);

                    frame.color.r = cmd->startRed + redChange;
                    frame.color.g = cmd->startGreen + greenChange;
                    frame.color.b = cmd->startBlue + blueChange;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_UV_SCROLL:
        {
            const zUIMotionCmdUVScroll* cmd = (const zUIMotionCmdUVScroll*)entity;
            size = sizeof(zUIMotionCmdUVScroll);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.offsetU = cmd->amountU;
                    frame.offsetV = cmd->amountV;
                } else {
                    frame.offsetU = CalcAcceleratedDistance(motionTime, cmd->amountU, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    frame.offsetV = CalcAcceleratedDistance(motionTime, cmd->amountV,
                                                            cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                }
            }
            break;
        }
        }
        entity += size;
    }

    ApplyMotionFrame(&frame);

    if (fireEndEvent) {
        if (!motionFiredEvent && !motionLoop) {
            motionFiredEvent = true;

            bool in = motion->in != 0;
#if !IN_JUL19
            xBase uiMotionBase;
            uiMotionBase.id = motion->id;
            uiMotionBase.baseType = eBaseTypeUIMotion;
            uiMotionBase.linkCount = 0;
            uiMotionBase.baseFlags = 0;
            uiMotionBase.link = NULL;
#endif
            motion = NULL;

#if IN_JUL19
            Signal(eEventUIMotionFinished);
            Signal(in ? eEventUIMotionInFinished : eEventUIMotionOutFinished);
#else
            Signal(&uiMotionBase, eEventUIMotionFinished);
            Signal(&uiMotionBase, in ? eEventUIMotionInFinished : eEventUIMotionOutFinished);
#endif
            return;
        } else if (motionLoop) {
            zUIMotionAsset* oldMotion = motion;
            Signal(eEventUIMotionLoop);

            if (oldMotion != motion) {
                timeCompensation = 0.0f;
            }
        }
    }

    if (motion && timeCompensation > 0.0f) {
        motionTime = motion->loopTime + timeCompensation;
        if (motionTime > motion->totalTime)
            motionTime = 0.0f;
        ApplyMotion();
    }
}

void zUI::DoInitMotion()
{
    startMovement = current;
}

void zUI::DoApplyMotionFrame(const zUIMotionFrame* frame)
{
    current.x = startMovement.x + frame->offsetX;
    current.y = startMovement.y + frame->offsetY;
    current.width = startMovement.width * frame->scaleX;
    current.height = startMovement.height * frame->scaleY;

    current.x -= (frame->centerScaleX - 1.0f) * current.width / 2.0f; current.width *= frame->centerScaleX;
    current.y -= (frame->centerScaleY - 1.0f) * current.height / 2.0f; current.height *= frame->centerScaleY;

    current.color = frame->color;

    current.brightness = frame->brightness;
}

void zUI::AutoMenu(U32 zUIAsset::*item, U32 event)
{
    zUI* ui;
    const zUIAsset* asset = GetAsset();
    U32 id = asset->*item;
#if IN_JUL19
    for (;;) {
#else
    U32 autoMenuLimit = 0;
    for (; autoMenuLimit++ < 32;) {
#endif
        if (!id)
            return;
        ui = (zUI*)zSceneFindObject(id);
        if (!ui)
            return;
#if !IN_JUL19
        if (ui == this) {
            break;
        }
#endif
        bool bAllowAutoMenu = ui->visible;
#if !IN_JUL19
        if (ui->custom) {
            bAllowAutoMenu &= ui->custom->PreAutoMenu();
        }
#endif
        if (bAllowAutoMenu)
            break;
        id = ui->GetAsset()->*item;
    }

    if (gSysMessageManager_active && (!pSysMessageManager_Custom->IsSystem(this) || gDontAutoMenu)) {
        return;
    }
    if (ui && ui->locked) {
        switch (event) {
        case eEventUIAutoMenuRunUp:
            ui->AutoMenu(&zUIAsset::autoMenuUp, eEventUIAutoMenuRunUp);
            break;
        case eEventUIAutoMenuRunDown:
            ui->AutoMenu(&zUIAsset::autoMenuDown, eEventUIAutoMenuRunDown);
            break;
        }
        Signal(eEventUIAutoMenuRun);
        Signal(event);

        HandleEvent(this, eEventUIFocusOff_Unselect);
        Signal(eEventUIFocusOff_Unselect);
        return;
    }

    Signal(eEventUIAutoMenuRun);
    Signal(event);

    HandleEvent(this, eEventUIFocusOff_Unselect);
    Signal(eEventUIFocusOff_Unselect);

    ui->HandleEvent(this, eEventUIFocusOn_Select);
    ui->Signal(this, eEventUIFocusOn_Select);
}

void zUI::FocusOn()
{
    focus = true;
    if (GetAsset()->flags & k_ZUIASSET_VISIBLE_WITH_FOCUS) {
        Visible();
        Signal(eEventVisible);
    }
}

void zUI::FocusOff()
{
    focus = false;
    if (GetAsset()->flags & k_ZUIASSET_VISIBLE_WITH_FOCUS) {
        Invisible();
        Signal(eEventInvisible);
    }
}

void zUI::Visible()
{
    zUIMgrSignalActive();
    visible = true;
    if (GetAsset()->flags & k_ZUIASSET_FOCUS_ON_VISIBLE)
        focus = true;
}

void zUI::Invisible()
{
    visible = false;
    if (GetAsset()->flags & k_ZUIASSET_UNFOCUS_ON_INVISIBLE)
        focus = false;
}

void zUI::Select()
{
    selected = true;
    if (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION) {
        if (selectedMotion)
            RunMotion(selectedMotion, (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION_LOOP) != 0, (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION_RESET) != 0);
    } else if (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION)
        StopMotion();
}

void zUI::Unselect()
{
    selected = false;
    if (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION) {
        if (unselectedMotion)
            RunMotion(unselectedMotion, (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION_LOOP) != 0, (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION_RESET) != 0);
    } else if (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION)
        StopMotion();
}

void* zUIAllocStaticMemory(U32 size)
{
    return staticAllocator ? staticAllocator(size, staticUser) : xMEMALLOC(size, 0);
}

void zUISetCustomStaticAllocator(zUICustomStaticAllocator allocator, void* user)
{
    staticAllocator = allocator;
    staticUser = user;
}

void zUISetCustomSignalHandler(zUICustomSignalHandler handler, void* user)
{
    signalHandler = handler;
    signalUser = user;
}
