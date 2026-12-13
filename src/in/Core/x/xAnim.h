#ifndef XANIM_H
#define XANIM_H

#include "xMath3.h"
#include "xMemMgr.h"
#include "iSnd.h"

struct xModelInstance;

struct xAnimPhysicsData;
struct xAnimFile;
struct xAnimMultiFileBase;
struct xAnimMultiFileEntry;
struct xAnimMultiFile;
struct xAnimEffect;
struct xAnimActiveEffect;
struct xAnimState;
struct xAnimTransition;
struct xAnimTransitionList;
struct xAnimTable;
struct xAnimSingle;
struct xAnimPlay;

// xAnimFile::FileFlags
enum
{
    AnimFile_Reverse = 0x1000,
    AnimFile_BackAndForth = 0x2000,
    // GUESSED NAMES
    AnimFile_Bilinear = 0x4000,
    AnimFile_Morph = 0x8000,
    AnimFile_PhysicsX = 0x10000,
    AnimFile_PhysicsY = 0x20000,
    AnimFile_PhysicsZ = 0x40000,
    AnimFile_PhysicsYaw = 0x80000,
    AnimFile_PhysicsKillVelY = 0x100000
};

// xAnimEffect::Flags
// GUESSED NAMES
#define AnimEffect_Enabled 0x1
#define AnimEffect_Duration 0x2
#define AnimEffect_StartMid 0x4
#define AnimEffect_OnStop 0x8
#define AnimEffect_NoLateStart 0x10
#define AnimEffect_Persistent 0x20

// xAnimEffectCallback cbenum
// GUESSED NAMES
#define AnimEffectCB_Start 1
#define AnimEffectCB_Update 2
#define AnimEffectCB_End 3

// xAnimState::Flags
enum exAnimStateFlags
{
    AnimState_IndexMask = 0xF,
    AnimState_EndStop = 0x0,
    AnimState_EndLoop = 0x10,
    AnimState_EndTransition = 0x20,
    AnimState_EndFadeOut = 0x30,
    AnimState_EndTranToSelf = 0x40,
    AnimState_EndMask = 0x70,
    AnimState_Randomize = 0x100,
    AnimState_FadeAtEnd = 0x200,
    AnimState_CopyOnWrite = 0x400,
    AnimState_Temp = 0x800
};

// xAnimTransition::Flags
enum
{
    // GUESSED NAMES
    AnimTransition_Temp = 0x2,
    AnimTransition_WaitBlend = 0x4,
    AnimTransition_HoldSpeed = 0x8,
    AnimTransition_Default = 0x10,
    AnimTransition_TimeKeep = 0x20,
    AnimTransition_TimeScale = 0x40,
    AnimTransition_TimeReverse = 0x80,
    AnimTransition_TimeMask = 0xE0
};

// xAnimSingle::SingleFlags
// GUESSED NAMES
#define AnimSingle_Blend 0x1
#define AnimSingle_Additive 0x2
#define AnimSingle_BlendMask 0x3
#define AnimSingle_PhysDisp 0x4
#define AnimSingle_Morph 0x8000

struct xAnimPhysicsData
{
    xVec3* tranTable;
    F32* yawTable;
    S32 tranCount;
};

struct xAnimFile
{
    xAnimFile* Next;
    const char* Name;
    U32 ID;
    U32 FileFlags;
    F32 Duration;
    F32 TimeOffset;
    U16 BoneCount;
    U8 NumAnims[2];
    void** RawData;
    xAnimPhysicsData* PhysicsData;
};

struct xAnimMultiFileBase
{
    U32 Count;
};

struct xAnimMultiFileEntry
{
    U32 ID;
    xAnimFile* File;
};

struct xAnimMultiFile : xAnimMultiFileBase
{
    xAnimMultiFileEntry Files[1];
};

typedef U32(*xAnimEffectCallback)(U32, xAnimActiveEffect*, xAnimSingle*, void*); // GUESSED NAME

struct xAnimEffect
{
    xAnimEffect* Next;
    U16 Flags;
    U16 Probability;
    F32 StartTime;
    F32 EndTime;
    xAnimEffectCallback Callback;
};

struct xAnimActiveEffect
{
    xAnimEffect* Effect;
    union
    {
        U32 Handle;
        iSndHandle SndHandle;
    };
};

