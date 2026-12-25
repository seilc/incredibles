#include "rtanim.h"
#include "rpdbgerr.h"

#define rtANIMMAXINTERPOLATORS 16 // GUESSED NAME

#define AnimKeyFramePtrValid(_anim, _keyFrame)                                                                             \
    (((RwUInt8*)(_keyFrame) >= (RwUInt8*)(_anim)->pFrames) &&                                                              \
     ((RwUInt8*)(_keyFrame) < ((RwUInt8*)(_anim)->pFrames + (_anim)->interpInfo->animKeyFrameSize * (_anim)->numFrames)))

RwInt32 RtAnimInterpolatorInfoBlockNumEntries = 0;
RtAnimInterpolatorInfo RtAnimInterpolatorInfoBlock[rtANIMMAXINTERPOLATORS];
RwFreeList* RtAnimAnimationFreeList;
RwFreeList RtAnimAnimationFreeListSpace;
static RwInt32 _rtAnimAnimationFreeListBlockSize = 128;
static RwInt32 _rtAnimAnimationFreeListPreallocBlocks = 1;

void RtAnimAnimationFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rtAnimAnimationFreeListBlockSize = blockSize;
    _rtAnimAnimationFreeListPreallocBlocks = numBlocksToPrealloc;
}

static void* AnimOpen(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("AnimOpen");
    RWASSERT(instance);

    RtAnimAnimationFreeList = RwFreeListCreateAndPreallocateSpace(sizeof(RtAnimAnimation), _rtAnimAnimationFreeListBlockSize, sizeof(RwUInt32), _rtAnimAnimationFreeListPreallocBlocks, &RtAnimAnimationFreeListSpace, rwMEMHINTDUR_GLOBAL | rwID_ANIMANIMATION);

    if (RtAnimAnimationFreeList == NULL)
    {
        instance = NULL;
    }

    RWRETURN(instance);
}

static void* AnimClose(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("AnimClose");
    RWASSERT(instance);

    RtAnimInterpolatorInfoBlockNumEntries = 0;

    if (RtAnimAnimationFreeList)
    {
        RwFreeListDestroy(RtAnimAnimationFreeList);
        RtAnimAnimationFreeList = (RwFreeList*)NULL;
    }

    RWRETURN(instance);
}

RwBool RtAnimInitialize(void)
{
    RwInt32 offset;

    RWFUNCTION("RtAnimInitialize");

    offset = RwEngineRegisterPlugin(0, rwPLUGIN_ID, AnimOpen, AnimClose);

    RWRETURN(offset > 0);
}

RwBool RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* interpInfo)
{
    RWFUNCTION("RtAnimRegisterInterpolationScheme");
    RWASSERT_L(243, interpInfo);
    RWASSERT_L(244, interpInfo->animKeyFrameSize >= 0);
    RWASSERT_L(245, interpInfo->interpKeyFrameSize >= 0);

    if (RtAnimInterpolatorInfoBlockNumEntries < rtANIMMAXINTERPOLATORS)
    {
        RwInt32 i;

        for (i = 0; i < RtAnimInterpolatorInfoBlockNumEntries; i++)
        {
            if (RtAnimInterpolatorInfoBlock[i].typeID == interpInfo->typeID)
            {
                RWERROR_L(257, (E_RT_ANIM_INTERP_IDINUSE));
                RWRETURN(FALSE);
            }
        }

        RtAnimInterpolatorInfoBlock[RtAnimInterpolatorInfoBlockNumEntries] = *interpInfo;

        RtAnimInterpolatorInfoBlockNumEntries++;

        RWRETURN(TRUE);
    }

    RWERROR_L(269, (E_RT_ANIM_INTERP_BLOCKFULL));
    RWRETURN(FALSE);
}

RtAnimInterpolatorInfo* RtAnimGetInterpolatorInfo(RwInt32 typeID)
{
    RwInt32 i;

    RWFUNCTION("RtAnimGetInterpolatorInfo");

    for (i = 0; i < RtAnimInterpolatorInfoBlockNumEntries; i++)
    {
        if (RtAnimInterpolatorInfoBlock[i].typeID == typeID)
        {
            RWRETURN(&RtAnimInterpolatorInfoBlock[i]);
        }
    }

    RWERROR((E_RT_ANIM_INTERP_IDUNKNOWN));
    RWRETURN((RtAnimInterpolatorInfo*)NULL);
}

