#ifndef RTANIM_H
#define RTANIM_H

#include "rwplcore.h"

typedef struct RtAnimAnimation RtAnimAnimation;
typedef struct RtAnimInterpFrameHeader RtAnimInterpFrameHeader;
typedef struct RtAnimInterpolator RtAnimInterpolator;
typedef struct RtAnimInterpolatorInfo RtAnimInterpolatorInfo;
typedef struct RtAnimKeyFrameHeader RtAnimKeyFrameHeader;

typedef void (*RtAnimKeyFrameApplyCallBack)(void* result, void* voidIFrame);
typedef void (*RtAnimKeyFrameBlendCallBack)(void* voidOut, void* voidIn1, void* voidIn2, RwReal alpha);
typedef void (*RtAnimKeyFrameInterpolateCallBack)(void* voidOut, void* voidIn1, void* voidIn2, RwReal time, void* customData);
typedef void (*RtAnimKeyFrameAddCallBack)(void* voidOut, void* voidIn1, void* voidIn2);
typedef void (*RtAnimKeyFrameMulRecipCallBack)(void* voidFrame, void* voidStart);
typedef RtAnimAnimation* (*RtAnimKeyFrameStreamReadCallBack)(RwStream* stream, RtAnimAnimation* animation);
typedef RwBool (*RtAnimKeyFrameStreamWriteCallBack)(const RtAnimAnimation* animation, RwStream* stream);
typedef RwInt32 (*RtAnimKeyFrameStreamGetSizeCallBack)(const RtAnimAnimation* animation);
typedef RtAnimInterpolator* (*RtAnimCallBack)(RtAnimInterpolator* animInstance, void* data);

enum e_rwdb_CriterionAnim
{
    E_RT_ANIM_INTERP_IDINUSE,
    E_RT_ANIM_INTERP_BLOCKFULL,
    E_RT_ANIM_INTERP_IDUNKNOWN,
    e_rwdb_CriterionAnimLAST = RWFORCEENUMSIZEINT
};

struct RtAnimInterpolatorInfo
{
    RwInt32 typeID;
    RwInt32 interpKeyFrameSize;
    RwInt32 animKeyFrameSize;
    RtAnimKeyFrameApplyCallBack keyFrameApplyCB;
    RtAnimKeyFrameBlendCallBack keyFrameBlendCB;
    RtAnimKeyFrameInterpolateCallBack keyFrameInterpolateCB;
    RtAnimKeyFrameAddCallBack keyFrameAddCB;
    RtAnimKeyFrameMulRecipCallBack keyFrameMulRecipCB;
    RtAnimKeyFrameStreamReadCallBack keyFrameStreamReadCB;
    RtAnimKeyFrameStreamWriteCallBack keyFrameStreamWriteCB;
    RtAnimKeyFrameStreamGetSizeCallBack keyFrameStreamGetSizeCB;
    RwInt32 customDataSize;
};

struct RtAnimAnimation
{
    RtAnimInterpolatorInfo* interpInfo;
    RwInt32 numFrames;
    RwInt32 flags;
    RwReal duration;
    void* pFrames;
    void* customData;
};

struct RtAnimKeyFrameHeader
{
    void* prevFrame;
    RwReal time;
};

struct RtAnimInterpFrameHeader
{
    RtAnimKeyFrameHeader* keyFrame1;
    RtAnimKeyFrameHeader* keyFrame2;
};

struct RtAnimInterpolator
{
    RtAnimAnimation* pCurrentAnim;
    RwReal currentTime;
    void* pNextFrame;
    RtAnimCallBack pAnimCallBack;
    void* pAnimCallBackData;
    RwReal animCallBackTime;
    RtAnimCallBack pAnimLoopCallBack;
    void* pAnimLoopCallBackData;
    RwInt32 maxInterpKeyFrameSize;
    RwInt32 currentInterpKeyFrameSize;
    RwInt32 currentAnimKeyFrameSize;
    RwInt32 numNodes;
    RwBool isSubInterpolator;
    RwInt32 offsetInParent;
    RtAnimInterpolator* parentAnimation;
    RtAnimKeyFrameApplyCallBack keyFrameApplyCB;
    RtAnimKeyFrameBlendCallBack keyFrameBlendCB;
    RtAnimKeyFrameInterpolateCallBack keyFrameInterpolateCB;
    RtAnimKeyFrameAddCallBack keyFrameAddCB;
};

#define rtANIMSTREAMCURRENTVERSION 0x100

#define rtANIMGETINTERPFRAME(anim, nodeIndex) \
    ((void*)(((RwUInt8*)&(anim[1]) + ((nodeIndex) * anim->currentInterpKeyFrameSize))))

#define RtAnimKeyFrameApplyMacro(anim, out, in)  \
    MACRO_START                                  \
    {                                            \
        (anim)->keyFrameApplyCB((out), (in));    \
    }                                            \
    MACRO_STOP

#define RtAnimKeyFrameInterpolateMacro(anim, out, in1, in2, time)                                      \
    MACRO_START                                                                                        \
    {                                                                                                  \
        (anim)->keyFrameInterpolateCB((out), (in1), (in2), (time), (anim->pCurrentAnim->customData));  \
    }                                                                                                  \
    MACRO_STOP

