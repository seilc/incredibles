#ifndef RPHANIM_H
#define RPHANIM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rwcore.h"
#include "rpworld.h"
#include "rpcriter.h"
#include "rtquat.h"
#include "rtanim.h"

typedef struct RpHAnimAtomicGlobalVars RpHAnimAtomicGlobalVars;
typedef struct RpHAnimFrameExtension RpHAnimFrameExtension;
typedef struct RpHAnimHierarchy RpHAnimHierarchy;
typedef struct RpHAnimInterpFrame RpHAnimInterpFrame;
typedef struct RpHAnimKeyFrame RpHAnimKeyFrame;
typedef struct RpHAnimNodeInfo RpHAnimNodeInfo;

struct RpHAnimAtomicGlobalVars
{
    RwInt32 engineOffset;
    RwFreeList* HAnimFreeList;
};

struct RpHAnimKeyFrame
{
    RpHAnimKeyFrame* prevFrame;
    RwReal time;
    RtQuat q;
    RwV3d t;
};

struct RpHAnimInterpFrame
{
    RpHAnimKeyFrame* keyFrame1;
    RpHAnimKeyFrame* keyFrame2;
    RtQuat q;
    RwV3d t;
};

struct RpHAnimNodeInfo
{
    RwInt32 nodeID;
    RwInt32 nodeIndex;
    RwInt32 flags;
    RwFrame* pFrame;
};

enum RpHAnimHierarchyFlag
{
    rpHANIMHIERARCHYSUBHIERARCHY = 0x1,
    rpHANIMHIERARCHYNOMATRICES = 0x2,
    rpHANIMHIERARCHYUPDATEMODELLINGMATRICES = 0x1000,
    rpHANIMHIERARCHYUPDATELTMS = 0x2000,
    rpHANIMHIERARCHYLOCALSPACEMATRICES = 0x4000,
    rpHANIMHIERARCHYFLAGFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RpHAnimHierarchyFlag RpHAnimHierarchyFlag;

struct RpHAnimHierarchy
{
    RwInt32 flags;
    RwInt32 numNodes;
    RwMatrix* pMatrixArray;
    void* pMatrixArrayUnaligned;
    RpHAnimNodeInfo* pNodeInfo;
    RwFrame* parentFrame;
    RpHAnimHierarchy* parentHierarchy;
    RwInt32 rootParentOffset;
    RtAnimInterpolator* currentAnim;
};

struct RpHAnimFrameExtension
{
    RwInt32 id;
    RpHAnimHierarchy* hierarchy;
};

#define rpHANIMPOPPARENTMATRIX 0x01
#define rpHANIMPUSHPARENTMATRIX 0x02
#define rpHANIMSTDKEYFRAMESIZE sizeof(RpHAnimKeyFrame)
#define rpHANIMSTDKEYFRAMETYPEID 0x1
#define rpHANIMSTREAMCURRENTVERSION 0x100
#define RpHAnimHierarchyGetFlagsMacro(hierarchy) ((hierarchy)->flags)
#define RpHAnimHierarchySetFlagsMacro(hierarchy, _flags) (((hierarchy)->flags = _flags), (hierarchy))

#define RpV3dInterpolate(o, a, s, b)                          \
    MACRO_START                                               \
    {                                                         \
        (o)->x = (((a)->x) + ((s)) * (((b)->x) - ((a)->x)));  \
        (o)->y = (((a)->y) + ((s)) * (((b)->y) - ((a)->y)));  \
        (o)->z = (((a)->z) + ((s)) * (((b)->z) - ((a)->z)));  \
    }                                                         \
    MACRO_STOP

#define RpHAnimKeyFrameToMatrixMacro(_matrix, _voidIFrame)                \
    MACRO_START                                                           \
    {                                                                     \
        RpHAnimInterpFrame* iFrame = (RpHAnimInterpFrame*)(_voidIFrame);  \
                                                                          \
        RtQuatUnitConvertToMatrix(&iFrame->q, (_matrix));                 \
        (_matrix)->pos.x = iFrame->t.x;                                   \
        (_matrix)->pos.y = iFrame->t.y;                                   \
        (_matrix)->pos.z = iFrame->t.z;                                   \
    }                                                                     \
    MACRO_STOP

#ifdef __cplusplus
extern "C" {
#endif

extern RpHAnimAtomicGlobalVars RpHAnimAtomicGlobals;

RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
RwInt32 RpHAnimFrameGetID(RwFrame* frame);
RwBool RpHAnimFrameSetHierarchy(RwFrame* frame, RpHAnimHierarchy* hierarchy);
RwBool RpHAnimFrameSetID(RwFrame* frame, RwInt32 id);
RpHAnimHierarchy* RpHAnimHierarchyAttach(RpHAnimHierarchy* hierarchy);
RpHAnimHierarchy* RpHAnimHierarchyAttachFrameIndex(RpHAnimHierarchy* hierarchy, RwInt32 nodeIndex);
RpHAnimHierarchy* RpHAnimHierarchyCreate(RwInt32 numNodes, RwUInt32* nodeFlags, RwInt32* nodeIDs, RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize);
RpHAnimHierarchy* RpHAnimHierarchyCreateFromHierarchy(RpHAnimHierarchy* hierarchy, RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize);
RpHAnimHierarchy* RpHAnimHierarchyCreateSubHierarchy(RpHAnimHierarchy* parentHierarchy, RwInt32 startNode, RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize);
RpHAnimHierarchy* RpHAnimHierarchyDestroy(RpHAnimHierarchy* hierarchy);
RpHAnimHierarchy* RpHAnimHierarchyDetach(RpHAnimHierarchy* hierarchy);
RpHAnimHierarchy* RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy* hierarchy, RwInt32 nodeIndex);
RwMatrix* RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy* hierarchy);
void RpHAnimHierarchySetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc);
RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* hierarchy);
RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, RwInt32 ID);
void RpHAnimKeyFrameAdd(void* pVoidOut, void* pVoidIn1, void* pVoidIn2);
void RpHAnimKeyFrameApply(void* pMatrix, void* pVoidIFrame);
void RpHAnimKeyFrameBlend(void* pVoidOut, void* pVoidIn1, void* pVoidIn2, RwReal fAlpha);
void RpHAnimKeyFrameInterpolate(void* pVoidOut, void* pVoidIn1, void* pVoidIn2, RwReal time, void* customData);
void RpHAnimKeyFrameMulRecip(void* pVoidFrame, void* pVoidStart);
RwInt32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation);
RtAnimAnimation* RpHAnimKeyFrameStreamRead(RwStream* stream, RtAnimAnimation* pAnimation);
RwBool RpHAnimKeyFrameStreamWrite(const RtAnimAnimation* pAnimation, RwStream* stream);
RwBool RpHAnimPluginAttach(void);

