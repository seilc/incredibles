#include "rphanim.h"
#include "rpdbgerr.h"

// GUESSED NAME
#define RwCosecMinusPiToPiMacro(result, x)  \
    MACRO_START                             \
    {                                       \
        RwSinMinusPiToPiMacro(result, x);   \
        result = ((RwReal) 1) / result;     \
    }                                       \
    MACRO_STOP

// GUESSED NAME
#define RpHAnimKeyFrameAddMacro(_out, _in1, _in2)            \
    MACRO_START                                              \
    {                                                        \
        RtQuatMultiply(&(_out)->q, &(_in1)->q, &(_in2)->q);  \
        RwV3dAdd(&(_out)->t, &(_in1)->t, &(_in2)->t);        \
    }                                                        \
    MACRO_STOP

void RpHAnimKeyFrameApply(void* pMatrix, void* pVoidIFrame)
{
    RWFUNCTION("RpHAnimKeyFrameApply");
    RWASSERT_L(113, pMatrix);
    RWASSERT_L(114, pVoidIFrame);

    RpHAnimKeyFrameToMatrixMacro((RwMatrix*)pMatrix, pVoidIFrame);

    RWRETURNVOID();
}

void RpHAnimKeyFrameInterpolate(void* pVoidOut, void* pVoidIn1, void* pVoidIn2, RwReal time, void* customData)
{
    RpHAnimInterpFrame* pOut = (RpHAnimInterpFrame*)pVoidOut;
    RpHAnimKeyFrame* pIn1 = (RpHAnimKeyFrame*)pVoidIn1;
    RpHAnimKeyFrame* pIn2 = (RpHAnimKeyFrame*)pVoidIn2;
    RwReal fCosTheta = (RwV3dDotProduct(&pIn1->q.imag, &pIn2->q.imag) + pIn1->q.real * pIn2->q.real);
    RwReal fAlpha = ((time - pIn1->time) / (pIn2->time - pIn1->time));
    RwReal fBeta;
    RwBool bObtuseTheta;
    RwBool bNearlyZeroTheta;

    RWFUNCTION("RpHAnimKeyFrameInterpolate");
    RWASSERT_L(160, pOut);
    RWASSERT_L(161, pIn1);
    RWASSERT_L(162, pIn2);
    RWASSERT_L(163, pIn1->time <= time);
    RWASSERT_L(164, pIn2->time >= time);

    RpV3dInterpolate(&pOut->t, &pIn1->t, fAlpha, &pIn2->t);

    bObtuseTheta = (fCosTheta < ((RwReal)0));

    if (bObtuseTheta)
    {
        fCosTheta = -fCosTheta;
        RwV3dNegate(&pIn2->q.imag, &pIn2->q.imag);
        pIn2->q.real = -pIn2->q.real;
    }

    fBeta = ((RwReal)1) - fAlpha;

    bNearlyZeroTheta = (fCosTheta >= ((RwReal)0.999));

    if (!bNearlyZeroTheta)
    {
        RwReal fTheta;
        RwReal fCosecTheta;

        RwIEEEACosfMacro(fTheta, fCosTheta);
        RwCosecMinusPiToPiMacro(fCosecTheta, fTheta);

        fBeta *= fTheta;
        RwSinMinusPiToPiMacro(fBeta, fBeta);
        fBeta *= fCosecTheta;

        fAlpha *= fTheta;
        RwSinMinusPiToPiMacro(fAlpha, fAlpha);
        fAlpha *= fCosecTheta;
    }

    pOut->q.imag.x = fBeta * pIn1->q.imag.x + fAlpha * pIn2->q.imag.x;
    pOut->q.imag.y = fBeta * pIn1->q.imag.y + fAlpha * pIn2->q.imag.y;
    pOut->q.imag.z = fBeta * pIn1->q.imag.z + fAlpha * pIn2->q.imag.z;
    pOut->q.real = fBeta * pIn1->q.real + fAlpha * pIn2->q.real;

    RWRETURNVOID();
}

void RpHAnimKeyFrameBlend(void* pVoidOut, void* pVoidIn1, void* pVoidIn2, RwReal fAlpha)
{
    RpHAnimInterpFrame* pOut = (RpHAnimInterpFrame*)pVoidOut;
    RpHAnimInterpFrame* pIn1 = (RpHAnimInterpFrame*)pVoidIn1;
    RpHAnimInterpFrame* pIn2 = (RpHAnimInterpFrame*)pVoidIn2;
    RwReal fBeta;
    RwReal fTheta;
    RwReal fCosTheta = RwV3dDotProduct(&pIn1->q.imag, &pIn2->q.imag) + pIn1->q.real * pIn2->q.real;
    RwBool bObtuseTheta;
    RwBool bNearlyZeroTheta;

    RWFUNCTION("RpHAnimKeyFrameBlend");
    RWASSERT_L(265, pOut);
    RWASSERT_L(266, pIn1);
    RWASSERT_L(267, pIn2);

    RpV3dInterpolate(&pOut->t, &pIn1->t, fAlpha, &pIn2->t);

    bObtuseTheta = (fCosTheta < ((RwReal)0));

    if (bObtuseTheta)
    {
        fCosTheta = -fCosTheta;
        RwV3dNegate(&pIn2->q.imag, &pIn2->q.imag);
        pIn2->q.real = -pIn2->q.real;
    }

    fBeta = ((RwReal)1) - fAlpha;

    bNearlyZeroTheta = (fCosTheta >= ((RwReal)0.999));

    if (!bNearlyZeroTheta)
    {
        RwReal fCosecTheta;

        RwIEEEACosfMacro(fTheta, fCosTheta);
        RwCosecMinusPiToPiMacro(fCosecTheta, fTheta);

        fBeta *= fTheta;
        RwSinMinusPiToPiMacro(fBeta, fBeta);
        fBeta *= fCosecTheta;

        fAlpha *= fTheta;
        RwSinMinusPiToPiMacro(fAlpha, fAlpha);
        fAlpha *= fCosecTheta;
    }

    pOut->q.imag.x = fBeta * pIn1->q.imag.x + fAlpha * pIn2->q.imag.x;
    pOut->q.imag.y = fBeta * pIn1->q.imag.y + fAlpha * pIn2->q.imag.y;
    pOut->q.imag.z = fBeta * pIn1->q.imag.z + fAlpha * pIn2->q.imag.z;
    pOut->q.real = fBeta * pIn1->q.real + fAlpha * pIn2->q.real;

    RWRETURNVOID();
}

