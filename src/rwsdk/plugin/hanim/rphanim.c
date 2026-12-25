#include "rphanim.h"
#include "rpdbgerr.h"

#define rpHANIMMATRIXALIGNMENT 16 // GUESSED NAME
#define HANIMMATRIXSTACKHEIGHT 32

typedef struct HAnimFrameLinkData HAnimFrameLinkData;

// GUESSED NAMES
struct HAnimFrameLinkData
{
    RpHAnimHierarchy* hierarchy;
    RwInt32 id;
};

#ifdef RWDEBUG
RwInt32 rpHANIMStackDepth = 0;
#endif

RpHAnimAtomicGlobalVars RpHAnimAtomicGlobals;
static RwInt32 _rpHAnimHierarchyFreeListBlockSize = 128;
static RwInt32 _rpHAnimHierarchyFreeListPreallocBlocks = 1;
static RwFreeList _rpHAnimHierarchyFreeList;

static RwFrame* HAnimFramesLinkToHierarchy(RwFrame* rootFrame, void* pData)
{
    RpHAnimHierarchy* pHierarchy = (RpHAnimHierarchy*)pData;
    RwInt32 i;

    RWFUNCTION("HAnimFramesLinkToHierarchy");
    RWASSERT(rootFrame);
    RWASSERT(pData);

    for (i = 0; i < pHierarchy->numNodes; i++)
    {
        if (RpHAnimFrameGetID(rootFrame) == pHierarchy->pNodeInfo[i].nodeID)
        {
            pHierarchy->pNodeInfo[i].pFrame = rootFrame;
        }
    }

    RwFrameUpdateObjects(rootFrame);
    RwFrameForAllChildren(rootFrame, HAnimFramesLinkToHierarchy, pData);

    RWRETURN(rootFrame);
}

static RwFrame* HAnimFrameLinkToHierarchy(RwFrame* rootFrame, void* pData)
{
    HAnimFrameLinkData* pLink = (HAnimFrameLinkData*)pData;
    RpHAnimHierarchy* pHierarchy = pLink->hierarchy;
    RwInt32 i;

    RWFUNCTION("HAnimFrameLinkToHierarchy");
    RWASSERT(rootFrame);
    RWASSERT(pData);

    if (RpHAnimFrameGetID(rootFrame) == pLink->id)
    {
        for (i = 0; i < pHierarchy->numNodes; i++)
        {
            if (pHierarchy->pNodeInfo[i].nodeID == pLink->id)
            {
                pHierarchy->pNodeInfo[i].pFrame = rootFrame;
            }
        }
    }

    RwFrameUpdateObjects(rootFrame);
    RwFrameForAllChildren(rootFrame, HAnimFrameLinkToHierarchy, pData);

    RWRETURN(rootFrame);
}

void RpHAnimHierarchySetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rpHAnimHierarchyFreeListBlockSize = blockSize;
    _rpHAnimHierarchyFreeListPreallocBlocks = numBlocksToPrealloc;
}

static void* HAnimOpen(void* instance, RwInt32 offset, RwInt32 size)
{
    RtAnimInterpolatorInfo interpInfo;

    RWFUNCTION("HAnimOpen");
    RWASSERT_L(353, instance);

    RpHAnimAtomicGlobals.HAnimFreeList = RwFreeListCreateAndPreallocateSpace(sizeof(RpHAnimHierarchy), _rpHAnimHierarchyFreeListBlockSize, sizeof(RwUInt32), _rpHAnimHierarchyFreeListPreallocBlocks, &_rpHAnimHierarchyFreeList, rwMEMHINTDUR_GLOBAL | rwID_HANIMPLUGIN);

    if (RpHAnimAtomicGlobals.HAnimFreeList == NULL)
    {
        instance = NULL;
    }

    interpInfo.typeID = rpHANIMSTDKEYFRAMETYPEID;
    interpInfo.interpKeyFrameSize = sizeof(RpHAnimInterpFrame);
    interpInfo.animKeyFrameSize = sizeof(RpHAnimKeyFrame);
    interpInfo.keyFrameApplyCB = RpHAnimKeyFrameApply;
    interpInfo.keyFrameBlendCB = RpHAnimKeyFrameBlend;
    interpInfo.keyFrameInterpolateCB = RpHAnimKeyFrameInterpolate;
    interpInfo.keyFrameAddCB = RpHAnimKeyFrameAdd;
    interpInfo.keyFrameMulRecipCB = RpHAnimKeyFrameMulRecip;
    interpInfo.keyFrameStreamReadCB = RpHAnimKeyFrameStreamRead;
    interpInfo.keyFrameStreamWriteCB = RpHAnimKeyFrameStreamWrite;
    interpInfo.keyFrameStreamGetSizeCB = RpHAnimKeyFrameStreamGetSize;
    interpInfo.customDataSize = 0;

    RtAnimRegisterInterpolationScheme(&interpInfo);

    RWRETURN(instance);
}

static void* HAnimClose(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("HAnimClose");
    RWASSERT_L(394, instance);

    if (RpHAnimAtomicGlobals.HAnimFreeList)
    {
        RwFreeListDestroy(RpHAnimAtomicGlobals.HAnimFreeList);
        RpHAnimAtomicGlobals.HAnimFreeList = (RwFreeList*)NULL;
    }

    RWRETURN(instance);
}

static void* HAnimConstructor(void* object, RwInt32 offset, RwInt32 size)
{
    RpHAnimFrameExtension* frameExt;
    RWFUNCTION("HAnimConstructor");
    RWASSERT_L(419, object);

    frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, object, RpHAnimAtomicGlobals.engineOffset);
    frameExt->hierarchy = (RpHAnimHierarchy*)NULL;
    frameExt->id = -1;

    RWRETURN(object);
}

