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

typedef struct RpHAnimHierarchy RpHAnimHierarchy;
typedef struct RpHAnimInterpFrame RpHAnimInterpFrame;
typedef struct RpHAnimKeyFrame RpHAnimKeyFrame;
typedef struct RpHAnimNodeInfo RpHAnimNodeInfo;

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

#define rpHANIMPOPPARENTMATRIX 0x01
#define rpHANIMPUSHPARENTMATRIX 0x02
#define rpHANIMSTDKEYFRAMESIZE sizeof(RpHAnimKeyFrame)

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

RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
RwBool RpHAnimFrameSetHierarchy(RwFrame* frame, RpHAnimHierarchy* hierarchy);
RpHAnimHierarchy* RpHAnimHierarchyCreate(RwInt32 numNodes, RwUInt32* nodeFlags, RwInt32* nodeIDs, RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize);
void RpHAnimKeyFrameAdd(void* pVoidOut, void* pVoidIn1, void* pVoidIn2);
void RpHAnimKeyFrameApply(void* pMatrix, void* pVoidIFrame);
void RpHAnimKeyFrameBlend(void* pVoidOut, void* pVoidIn1, void* pVoidIn2, RwReal fAlpha);
void RpHAnimKeyFrameInterpolate(void* pVoidOut, void* pVoidIn1, void* pVoidIn2, RwReal time, void* customData);
void RpHAnimKeyFrameMulRecip(void* pVoidFrame, void* pVoidStart);
RwInt32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation);
RtAnimAnimation* RpHAnimKeyFrameStreamRead(RwStream* stream, RtAnimAnimation* pAnimation);
RwBool RpHAnimKeyFrameStreamWrite(const RtAnimAnimation* pAnimation, RwStream* stream);
RwBool RpHAnimPluginAttach(void);

#ifdef __cplusplus
}
#endif

#endif