RtAnimAnimation* RtAnimAnimationCreate(RwInt32 typeID, RwInt32 numFrames, RwInt32 flags, RwReal duration)
{
    RtAnimAnimation* animation;
    RtAnimInterpolatorInfo* interpInfo;

    RWFUNCTION("RtAnimAnimationCreate");
    RWASSERT(numFrames > 0);

    interpInfo = RtAnimGetInterpolatorInfo(typeID);

    if (interpInfo == NULL)
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    animation = (RtAnimAnimation*)RwMalloc(sizeof(RtAnimAnimation) + numFrames * interpInfo->animKeyFrameSize + interpInfo->customDataSize, rwMEMHINTDUR_EVENT | rwID_ANIMANIMATION);

    animation->numFrames = numFrames;
    animation->duration = duration;
    animation->flags = flags;
    animation->interpInfo = interpInfo;
    animation->pFrames = (void*)&animation[1];

    if (interpInfo->customDataSize > 0)
    {
        animation->customData = (void*)((RwUInt8*)animation->pFrames + numFrames * interpInfo->animKeyFrameSize);
    }
    else
    {
        animation->customData = NULL;
    }

    RWRETURN(animation);
}

RwBool RtAnimAnimationDestroy(RtAnimAnimation* animation)
{
    RWFUNCTION("RtAnimAnimationDestroy");
    RWASSERT(animation);

    RwFree(animation);

    RWRETURN(TRUE);
}

RtAnimAnimation* RtAnimAnimationRead(const RwChar* filename)
{
    RwStream* stream;
    RtAnimAnimation* animation;

    RWFUNCTION("RtAnimAnimationRead");
    RWASSERT(filename);

    stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);

    if (stream == NULL)
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    if (!RwStreamFindChunk(stream, rwID_ANIMANIMATION, (RwUInt32*)NULL, (RwUInt32*)NULL))
    {
        // BUG: never closes stream
        RWRETURN((RtAnimAnimation*)NULL);
    }

    animation = RtAnimAnimationStreamRead(stream);

    RwStreamClose(stream, NULL);

    RWRETURN(animation);
}

RwBool RtAnimAnimationWrite(const RtAnimAnimation* animation, const RwChar* filename)
{
    RwStream* stream;

    RWFUNCTION("RtAnimAnimationWrite");
    RWASSERT(animation);
    RWASSERT(filename);

    stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMWRITE, filename);

    if (stream == NULL)
    {
        RWRETURN(FALSE);
    }

    RtAnimAnimationStreamWrite(animation, stream);

    RwStreamClose(stream, NULL);

    RWRETURN(TRUE);
}

RtAnimAnimation* RtAnimAnimationStreamRead(RwStream* stream)
{
    RtAnimAnimation* pAnimation;
    RtAnimInterpolatorInfo* interpInfo;
    RwInt32 version;
    RwInt32 typeID;
    RwInt32 numFrames;
    RwInt32 flags;
    RwReal duration;
#ifdef RWDEBUG
    void* pFramesCheck;
#endif

    RWFUNCTION("RtAnimAnimationStreamRead");
    RWASSERT(stream);

    if (!RwStreamReadInt32(stream, &version, sizeof(version)))
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    if (version != rtANIMSTREAMCURRENTVERSION)
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    if (!RwStreamReadInt32(stream, &typeID, sizeof(typeID)))
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    interpInfo = RtAnimGetInterpolatorInfo(typeID);

    if (interpInfo == NULL)
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    if (!RwStreamReadInt32(stream, &numFrames, sizeof(numFrames)))
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    if (!RwStreamReadInt32(stream, &flags, sizeof(flags)))
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    if (!RwStreamReadReal(stream, &duration, sizeof(duration)))
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

    if ((pAnimation = RtAnimAnimationCreate(typeID, numFrames, flags, duration)) == NULL)
    {
        RWRETURN((RtAnimAnimation*)NULL);
    }

#ifdef RWDEBUG
    pFramesCheck = pAnimation->pFrames;
#endif

    RWASSERT(interpInfo->keyFrameStreamReadCB);
    interpInfo->keyFrameStreamReadCB(stream, pAnimation);

    RWASSERTM(pAnimation->pFrames == pFramesCheck, ("This function has allocated memory for keyframes, but this appears to have been done a second time in the keyFrameStreamReadCB."));

    RWRETURN(pAnimation);
}

