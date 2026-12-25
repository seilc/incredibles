#include "rtslerp.h"
#include "rpdbgerr.h"

// GUESSED NAME
#define RwCosecMinusPiToPiMacro(result, x)  \
    MACRO_START                             \
    {                                       \
        RwSinMinusPiToPiMacro(result, x);   \
        result = ((RwReal) 1) / result;     \
    }                                       \
    MACRO_STOP

RtSlerp* RtSlerpCreate(RwInt32 nMatRefMask)
{
    RtSlerp* spSlerp;

    RWFUNCTION("RtSlerpCreate");

    spSlerp = (RtSlerp*)RwMalloc(sizeof(RtSlerp), rwMEMHINTDUR_EVENT | rwPLUGIN_ID);
    if (!spSlerp)
    {
        RWERROR((E_RW_NOMEM, sizeof(RtSlerp)));
        RWRETURN((RtSlerp*)NULL);
    }

    spSlerp->matRefMask = nMatRefMask;

    if (spSlerp->matRefMask & rtSLERPREFSTARTMAT)
    {
        spSlerp->startMat = (RwMatrix*)NULL;
    }
    else
    {
        spSlerp->startMat = RwMatrixCreate();
    }

    if (spSlerp->matRefMask & rtSLERPREFENDMAT)
    {
        spSlerp->endMat = (RwMatrix*)NULL;
    }
    else
    {
        spSlerp->endMat = RwMatrixCreate();
    }

    RWRETURN(spSlerp);
}

RtSlerp* RtSlerpInitialize(RtSlerp* spSlerp, RwMatrix* mpMat1, RwMatrix* mpMat2)
{
    RwMatrix mTrans;
    RwV3d vCentre;

    RWFUNCTION("RtSlerpInitialize");
    RWASSERT(spSlerp);
    RWASSERT(mpMat1);
    RWASSERT(mpMat2);

    RwMatrixSetIdentity(&mTrans);

    if (spSlerp->matRefMask & rtSLERPREFSTARTMAT)
    {
        spSlerp->startMat = mpMat1;
    }
    else
    {
        RwMatrixCopy(spSlerp->startMat, mpMat1);
    }

    if (spSlerp->matRefMask & rtSLERPREFENDMAT)
    {
        spSlerp->endMat = mpMat2;
    }
    else
    {
        RwMatrixCopy(spSlerp->endMat, mpMat2);
    }

    RwMatrixInvert(&mTrans, spSlerp->startMat);
    RwMatrixTransform(&mTrans, spSlerp->endMat, rwCOMBINEPOSTCONCAT);
    RwMatrixQueryRotate(&mTrans, &spSlerp->axis, &spSlerp->angle, &vCentre);

    spSlerp->useLerp = (spSlerp->angle < ((RwReal)2));

    RWRETURN(spSlerp);
}

void RtSlerpDestroy(RtSlerp* spSlerp)
{
    RWFUNCTION("RtSlerpDestroy");
    RWASSERT(spSlerp);

    if (!(spSlerp->matRefMask & rtSLERPREFSTARTMAT))
    {
        RwMatrixDestroy(spSlerp->startMat);
    }

    if (!(spSlerp->matRefMask & rtSLERPREFENDMAT))
    {
        RwMatrixDestroy(spSlerp->endMat);
    }

    RwFree(spSlerp);

    RWRETURNVOID();
}

RwMatrix* RtSlerpGetMatrix(RtSlerp* spSlerp, RwMatrix* mpResultMat, RwReal nDelta)
{
    RWFUNCTION("RtSlerpGetMatrix");
    RWASSERT(spSlerp);
    RWASSERT(mpResultMat);

    if (nDelta <= ((RwReal)0))
    {
        if (mpResultMat != spSlerp->startMat)
        {
            RwMatrixCopy(mpResultMat, spSlerp->startMat);
        }

        RWRETURN(mpResultMat);
    }

    if (nDelta >= ((RwReal)1))
    {
        if (mpResultMat != spSlerp->endMat)
        {
            RwMatrixCopy(mpResultMat, spSlerp->endMat);
        }

        RWRETURN(mpResultMat);
    }
    else if (spSlerp->useLerp)
    {
        RwMatrix mLerp;

        RwMatrixSetIdentity(&mLerp);

        RwV3dSub(&mLerp.right, &spSlerp->endMat->right, &spSlerp->startMat->right);
        RwV3dSub(&mLerp.up, &spSlerp->endMat->up, &spSlerp->startMat->up);
        RwV3dSub(&mLerp.at, &spSlerp->endMat->at, &spSlerp->startMat->at);
        RwV3dSub(&mLerp.pos, &spSlerp->endMat->pos, &spSlerp->startMat->pos);

        RwV3dScale(&mLerp.right, &mLerp.right, nDelta);
        RwV3dScale(&mLerp.up, &mLerp.up, nDelta);
        RwV3dScale(&mLerp.at, &mLerp.at, nDelta);
        RwV3dScale(&mLerp.pos, &mLerp.pos, nDelta);

        RwV3dAdd(&mpResultMat->right, &spSlerp->startMat->right, &mLerp.right);
        RwV3dAdd(&mpResultMat->up, &spSlerp->startMat->up, &mLerp.up);
        RwV3dAdd(&mpResultMat->at, &spSlerp->startMat->at, &mLerp.at);
        RwV3dAdd(&mpResultMat->pos, &spSlerp->startMat->pos, &mLerp.pos);

        RwV3dNormalize(&mpResultMat->right, &mpResultMat->right);
        RwV3dNormalize(&mpResultMat->up, &mpResultMat->up);
        RwV3dNormalize(&mpResultMat->at, &mpResultMat->at);
    }
    else
    {
        RwV3d startPos, endPos;

        startPos = spSlerp->startMat->pos;
        endPos = spSlerp->endMat->pos;

        RwMatrixCopy(mpResultMat, spSlerp->startMat);
        mpResultMat->pos.x = (RwReal)0;
        mpResultMat->pos.y = (RwReal)0;
        mpResultMat->pos.z = (RwReal)0;

        RwMatrixRotate(mpResultMat, &spSlerp->axis, (spSlerp->angle) * (nDelta), rwCOMBINEPOSTCONCAT);

        RwV3dSub(&mpResultMat->pos, &endPos, &startPos);
        RwV3dScale(&mpResultMat->pos, &mpResultMat->pos, nDelta);
        RwV3dAdd(&mpResultMat->pos, &mpResultMat->pos, &startPos);
    }

    RWRETURN(mpResultMat);
}