RtAnimAnimation* RpHAnimKeyFrameStreamRead(RwStream* stream, RtAnimAnimation* pAnimation)
{
    RwInt32 i;
    RwInt32 temp;
    RpHAnimKeyFrame* pFrames;

    RWFUNCTION("RpHAnimKeyFrameStreamRead");
    RWASSERT_L(334, stream);
    RWASSERT_L(335, pAnimation->pFrames);

    pFrames = (RpHAnimKeyFrame*)pAnimation->pFrames;

    for (i = 0; i < pAnimation->numFrames; i++)
    {
        if (!RwStreamReadReal(stream, &pFrames[i].time,
                              sizeof(RwReal) + sizeof(RtQuat) + sizeof(RwV3d)))
        {
            RWRETURN((RtAnimAnimation*)NULL);
        }

        if (!RwStreamReadInt32(stream, &temp, sizeof(temp)))
        {
            RWRETURN((RtAnimAnimation*)NULL);
        }

        pFrames[i].prevFrame = &pFrames[temp / sizeof(RpHAnimKeyFrame)];
    }

    RWRETURN(pAnimation);
}

RwBool RpHAnimKeyFrameStreamWrite(const RtAnimAnimation* pAnimation, RwStream* stream)
{
    RwInt32 i;
    RwInt32 temp;
    RpHAnimKeyFrame* pFrames;

    RWFUNCTION("RpHAnimKeyFrameStreamWrite");
    RWASSERT_L(381, pAnimation);
    RWASSERT_L(382, stream);

    pFrames = (RpHAnimKeyFrame*)pAnimation->pFrames;

    for (i = 0; i < pAnimation->numFrames; i++)
    {
        if (!RwStreamWriteReal(stream, &pFrames[i].time,
                               sizeof(RwReal) + sizeof(RtQuat) + sizeof(RwV3d)))
        {
            RWRETURN(FALSE);
        }

        temp = (RwInt32)((RwUInt8*)pFrames[i].prevFrame - (RwUInt8*)pFrames);

        if (!RwStreamWriteInt32(stream, &temp, sizeof(temp)))
        {
            RWRETURN(FALSE);
        }
    }

    RWRETURN(TRUE);
}

RwInt32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation)
{
    RwInt32 size;

    RWFUNCTION("RpHAnimKeyFrameStreamGetSize");
    RWASSERT_L(426, NULL != animation);

    size = rpHANIMSTDKEYFRAMESIZE;
    size *= animation->numFrames;

    RWRETURN(size);
}

void RpHAnimKeyFrameMulRecip(void* pVoidFrame, void* pVoidStart)
{
    RpHAnimKeyFrame* pAnimFrame = (RpHAnimKeyFrame*)pVoidFrame;
    RpHAnimKeyFrame* pStartFrame = (RpHAnimKeyFrame*)pVoidStart;
    RtQuat qInverse, qFrame;
    RWFUNCTION("RpHAnimKeyFrameMulRecip");
    RWASSERT_L(453, pVoidFrame);
    RWASSERT_L(454, pVoidStart);

    RtQuatReciprocal(&qInverse, &pStartFrame->q);

    qFrame = pAnimFrame->q;
    RtQuatMultiply(&pAnimFrame->q, &qInverse, &qFrame);
    RwV3dSub(&pAnimFrame->t, &pAnimFrame->t, &pStartFrame->t);

    RWRETURNVOID();
}

void RpHAnimKeyFrameAdd(void* pVoidOut, void* pVoidIn1, void* pVoidIn2)
{
    RpHAnimInterpFrame* pOut = (RpHAnimInterpFrame*)pVoidOut;
    RpHAnimInterpFrame* pIn1 = (RpHAnimInterpFrame*)pVoidIn1;
    RpHAnimInterpFrame* pIn2 = (RpHAnimInterpFrame*)pVoidIn2;

    RWFUNCTION("RpHAnimKeyFrameAdd");
    RWASSERT_L(490, pVoidOut);
    RWASSERT_L(491, pVoidIn1);
    RWASSERT_L(492, pVoidIn2);

    RpHAnimKeyFrameAddMacro(pOut, pIn1, pIn2);

    RWRETURNVOID();
}