RwBool RtAnimAnimationStreamWrite(const RtAnimAnimation* animation, RwStream* stream)
{
    RwInt32 version = rtANIMSTREAMCURRENTVERSION;

    RWFUNCTION("RtAnimAnimationStreamWrite");
    RWASSERT(animation);
    RWASSERT(stream);

    RwStreamWriteChunkHeader(stream, rwID_ANIMANIMATION, RtAnimAnimationStreamGetSize(animation));

    if (!RwStreamWriteInt32(stream, &version, sizeof(version)))
    {
        RWRETURN(FALSE);
    }

    if (!RwStreamWriteInt32(stream, &animation->interpInfo->typeID, sizeof(animation->interpInfo->typeID)))
    {
        RWRETURN(FALSE);
    }

    if (!RwStreamWriteInt32(stream, &animation->numFrames, sizeof(animation->numFrames)))
    {
        RWRETURN(FALSE);
    }

    if (!RwStreamWriteInt32(stream, &animation->flags, sizeof(animation->flags)))
    {
        RWRETURN(FALSE);
    }

    if (!RwStreamWriteReal(stream, &animation->duration, sizeof(animation->duration)))
    {
        RWRETURN(FALSE);
    }

    RWASSERT(animation->interpInfo->keyFrameStreamWriteCB);
    animation->interpInfo->keyFrameStreamWriteCB(animation, stream);

    RWRETURN(TRUE);
}

RwInt32 RtAnimAnimationStreamGetSize(const RtAnimAnimation* animation)
{
    RwInt32 size = 0;

    RWFUNCTION("RtAnimAnimationStreamGetSize");
    RWASSERT(animation);

    size += sizeof(RwInt32);
    size += sizeof(animation->interpInfo->typeID);
    size += sizeof(animation->numFrames);
    size += sizeof(animation->flags);
    size += sizeof(animation->duration);

    RWASSERT(animation->interpInfo->keyFrameStreamGetSizeCB);
    size += animation->interpInfo->keyFrameStreamGetSizeCB(animation);

    RWRETURN(size);
}

