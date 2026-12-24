#include "xCommon.h"
#include "zEntButton.h"

#include "xEvent.h"
#include "xFX.h"
#include "xstransvc.h"
#include "xString.h"
#include "xserializer.h"
#include "xSndMgr.h"
#include "xUpdateCull.h"
#include "zCollGeom.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zShrapnelAsset.h"

static F32 sRedMultiplier = 1.0f;
static F32 sGreenMultiplier = 1.0f;
static F32 sBlueMultiplier = 1.0f;
static F32 sColorMultiplier = 1.0f;
static S32 sColorMultiplierSign = 1;

static void zEntButton_Press(zEntButton* ent);

void zEntButton_Init(void* ent, void* asset)
{
    zEntButton_Init((zEntButton*)ent, (xEntAsset*)asset);
}
void zEntButton_Init(zEntButton* ent, xEntAsset* asset)
{
    zEntInit(ent, asset, 'BUTN');

    zEntButtonAsset* passet = (zEntButtonAsset*)(asset + 1);
    xEntMotionAsset* emasset = (xEntMotionAsset*)(passet + 1);

    ent->basset = passet;

    U32 bufsize;
    void* info = xSTFindAsset(passet->modelPressedInfoID, &bufsize);
    if (info) {
        ent->modelPressed = xEntLoadModel(NULL, (RpAtomic*)info);
    } else {
        ent->modelPressed = NULL;
    }

    if (asset->modelInfoID == xStrHash("button"))
        ent->topHeight = 0.36f;
    else if (asset->modelInfoID == xStrHash("plate_pressure"))
        ent->topHeight = 0.32524f;
    else
        ent->topHeight = 0.0f;

    ent->pflags |= k_XENT_IS_MOVING;
    ent->penby |= k_XENT_COLLTYPE_PC;
    ent->chkby |= k_XENT_COLLTYPE_PC;

    ent->update = (xEntUpdateCallback)zEntButton_Update;
    ent->move = (xEntMoveCallback)zEntButton_Move;
    ent->eventFunc = zEntButtonEventCB;
    ent->render = (xEntRenderCallback)zEntButton_Render;

    if (ent->linkCount)
        ent->link = (xLinkAsset*)(emasset + 1);
    else
        ent->link = NULL;

    ent->eventFunc = zEntButtonEventCB;

    ent->state = 0;
    ent->oldState = ent->state;
    ent->holdTimer = 0.0f;
    ent->counter = ent->basset->resetDelay;

    xEntReset(ent);

    xEntMotionInit(&ent->motion, ent, emasset);
    xEntMotionRun(&ent->motion);

    ent->oldMotState = ent->motion.mech.state;
}

