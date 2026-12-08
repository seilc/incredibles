#ifndef ZENT_H
#define ZENT_H

#include "xEnt.h"

struct xModelAssetParam;
struct zScene;

struct zEnt : xEnt
{
    xAnimTable* atbl;
};

void zEntInit(zEnt* ent, xEntAsset* asset, U32 type);
void zEntSetup(zEnt* ent);
void zEntSave(zEnt* ent, xSerial* s);
void zEntLoad(zEnt* ent, xSerial* s);
void zEntReset(zEnt* ent);
void zEntUpdate(zEnt* ent, zScene* scene, F32 elapsedSec);
void zEntEventAll(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam = NULL);
void zEntEventAllOfType(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam, U32 type);
void zEntEventAllOfType(U32 toEvent, U32 type);
xModelInstance* zEntRecurseModelInfo(void* info, xEnt* ent);
void zEntParseModelInfo(xEnt* ent, U32 assetID);
void zEntAnimEventCore(xModelInstance* model, xAnimTable* atbl, U32 animEvent, const F32* animParam, xEnt*);
void zEntAnimEvent(zEnt* ent, U32 animEvent, const F32* animParam);
void zEntAnimEvent_AutoAnim(zEnt* ent, U32 animEvent, const F32* animParam);
xModelAssetParam* zEntGetModelParams(U32 assetID, U16* size);
xModelAssetParam* zParamGetNext(xModelAssetParam* param, U16* size);
char* zParamGetString(xModelAssetParam* param, U32 size, const char* tok, const char* def = NULL);
char* zParamGetString(xModelAssetParam* param, U32 size, char* tok, char* def);
S32 zParamGetInt(xModelAssetParam* param, U32 size, const char* tok, S32 def);
S32 zParamGetInt(xModelAssetParam* param, U32 size, char* tok, S32 def);
F32 zParamGetFloat(xModelAssetParam* param, U32 size, const char* tok, F32 def);
F32 zParamGetFloat(xModelAssetParam* param, U32 size, char* tok, F32 def);
S32 zParamGetVector(xModelAssetParam* param, U32 size, const char* tok, xVec3 def, xVec3* result);
S32 zParamGetVector(xModelAssetParam* param, U32 size, char* tok, xVec3 def, xVec3* result);
void zEntGetShadowParams(xEnt* ent, xVec3* center, F32* radius, F32* strength, xEntShadow::radius_enum rtype);

#endif