RwUInt32 RtAnimAnimationGetNumNodes(const RtAnimAnimation* animation)
{
    RtAnimKeyFrameHeader* kf;
    RwInt32 kfSize;
    RwUInt32 numNodes;

    RWFUNCTION("RtAnimAnimationGetNumNodes");
    RWASSERT(animation);
    RWASSERT(animation->pFrames);
    RWASSERT(animation->numFrames > 0);

    numNodes = 0;
    kfSize = animation->interpInfo->animKeyFrameSize;
    kf = (RtAnimKeyFrameHeader*)animation->pFrames;

    while (kf->prevFrame != animation->pFrames)
    {
        kf = (RtAnimKeyFrameHeader*)((RwUInt8*)kf + kfSize);
        numNodes++;

        RWASSERTM((RwUInt8*)kf < ((RwUInt8*)animation->pFrames + animation->numFrames*kfSize), ("Invalid prevFrame pointers in animation."));
    }

    RWASSERT(numNodes > 0);

    RWRETURN(numNodes);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RwInt32 RtAnimAnimationGetTypeID(RtAnimAnimation* animation)
{
    RwInt32 typeID;

    RWFUNCTION("RtAnimAnimationGetTypeID");
    RWASSERT(animation);

    typeID = animation->interpInfo->typeID;

    RWRETURN(typeID);
}
#endif

RtAnimInterpolator* RtAnimInterpolatorCreate(RwInt32 numNodes, RwInt32 maxInterpKeyFrameSize)
{
    void* ptr;
    RtAnimInterpolator* anim;

    RWFUNCTION("RtAnimInterpolatorCreate");
    RWASSERT_L(825, numNodes >= 1);

    ptr = RwMalloc_L(sizeof(RtAnimInterpolator) + numNodes * maxInterpKeyFrameSize, rwMEMHINTDUR_EVENT | rwID_ANIMANIMATION, 829);

    anim = (RtAnimInterpolator*)ptr;

    anim->numNodes = numNodes;

    anim->pCurrentAnim = (RtAnimAnimation*)NULL;
    anim->pNextFrame = NULL;
    anim->currentTime = 0.0f;

    anim->pAnimCallBack = (RtAnimCallBack)NULL;
    anim->animCallBackTime = -1.0f;
    anim->pAnimCallBackData = NULL;
    anim->pAnimLoopCallBack = (RtAnimCallBack)NULL;
    anim->pAnimLoopCallBackData = NULL;

    anim->currentInterpKeyFrameSize = maxInterpKeyFrameSize;
    anim->currentAnimKeyFrameSize = -1;
    anim->maxInterpKeyFrameSize = maxInterpKeyFrameSize;

    anim->isSubInterpolator = FALSE;
    anim->offsetInParent = 0;
    anim->parentAnimation = anim;

    anim->keyFrameApplyCB = NULL;
    anim->keyFrameInterpolateCB = NULL;
    anim->keyFrameBlendCB = NULL;
    anim->keyFrameAddCB = NULL;

    RWRETURN(anim);
}

void RtAnimInterpolatorDestroy(RtAnimInterpolator* anim)
{
    RWFUNCTION("RtAnimInterpolatorDestroy");
    RWASSERT_L(878, anim);

    RwFree(anim);

    RWRETURNVOID();
}

RwBool RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator* animI, RtAnimAnimation* anim)
{
    RwInt32 i;
    RtAnimInterpolatorInfo* interpInfo;
    RwUInt8* interpKeyFrame;
    RwUInt8* keyFrame1;
    RwUInt8* keyFrame2;

    RWFUNCTION("RtAnimInterpolatorSetCurrentAnim");
    RWASSERT(animI);
    RWASSERT(anim);
    RWASSERT(anim->numFrames >= animI->numNodes * 2);

    animI->pCurrentAnim = anim;
    animI->currentTime = 0.0f;

    interpInfo = anim->interpInfo;

    animI->currentInterpKeyFrameSize = interpInfo->interpKeyFrameSize;
    RWASSERT(animI->currentInterpKeyFrameSize <= animI->maxInterpKeyFrameSize);
    animI->currentAnimKeyFrameSize = interpInfo->animKeyFrameSize;
    animI->keyFrameApplyCB = interpInfo->keyFrameApplyCB;
    animI->keyFrameBlendCB = interpInfo->keyFrameBlendCB;
    animI->keyFrameInterpolateCB = interpInfo->keyFrameInterpolateCB;
    animI->keyFrameAddCB = interpInfo->keyFrameAddCB;

    for (i = 0; i < animI->numNodes; i++)
    {
        animI->keyFrameInterpolateCB(rtANIMGETINTERPFRAME(animI, i), (RwUInt8*)anim->pFrames + i * animI->currentAnimKeyFrameSize, (RwUInt8*)anim->pFrames + (i + animI->numNodes) * animI->currentAnimKeyFrameSize, 0.0f, anim->customData);
    }

    interpKeyFrame = (RwUInt8*)rtANIMGETINTERPFRAME(animI, 0);
    keyFrame1 = (RwUInt8*)anim->pFrames;
    keyFrame2 = (RwUInt8*)anim->pFrames + animI->numNodes * animI->currentAnimKeyFrameSize;

    for (i = 0; i < animI->numNodes; i++)
    {
        RtAnimInterpFrameHeader* interpFrame = (RtAnimInterpFrameHeader*)interpKeyFrame;

        interpFrame->keyFrame1 = (RtAnimKeyFrameHeader*)keyFrame1;
        interpFrame->keyFrame2 = (RtAnimKeyFrameHeader*)keyFrame2;

        interpKeyFrame += animI->currentInterpKeyFrameSize;
        keyFrame1 += animI->currentAnimKeyFrameSize;
        keyFrame2 += animI->currentAnimKeyFrameSize;
    }

    animI->pNextFrame = (RwUInt8*)anim->pFrames + animI->currentAnimKeyFrameSize * animI->numNodes * 2;

    RWRETURN(TRUE);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RtAnimAnimation* RtAnimInterpolatorGetCurrentAnim(RtAnimInterpolator* animI)
{
    RWFUNCTION("RtAnimInterpolatorGetCurrentAnim");
    RWASSERT(animI);

    RWRETURN(animI->pCurrentAnim);
}
#endif

RwBool RtAnimInterpolatorSetKeyFrameCallBacks(RtAnimInterpolator* anim, RwInt32 keyFrameTypeID)
{
    RtAnimInterpolatorInfo* interpInfo;

    RWFUNCTION("RtAnimInterpolatorSetKeyFrameCallBacks");
    RWASSERT(anim);

    interpInfo = RtAnimGetInterpolatorInfo(keyFrameTypeID);

    if (interpInfo == NULL)
    {
        RWRETURN(FALSE);
    }

    anim->keyFrameApplyCB = interpInfo->keyFrameApplyCB;
    anim->keyFrameBlendCB = interpInfo->keyFrameBlendCB;
    anim->keyFrameInterpolateCB = interpInfo->keyFrameInterpolateCB;
    anim->keyFrameAddCB = interpInfo->keyFrameAddCB;

    RWRETURN(TRUE);
}

void RtAnimInterpolatorSetAnimLoopCallBack(RtAnimInterpolator* anim, RtAnimCallBack callBack, void* data)
{
    RWFUNCTION("RtAnimInterpolatorSetAnimLoopCallBack");
    RWASSERT(anim);

    anim->pAnimLoopCallBack = callBack;
    anim->pAnimLoopCallBackData = data;

    RWRETURNVOID();
}

void RtAnimInterpolatorSetAnimCallBack(RtAnimInterpolator* anim, RtAnimCallBack callBack, RwReal time, void* data)
{
    RWFUNCTION("RtAnimInterpolatorSetAnimCallBack");
    RWASSERT(anim);

    anim->pAnimCallBack = callBack;
    anim->animCallBackTime = time;
    anim->pAnimCallBackData = data;

    RWRETURNVOID();
}

RwBool RtAnimInterpolatorCopy(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim)
{
    RWFUNCTION("RtAnimInterpolatorCopy");
    RWASSERT(outAnim);
    RWASSERT(inAnim);
    RWASSERT(outAnim->numNodes == inAnim->numNodes);

    memcpy(rtANIMGETINTERPFRAME(outAnim, 0), rtANIMGETINTERPFRAME(inAnim, 0), outAnim->currentInterpKeyFrameSize * outAnim->numNodes);

    RWRETURN(TRUE);
}

RwBool RtAnimInterpolatorSubAnimTime(RtAnimInterpolator* interp, RwReal time)
{
    RtAnimAnimation* anim;
    RwBool doCallBack = FALSE;
    RwBool looped = FALSE;

    RWFUNCTION("RtAnimInterpolatorSubAnimTime");
    RWASSERT(interp);
    RWASSERT(time >= 0.0f);

    doCallBack |= ((interp->currentTime > interp->animCallBackTime) && (interp->currentTime - time <= interp->animCallBackTime));

    anim = interp->pCurrentAnim;
    interp->currentTime -= time;

    if (interp->currentTime < 0.0f)
    {
        RwReal duration = anim->duration;

        while (interp->currentTime < 0.0f)
        {
            interp->currentTime += duration;
        }

        time = interp->currentTime;

        RtAnimInterpolatorSetCurrentAnim(interp, anim);
        RtAnimInterpolatorAddAnimTime(interp, time);

        doCallBack |= (interp->currentTime < interp->animCallBackTime);
        looped = TRUE;
    }
    else
    {
        RtAnimInterpFrameHeader* interpFrameHdr = rtANIMGETINTERPFRAME(interp, 0);
        RwInt32 i;

        for (i = interp->numNodes; i; i--)
        {
            RWASSERT(AnimKeyFramePtrValid(anim, interpFrameHdr->keyFrame1));
            RWASSERT(AnimKeyFramePtrValid(anim, interpFrameHdr->keyFrame2));

            while (interp->currentTime < interpFrameHdr->keyFrame1->time)
            {
                interpFrameHdr->keyFrame2 = interpFrameHdr->keyFrame1;
                interpFrameHdr->keyFrame1 = interpFrameHdr->keyFrame1->prevFrame;
            }

            RtAnimKeyFrameInterpolate(interp, interpFrameHdr, interpFrameHdr->keyFrame1, interpFrameHdr->keyFrame2, interp->currentTime);

            interpFrameHdr = (RtAnimInterpFrameHeader*)((RwUInt8*)interpFrameHdr + interp->currentInterpKeyFrameSize);
        }

        interp->pNextFrame = NULL;
    }

    if (doCallBack && interp->pAnimCallBack)
    {
        if (!interp->pAnimCallBack(interp, interp->pAnimCallBackData))
        {
            interp->pAnimCallBack = (RtAnimCallBack)NULL;
        }
    }

    if (looped && interp->pAnimLoopCallBack)
    {
        if (!interp->pAnimLoopCallBack(interp, interp->pAnimLoopCallBackData))
        {
            interp->pAnimLoopCallBack = (RtAnimCallBack)NULL;
        }
    }

    RWRETURN(TRUE);
}

RwBool RtAnimInterpolatorAddAnimTime(RtAnimInterpolator* interp, RwReal time)
{
    RWFUNCTION("RtAnimInterpolatorAddAnimTime");
    RWASSERT(interp);
    RWASSERT(time >= 0.0f);

    if (time > 0.0f)
    {
        RtAnimAnimation* anim = interp->pCurrentAnim;
        RwReal duration = anim->duration;
        RwInt32 numNodes = interp->numNodes;
        RwBool looped = FALSE;
        RwBool doCallBack = FALSE;
        RwUInt8* lastFrame;
        RtAnimInterpFrameHeader* interpFrame;
        RwInt32 i;

        doCallBack |= ((interp->currentTime < interp->animCallBackTime) && (time + interp->currentTime >= interp->animCallBackTime));

        interp->currentTime += time;

        if (interp->currentTime > duration)
        {
            RwReal currentTime;

            looped = TRUE;

            while (interp->currentTime > duration)
            {
                interp->currentTime -= duration;
                doCallBack |= (interp->currentTime >= interp->animCallBackTime);
            }

            currentTime = interp->currentTime;
            RtAnimInterpolatorSetCurrentAnim(interp, anim);
            interp->currentTime = currentTime;
        }

        if (interp->pNextFrame == NULL)
        {
            RwReal currentTime = interp->currentTime;

            RtAnimInterpolatorSetCurrentAnim(interp, anim);
            interp->currentTime = currentTime;
            RWASSERT(interp->pNextFrame);
        }

        lastFrame = (RwUInt8*)anim->pFrames;
        lastFrame += anim->numFrames * interp->currentAnimKeyFrameSize;
        i = 0;

        while ((RwUInt8*)interp->pNextFrame < lastFrame)
        {
            RtAnimKeyFrameHeader* prevFrame = ((RtAnimKeyFrameHeader*)interp->pNextFrame)->prevFrame;
#ifdef RWDEBUG
            RwInt32 count = 0;
#endif

            RWASSERT(AnimKeyFramePtrValid(anim, prevFrame));

            if (prevFrame->time > interp->currentTime)
            {
                break;
            }

            do
            {
                RWASSERTM(count < numNodes, ("Infinite loop. Either an RtAnimInterpFrameHeader or RtAnimAnimation previous frame pointer is probably invalid."));
#ifdef RWDEBUG
                count++;
#endif

                interpFrame = rtANIMGETINTERPFRAME(interp, i);

                RWASSERT(AnimKeyFramePtrValid(anim, interpFrame->keyFrame2));
                RWASSERT(interpFrame->keyFrame1 < interpFrame->keyFrame2);

                i++;
                if (i >= numNodes)
                {
                    i = 0;
                }
            } while (interpFrame->keyFrame2 != prevFrame);

            interpFrame->keyFrame1 = interpFrame->keyFrame2;
            interpFrame->keyFrame2 = (RtAnimKeyFrameHeader*)interp->pNextFrame;

            interp->pNextFrame = (RwUInt8*)interp->pNextFrame + interp->currentAnimKeyFrameSize;
        }

        interpFrame = rtANIMGETINTERPFRAME(interp, 0);

        for (i = 0; i < numNodes; i++)
        {
            RtAnimKeyFrameInterpolate(interp, interpFrame, interpFrame->keyFrame1, interpFrame->keyFrame2, interp->currentTime);

            interpFrame = (RtAnimInterpFrameHeader*)((RwUInt8*)interpFrame + interp->currentInterpKeyFrameSize);
        }

        if (doCallBack && interp->pAnimCallBack)
        {
            if (!interp->pAnimCallBack(interp, interp->pAnimCallBackData))
            {
                interp->pAnimCallBack = (RtAnimCallBack)NULL;
            }
        }

        if (looped && interp->pAnimLoopCallBack)
        {
            if (!interp->pAnimLoopCallBack(interp, interp->pAnimLoopCallBackData))
            {
                interp->pAnimLoopCallBack = (RtAnimCallBack)NULL;
            }
        }
    }

    RWRETURN(TRUE);
}

RwBool RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator* anim, RwReal time)
{
    RwReal offset;

    RWFUNCTION("RtAnimInterpolatorSetCurrentTime");
    RWASSERT(anim);

    offset = time - anim->currentTime;

    if (offset < 0.0f)
    {
        RtAnimInterpolatorSubAnimTime(anim, -offset);
    }
    else
    {
        RtAnimInterpolatorAddAnimTime(anim, offset);
    }

    RWRETURN(TRUE);
}

