#ifndef ZINTERACTION_H
#define ZINTERACTION_H

#include "xBase.h"
#include "xCollide.h"
#include "xMath3.h"
#include "zInteractionAsset.h"

struct pointer_asset;
struct xAnimTable;
struct xEnt;
struct zProgressScript;
struct zScene;

enum zInteractionType
{
    eInteractionTypeTurn,
    eInteractionTypeLaunch,
    eInteractionTypeLift,
    eInteractionTypeCount
};

struct zInteraction : xBase
{
    xEnt* object;
    xMat4x3 playerMat;
    zInteractionType type;
};

enum zTurnState
{
    eTurnStateReleased,
    eTurnStateIdle,
    eTurnStateTurnLeft,
    eTurnStateTurnRight,
    eTurnStateCount,
    eTurnStateForceSize = FORCEENUMSIZEINT
};

struct zTurn : zInteraction
{
    zTurnAsset* turnAsset;
    zTurnState turnState;
    zProgressScript* forward;
    zProgressScript* backward;
    F32 currIncrement;
    F32 initObjYaw;
    F32 playerYaw;
    U32 runFlags;
};

struct LeavesState
{
    bool have_bone_pos;
    xVec3 last_bone_pos;
    F32 num_leaves;
};

enum zLaunchState
{
    eLaunchStateReleased,
    eLaunchStateIntro,
    eLaunchStateWindupGrab,
    eLaunchStateWindupReelIn,
    eLaunchStateWindupFlingWait,
    eLaunchStateFlingBegin,
    eLaunchStateFlungLift,
    eLaunchStateFlungFall,
    eLaunchStateFlungLand,
    eLaunchStateCount,
    eLaunchStateForceSize = FORCEENUMSIZEINT
};

struct zLaunch : zInteraction
{
    zLaunchAsset* launchAsset;
    zLaunchState launchState;
    F32 jumpYaw;
    xVec3* target;
    F32 initYaw;
    F32 deltaYaw;
    xVec3 initPos;
    F32 currAlpha;
    xParabola path;
    F32 param;
    U32 runFlags;
    LeavesState leaves;
};

enum zLiftState
{
    eLiftStateIdle,
    eLiftStateStruggle,
    eLiftStateDrop,
    eLiftStateToss,
    eLiftStateCount,
    eLiftStateForceSize = FORCEENUMSIZEINT
};

struct zLiftTranslate
{
    F32 origHeight;
};

struct zLiftRotate
{
    xVec3 rotVec;
    xMat3x3 origMat;
    F32 currAngle;
};

struct zLiftInfo
{
    union
    {
        zLiftTranslate lift;
        zLiftRotate tilt;
    };
};

// zLift::runFlags
#define k_ZLIFT_COMPLETED 0x1 // GUESSED NAME

struct zLift : zInteraction
{
    zLiftAsset* liftAsset;
    zLiftState liftState;
    zProgressScript* forward;
    zProgressScript* backward;
    pointer_asset* stand;
    F32 buttonTimer;
    F32 speed;
    xVec3 contactOffset;
    xVec3 contactPoint;
    zLiftInfo info;
    U32 runFlags;
};

S32 zTurn_IntFloor(F32 x);
void zInteraction_SceneInit(zScene* zsc);
void zInteraction_SceneReset(zScene* zsc);
void zInteraction_Update(F32 dt);
void zInteraction_Render();
void zInteraction_Ready(zInteraction* action);

void zTurn_SceneInit(zScene* zsc);
void zTurn_SceneReset(zScene* zsc);
void zTurn_Init(xBase& data, xDynAsset& asset, size_t asset_size);
void zTurn_Init(zTurn* turn, zTurnAsset* asset);
void zTurn_Reset(zTurn* turn);
void zTurn_SetPointer(zTurn* turn);
void zTurn_Start(zTurn* turn);
void zTurn_Stop(zTurn* turn);
void zTurn_Ready(zTurn* turn);
void zTurn_EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                   U32 toParamWidgetID);
void zTurn_UpdateOrientation(zTurn* turn, F32 deltaYaw);
F32 zTurn_GetTurnDirection();
bool zTurn_Update(zTurn* turn, F32 dt);

void zLaunch_SceneInit(zScene* zsc);
void zLaunch_SceneReset(zScene* zsc);
void zLaunch_Init(xBase& data, xDynAsset& asset, size_t asset_size);
void zLaunch_Init(zLaunch* launch, zLaunchAsset* asset);
void zLaunch_Reset(zLaunch* launch);
bool zLaunch_Update(zLaunch* launch, F32 dt);
void zLaunch_Render(zLaunch* launch);
void zLaunch_EarlyQuit(zLaunch* launch);
void zLaunch_GotoLiftState(zLaunch* launch);
void zLaunch_EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                     U32 toParamWidgetID);
xAnimTable* zLaunch_CreateAnimTable();

void zLift_SceneInit(zScene* zsc);
void zLift_SceneReset(zScene* zsc);
void zLift_Init(xBase& data, xDynAsset& asset, size_t asset_size);
void zLift_Init(zLift* lift, zLiftAsset* asset);
void zLift_ResetLift(zLift* lift);
void zLift_ResetTilt(zLift* lift);
void zLift_Reset(zLift* lift);
void zLift_Start(zLift* lift);
void zLift_Stop(zLift* lift);
void zLift_Ready(zLift* lift);
bool zLift_Update(zLift* lift, F32 dt);
void zLift_Render(zLift* lift);
void zLift_MoveLift(zLift* lift);
void zLift_CalcTilt(zLift* lift);
void zLift_MoveTilt(zLift* lift);
void zLift_EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                   U32 toParamWidgetID);

#endif