#define RtAnimKeyFrameBlendMacro(anim, out, in1, in2, fAlpha)    \
    MACRO_START                                                  \
    {                                                            \
        (anim)->keyFrameBlendCB((out), (in1), (in2), (fAlpha));  \
    }                                                            \
    MACRO_STOP

#define RtAnimKeyFrameAddTogetherMacro(anim, out, in1, in2)  \
    MACRO_START                                              \
    {                                                        \
        (anim)->keyFrameAddCB((out), (in1), (in2));          \
    }                                                        \
    MACRO_STOP

#ifdef __cplusplus
extern "C" {
#endif

RtAnimAnimation* RtAnimAnimationCreate(RwInt32 typeID, RwInt32 numFrames, RwInt32 flags, RwReal duration);
RwBool RtAnimAnimationDestroy(RtAnimAnimation* animation);
void RtAnimAnimationFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc);
RwUInt32 RtAnimAnimationGetNumNodes(const RtAnimAnimation* animation);
RwBool RtAnimAnimationMakeDelta(RtAnimAnimation* animation, RwInt32 numNodes, RwReal time);
RtAnimAnimation* RtAnimAnimationRead(const RwChar* filename);
RwInt32 RtAnimAnimationStreamGetSize(const RtAnimAnimation* animation);
RtAnimAnimation* RtAnimAnimationStreamRead(RwStream* stream);
RwBool RtAnimAnimationStreamWrite(const RtAnimAnimation* animation, RwStream* stream);
RwBool RtAnimAnimationWrite(const RtAnimAnimation* animation, const RwChar* filename);
RtAnimInterpolatorInfo* RtAnimGetInterpolatorInfo(RwInt32 typeID);
RwBool RtAnimInitialize(void);
RwBool RtAnimInterpolatorAddAnimTime(RtAnimInterpolator* anim, RwReal time);
RwBool RtAnimInterpolatorAddSubInterpolator(RtAnimInterpolator* outAnim, RtAnimInterpolator* mainAnim, RtAnimInterpolator* subAnim);
RwBool RtAnimInterpolatorAddTogether(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim1, RtAnimInterpolator* inAnim2);
RwBool RtAnimInterpolatorBlend(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim1, RtAnimInterpolator* inAnim2, RwReal alpha);
RwBool RtAnimInterpolatorBlendSubInterpolator(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim1, RtAnimInterpolator* inAnim2, RwReal alpha);
RwBool RtAnimInterpolatorCopy(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim);
RtAnimInterpolator* RtAnimInterpolatorCreate(RwInt32 numNodes, RwInt32 maxInterpKeyFrameSize);
RtAnimInterpolator* RtAnimInterpolatorCreateSubInterpolator(RtAnimInterpolator* parentAnim, RwInt32 startNode, RwInt32 numNodes, RwInt32 maxInterpKeyFrameSize);
void RtAnimInterpolatorDestroy(RtAnimInterpolator* anim);
void RtAnimInterpolatorSetAnimCallBack(RtAnimInterpolator* anim, RtAnimCallBack callBack, RwReal time, void* data);
void RtAnimInterpolatorSetAnimLoopCallBack(RtAnimInterpolator* anim, RtAnimCallBack callBack, void* data);
RwBool RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator* animI, RtAnimAnimation* anim);
RwBool RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator* anim, RwReal time);
RwBool RtAnimInterpolatorSetKeyFrameCallBacks(RtAnimInterpolator* anim, RwInt32 keyFrameTypeID);
RwBool RtAnimInterpolatorSubAnimTime(RtAnimInterpolator* anim, RwReal time);
RwBool RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* interpolatorInfo);

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RwInt32 RtAnimAnimationGetTypeID(RtAnimAnimation* animation);
RtAnimAnimation* RtAnimInterpolatorGetCurrentAnim(RtAnimInterpolator* animI);
void RtAnimKeyFrameAddTogether(RtAnimInterpolator* animation, void* out, void* in1, void* in2);
void RtAnimKeyFrameApply(RtAnimInterpolator* animation, void* result, void* iFrame);
void RtAnimKeyFrameBlend(RtAnimInterpolator* animation, void* out, void* in1, void* in2, RwReal alpha);
void RtAnimKeyFrameInterpolate(RtAnimInterpolator* animation, void* out, void* in1, void* in2, RwReal time);
#endif

#ifdef __cplusplus
}
#endif

#if !(defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
#define RtAnimAnimationGetTypeID(animation) (animation->interpInfo->typeID)
#define RtAnimInterpolatorGetCurrentAnim(animI) ((animI)->pCurrentAnim)
#define RtAnimKeyFrameAddTogether(animation, out, in1, in2) RtAnimKeyFrameAddTogetherMacro(animation, out, in1, in2)
#define RtAnimKeyFrameApply(animation, out, in) RtAnimKeyFrameApplyMacro(animation, out, in)
#define RtAnimKeyFrameBlend(animation, out, in1, in2, alpha) RtAnimKeyFrameBlendMacro(animation, out, in1, in2, alpha)
#define RtAnimKeyFrameInterpolate(animation, out, in1, in2, time) RtAnimKeyFrameInterpolateMacro(animation, out, in1, in2, time)
#endif

#endif