#ifdef RWDEBUG
RwBool RpHAnimHierarchyAddAnimTime(RpHAnimHierarchy* hierarchy, RwReal time);
RwBool RpHAnimHierarchyAddSubHierarchy(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* mainHierarchy, RpHAnimHierarchy* subHierarchy);
RwBool RpHAnimHierarchyAddTogether(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy1, RpHAnimHierarchy* inHierarchy2);
RwBool RpHAnimHierarchyBlend(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy1, RpHAnimHierarchy* inHierarchy2, RwReal alpha);
RwBool RpHAnimHierarchyBlendSubHierarchy(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy1, RpHAnimHierarchy* inHierarchy2, RwReal alpha);
RwBool RpHAnimHierarchyCopy(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy);
RtAnimAnimation* RpHAnimHierarchyGetCurrentAnim(RpHAnimHierarchy* hierarchy);
RpHAnimHierarchyFlag RpHAnimHierarchyGetFlags(RpHAnimHierarchy* hierarchy);
void RpHAnimHierarchySetAnimCallBack(RpHAnimHierarchy* hierarchy, RtAnimCallBack callBack, RwReal time, void* data);
void RpHAnimHierarchySetAnimLoopCallBack(RpHAnimHierarchy* hierarchy, RtAnimCallBack callBack, void* data);
RwBool RpHAnimHierarchySetCurrentAnim(RpHAnimHierarchy* hierarchy, RtAnimAnimation* anim);
RwBool RpHAnimHierarchySetCurrentAnimTime(RpHAnimHierarchy* hierarchy, RwReal time);
RpHAnimHierarchy* RpHAnimHierarchySetFlags(RpHAnimHierarchy* hierarchy, RpHAnimHierarchyFlag flags);
RwBool RpHAnimHierarchySetKeyFrameCallBacks(RpHAnimHierarchy* hierarchy, RwInt32 keyFrameTypeID);
RwBool RpHAnimHierarchySubAnimTime(RpHAnimHierarchy* hierarchy, RwReal time);
#endif

#ifdef __cplusplus
}
#endif

#endif