// GUESSED NAMES
typedef void(*xAnimBeforeEnterCallback)(xAnimPlay*, xAnimState*, void*);
typedef void(*xAnimStateCallback)(xAnimState*, xAnimSingle*, void*);
typedef void(*xAnimBeforeAnimMatricesCallback)(xAnimPlay*, xQuat*, xVec3*, S32);

struct xAnimState
{
    xAnimState* Next;
    const char* Name;
    U32 ID;
    U32 Flags;
    U32 UserFlags;
    F32 Speed;
    xAnimFile* Data;
    xAnimEffect* Effects;
    xAnimTransitionList* Default;
    xAnimTransitionList* List;
    F32* BoneBlend;
    F32* TimeSnap;
    F32 FadeRecip;
    U16* FadeOffset;
    void* CallbackData;
    xAnimMultiFile* MultiFile;
    xAnimBeforeEnterCallback BeforeEnter;
    xAnimStateCallback StateCallback;
    xAnimBeforeAnimMatricesCallback BeforeAnimMatrices;
};

typedef U32(*xAnimTransitionCallback)(xAnimTransition*, xAnimSingle*, void*); // GUESSED NAME

// GUESSED NAME
#define ANIM_CALLBACK(cls, method)                                                                \
    static U32 an##method(xAnimTransition* tran, xAnimSingle* anim, void* object)                 \
    {                                                                                             \
        return ((cls*)object)->method(tran, anim);                                                \
    }

// GUESSED NAME
#define ANIM_BEFORE_ENTER(cls, method)                                                            \
    static void an##method(xAnimPlay* play, xAnimState* state, void* object)                      \
    {                                                                                             \
        ((cls*)object)->method(play, state);                                                      \
    }

// GUESSED NAME
#define ANIM_STATE_CALLBACK(cls, method)                                                          \
    static void an##method(xAnimState* state, xAnimSingle* anim, void* object)                    \
    {                                                                                             \
        ((cls*)object)->method(state, anim);                                                      \
    }

struct xAnimTransition
{
    xAnimTransition* Next;
    xAnimState* Dest;
    xAnimTransitionCallback Conditional;
    xAnimTransitionCallback Callback;
    U32 Flags;
    U32 UserFlags;
    F32 SrcTime;
    F32 DestTime;
    U16 Priority;
    U16 QueuePriority;
    F32 BlendRecip;
    U16* BlendOffset;
};

struct xAnimTransitionList
{
    xAnimTransitionList* Next;
    xAnimTransition* T;
};

struct xAnimTable
{
    const char* Name;
    xAnimTransition* TransitionList;
    xAnimState* StateList;
    U32 AnimIndex;
    U32 MorphIndex;
    U32 UserFlags;
};

struct xAnimSingle
{
    U32 SingleFlags;
    xAnimState* State;
    F32 Time;
    F32 CurrentSpeed;
    F32 BilinearLerp[2];
    xAnimEffect* Effect;
    U32 ActiveCount;
    F32 LastTime;
    xAnimActiveEffect* ActiveList;
    xAnimPlay* Play;
    xAnimTransition* Sync;
    xAnimTransition* Tran;
    xAnimSingle* Blend;
    F32 BlendFactor;
    xVec3 PhysDisp;
    F32 YawDisp;
    U32 pad[1];
};

struct xAnimPlay
{
    xAnimPlay* Next;
    U16 NumSingle;
    U16 BoneCount;
    xAnimSingle* Single;
    void* Object;
    xAnimTable* Table;
    xMemPool* Pool;
    xModelInstance* ModelInst;
    xAnimBeforeAnimMatricesCallback BeforeAnimMatrices;
};

extern U32 gxAnimUseGrowAlloc;