RwBool RtAnimAnimationMakeDelta(RtAnimAnimation* animation, RwInt32 numNodes, RwReal time)
{
    RwInt32 i;
    RtAnimInterpolator* interp;
    RtAnimInterpFrameHeader* interpFrame;
    RwInt32 size;
    RtAnimKeyFrameHeader* firstFrame;

    RWFUNCTION("RtAnimAnimationMakeDelta");
    RWASSERT(animation);

    size = animation->interpInfo->interpKeyFrameSize;
    interp = RtAnimInterpolatorCreate(numNodes, size);

    if (interp == NULL)
    {
        RWRETURN(FALSE);
    }

    RtAnimInterpolatorSetCurrentAnim(interp, animation);
    RtAnimInterpolatorSetCurrentTime(interp, time);

    interpFrame = rtANIMGETINTERPFRAME(interp, 0);
    firstFrame = (RtAnimKeyFrameHeader*)animation->pFrames;

    for (i = 0; i < numNodes; i++)
    {
        RtAnimKeyFrameHeader* keyFrame = firstFrame;
        RtAnimKeyFrameHeader* nextFrame;

        while (TRUE)
        {
            RWASSERT(animation->interpInfo->keyFrameMulRecipCB);
            animation->interpInfo->keyFrameMulRecipCB(keyFrame, interpFrame);

            if (keyFrame->time == animation->duration)
            {
                break;
            }

            nextFrame = keyFrame;
            while (nextFrame->prevFrame != keyFrame)
            {
                nextFrame = (RtAnimKeyFrameHeader*)((RwUInt8*)nextFrame + interp->currentAnimKeyFrameSize);
            }

            keyFrame = nextFrame;
        }

        interpFrame = (RtAnimInterpFrameHeader*)((RwUInt8*)interpFrame + interp->currentInterpKeyFrameSize);
        firstFrame = (RtAnimKeyFrameHeader*)((RwUInt8*)firstFrame + interp->currentAnimKeyFrameSize);
    }

    RtAnimInterpolatorDestroy(interp);

    RWRETURN(TRUE);
}

