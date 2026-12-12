#ifndef ZCUTSCENEMGR_H
#define ZCUTSCENEMGR_H

#include "xCutsceneMgr.h"
#include "xModelPipe.h"

#include <rpworld.h>

struct zCutsceneMgr : xCutsceneMgr
{
    bool pausedMusic;
    bool sendDoneForDisabledCutscene;
};

struct zCutsceneHack
{
    char* cinname;
    char* modelname;
    U32 noshadow;
#if IN_JUL19
    U32 alphaBits;
#else
    U32 numPipes;
#endif
    RpAtomicCallBackRender renderCB;
#if !IN_JUL19
    xModelPipe pipe[8];
    void* dataPtr;
    U32 numAtomics;
    void* morph_dataPtr[8];
    void* atomic_dataPtr[8];
    U32 atomic_Idx[8];
#endif
};

struct xScene;
struct xSerial;

S32 zCutsceneMgrGetHackTableSize();
zCutsceneHack& zCutsceneMgrGetHackTableDataByIdx(S32 idx);
void zCutsceneMgrInit(void* b, void* tasset);
void zCutsceneMgrInit(xBase* b, xCutsceneMgrAsset* tasset);
void zCutsceneMgrReset(zCutsceneMgr* t);
void zCutsceneMgrSave(zCutsceneMgr*, xSerial* s);
void zCutsceneMgrLoad(zCutsceneMgr*, xSerial* s);
void zCutsceneMgrEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);
void zCutsceneMgrFinishLoad(xBase* to);
void zCutsceneMgrFinishExit(xBase* to);
void zCutsceneMgrUpdate(xBase* to, xScene* sc, F32 dt);
void zCutsceneMgr_Started();

inline bool zCutsceneMgrRunning(zCutsceneMgr* t)
{
    return t && t->csn && t->csn->Ready;
}

#endif
