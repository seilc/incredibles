#ifndef ZENTTRIGGER_H
#define ZENTTRIGGER_H

#include "zEnt.h"
#include "xEntDrive.h"
#include "xTriggerAsset.h"

enum
{
    eEntTriggerTypeBox,
    // GUESSED NAMES
    eEntTriggerTypeSphere,
    eEntTriggerTypeCylinder,
    eEntTriggerTypeCircle,
    eEntTriggerTypeQuad,
    eEntTriggerTypeRect
};

struct zEntTrigger : zEnt
{
    xBox triggerBox;
    U32 entered;
    xEntDrive drive;
};

// zEntTrigger::entered
#define ZENTTRIGGER_CAM 0x4 // GUESSED NAME

inline xTriggerAsset& zEntTriggerAsset(const zEntTrigger& trig) { return *(xTriggerAsset*)(trig.asset + 1); }

void zEntTriggerInit(void* ent, void* asset);
void zEntTriggerInit(zEntTrigger* ent, xEntAsset* asset);
void zEntTriggerUpdate(zEntTrigger* trig, xScene* sc, F32 dt);
void zEntTriggerEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
void zEntTriggerSave(zEntTrigger* ent, xSerial* s);
void zEntTriggerLoad(zEntTrigger* ent, xSerial* s);
void zEntTriggerReset(zEntTrigger* ent);
bool zEntTriggerHitsSphere(const zEntTrigger& trig, const xSphere& o, const xVec3& dir);

#endif