RwBool RtAnimInterpolatorBlend(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim1, RtAnimInterpolator* inAnim2, RwReal alpha)
{
    RwInt32 i;

    RWFUNCTION("RtAnimInterpolatorBlend");
    RWASSERT(outAnim);
    RWASSERT(inAnim1);
    RWASSERT(inAnim2);
    RWASSERT((alpha >= (RwReal) 0.0) && (alpha <= (RwReal) 1.0));
    RWASSERT(outAnim->numNodes == inAnim1->numNodes);
    RWASSERT(outAnim->numNodes == inAnim2->numNodes);

    for (i = 0; i < outAnim->numNodes; i++)
    {
        RtAnimKeyFrameBlend(outAnim, rtANIMGETINTERPFRAME(outAnim, i), rtANIMGETINTERPFRAME(inAnim1, i), rtANIMGETINTERPFRAME(inAnim2, i), alpha);
    }

    RWRETURN(TRUE);
}

RwBool RtAnimInterpolatorAddTogether(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim1, RtAnimInterpolator* inAnim2)
{
    RwInt32 i;

    RWFUNCTION("RtAnimInterpolatorAddTogether");
    RWASSERT(outAnim);
    RWASSERT(inAnim1);
    RWASSERT(inAnim2);
    RWASSERT(outAnim->numNodes == inAnim1->numNodes);
    RWASSERT(outAnim->numNodes == inAnim2->numNodes);

    for (i = 0; i < outAnim->numNodes; i++)
    {
        RtAnimKeyFrameAddTogether(outAnim, rtANIMGETINTERPFRAME(outAnim, i), rtANIMGETINTERPFRAME(inAnim1, i), rtANIMGETINTERPFRAME(inAnim2, i));
    }

    RWRETURN(TRUE);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
void RtAnimKeyFrameInterpolate(RtAnimInterpolator* animation, void* out, void* in1, void* in2, RwReal time)
{
    RWFUNCTION("RtAnimKeyFrameInterpolate");
    RWASSERT(animation);
    RWASSERT(animation->pCurrentAnim);

    RWASSERT(animation->keyFrameInterpolateCB);
    animation->keyFrameInterpolateCB(out, in1, in2, time, animation->pCurrentAnim->customData);

    RWRETURNVOID();
}

void RtAnimKeyFrameBlend(RtAnimInterpolator* animation, void* out, void* in1, void* in2, RwReal alpha)
{
    RWFUNCTION("RtAnimKeyFrameBlend");
    RWASSERT(animation);

    RWASSERT(animation->keyFrameBlendCB);
    animation->keyFrameBlendCB(out, in1, in2, alpha);

    RWRETURNVOID();
}

void RtAnimKeyFrameApply(RtAnimInterpolator* animation, void* result, void* iFrame)
{
    RWFUNCTION("RtAnimKeyFrameApply");
    RWASSERT(animation);
    RWASSERT(result);
    RWASSERT(iFrame);

    RWASSERT(animation->keyFrameApplyCB);
    animation->keyFrameApplyCB(result, iFrame);

    RWRETURNVOID();
}

void RtAnimKeyFrameAddTogether(RtAnimInterpolator* animation, void* out, void* in1, void* in2)
{
    RWFUNCTION("RtAnimKeyFrameAddTogether");
    RWASSERT(animation);
    RWASSERT(out);
    RWASSERT(in1);
    RWASSERT(in2);

    RWASSERT(animation->keyFrameAddCB);
    animation->keyFrameAddCB(out, in1, in2);

    RWRETURNVOID();
}
#endif

RtAnimInterpolator* RtAnimInterpolatorCreateSubInterpolator(RtAnimInterpolator* parentAnim, RwInt32 startNode, RwInt32 numNodes, RwInt32 maxInterpKeyFrameSize)
{
    RtAnimInterpolator* anim;

    RWFUNCTION("RtAnimInterpolatorCreateSubInterpolator");
    RWASSERT(parentAnim);
    RWASSERT(parentAnim->numNodes > startNode);
    RWASSERT(parentAnim->numNodes > numNodes);
    RWASSERT(parentAnim->numNodes >= startNode + numNodes);

    if (maxInterpKeyFrameSize == -1)
    {
        maxInterpKeyFrameSize = parentAnim->maxInterpKeyFrameSize;
    }

    anim = RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);

    anim->parentAnimation = parentAnim;
    anim->offsetInParent = startNode;
    anim->isSubInterpolator = TRUE;

    RWRETURN(anim);
}