static void* HAnimDestructor(void* object, RwInt32 offset, RwInt32 size)
{
    RpHAnimFrameExtension* frameExt;

    RWFUNCTION("HAnimDestructor");
    RWASSERT_L(436, object);

    frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, object, RpHAnimAtomicGlobals.engineOffset);
    if (frameExt->hierarchy)
    {
        RpHAnimHierarchy* pHierarchy = frameExt->hierarchy;
        RwInt32 frameNum;

        for (frameNum = 0; frameNum < pHierarchy->numNodes; frameNum++)
        {
            if (pHierarchy->pNodeInfo[frameNum].pFrame)
            {
            }

            pHierarchy->pNodeInfo[frameNum].pFrame = (RwFrame*)NULL;
        }

        if (pHierarchy->parentFrame == object)
        {
            RpHAnimHierarchyDestroy(pHierarchy);
        }

        frameExt->hierarchy = (RpHAnimHierarchy*)NULL;
    }
    frameExt->id = -1;

    RWRETURN(object);
}

static void* HAnimCopy(void* dstObject, const void* srcObject, RwInt32 offset, RwInt32 size)
{
    const RpHAnimFrameExtension* srcFrameExt;
    RpHAnimFrameExtension* dstFrameExt;

    RWFUNCTION("HAnimCopy");
    RWASSERT_L(481, srcObject);
    RWASSERT_L(482, dstObject);

    srcFrameExt = RWPLUGINOFFSET(const RpHAnimFrameExtension, srcObject, RpHAnimAtomicGlobals.engineOffset);
    dstFrameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, dstObject, RpHAnimAtomicGlobals.engineOffset);

    dstFrameExt->id = srcFrameExt->id;
    if (srcFrameExt->hierarchy)
    {
        RpHAnimHierarchy* srcHierarchy = srcFrameExt->hierarchy;
        if (!(srcHierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
        {
            RpHAnimHierarchy* dstHierarchy;
            RwInt32 i;

            dstHierarchy = RpHAnimHierarchyCreate(srcHierarchy->numNodes, (RwUInt32*)NULL, (RwInt32*)NULL, (RpHAnimHierarchyFlag)srcHierarchy->flags, srcHierarchy->currentAnim->maxInterpKeyFrameSize);

            for (i = 0; i < dstHierarchy->numNodes; i++)
            {
                dstHierarchy->pNodeInfo[i].pFrame = (RwFrame*)NULL;
                dstHierarchy->pNodeInfo[i].flags = srcHierarchy->pNodeInfo[i].flags;
                dstHierarchy->pNodeInfo[i].nodeIndex = srcHierarchy->pNodeInfo[i].nodeIndex;
                dstHierarchy->pNodeInfo[i].nodeID = srcHierarchy->pNodeInfo[i].nodeID;
            }

            dstFrameExt->hierarchy = dstHierarchy;
            dstHierarchy->parentFrame = (RwFrame*)dstObject;
        }
    }

    RWRETURN(dstObject);
}

static RwStream* HAnimWrite(RwStream* stream, RwInt32 len, const void* object, RwInt32 offset, RwInt32 size)
{
    RwInt32 i;
    const RpHAnimFrameExtension* frameExt;
    RpHAnimNodeInfo* pNodeInfo;
    RpHAnimHierarchy* animHierarchy;
    RwInt32 streamVersion = rpHANIMSTREAMCURRENTVERSION;

    RWFUNCTION("HAnimWrite");
    RWASSERT_L(548, stream);
    RWASSERT_L(549, object);

    if (!RwStreamWriteInt32(stream, &streamVersion, sizeof(streamVersion)))
    {
        RWRETURN((RwStream*)NULL);
    }

    frameExt = RWPLUGINOFFSET(const RpHAnimFrameExtension, object, RpHAnimAtomicGlobals.engineOffset);

    if (!RwStreamWriteInt32(stream, &frameExt->id, sizeof(frameExt->id)))
    {
        RWRETURN((RwStream*)NULL);
    }

    animHierarchy = frameExt->hierarchy;

    if (animHierarchy && !(animHierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
    {
        if (!RwStreamWriteInt32(stream, &animHierarchy->numNodes, sizeof(animHierarchy->numNodes)))
        {
            RWRETURN((RwStream*)NULL);
        }

        if (!RwStreamWriteInt32(stream, &animHierarchy->flags, sizeof(animHierarchy->flags)))
        {
            RWRETURN((RwStream*)NULL);
        }

        if (!RwStreamWriteInt32(stream, &animHierarchy->currentAnim->maxInterpKeyFrameSize, sizeof(animHierarchy->currentAnim->maxInterpKeyFrameSize)))
        {
            RWRETURN((RwStream*)NULL);
        }

        pNodeInfo = animHierarchy->pNodeInfo;

        for (i = 0; i < animHierarchy->numNodes; i++)
        {
            if (!RwStreamWriteInt32(stream, &pNodeInfo->nodeID, sizeof(pNodeInfo->nodeID)))
            {
                RWRETURN((RwStream*)NULL);
            }

            if (!RwStreamWriteInt32(stream, &pNodeInfo->nodeIndex, sizeof(pNodeInfo->nodeIndex)))
            {
                RWRETURN((RwStream*)NULL);
            }

            if (!RwStreamWriteInt32(stream, &pNodeInfo->flags, sizeof(pNodeInfo->flags)))
            {
                RWRETURN((RwStream*)NULL);
            }

            pNodeInfo++;
        }
    }
    else
    {
        RwInt32 numNodes = 0;

        if (!RwStreamWriteInt32(stream, &numNodes, sizeof(numNodes)))
        {
            RWRETURN((RwStream*)NULL);
        }
    }

    RWRETURN(stream);
}

static RwStream* HAnimRead(RwStream* stream, RwInt32 len, void* object, RwInt32 offset, RwInt32 size)
{
    RwInt32 i;
    RwInt32 numNodes;
    RwInt32 streamVersion;
    RpHAnimNodeInfo* pNodeInfo;
    RpHAnimHierarchy* pHierarchy;
    RpHAnimFrameExtension* frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, object, RpHAnimAtomicGlobals.engineOffset);

    RWFUNCTION("HAnimRead");
    RWASSERT_L(669, stream);
    RWASSERT_L(670, object);

    if (!RwStreamReadInt32(stream, &streamVersion, sizeof(streamVersion)))
    {
        RWRETURN((RwStream*)NULL);
    }

    if (streamVersion != rpHANIMSTREAMCURRENTVERSION)
    {
        RWRETURN((RwStream*)NULL);
    }

    if (!RwStreamReadInt32(stream, &frameExt->id, sizeof(frameExt->id)))
    {
        RWRETURN((RwStream*)NULL);
    }

    if (!RwStreamReadInt32(stream, &numNodes, sizeof(numNodes)))
    {
        RWRETURN((RwStream*)NULL);
    }

    if (numNodes > 0)
    {
        RpHAnimHierarchyFlag flags;
        RwInt32 maxInterpKeyFrameSize;

        if (!RwStreamReadInt32(stream, (RwInt32*)&flags, sizeof(flags)))
        {
            RWRETURN((RwStream*)NULL);
        }

        if (!RwStreamReadInt32(stream, &maxInterpKeyFrameSize, sizeof(maxInterpKeyFrameSize)))
        {
            RWRETURN((RwStream*)NULL);
        }

        pHierarchy = (RpHAnimHierarchy*)RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, rwMEMHINTDUR_EVENT | rwID_HANIMPLUGIN);

        // BUG: clears the hierarchy before checking it
        memset(pHierarchy, 0, sizeof(RpHAnimHierarchy));

        RWASSERT_L(720, pHierarchy);

        if (pHierarchy)
        {
            void* ptr = NULL;

            pHierarchy->currentAnim = RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);

            pHierarchy->flags = flags;
            pHierarchy->parentFrame = (RwFrame*)object;

            pHierarchy->numNodes = numNodes;

            pHierarchy->parentHierarchy = pHierarchy;

            if (pHierarchy->flags & rpHANIMHIERARCHYNOMATRICES)
            {
                pHierarchy->pMatrixArray = (RwMatrix*)NULL;
                pHierarchy->pMatrixArrayUnaligned = NULL;
            }
            else
            {
                ptr = (void*)RwMalloc_L(numNodes * sizeof(RwMatrix) + (rpHANIMMATRIXALIGNMENT - 1), rwMEMHINTDUR_EVENT | rwID_HANIMPLUGIN, 749);

                pHierarchy->pMatrixArray = (RwMatrix*)(((RwUInt32)ptr + (rpHANIMMATRIXALIGNMENT - 1)) & ~(rpHANIMMATRIXALIGNMENT - 1));
                pHierarchy->pMatrixArrayUnaligned = ptr;
            }

            pHierarchy->pNodeInfo = (RpHAnimNodeInfo*)RwMalloc_L(numNodes * sizeof(RpHAnimNodeInfo), rwMEMHINTDUR_EVENT | rwID_HANIMPLUGIN, 755);

            pNodeInfo = pHierarchy->pNodeInfo;

            // BUG: a failed read leaks the hierarchy
            for (i = 0; i < pHierarchy->numNodes; i++)
            {
                if (!RwStreamReadInt32(stream, &pNodeInfo->nodeID, sizeof(pNodeInfo->nodeID)))
                {
                    RWRETURN((RwStream*)NULL);
                }

                if (!RwStreamReadInt32(stream, &pNodeInfo->nodeIndex, sizeof(pNodeInfo->nodeIndex)))
                {
                    RWRETURN((RwStream*)NULL);
                }

                if (!RwStreamReadInt32(stream, &pNodeInfo->flags, sizeof(pNodeInfo->flags)))
                {
                    RWRETURN((RwStream*)NULL);
                }

                pNodeInfo->pFrame = (RwFrame*)NULL;

                pNodeInfo++;
            }
        }

        frameExt->hierarchy = pHierarchy;
    }

    RWRETURN(stream);
}