RtSlerp* RtSlerpSetLerp(RtSlerp* spSlerp, RwBool bUseLerp)
{
    RWFUNCTION("RtSlerpSetLerp");
    RWASSERT(spSlerp);

    spSlerp->useLerp = bUseLerp;

    RWRETURN(spSlerp);
}

void RtQuatSetupSlerpCache(RtQuat* qpFrom, RtQuat* qpTo, RtQuatSlerpCache* sCache)
{
    RwReal cosOm;
    RwBool obtuseOm;

    RWFUNCTION("RtQuatSetupSlerpCache");

    RtQuatAssign(&sCache->raFrom, qpFrom);

    cosOm = RwV3dDotProduct(&qpFrom->imag, &qpTo->imag) + qpFrom->real * qpTo->real;

    obtuseOm = (cosOm < ((RwReal)0));

    if (obtuseOm)
    {
        cosOm = (cosOm < ((RwReal)-1)) ? ((RwReal)1) : -cosOm;
        RtQuatNegate(&sCache->raTo, qpTo);
    }
    else
    {
        cosOm = (cosOm > ((RwReal)1)) ? ((RwReal)1) : cosOm;
        RtQuatAssign(&sCache->raTo, qpTo);
    }

    RwIEEEACosfMacro(sCache->omega, cosOm);
    RWASSERT_L(476, (0 <= sCache->omega) && (sCache->omega <= rwPIOVER2));

    sCache->nearlyZeroOm = (cosOm >= ((RwReal)0.99999));

    if (!sCache->nearlyZeroOm)
    {
        RwReal omega = sCache->omega;
        RwReal cosecOm;

        RwCosecMinusPiToPiMacro(cosecOm, omega);

        RtQuatScale(&sCache->raFrom, &sCache->raFrom, cosecOm);
        RtQuatScale(&sCache->raTo, &sCache->raTo, cosecOm);
    }
    RWRETURNVOID();
}

void RtQuatSetupSlerpArgandCache(RtQuat* qpFrom, RtQuat* qpTo, RtQuatSlerpArgandCache* sArgandCache)
{
    RtQuat raTo;
    RwReal cosOm;
    RwBool obtuseOm;

    RWFUNCTION("RtQuatSetupSlerpArgandCache");

    cosOm = RwV3dDotProduct(&qpFrom->imag, &qpTo->imag) + qpFrom->real * qpTo->real;

    obtuseOm = (cosOm < ((RwReal)0));

    if (obtuseOm)
    {
        RtQuatNegate(&raTo, qpTo);
    }
    else
    {
        RtQuatAssign(&raTo, qpTo);
    }

    RtQuatUnitLog(&sArgandCache->logTo, &raTo);
    RtQuatUnitLog(&sArgandCache->logBase, qpFrom);
    // BUG: overwrites the base, not the delta
    RtQuatSub(&sArgandCache->logBase, &sArgandCache->logTo, &sArgandCache->logBase);

    RWRETURNVOID();
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
void RtQuatSlerp(RtQuat* qpResult, RtQuat* qpFrom, RtQuat* qpTo, RwReal rT, RtQuatSlerpCache* sCache)
{
    RWFUNCTION("RtQuatSlerp");

    RWASSERT_L(583, qpResult && qpFrom && qpTo);
    RWASSERT_L(584, sCache);
    RWASSERT_L(585, (0 <= sCache->omega) && (sCache->omega <= rwPIOVER2));

    RtQuatSlerpMacro(qpResult, qpFrom, qpTo, rT, sCache);

    RWRETURNVOID();
}

void RtQuatSlerpArgand(RtQuat* qpResult, RtQuat* qpFrom, RtQuat* qpTo, RwReal rT, RtQuatSlerpArgandCache* sArgandCache)
{
    RWFUNCTION("RtQuatSlerpArgand");

    RWASSERT(qpResult && qpFrom && qpTo);

    RtQuatSlerpArgandMacro(qpResult, qpFrom, qpTo, rT, sArgandCache);

    RWRETURNVOID();
}
#endif