RwBool RtAnimInterpolatorBlendSubInterpolator(RtAnimInterpolator* outAnim, RtAnimInterpolator* inAnim1, RtAnimInterpolator* inAnim2, RwReal alpha)
{
    RwInt32 i;

    RWFUNCTION("RtAnimInterpolatorBlendSubInterpolator");
    RWASSERT(outAnim);
    RWASSERT(inAnim1);
    RWASSERT(inAnim2);
    RWASSERT((alpha >= (RwReal) 0.0) && (alpha <= (RwReal) 1.0));

    RWASSERT(outAnim->numNodes == inAnim1->numNodes || outAnim->numNodes == inAnim2->numNodes);

    if (outAnim->isSubInterpolator == TRUE)
    {
        RwInt32 outOffset = outAnim->offsetInParent;
        RwInt32 inOffset1 = inAnim1->offsetInParent;
        RwInt32 inOffset2 = inAnim2->offsetInParent;

        for (i = outAnim->offsetInParent; i < outAnim->offsetInParent + outAnim->numNodes; i++)
        {
            RtAnimKeyFrameBlend(outAnim, rtANIMGETINTERPFRAME(outAnim, i - outOffset), rtANIMGETINTERPFRAME(inAnim1, i - inOffset1), rtANIMGETINTERPFRAME(inAnim2, i - inOffset2), alpha);
        }
    }
    else if (inAnim1->isSubInterpolator == TRUE)
    {
        memcpy(rtANIMGETINTERPFRAME(outAnim, 0), rtANIMGETINTERPFRAME(inAnim2, 0), inAnim1->offsetInParent * outAnim->currentInterpKeyFrameSize);

        for (i = inAnim1->offsetInParent; i < inAnim1->offsetInParent + inAnim1->numNodes; i++)
        {
            RtAnimKeyFrameBlend(outAnim, rtANIMGETINTERPFRAME(outAnim, i), rtANIMGETINTERPFRAME(inAnim1, i - inAnim1->offsetInParent), rtANIMGETINTERPFRAME(inAnim2, i), alpha);
        }

        memcpy(rtANIMGETINTERPFRAME(outAnim, inAnim1->offsetInParent + inAnim1->numNodes), rtANIMGETINTERPFRAME(inAnim2, inAnim1->offsetInParent + inAnim1->numNodes), (outAnim->numNodes - (inAnim1->offsetInParent + inAnim1->numNodes)) * outAnim->currentInterpKeyFrameSize);
    }
    else
    {
        memcpy(rtANIMGETINTERPFRAME(outAnim, 0), rtANIMGETINTERPFRAME(inAnim1, 0), inAnim2->offsetInParent * outAnim->currentInterpKeyFrameSize);

        for (i = inAnim2->offsetInParent; i < inAnim2->offsetInParent + inAnim2->numNodes; i++)
        {
            RtAnimKeyFrameBlend(outAnim, rtANIMGETINTERPFRAME(outAnim, i), rtANIMGETINTERPFRAME(inAnim1, i), rtANIMGETINTERPFRAME(inAnim2, i - inAnim2->offsetInParent), alpha);
        }

        memcpy(rtANIMGETINTERPFRAME(outAnim, inAnim2->offsetInParent + inAnim2->numNodes), rtANIMGETINTERPFRAME(inAnim1, inAnim2->offsetInParent + inAnim2->numNodes), (outAnim->numNodes - (inAnim2->offsetInParent + inAnim2->numNodes)) * outAnim->currentInterpKeyFrameSize);
    }

    RWRETURN(TRUE);
}

RwBool RtAnimInterpolatorAddSubInterpolator(RtAnimInterpolator* outAnim, RtAnimInterpolator* mainAnim, RtAnimInterpolator* subAnim)
{
    RwInt32 i;
    RwInt32 offset = 0;

    RWFUNCTION("RtAnimInterpolatorAddSubInterpolator");
    RWASSERT(outAnim);
    RWASSERT(mainAnim);
    RWASSERT(subAnim);

    RWASSERT(outAnim->numNodes == mainAnim->numNodes || outAnim->numNodes == subAnim->numNodes);

    if (outAnim->isSubInterpolator == FALSE)
    {
        offset = subAnim->offsetInParent;
    }

    for (i = 0; i < outAnim->numNodes; i++)
    {
        RtAnimKeyFrameAddTogether(outAnim, rtANIMGETINTERPFRAME(outAnim, i + offset), rtANIMGETINTERPFRAME(mainAnim, i + subAnim->offsetInParent), rtANIMGETINTERPFRAME(subAnim, i));
    }

    RWRETURN(TRUE);
}
