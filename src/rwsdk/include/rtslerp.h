#ifndef RTSLERP_H
#define RTSLERP_H

#include "rwcore.h"
#include "rtquat.h"

typedef struct RtQuatSlerpArgandCache RtQuatSlerpArgandCache;
typedef struct RtQuatSlerpCache RtQuatSlerpCache;
typedef struct RtSlerp RtSlerp;

#define rtSLERPREFNONE 0x00
#define rtSLERPREFSTARTMAT 0x01
#define rtSLERPREFENDMAT 0x02
#define rtSLERPREFALL (~rtSLERPREFNONE)

struct RtSlerp
{
    RwInt32 matRefMask;
    RwMatrix* startMat;
    RwMatrix* endMat;
    RwV3d axis;
    RwReal angle;
    RwBool useLerp;
};

struct RtQuatSlerpCache
{
    RtQuat raFrom;
    RtQuat raTo;
    RwReal omega;
    RwBool nearlyZeroOm;
};

struct RtQuatSlerpArgandCache
{
    RtQuat logTo;
    RtQuat logBase;
};

#define RtQuatSlerpMacro(qpResult, qpFrom, qpTo, rT, sCache)                                         \
    MACRO_START                                                                                      \
    {                                                                                                \
        if ((rT) <= ((RwReal) 0))                                                                    \
        {                                                                                            \
            *(qpResult) = *(qpFrom);                                                                 \
        }                                                                                            \
        else if (((RwReal) 1) <= (rT))                                                               \
        {                                                                                            \
            *(qpResult) = *(qpTo);                                                                   \
        }                                                                                            \
        else                                                                                         \
        {                                                                                            \
            RwReal rSclFrom = ((RwReal) 1) - (rT);                                                   \
            RwReal rSclTo = (rT);                                                                    \
            if (!((sCache)->nearlyZeroOm))                                                           \
            {                                                                                        \
                rSclFrom *= (sCache)->omega;                                                         \
                RwSinMinusPiToPiMacro(rSclFrom, rSclFrom);                                           \
                rSclTo *= (sCache)->omega;                                                           \
                RwSinMinusPiToPiMacro(rSclTo, rSclTo);                                               \
            }                                                                                        \
            RwV3dScaleMacro(&(qpResult)->imag, &(sCache)->raFrom.imag, rSclFrom);                    \
            RwV3dIncrementScaledMacro(&(qpResult)->imag, &(sCache)->raTo.imag, rSclTo);              \
            (qpResult)->real = ((sCache)->raFrom.real * rSclFrom) + ((sCache)->raTo.real * rSclTo);  \
        }                                                                                            \
    }                                                                                                \
    MACRO_STOP

#define RtQuatSlerpArgandMacro(qpResult, qpFrom, qpTo, rT, sArgandCache)                             \
    MACRO_START                                                                                      \
    {                                                                                                \
        if ((rT) <= ((RwReal) 0))                                                                    \
        {                                                                                            \
            *(qpResult) = *(qpFrom);                                                                 \
        }                                                                                            \
        else if (((RwReal) 1) <= (rT))                                                               \
        {                                                                                            \
            *(qpResult) = *(qpTo);                                                                   \
        }                                                                                            \
        else                                                                                         \
        {                                                                                            \
            RtQuat logBlend;                                                                         \
            logBlend.imag.x = (sArgandCache)->logBase.imag.x + (rT) * (sArgandCache)->logTo.imag.x;  \
            logBlend.imag.y = (sArgandCache)->logBase.imag.y + (rT) * (sArgandCache)->logTo.imag.y;  \
            logBlend.imag.z = (sArgandCache)->logBase.imag.z + (rT) * (sArgandCache)->logTo.imag.z;  \
            logBlend.real = 0;                                                                       \
            RtQuatUnitExpMacro((qpResult), &logBlend);                                               \
        }                                                                                            \
    }                                                                                                \
    MACRO_STOP

#ifdef __cplusplus
extern "C" {
#endif

void RtQuatSetupSlerpArgandCache(RtQuat* qpFrom, RtQuat* qpTo, RtQuatSlerpArgandCache* sArgandCache);
void RtQuatSetupSlerpCache(RtQuat* qpFrom, RtQuat* qpTo, RtQuatSlerpCache* sCache);
RtSlerp* RtSlerpCreate(RwInt32 nMatRefMask);
void RtSlerpDestroy(RtSlerp* spSlerp);
RwMatrix* RtSlerpGetMatrix(RtSlerp* spSlerp, RwMatrix* mpResultMat, RwReal nDelta);
RtSlerp* RtSlerpInitialize(RtSlerp* spSlerp, RwMatrix* mpMat1, RwMatrix* mpMat2);
RtSlerp* RtSlerpSetLerp(RtSlerp* spSlerp, RwBool bUseLerp);

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
void RtQuatSlerp(RtQuat* qpResult, RtQuat* qpFrom, RtQuat* qpTo, RwReal rT, RtQuatSlerpCache* sCache);
void RtQuatSlerpArgand(RtQuat* qpResult, RtQuat* qpFrom, RtQuat* qpTo, RwReal rT, RtQuatSlerpArgandCache* sArgandCache);
#endif

#ifdef __cplusplus
}
#endif

#if !(defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
#define RtQuatSlerp(qpResult, qpFrom, qpTo, rT, sCache) RtQuatSlerpMacro(qpResult, qpFrom, qpTo, rT, sCache)
#define RtQuatSlerpArgand(qpResult, qpFrom, qpTo, rT, sArgandCache) RtQuatSlerpArgandMacro(qpResult, qpFrom, qpTo, rT, sArgandCache)
#endif

#endif
