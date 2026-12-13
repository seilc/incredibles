#ifndef ZFROZONEICE_H
#define ZFROZONEICE_H

#include "xVec3.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;

struct zFrozoneIceRecordEntry
{
    F32 time;
    xVec3 loc;
};

// cinfx_frobridge_context::flags
#define CINFX_FROBRIDGE_KEEP_ACTIVE (1<<0) // GUESSED NAME

struct cinfx_frobridge_context
{
    S32 flags;
    const zFrozoneIceRecordEntry* record;
    S32 record_size;
};

void zFrozoneIceSceneEnter();
void zFrozoneIceSceneExit();
void zFrozoneIceUpdate(F32 dt);
void zFrozoneIceRender();
#if IN_JUL19
void zFrozoneIceBridgeStart();
void zFrozoneIceBridgeMove(const xVec3& lead_loc, const xVec3& foot_loc);
#else
void zFrozoneIceBridgeStart(bool force_gap);
void zFrozoneIceBridgeMove(const xVec3& lead_loc, const xVec3& foot_loc, bool gap);
#endif
void zFrozoneIceBridgeStop();
bool zFrozoneIceEvalRecord(xVec3& v0, xVec3& v1, F32 t0, F32 t1, const zFrozoneIceRecordEntry* record,
                           S32 record_size);

#if IN_JUL19
void zCineFX_Register_FrozoneBridge();
#else
void cinfx_frobridge_update(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit);
void cinfx_frobridge_animate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex, U32,
                             U32&);
void cinfx_frobridge_render(const zCutsceneMgr*, NCINEntry*);
void cinfx_frobridge_add_tweaks(const char*, NCINEntry*);
#endif

#endif