static RwInt32 HAnimSize(const void* object, RwInt32 offset, RwInt32 size)
{
    RwBool needToStream;
    const RpHAnimFrameExtension* frameExt = RWPLUGINOFFSET(const RpHAnimFrameExtension, object, RpHAnimAtomicGlobals.engineOffset);

    RWFUNCTION("HAnimSize");

    needToStream = (frameExt->id != -1) || (frameExt->hierarchy != NULL);

    if (needToStream)
    {
        RwInt32 size;

        size = sizeof(RwInt32);
        size += sizeof(RwInt32);
        size += sizeof(RwInt32);

        if (frameExt->hierarchy && !(frameExt->hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
        {
            size += sizeof(RwInt32);
            size += sizeof(RwInt32);
            size += frameExt->hierarchy->numNodes * (sizeof(RwInt32) + sizeof(RwInt32) + sizeof(RwInt32));
        }

        RWRETURN(size);
    }

    RWRETURN(0);
}

RwBool RpHAnimPluginAttach(void)
{
    RwInt32 success = 0;
    RWFUNCTION("RpHAnimPluginAttach");

    if (RwEngineRegisterPlugin(0, rwID_HANIMPLUGIN, HAnimOpen, HAnimClose) < 0)
    {
        RWRETURN(FALSE);
    }

    RpHAnimAtomicGlobals.engineOffset = RwFrameRegisterPlugin(sizeof(RpHAnimFrameExtension), rwID_HANIMPLUGIN, HAnimConstructor, HAnimDestructor, HAnimCopy);

    success = RwFrameRegisterPluginStream(rwID_HANIMPLUGIN, HAnimRead, HAnimWrite, HAnimSize);

    RWRETURN((success >= 0) && (RpHAnimAtomicGlobals.engineOffset >= 0));
}

#ifdef RWDEBUG
RpHAnimHierarchy* RpHAnimHierarchySetFlags(RpHAnimHierarchy* hierarchy, RpHAnimHierarchyFlag flags)
{
    RWFUNCTION("RpHAnimHierarchySetFlags");
    RWASSERT(hierarchy);

    RpHAnimHierarchySetFlagsMacro(hierarchy, flags);

    RWRETURN(hierarchy);
}

RpHAnimHierarchyFlag RpHAnimHierarchyGetFlags(RpHAnimHierarchy* hierarchy)
{
    RpHAnimHierarchyFlag result;

    RWFUNCTION("RpHAnimHierarchyGetFlags");
    RWASSERT(hierarchy);

    result = (RpHAnimHierarchyFlag)RpHAnimHierarchyGetFlagsMacro(hierarchy);

    RWRETURN(result);
}
#endif

RpHAnimHierarchy* RpHAnimHierarchyCreate(RwInt32 numNodes, RwUInt32* nodeFlags, RwInt32* nodeIDs, RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize)
{
    void* ptr;
    RpHAnimHierarchy* pHierarchy;
    RwInt32 node;

    RWFUNCTION("RpHAnimHierarchyCreate");
    RWASSERT_L(1042, numNodes >= 1);

    ptr = (void*)RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, rwMEMHINTDUR_EVENT | rwID_HANIMPLUGIN);

    pHierarchy = (RpHAnimHierarchy*)ptr;

    pHierarchy->currentAnim = RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);

    pHierarchy->flags = flags;
    pHierarchy->numNodes = numNodes;
    pHierarchy->parentFrame = (RwFrame*)NULL;

    if (!(flags & rpHANIMHIERARCHYNOMATRICES))
    {
        ptr = (void*)RwMalloc_L(numNodes * sizeof(RwMatrix) + (rpHANIMMATRIXALIGNMENT - 1), rwMEMHINTDUR_EVENT | rwID_HANIMPLUGIN, 1058);

        pHierarchy->pMatrixArray = (RwMatrix*)(((RwUInt32)ptr + (rpHANIMMATRIXALIGNMENT - 1)) & ~(rpHANIMMATRIXALIGNMENT - 1));
        pHierarchy->pMatrixArrayUnaligned = ptr;
    }
    else
    {
        pHierarchy->pMatrixArray = (RwMatrix*)NULL;
        pHierarchy->pMatrixArrayUnaligned = NULL;
    }

    pHierarchy->pNodeInfo = (RpHAnimNodeInfo*)RwMalloc_L(numNodes * sizeof(RpHAnimNodeInfo), rwMEMHINTDUR_EVENT | rwID_HANIMPLUGIN, 1070);

    for (node = 0; node < numNodes; node++)
    {
        pHierarchy->pNodeInfo[node].pFrame = (RwFrame*)NULL;
        if (nodeIDs)
        {
            pHierarchy->pNodeInfo[node].nodeID = nodeIDs[node];
        }
        pHierarchy->pNodeInfo[node].nodeIndex = node;
        if (nodeFlags)
        {
            pHierarchy->pNodeInfo[node].flags = nodeFlags[node];
        }
    }

    pHierarchy->parentHierarchy = pHierarchy;

    RWRETURN(pHierarchy);
}