void xAnimInit();
void xAnimTempTransitionInit(U32 count);
xAnimTransition* xAnimTempTransitionAlloc(const xAnimTransition* source = NULL);
void xAnimTempStateInit(U32 count);
xAnimState* xAnimTempStateAlloc(const xAnimState* source);
void xAnimCalcPhysicsData(xAnimFile* afile, xAnimFile* endPose);
xAnimFile* xAnimFileNewBilinear(void** rawData, const char* name, U32 hashed_name_id, U32 flags, xAnimFile** linkedList, U32 numX, U32 numY);
xAnimFile* xAnimFileNew(void* rawData, const char* name, U32 flags = 0, xAnimFile** linkedList = NULL);
void xAnimFileSetTime(xAnimFile* data, F32 duration, F32 timeOffset);
void xAnimFileEval(xAnimFile* data, F32 time, F32* bilinear, U32 flags, xVec3* tran, xQuat* quat, F32* = NULL);
xAnimEffect* xAnimStateNewEffect(xAnimState* state, U16 flags, U16 probability, F32 startTime, F32 endTime, xAnimEffectCallback callback, U32 userDataSize);
xAnimTable* xAnimTableNew(const char* name, U32 userFlags = 0);
void xAnimDefaultBeforeEnter(xAnimPlay*, xAnimState* state, void*);
xAnimState* xAnimTableNewState(xAnimTable* table, const char* name, U32 flags, U32 userFlags, F32 speed, F32* boneBlend, F32* timeSnap, F32 fadeRecip, U16* fadeOffset, void* callbackData, xAnimBeforeEnterCallback beforeEnter, xAnimStateCallback stateCallback = NULL, xAnimBeforeAnimMatricesCallback beforeAnimMatrices = NULL);
void xAnimTableNewStateMany(xAnimTable* table, const char* name, S32 howMany, U32 flags, U32 userFlags, F32 speed, F32* boneBlend, F32* timeSnap, F32 fadeRecip, U16* fadeOffset, void* callbackData, xAnimBeforeEnterCallback beforeEnter, xAnimStateCallback stateCallback = NULL, xAnimBeforeAnimMatricesCallback beforeAnimMatrices = NULL);
xAnimTransition* xAnimTableNewTransition(xAnimTable* table, const char* source, const char* dest, xAnimTransitionCallback conditional, xAnimTransitionCallback callback, U32 flags, U32 userFlags, F32 srcTime, F32 destTime, U16 priority, U16 queuePriority, F32 fBlendTime, U16* blendOffset = NULL);
void xAnimTableAddFile(xAnimTable* table, xAnimFile* file, const char* states);
xAnimState* xAnimTableAddFileID(xAnimTable* table, xAnimFile* file, U32 stateID, U32 subStateID, U32 subStateCount);
xAnimState* xAnimTableGetStateID(xAnimTable* table, U32 ID);
xAnimState* xAnimTableGetState(xAnimTable* table, const char* name);
void EffectSingleStart_ForceEffect(xAnimSingle* single, xAnimEffect* force_effect);
void xAnimPhysicsEval(xAnimPhysicsData* phys, F32 time, xVec3* disp, F32* yaw);
void xAnimPlaySetState(xAnimSingle* single, xAnimState* state, F32 startTime = 0.0f);
void xAnimPlaySetup(xAnimPlay* play, void* object, xAnimTable* table, xModelInstance* modelInst);
void xAnimPlayChooseTransition(xAnimPlay* play);
void xAnimPlayStartTransition(xAnimPlay* play, xAnimTransition* transition);
void xAnimPlayUpdate(xAnimPlay* play, F32 timeDelta);
void xAnimPlayEval(xAnimPlay* play);
void xAnimPoolCB(xMemPool* pool, void* data);
void xAnimPoolInit(xMemPool* pool, U32 count, U32 singles, U32 blendFlags, U32 effectMax);
xAnimPlay* xAnimPoolAlloc(xMemPool* pool, void* object, xAnimTable* table, xModelInstance* modelInst);
void xAnimPoolFree(xAnimPlay* play);

inline F32 xAnimFileRawTime(xAnimFile* afile, F32 time)
{
    if ((afile->FileFlags & AnimFile_Reverse) || ((afile->FileFlags & AnimFile_BackAndForth) && time > 0.5f * afile->Duration))
        return afile->TimeOffset + afile->Duration - time;
    return afile->TimeOffset + time;
}

#if IN_JUL19
inline F32 xAnimGetCurrentTimePercent(xAnimSingle* single)
{
    return single->Time / single->State->Data->Duration;
}

inline F32 xAnimGetCurrentTimePercent(xAnimPlay* play)
{
    return xAnimGetCurrentTimePercent(play->Single);
}
#endif

#endif