void zEntButton_Move(zEntButton* ent, xScene* s, F32 dt, xEntFrame* frame)
{
    if (ent->driver) {
#if IN_JUL19 || IN_AUG05
        xEntFrame* dframe = ent->driver->frame;
        if (ent->driveMode == 0) {
#elif IN_AUG10
        if (ent->driveMode == 0) {
            xEntFrame* dframe = ent->driver->frame;
#else
        if (ent->driveInfo == NULL) {
            xEntFrame* dframe = ent->driver->frame;
#endif
            xVec3 dpos;
            xVec3Sub(&dpos, &dframe->mat.pos, &dframe->oldmat.pos);
            xVec3Add(&ent->motion.mech.original_position, &ent->motion.mech.original_position, &dpos);
            xVec3Add(&ent->motion.mech.destination_position, &ent->motion.mech.destination_position, &dpos);
        }
    }
    xEntMotionMove(&ent->motion, s, dt, frame);
}

void zEntButton_Setup(zEntButton* ent, xScene* sc)
{
    zEntSetup(ent);

    xEntMotionSetup(&ent->motion, sc);
}

void zEntButton_Save(zEntButton* ent, xSerial* s)
{
    zEntSave(ent, s);

    if (ent->state == 3)
        s->Write_b1(1);
    else
        s->Write_b1(0);

    if (ent->state == 1)
        s->Write_b1(1);
    else
        s->Write_b1(0);
}

void zEntButton_Load(zEntButton* ent, xSerial* s)
{
    zEntLoad(ent, s);

    S32 pressed = 0;
    S32 pushing = 0;
    s->Read_b1(&pressed);
    if (pressed)
        ent->state = 1;
    s->Read_b1(&pushing);
    if (pushing)
        ent->state = 1;
}

void zEntButton_Reset(zEntButton* ent, xScene* sc)
{
    xEntReset(ent);

    xEntMotionInit(&ent->motion, ent, (xEntMotionAsset*)(ent->basset + 1));

    xEntMotionReset(&ent->motion, sc);

    ent->pflags |= k_XENT_IS_MOVING;
    ent->penby |= k_XENT_COLLTYPE_PC;

    if (ent->asset->flags & k_XENT_IS_VISIBLE)
        xEntShow(ent);

    ent->chkby |= k_XENT_COLLTYPE_PC;
    ent->bupdate(ent, &((xMat4x3*)ent->model->Mat)->pos);

    ent->state = 0;
    xEntMotionStop(&ent->motion);

    ent->oldState = 5;
    ent->oldMotState = k_XENTMECHSTATE_DONE;
}

void zEntButton_Update(zEntButton* ent, xScene* sc, F32 dt)
{
    if (ent->modelPressed)
        ent->modelPressed->Mat = ent->model->Mat;

    xEntUpdate(ent, sc, dt);

    if (ent->motion.mech.state != ent->oldMotState) {
        switch (ent->motion.mech.state) {
        case k_XENTMECHSTATE_SLIDE_FORTH:
            if (ent->state == 4)
                ent->state = 0;
            break;

        case k_XENTMECHSTATE_WAIT_RETURN:
            if (!xEntMotionIsStopped(&ent->motion))
                ent->state = 3;
            break;
        case k_XENTMECHSTATE_SLIDE_BACK:
            ent->state = 4;
            break;

        case k_XENTMECHSTATE_ROT_BACK:
        case k_XENTMECHSTATE_WAIT_AGAIN:
        case k_XENTMECHSTATE_DONE:
            break;
        }
    }

    ent->oldMotState = ent->motion.mech.state;

    if (ent->state != ent->oldState) {
        switch (ent->state) {
        case 1:
            xEntMotionRun(&ent->motion);
            break;
        case 2:
            break;
        case 3:
            xEntMotionStop(&ent->motion);
            break;
        case 4:
            xEntMotionRun(&ent->motion);
            break;
        case 0:
            if (ent->motion.mech.state == k_XENTMECHSTATE_SLIDE_FORTH)
                xEntMotionStop(&ent->motion);
            if (ent->basset->actMethod == 1) {
                zEntEvent(ent, ent, eEventUnpress);
#if IN_JUL19
                xSndMgrPlay(xSndMgrGetSoundGroup("Button_up"), 0, NULL);
#else
                xSndMgrPlay(xSndMgrGetSoundGroup("Button_up"), 0, &((xMat4x3*)ent->model->Mat)->pos);
#endif
            }
            break;
        }

        ent->oldState = ent->state;
    }

    if (ent->basset->actMethod == 0) {
        if (ent->basset->isReset && ent->state)
            ent->counter += dt;

        if (ent->counter > ent->basset->resetDelay && ent->state == 3) {
            zEntEvent(ent, ent, eEventUnpress);
#if IN_JUL19
            xSndMgrPlay(xSndMgrGetSoundGroup("Button_up"), 0, NULL);
#else
            xSndMgrPlay(xSndMgrGetSoundGroup("Button_up"), 0, &((xMat4x3*)ent->model->Mat)->pos);
#endif
        }
    }
    else if (ent->basset->actMethod == 1) {
        if (!ent->hold)
            zEntButton_SetReady(ent);
    }

    ent->holdTimer -= dt;
    if (ent->holdTimer < 0.0f) {
        ent->holdTimer = 0.5f;
        ent->hold = FALSE;
    }
}

void zEntButton_Render(zEntButton* ent)
{
    xModelInstance* model = ent->model;

    if (ent->state == 3 && ent->modelPressed) {
        ent->modelPressed->LightKit = model->LightKit;
        ent->model = ent->modelPressed;
    }
    else if (ent->basset->actMethod == 0) {
        model->RedMultiplier = sRedMultiplier;
        model->GreenMultiplier = sGreenMultiplier;
        model->BlueMultiplier = sBlueMultiplier;
    }

    if (ent->collType != k_XENT_COLLTYPE_TRIG)
        xEntRender(ent);

    ent->model = model;
}

void zEntButton_SetReady(zEntButton* ent)
{
    if (ent->state)
        ent->state = 4;
}

static void zEntButton_Press(zEntButton* ent)
{
    if (ent->state == 0) {
        ent->state = 1;
        ent->counter = 0.0f;
    }
}

#if IN_JUL19
static void _PressButtonSound(U32)
#else
static void _PressButtonSound(zEntButton* ent, U32)
#endif
{
#if IN_JUL19
    xSndMgrPlay(xSndMgrGetSoundGroup("Button_press"), 0, NULL);
#else
    xSndMgrPlay(xSndMgrGetSoundGroup("Button_press"), 0, &((xMat4x3*)ent->model->Mat)->pos);
#endif
}

void zEntButton_Press(zEntButton* ent, U32 mask)
{
    if (ent->basset->buttonActFlags & mask) {
        if (ent->state == 0) {
            zEntEvent(ent, eEventPress);
#if IN_JUL19
            _PressButtonSound(mask);
#else
            _PressButtonSound(ent, mask);
#endif
        }
    }
}

void zEntButton_Hold(zEntButton* ent, U32 mask)
{
    if (ent->basset->buttonActFlags & mask) {
        if (mask & 0x400) {
            switch (ent->bound.type) {
            case k_XBOUNDTYPE_SPHERE:
                break;
            case k_XBOUNDTYPE_BOX:
                break;

            case k_XBOUNDTYPE_CYLINDER:
                break;

            case k_XBOUNDTYPE_OBB:
                xVec3* player = &((xMat4x3*)ZPLAYER->model->Mat)->pos;
                xBound* bound = &ent->bound;
                xVec3 lv;

                xMat4x3Tolocal(&lv, bound->mat, player);
                lv.y = 0.0f;

                if (!xPointInBox(&bound->box.box, &lv))
                    return;
                break;
            }
        }

        if (ent->state == 0) {
            zEntEvent(ent, eEventPress);
#if IN_JUL19
            _PressButtonSound(0);
#else
            _PressButtonSound(ent, 0);
#endif
        } else {
            ent->hold = TRUE;
        }
    }
}

void zEntButtonEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    zEntButton* s = (zEntButton*)to;

    switch (toEvent) {
    case eEventVisible:
    case eEventFastVisible:
    case eEventCollision_Visible_On:
        s->chkby |= k_XENT_COLLTYPE_PC;
        xEntShow(s);
        s->bupdate(s, &((xMat4x3*)s->model->Mat)->pos);
        break;

    case eEventInvisible:
    case eEventFastInvisible:
    case eEventCollision_Visible_Off:
        s->chkby &= (U8)~k_XENT_COLLTYPE_PC;
        xEntHide(s);
        break;

    case eEventCameraCollideOn:
        zCollGeom_CamEnable(s);
        break;
    case eEventCameraCollideOff:
        zCollGeom_CamDisable(s);
        break;

    case eEventReset:
        zEntButton_Reset(s, globals.sceneCur);
        break;

    case eEventPress:
        zEntButton_Press(s);
        break;

    case eEventUnpress:
        if (s->state)
            zEntButton_SetReady(s);
        break;

    case eEventToggle:
        if (s->state) {
            zEntEvent(s, s, eEventUnpress);
#if IN_JUL19
            xSndMgrPlay(xSndMgrGetSoundGroup("Button_up"), 0, NULL);
#else
            xSndMgrPlay(xSndMgrGetSoundGroup("Button_up"), 0, &((xMat4x3*)s->model->Mat)->pos);
#endif
        } else {
            zEntEvent(s, s, eEventPress);
#if IN_JUL19
            xSndMgrPlay(xSndMgrGetSoundGroup("Button_press"), 0, NULL);
#else
            xSndMgrPlay(xSndMgrGetSoundGroup("Button_press"), 0, &((xMat4x3*)s->model->Mat)->pos);
#endif
        }
        break;

    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    case eEventAnimStop:
    case eEventAnimPause:
    case eEventAnimResume:
    case eEventAnimTogglePause:
    case eEventAnimPlayRandom:
    case eEventAnimPlayMaybe:
        zEntAnimEvent(s, toEvent, toParam);
        break;

    case eEventSetUpdateDistance:
        if (globals.updateMgr) {
            if (toParam[0] <= 0.0f) {
                xUpdateCull_SetCB(globals.updateMgr, s, xUpdateCull_AlwaysTrueCB, NULL);
            } else {
                FloatAndVoid dist;
                dist.f = xsqr(toParam[0]);
                xUpdateCull_SetCB(globals.updateMgr, s, xUpdateCull_DistanceSquaredCB, dist.v);
            }
        }
        break;

    case eEventLaunchShrapnel:
    {
        zShrapnelAsset* shrap = (zShrapnelAsset*)toParamWidget;
        if (shrap && shrap->initCB)
            shrap->initCB(shrap, s->model, NULL, NULL);
        break;
    }

    case eEventSetLightKit:
        xModelSetLightKit(s->model, (xLightKit*)toParamWidget);

        if (s->modelPressed)
            xModelSetLightKit(s->modelPressed, (xLightKit*)toParamWidget);
        break;

    default:
        break;
    }
    return;
}