RpHAnimHierarchy* RpHAnimHierarchyDestroy(RpHAnimHierarchy* hierarchy)
{
    RwFrame* parentFrame;

    RWFUNCTION("RpHAnimHierarchyDestroy");
    RWASSERT_L(1113, NULL != hierarchy);

    parentFrame = hierarchy->parentFrame;
    if (!(hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
    {
        if (!(hierarchy->flags & rpHANIMHIERARCHYNOMATRICES))
        {
            RwFree(hierarchy->pMatrixArrayUnaligned);
        }
        RwFree(hierarchy->pNodeInfo);
    }

    hierarchy->pMatrixArrayUnaligned = NULL;
    hierarchy->pMatrixArray = (RwMatrix*)NULL;
    hierarchy->pNodeInfo = (RpHAnimNodeInfo*)NULL;

    RtAnimInterpolatorDestroy(hierarchy->currentAnim);

    RwFreeListFree(RpHAnimAtomicGlobals.HAnimFreeList, hierarchy);
    hierarchy = (RpHAnimHierarchy*)NULL;

    if (parentFrame)
    {
        RpHAnimFrameExtension* frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, parentFrame, RpHAnimAtomicGlobals.engineOffset);

        frameExt->hierarchy = (RpHAnimHierarchy*)NULL;
    }

    RWRETURN(hierarchy);
}

RpHAnimHierarchy* RpHAnimHierarchyCreateSubHierarchy(RpHAnimHierarchy* parentHierarchy, RwInt32 startNode, RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize)
{
    RpHAnimHierarchy* pHierarchy;
    RpHAnimNodeInfo* pNodeInfo;
    RwFrame* parentFrame;
    RwInt32 numSubNodes = 1, depth = 0;
    RwInt32 i;

    RWFUNCTION("RpHAnimHierarchyCreateSubHierarchy");
    RWASSERT(parentHierarchy);
    RWASSERT(parentHierarchy->numNodes > startNode);

    pNodeInfo = &parentHierarchy->pNodeInfo[startNode];

    if (!(pNodeInfo->flags & rpHANIMPOPPARENTMATRIX))
    {
        depth = 1;
    }

    while (depth)
    {
        pNodeInfo = &parentHierarchy->pNodeInfo[startNode + numSubNodes];

        if (pNodeInfo->flags & rpHANIMPUSHPARENTMATRIX)
        {
            depth++;
        }

        if (pNodeInfo->flags & rpHANIMPOPPARENTMATRIX)
        {
            depth--;
        }

        numSubNodes++;
    }

    pHierarchy = (RpHAnimHierarchy*)RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, rwMEMHINTDUR_EVENT | rwID_HANIMPLUGIN);

    pHierarchy->flags = flags | rpHANIMHIERARCHYSUBHIERARCHY;
    pHierarchy->numNodes = numSubNodes;

    pHierarchy->currentAnim = RtAnimInterpolatorCreateSubInterpolator(parentHierarchy->currentAnim, startNode, numSubNodes, maxInterpKeyFrameSize);

    if (startNode == 0)
    {
        pHierarchy->rootParentOffset = -1;
    }
    else
    {
        RwInt32 parentStack[HANIMMATRIXSTACKHEIGHT];
        RwInt32* stackTop = parentStack;
        RwInt32 parent = -1;

        for (i = 0; i < startNode; i++)
        {
            if (parentHierarchy->pNodeInfo[i].flags & rpHANIMPUSHPARENTMATRIX)
            {
                *stackTop++ = parent;
            }

            if (parentHierarchy->pNodeInfo[i].flags & rpHANIMPOPPARENTMATRIX)
            {
                parent = *--stackTop;
            }
            else
            {
                parent = i;
            }
        }

        pHierarchy->rootParentOffset = parent;
    }

    parentFrame = parentHierarchy->pNodeInfo[startNode].pFrame;
    pHierarchy->parentFrame = parentFrame;
    pHierarchy->pMatrixArray = &parentHierarchy->pMatrixArray[startNode];
    pHierarchy->pMatrixArrayUnaligned = NULL;
    pHierarchy->pNodeInfo = &parentHierarchy->pNodeInfo[startNode];
    pHierarchy->parentHierarchy = parentHierarchy;

    RWRETURN(pHierarchy);
}

RpHAnimHierarchy* RpHAnimHierarchyCreateFromHierarchy(RpHAnimHierarchy* hierarchy, RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize)
{
    RpHAnimHierarchy* pNewHierarchy;
    RwInt32 i;
    RwInt32 numNodes;

    RWFUNCTION("RpHAnimHierarchyCreateFromHierarchy");
    RWASSERT(hierarchy);
    RWASSERT((hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY) == 0);

    numNodes = hierarchy->numNodes;

    pNewHierarchy = RpHAnimHierarchyCreate(numNodes, (RwUInt32*)NULL, (RwInt32*)NULL, flags, maxInterpKeyFrameSize);

    for (i = 0; i < pNewHierarchy->numNodes; i++)
    {
        pNewHierarchy->pNodeInfo[i].pFrame = (RwFrame*)NULL;
        pNewHierarchy->pNodeInfo[i].flags = hierarchy->pNodeInfo[i].flags;
        pNewHierarchy->pNodeInfo[i].nodeIndex = hierarchy->pNodeInfo[i].nodeIndex;
        pNewHierarchy->pNodeInfo[i].nodeID = hierarchy->pNodeInfo[i].nodeID;
    }

    RWRETURN(pNewHierarchy);
}

RpHAnimHierarchy* RpHAnimHierarchyAttach(RpHAnimHierarchy* hierarchy)
{
    RWFUNCTION("RpHAnimHierarchyAttach");
    RWASSERT(hierarchy);

    HAnimFramesLinkToHierarchy(hierarchy->parentFrame, (void*)hierarchy);

    RWRETURN(hierarchy);
}

RpHAnimHierarchy* RpHAnimHierarchyDetach(RpHAnimHierarchy* hierarchy)
{
    RwInt32 i;

    RWFUNCTION("RpHAnimHierarchyDetach");
    RWASSERT(hierarchy);

    for (i = 0; i < hierarchy->numNodes; i++)
    {
        hierarchy->pNodeInfo[i].pFrame = (RwFrame*)NULL;
    }

    RWRETURN(hierarchy);
}

RpHAnimHierarchy* RpHAnimHierarchyAttachFrameIndex(RpHAnimHierarchy* hierarchy, RwInt32 nodeIndex)
{
    HAnimFrameLinkData linkData;

    RWFUNCTION("RpHAnimHierarchyAttachFrameIndex");
    RWASSERT(hierarchy);

    linkData.id = hierarchy->pNodeInfo[nodeIndex].nodeID;
    linkData.hierarchy = hierarchy;

    HAnimFrameLinkToHierarchy(hierarchy->parentFrame, (void*)&linkData);

    RWRETURN(hierarchy);
}

RpHAnimHierarchy* RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy* hierarchy, RwInt32 nodeIndex)
{
    RWFUNCTION("RpHAnimHierarchyDetachFrameIndex");
    RWASSERT(hierarchy);

    hierarchy->pNodeInfo[nodeIndex].pFrame = (RwFrame*)NULL;

    RWRETURN(hierarchy);
}

RwMatrix* RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy* hierarchy)
{
    RwMatrix* result = (RwMatrix*)NULL;

    RWFUNCTION("RpHAnimHierarchyGetMatrixArray");
    RWASSERT(hierarchy);

    result = hierarchy->pMatrixArray;

    RWRETURN(result);
}

RwBool RpHAnimFrameSetHierarchy(RwFrame* frame, RpHAnimHierarchy* hierarchy)
{
    RpHAnimFrameExtension* frameExt;
    RWFUNCTION("RpHAnimFrameSetHierarchy");
    RWASSERT_L(1498, frame);

    frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, frame, RpHAnimAtomicGlobals.engineOffset);

    if (frameExt->hierarchy)
    {
        frameExt->hierarchy->parentFrame = (RwFrame*)NULL;
    }

    frameExt->hierarchy = hierarchy;
    if (hierarchy)
    {
        hierarchy->parentFrame = frame;
    }

    RWRETURN(TRUE);
}

RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame)
{
    RpHAnimFrameExtension* frameExt;
    RpHAnimHierarchy* result = (RpHAnimHierarchy*)NULL;

    RWFUNCTION("RpHAnimFrameGetHierarchy");
    RWASSERT_L(1537, frame);

    frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, frame, RpHAnimAtomicGlobals.engineOffset);
    result = frameExt->hierarchy;

    RWRETURN(result);
}

RwBool RpHAnimFrameSetID(RwFrame* frame, RwInt32 id)
{
    RpHAnimFrameExtension* frameExt;

    RWFUNCTION("RpHAnimFrameSetID");
    RWASSERT(frame);

    frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, frame, RpHAnimAtomicGlobals.engineOffset);
    frameExt->id = id;

    RWRETURN(TRUE);
}

RwInt32 RpHAnimFrameGetID(RwFrame* frame)
{
    RpHAnimFrameExtension* frameExt;
    RwInt32 result = -1;

    RWFUNCTION("RpHAnimFrameGetID");
    RWASSERT(frame);

    frameExt = RWPLUGINOFFSET(RpHAnimFrameExtension, frame, RpHAnimAtomicGlobals.engineOffset);
    result = frameExt->id;

    RWRETURN(result);
}

RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, RwInt32 ID)
{
    RwInt32 i;
    RwInt32 result = -1;
    RpHAnimNodeInfo* pNodeInfo;

    RWFUNCTION("RpHAnimIDGetIndex");
    RWASSERT(hierarchy);

    pNodeInfo = hierarchy->pNodeInfo;

    for (i = 0; i < hierarchy->numNodes; i++)
    {
        if (ID == pNodeInfo[i].nodeID)
        {
            result = i;
            break;
        }
    }

    RWRETURN(result);
}

static RwBool HAnimHierarchyUpdateFramesOnly(RpHAnimHierarchy* hierarchy)
{
    RwInt32 i;
    RwMatrix parentMatrix;
    RwMatrix parentStack[HANIMMATRIXSTACKHEIGHT];
    RwMatrix* stackTop;
    RwUInt8* currentInterpKeyFrame;
    RpHAnimNodeInfo* currentNodeInfo;
    RwInt32 flags = hierarchy->flags;
    RwFrame* frame;
    RtAnimKeyFrameApplyCallBack keyFrameApplyCB;
    RwInt32 currentInterpKeyFrameSize;

    RWFUNCTION("HAnimHierarchyUpdateFramesOnly");
    RWASSERT(hierarchy);
    RWASSERT(!(flags & rpHANIMHIERARCHYLOCALSPACEMATRICES));
    RWASSERT(hierarchy->parentFrame);

    frame = RwFrameGetParent(hierarchy->parentFrame);

    if (frame)
    {
        if (!RwFrameDirty(frame))
        {
            RwMatrixCopy(&parentMatrix, RwFrameGetLTM(frame));
        }
        else
        {
            RwMatrixCopy(&parentMatrix, RwFrameGetMatrix(frame));

            frame = RwFrameGetParent(frame);
            while (frame)
            {
                RwMatrix tempMatrix;

                RwMatrixCopy(&tempMatrix, &parentMatrix);
                RwMatrixMultiply(&parentMatrix, &tempMatrix, RwFrameGetMatrix(frame));
                frame = RwFrameGetParent(frame);
            }
        }
    }
    else
    {
        RwMatrixSetIdentity(&parentMatrix);
    }

    if (flags & rpHANIMHIERARCHYUPDATELTMS)
    {
        if (!rwObjectTestPrivateFlags(hierarchy->parentFrame->root, rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ))
        {
            rwLinkListAddLLLink(&RWSRCGLOBAL(dirtyFrameList), &hierarchy->parentFrame->root->inDirtyListLink);
            rwObjectSetPrivateFlags(hierarchy->parentFrame->root, rwObjectGetPrivateFlags(hierarchy->parentFrame->root) | rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
        }
    }

    keyFrameApplyCB = hierarchy->currentAnim->keyFrameApplyCB;
    currentInterpKeyFrameSize = hierarchy->currentAnim->currentInterpKeyFrameSize;
    stackTop = &parentStack[1];
    currentNodeInfo = hierarchy->pNodeInfo;
    currentInterpKeyFrame = (RwUInt8*)rtANIMGETINTERPFRAME(hierarchy->currentAnim, 0);

    for (i = 0; i < hierarchy->numNodes; i++)
    {
        RwMatrix matrix;
        RwFrame* pFrame;
        RwMatrix ltm;

        RWASSERTM(stackTop > parentStack, ("Invalid hierarchy node flags."));

        if (keyFrameApplyCB == RpHAnimKeyFrameApply)
        {
            RpHAnimKeyFrameToMatrixMacro(&matrix, currentInterpKeyFrame);
        }
        else
        {
            keyFrameApplyCB(&matrix, currentInterpKeyFrame);
        }

        RwMatrixMultiply(&ltm, &matrix, &parentMatrix);

        pFrame = currentNodeInfo->pFrame;
        if (pFrame)
        {
            if (flags & rpHANIMHIERARCHYUPDATEMODELLINGMATRICES)
            {
                RwMatrixCopy(RwFrameGetMatrix(pFrame), &matrix);
                if (!(flags & rpHANIMHIERARCHYUPDATELTMS))
                {
                    RwFrameUpdateObjects(pFrame);
                }
            }

            if (flags & rpHANIMHIERARCHYUPDATELTMS)
            {
                RwMatrixCopy(&pFrame->ltm, &ltm);
                rwObjectSetPrivateFlags(pFrame, (rwObjectGetPrivateFlags(pFrame) & ~rwFRAMEPRIVATESUBTREESYNCLTM) | rwFRAMEPRIVATESUBTREESYNCOBJ);
            }
        }

        switch (currentNodeInfo->flags & (rpHANIMPOPPARENTMATRIX | rpHANIMPUSHPARENTMATRIX))
        {
            case rpHANIMPUSHPARENTMATRIX:
                RWASSERT(stackTop < &parentStack[HANIMMATRIXSTACKHEIGHT]);
                RwMatrixCopy(stackTop++, &parentMatrix);
                RwMatrixCopy(&parentMatrix, &ltm);
                break;

            case rpHANIMPOPPARENTMATRIX:
                RwMatrixCopy(&parentMatrix, --stackTop);
                break;

            case 0:
                RwMatrixCopy(&parentMatrix, &ltm);
                break;

            default:
                break;
        }

        currentInterpKeyFrame += currentInterpKeyFrameSize;
        currentNodeInfo++;
    }

    RWRETURN(TRUE);
}

RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* hierarchy)
{
    RwInt32 i;
    RwMatrix rootMatrix;
    RwMatrix identityMatrix;
    RwMatrix* parentStack[HANIMMATRIXSTACKHEIGHT];
    RwMatrix** stackTop;
    RwMatrix* parentMatrix;
    RwMatrix* currentMatrix;
    RwUInt8* currentInterpKeyFrame;
    RpHAnimNodeInfo* currentNodeInfo;
    RwInt32 flags;
    RwFrame* frame = (RwFrame*)NULL;
    RwBool needRootMatrix;
    RtAnimKeyFrameApplyCallBack keyFrameApplyCB;
    RwInt32 currentInterpKeyFrameSize;

    RWFUNCTION("RpHAnimHierarchyUpdateMatrices");
    RWASSERT(hierarchy);

    flags = hierarchy->flags;

    if (flags & rpHANIMHIERARCHYNOMATRICES)
    {
        RWRETURN(HAnimHierarchyUpdateFramesOnly(hierarchy));
    }

    needRootMatrix = FALSE;

    if ((flags & rpHANIMHIERARCHYSUBHIERARCHY) && (hierarchy->rootParentOffset != -1))
    {
        parentMatrix = &hierarchy->parentHierarchy->pMatrixArray[hierarchy->rootParentOffset];

        if ((flags & rpHANIMHIERARCHYUPDATELTMS) && (flags & rpHANIMHIERARCHYLOCALSPACEMATRICES))
        {
            frame = hierarchy->parentHierarchy->parentFrame;
            needRootMatrix = TRUE;
        }
    }
    else if (flags & rpHANIMHIERARCHYLOCALSPACEMATRICES)
    {
        RwMatrixSetIdentity(&identityMatrix);
        parentMatrix = &identityMatrix;

        if (flags & rpHANIMHIERARCHYUPDATELTMS)
        {
            frame = hierarchy->parentFrame;
            needRootMatrix = TRUE;
        }
    }
    else
    {
        frame = hierarchy->parentFrame;
        parentMatrix = &rootMatrix;
        needRootMatrix = TRUE;
    }

    if (needRootMatrix)
    {
        if (frame && RwFrameGetParent(frame))
        {
            RwFrame* parent = RwFrameGetParent(frame);

            if (!RwFrameDirty(parent))
            {
                RwMatrixCopy(&rootMatrix, RwFrameGetLTM(parent));
            }
            else
            {
                RwMatrixCopy(&rootMatrix, RwFrameGetMatrix(parent));

                parent = RwFrameGetParent(parent);
                while (parent)
                {
                    RwMatrix tempMatrix;

                    RwMatrixCopy(&tempMatrix, &rootMatrix);
                    RwMatrixMultiply(&rootMatrix, &tempMatrix, RwFrameGetMatrix(parent));
                    parent = RwFrameGetParent(parent);
                }
            }
        }
        else
        {
            RwMatrixSetIdentity(&rootMatrix);
        }
    }

    if (flags & rpHANIMHIERARCHYUPDATELTMS)
    {
        if (!rwObjectTestPrivateFlags(hierarchy->parentFrame->root, rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ))
        {
            rwLinkListAddLLLink(&RWSRCGLOBAL(dirtyFrameList), &hierarchy->parentFrame->root->inDirtyListLink);
            rwObjectSetPrivateFlags(hierarchy->parentFrame->root, rwObjectGetPrivateFlags(hierarchy->parentFrame->root) | rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
        }
    }

    keyFrameApplyCB = hierarchy->currentAnim->keyFrameApplyCB;
    currentInterpKeyFrameSize = hierarchy->currentAnim->currentInterpKeyFrameSize;
    currentMatrix = hierarchy->pMatrixArray;
    stackTop = &parentStack[1];
    currentNodeInfo = hierarchy->pNodeInfo;
    currentInterpKeyFrame = (RwUInt8*)rtANIMGETINTERPFRAME(hierarchy->currentAnim, 0);

    for (i = 0; i < hierarchy->numNodes; i++)
    {
        RwMatrix matrix;
        RwFrame* pFrame;

        RWASSERTM(stackTop > parentStack, ("Invalid hierarchy node flags."));

        if (keyFrameApplyCB == RpHAnimKeyFrameApply)
        {
            RpHAnimKeyFrameToMatrixMacro(&matrix, currentInterpKeyFrame);
        }
        else
        {
            keyFrameApplyCB(&matrix, currentInterpKeyFrame);
        }

        RwMatrixMultiply(currentMatrix, &matrix, parentMatrix);

        pFrame = currentNodeInfo->pFrame;
        if (pFrame)
        {
            if (flags & rpHANIMHIERARCHYUPDATEMODELLINGMATRICES)
            {
                RwMatrixCopy(RwFrameGetMatrix(pFrame), &matrix);
                if (!(flags & rpHANIMHIERARCHYUPDATELTMS))
                {
                    RwFrameUpdateObjects(pFrame);
                }
            }

            if (flags & rpHANIMHIERARCHYUPDATELTMS)
            {
                if (flags & rpHANIMHIERARCHYLOCALSPACEMATRICES)
                {
                    RwMatrixMultiply(&pFrame->ltm, currentMatrix, &rootMatrix);
                }
                else
                {
                    RwMatrixCopy(&pFrame->ltm, currentMatrix);
                }
                rwObjectSetPrivateFlags(pFrame, (rwObjectGetPrivateFlags(pFrame) & ~rwFRAMEPRIVATESUBTREESYNCLTM) | rwFRAMEPRIVATESUBTREESYNCOBJ);
            }
        }

        switch (currentNodeInfo->flags & (rpHANIMPOPPARENTMATRIX | rpHANIMPUSHPARENTMATRIX))
        {
            case rpHANIMPUSHPARENTMATRIX:
                RWASSERT(stackTop < &parentStack[HANIMMATRIXSTACKHEIGHT]);
                *stackTop++ = parentMatrix;
                parentMatrix = currentMatrix;
                break;

            case rpHANIMPOPPARENTMATRIX:
                parentMatrix = *--stackTop;
                break;

            case 0:
                parentMatrix = currentMatrix;
                break;

            default:
                break;
        }

        currentInterpKeyFrame += currentInterpKeyFrameSize;
        currentMatrix++;
        currentNodeInfo++;
    }

    RWRETURN(TRUE);
}

#ifdef RWDEBUG
RwBool RpHAnimHierarchySetCurrentAnim(RpHAnimHierarchy* hierarchy, RtAnimAnimation* anim)
{
    RWFUNCTION("RpHAnimHierarchySetCurrentAnim");
    RWASSERT(hierarchy);
    RWASSERT(hierarchy->currentAnim);
    RWASSERT(anim);

    RWRETURN(RtAnimInterpolatorSetCurrentAnim(hierarchy->currentAnim, anim));
}

RtAnimAnimation* RpHAnimHierarchyGetCurrentAnim(RpHAnimHierarchy* hierarchy)
{
    RWFUNCTION("RpHAnimHierarchyGetCurrentAnim");
    RWASSERT(hierarchy);

    RWRETURN(RtAnimInterpolatorGetCurrentAnim(hierarchy->currentAnim));
}

RwBool RpHAnimHierarchySetCurrentAnimTime(RpHAnimHierarchy* hierarchy, RwReal time)
{
    RWFUNCTION("RpHAnimHierarchySetCurrentAnimTime");
    RWASSERT(hierarchy);
    RWASSERT(hierarchy->currentAnim);

    RWRETURN(RtAnimInterpolatorSetCurrentTime(hierarchy->currentAnim, time));
}

RwBool RpHAnimHierarchyAddAnimTime(RpHAnimHierarchy* hierarchy, RwReal time)
{
    RWFUNCTION("RpHAnimHierarchyAddAnimTime");
    RWASSERT(hierarchy);
    RWASSERT(hierarchy->currentAnim);

    RWRETURN(RtAnimInterpolatorAddAnimTime(hierarchy->currentAnim, time));
}

RwBool RpHAnimHierarchySubAnimTime(RpHAnimHierarchy* hierarchy, RwReal time)
{
    RWFUNCTION("RpHAnimHierarchySubAnimTime");
    RWASSERT(hierarchy);
    RWASSERT(hierarchy->currentAnim);

    RWRETURN(RtAnimInterpolatorSubAnimTime(hierarchy->currentAnim, time));
}

RwBool RpHAnimHierarchySetKeyFrameCallBacks(RpHAnimHierarchy* hierarchy, RwInt32 keyFrameTypeID)
{
    RWFUNCTION("RpHAnimHierarchySetKeyFrameCallBacks");
    RWASSERT(hierarchy);
    RWASSERT(hierarchy->currentAnim);

    RWRETURN(RtAnimInterpolatorSetKeyFrameCallBacks(hierarchy->currentAnim, keyFrameTypeID));
}

RwBool RpHAnimHierarchyBlend(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy1, RpHAnimHierarchy* inHierarchy2, RwReal alpha)
{
    RWFUNCTION("RpHAnimHierarchyBlend");
    RWASSERT(outHierarchy);
    RWASSERT(inHierarchy1);
    RWASSERT(inHierarchy2);

    RWRETURN(RtAnimInterpolatorBlend(outHierarchy->currentAnim, inHierarchy1->currentAnim, inHierarchy2->currentAnim, alpha));
}

RwBool RpHAnimHierarchyAddTogether(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy1, RpHAnimHierarchy* inHierarchy2)
{
    RWFUNCTION("RpHAnimHierarchyAddTogether");
    RWASSERT(outHierarchy);
    RWASSERT(inHierarchy1);
    RWASSERT(inHierarchy2);

    RWRETURN(RtAnimInterpolatorAddTogether(outHierarchy->currentAnim, inHierarchy1->currentAnim, inHierarchy2->currentAnim));
}

void RpHAnimHierarchySetAnimCallBack(RpHAnimHierarchy* hierarchy, RtAnimCallBack callBack, RwReal time, void* data)
{
    RWFUNCTION("RpHAnimHierarchySetAnimCallBack");
    RWASSERT(hierarchy);

    RtAnimInterpolatorSetAnimCallBack(hierarchy->currentAnim, callBack, time, data);

    RWRETURNVOID();
}

void RpHAnimHierarchySetAnimLoopCallBack(RpHAnimHierarchy* hierarchy, RtAnimCallBack callBack, void* data)
{
    RWFUNCTION("RpHAnimHierarchySetAnimLoopCallBack");
    RWASSERT(hierarchy);

    RtAnimInterpolatorSetAnimLoopCallBack(hierarchy->currentAnim, callBack, data);

    RWRETURNVOID();
}

RwBool RpHAnimHierarchyBlendSubHierarchy(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy1, RpHAnimHierarchy* inHierarchy2, RwReal alpha)
{
    RWFUNCTION("RpHAnimHierarchyBlendSubHierarchy");
    RWASSERT(outHierarchy);
    RWASSERT(inHierarchy1);
    RWASSERT(inHierarchy2);

    RWRETURN(RtAnimInterpolatorBlendSubInterpolator(outHierarchy->currentAnim, inHierarchy1->currentAnim, inHierarchy2->currentAnim, alpha));
}

RwBool RpHAnimHierarchyAddSubHierarchy(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* mainHierarchy, RpHAnimHierarchy* subHierarchy)
{
    RWFUNCTION("RpHAnimHierarchyAddSubHierarchy");
    RWASSERT(outHierarchy);
    RWASSERT(mainHierarchy);
    RWASSERT(subHierarchy);

    RWRETURN(RtAnimInterpolatorAddSubInterpolator(outHierarchy->currentAnim, mainHierarchy->currentAnim, subHierarchy->currentAnim));
}

RwBool RpHAnimHierarchyCopy(RpHAnimHierarchy* outHierarchy, RpHAnimHierarchy* inHierarchy)
{
    RWFUNCTION("RpHAnimHierarchyCopy");
    RWASSERT(outHierarchy);
    RWASSERT(inHierarchy);
    RWASSERT(outHierarchy->numNodes == inHierarchy->numNodes);

    RWRETURN(RtAnimInterpolatorCopy(outHierarchy->currentAnim, inHierarchy->currentAnim));
}
#endif
