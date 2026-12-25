#include "rpptank.h"
#include "ptankgcn.h"
#include "ptankgcncallbacks.h"
#include "rpdbgerr.h"

#define rpPTANKDATAALIGNMENT 16 // GUESSED NAME

// GUESSED NAME
#define rpPTANKDFLAGCLUSTERS                                                                           \
    (rpPTANKDFLAGPOSITION | rpPTANKDFLAGCOLOR | rpPTANKDFLAGSIZE | rpPTANKDFLAGMATRIX                  \
     | rpPTANKDFLAGNORMAL | rpPTANKDFLAG2DROTATE | rpPTANKDFLAGVTXCOLOR | rpPTANKDFLAGVTX2TEXCOORDS    \
     | rpPTANKDFLAGVTX4TEXCOORDS)

#ifdef RWDEBUG
RwInt32 rpPTankStackDepth = 0;
#endif

RwInt32 _rpPTankAtomicDataOffset = 0;
RwInt32 _rpPTankGlobalsOffset = 0;

const RwInt32 datasize[] =
{
    sizeof(RwV3d),
    sizeof(RwMatrix),
    sizeof(RwV3d),
    sizeof(RwV2d),
    sizeof(RwRGBA),
    sizeof(RwRGBA) * 4,
    sizeof(RwReal),
    sizeof(RwTexCoords) * 2,
    sizeof(RwTexCoords) * 4
};

static void* PTankAtomicInit(void* object, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("PTankAtomicInit");

    RPATOMICPTANKPLUGINDATA(object) = NULL;

    RWRETURN(object);
}

static void* PTankAtomicDestruct(void* object, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("PTankAtomicDestruct");

    if (RPATOMICPTANKPLUGINDATA(object) != NULL)
    {
        RpPTankAtomicSetTexture((RpAtomic*)object, NULL);

        if (RPATOMICPTANKPLUGINDATA(object)->rawdata != NULL)
        {
            RwFree(RPATOMICPTANKPLUGINDATA(object)->rawdata);
        }

        RwFree(RPATOMICPTANKPLUGINDATA(object));
        RPATOMICPTANKPLUGINDATA(object) = NULL;
    }

    RWRETURN(object);
}

RwBool RpPTankPluginAttach(void)
{
    RWFUNCTION("RpPTankPluginAttach");

    _rpPTankGlobalsOffset = RwEngineRegisterPlugin(sizeof(void*), rwID_PTANKPLUGIN,
                                                   PTankOpen, PTankClose);

    if (_rpPTankGlobalsOffset >= 0)
    {
        _rpPTankAtomicDataOffset = RpAtomicRegisterPlugin(sizeof(RpPTankAtomicExtPrv*),
                                                          rwID_PTANKPLUGIN, PTankAtomicInit, PTankAtomicDestruct, NULL);

        RWRETURN(_rpPTankAtomicDataOffset >= 0);
    }

    RWRETURN(FALSE);
}

static RwBool rpPTankAStructAlloc(RpPTankAtomicExtPrv* ptankGlobal, RwUInt32 dataFlags, RwUInt32 platFlags)
{
    RwBool result = FALSE;

    RwBool gotPosition;
    RwBool gotColor;
    RwBool gotSize;
    RwBool gotMatrix;
    RwBool gotNormal;
    RwBool got2DRotate;
    RwBool gotVtxColor;
    RwBool gotVtx2TexCoords;
    RwBool gotVtx4TexCoords;

    RwUInt32 size;
    RwUInt32 tmpSize;
    RwUInt8* data;
    RwUInt8* alignedData;

    RWFUNCTION("rpPTankAStructAlloc");
    RWASSERT_L(284, NULL != ptankGlobal);
    RWASSERT_L(285, 0 != dataFlags);

    gotPosition = ((dataFlags & rpPTANKDFLAGPOSITION) == rpPTANKDFLAGPOSITION);
    gotColor = ((dataFlags & rpPTANKDFLAGCOLOR) == rpPTANKDFLAGCOLOR);
    gotSize = ((dataFlags & rpPTANKDFLAGSIZE) == rpPTANKDFLAGSIZE);
    gotMatrix = ((dataFlags & rpPTANKDFLAGMATRIX) == rpPTANKDFLAGMATRIX);
    gotNormal = ((dataFlags & rpPTANKDFLAGNORMAL) == rpPTANKDFLAGNORMAL);
    got2DRotate = ((dataFlags & rpPTANKDFLAG2DROTATE) == rpPTANKDFLAG2DROTATE);
    gotVtxColor = ((dataFlags & rpPTANKDFLAGVTXCOLOR) == rpPTANKDFLAGVTXCOLOR);
    gotVtx2TexCoords = ((dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) == rpPTANKDFLAGVTX2TEXCOORDS);
    gotVtx4TexCoords = ((dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) == rpPTANKDFLAGVTX4TEXCOORDS);

    tmpSize = 0;
    ptankGlobal->publicData.format.dataFlags &= ~rpPTANKDFLAGCLUSTERS;
    ptankGlobal->publicData.format.numClusters = 0;
    ptankGlobal->lockFlags = 0;

    if (gotPosition == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGPOSITION;
        tmpSize += datasize[RPPTANKSIZEPOSITION] * ptankGlobal->maxPCount;
    }

    if (gotMatrix == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGMATRIX;
        tmpSize += datasize[RPPTANKSIZEMATRIX] * ptankGlobal->maxPCount;
    }

    if (gotNormal == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGNORMAL;
        tmpSize += datasize[RPPTANKSIZENORMAL] * ptankGlobal->maxPCount;
    }

    if (gotSize == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGSIZE;
        tmpSize += datasize[RPPTANKSIZESIZE] * ptankGlobal->maxPCount;
    }

    if (gotColor == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGCOLOR;
        tmpSize += datasize[RPPTANKSIZECOLOR] * ptankGlobal->maxPCount;
    }

    if (gotVtxColor == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTXCOLOR;
        tmpSize += datasize[RPPTANKSIZEVTXCOLOR] * ptankGlobal->maxPCount;
    }

    if (got2DRotate == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAG2DROTATE;
        tmpSize += datasize[RPPTANKSIZE2DROTATE] * ptankGlobal->maxPCount;
    }

    if (gotVtx2TexCoords == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX2TEXCOORDS;
        tmpSize += datasize[RPPTANKSIZEVTX2TEXCOORDS] * ptankGlobal->maxPCount;
    }

    if (gotVtx4TexCoords == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX4TEXCOORDS;
        tmpSize += datasize[RPPTANKSIZEVTX4TEXCOORDS] * ptankGlobal->maxPCount;
    }

    size = tmpSize + rpPTANKDATAALIGNMENT;

    data = (RwUInt8*)RwMalloc_L(size,
                                rwMEMHINTDUR_EVENT | rwID_PTANKPLUGIN, 375);

    if (data != NULL)
    {
        alignedData = (RwUInt8*)(((RwUInt32)data + (rpPTANKDATAALIGNMENT - 1)) & ~(rpPTANKDATAALIGNMENT - 1));

        tmpSize = 0;

        if (gotPosition == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEPOSITION].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEPOSITION].stride = sizeof(RwV3d);
            tmpSize += datasize[RPPTANKSIZEPOSITION] * ptankGlobal->maxPCount;
        }

        if (gotMatrix == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEMATRIX].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEMATRIX].stride = sizeof(RwMatrix);
            tmpSize += datasize[RPPTANKSIZEMATRIX] * ptankGlobal->maxPCount;
        }

        if (gotNormal == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZENORMAL].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZENORMAL].stride = sizeof(RwV3d);
            tmpSize += datasize[RPPTANKSIZENORMAL] * ptankGlobal->maxPCount;
        }

        if (gotSize == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZESIZE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZESIZE].stride = sizeof(RwV2d);
            tmpSize += datasize[RPPTANKSIZESIZE] * ptankGlobal->maxPCount;
        }

        if (gotColor == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZECOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZECOLOR].stride = sizeof(RwRGBA);
            tmpSize += datasize[RPPTANKSIZECOLOR] * ptankGlobal->maxPCount;
        }

        if (gotVtxColor == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTXCOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTXCOLOR].stride = sizeof(RwRGBA) * 4;
            tmpSize += datasize[RPPTANKSIZEVTXCOLOR] * ptankGlobal->maxPCount;
        }

        if (got2DRotate == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZE2DROTATE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZE2DROTATE].stride = sizeof(RwReal);
            tmpSize += datasize[RPPTANKSIZE2DROTATE] * ptankGlobal->maxPCount;
        }

        if (gotVtx2TexCoords == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX2TEXCOORDS].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX2TEXCOORDS].stride = sizeof(RwTexCoords) * 2;
            tmpSize += datasize[RPPTANKSIZEVTX2TEXCOORDS] * ptankGlobal->maxPCount;
        }

        if (gotVtx4TexCoords == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX4TEXCOORDS].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX4TEXCOORDS].stride = sizeof(RwTexCoords) * 4;
            tmpSize += datasize[RPPTANKSIZEVTX4TEXCOORDS] * ptankGlobal->maxPCount;
        }

        ptankGlobal->publicData.format.stride = 0;
        ptankGlobal->rawdata = data;

        result = TRUE;
    }

    RWRETURN(result);
}

static RwBool rpPTankSStructAlloc(RpPTankAtomicExtPrv* ptankGlobal, RwUInt32 dataFlags, RwUInt32 platFlags)
{
    RwBool result = FALSE;

    RwBool gotPosition;
    RwBool gotColor;
    RwBool gotSize;
    RwBool gotMatrix;
    RwBool gotNormal;
    RwBool got2DRotate;
    RwBool gotVtxColor;
    RwBool gotVtx2TexCoords;
    RwBool gotVtx4TexCoords;

    RwUInt32 size;
    RwUInt32 tmpSize;
    RwUInt8* data;
    RwUInt8* alignedData;

    RWFUNCTION("rpPTankSStructAlloc");
    RWASSERT_L(522, NULL != ptankGlobal);
    RWASSERT_L(523, 0 != dataFlags);

    gotPosition = ((dataFlags & rpPTANKDFLAGPOSITION) == rpPTANKDFLAGPOSITION);
    gotColor = ((dataFlags & rpPTANKDFLAGCOLOR) == rpPTANKDFLAGCOLOR);
    gotSize = ((dataFlags & rpPTANKDFLAGSIZE) == rpPTANKDFLAGSIZE);
    gotMatrix = ((dataFlags & rpPTANKDFLAGMATRIX) == rpPTANKDFLAGMATRIX);
    gotNormal = ((dataFlags & rpPTANKDFLAGNORMAL) == rpPTANKDFLAGNORMAL);
    got2DRotate = ((dataFlags & rpPTANKDFLAG2DROTATE) == rpPTANKDFLAG2DROTATE);
    gotVtxColor = ((dataFlags & rpPTANKDFLAGVTXCOLOR) == rpPTANKDFLAGVTXCOLOR);
    gotVtx2TexCoords = ((dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) == rpPTANKDFLAGVTX2TEXCOORDS);
    gotVtx4TexCoords = ((dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) == rpPTANKDFLAGVTX4TEXCOORDS);

    tmpSize = 0;
    ptankGlobal->publicData.format.dataFlags &= ~rpPTANKDFLAGCLUSTERS;
    ptankGlobal->publicData.format.numClusters = 0;

    if (gotPosition == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGPOSITION;
        tmpSize += datasize[RPPTANKSIZEPOSITION];
    }

    if (gotMatrix == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGMATRIX;
        tmpSize += datasize[RPPTANKSIZEMATRIX];
    }

    if (gotNormal == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGNORMAL;
        tmpSize += datasize[RPPTANKSIZENORMAL];
    }

    if (gotSize == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGSIZE;
        tmpSize += datasize[RPPTANKSIZESIZE];
    }

    if (gotColor == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGCOLOR;
        tmpSize += datasize[RPPTANKSIZECOLOR];
    }

    if (gotVtxColor == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTXCOLOR;
        tmpSize += datasize[RPPTANKSIZEVTXCOLOR];
    }

    if (got2DRotate == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAG2DROTATE;
        tmpSize += datasize[RPPTANKSIZE2DROTATE];
    }

    if (gotVtx2TexCoords == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX2TEXCOORDS;
        tmpSize += datasize[RPPTANKSIZEVTX2TEXCOORDS];
    }

    if (gotVtx4TexCoords == TRUE)
    {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX4TEXCOORDS;
        tmpSize += datasize[RPPTANKSIZEVTX4TEXCOORDS];
    }

    if (gotMatrix)
    {
        tmpSize = (tmpSize + 3) & ~3;
    }

    ptankGlobal->publicData.format.stride = tmpSize;

    size = tmpSize * ptankGlobal->maxPCount + rpPTANKDATAALIGNMENT;

    data = (RwUInt8*)RwMalloc_L(size, rwMEMHINTDUR_EVENT, 622);
    if (data != NULL)
    {
        alignedData = (RwUInt8*)(((RwUInt32)data + (rpPTANKDATAALIGNMENT - 1)) & ~(rpPTANKDATAALIGNMENT - 1));

        tmpSize = 0;

        if (gotPosition == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEPOSITION].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEPOSITION].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZEPOSITION];
        }

        if (gotMatrix == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEMATRIX].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEMATRIX].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZEMATRIX];
        }

        if (gotNormal == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZENORMAL].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZENORMAL].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZENORMAL];
        }

        if (gotSize == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZESIZE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZESIZE].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZESIZE];
        }

        if (gotColor == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZECOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZECOLOR].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZECOLOR];
        }

        if (gotVtxColor == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTXCOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTXCOLOR].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZEVTXCOLOR];
        }

        if (got2DRotate == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZE2DROTATE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZE2DROTATE].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZE2DROTATE];
        }

        if (gotVtx2TexCoords == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX2TEXCOORDS].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX2TEXCOORDS].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZEVTX2TEXCOORDS];
        }

        if (gotVtx4TexCoords == TRUE)
        {
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX4TEXCOORDS].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[RPPTANKSIZEVTX4TEXCOORDS].stride = ptankGlobal->publicData.format.stride;
            tmpSize += datasize[RPPTANKSIZEVTX4TEXCOORDS];
        }

        ptankGlobal->rawdata = data;

        result = TRUE;
    }

    RWRETURN(result);
}

static RwUInt32 rpPTankValidateFlag(RwUInt32 dataFlags)
{
    RwUInt32 result = 0;

    RwBool gotPosition;
    RwBool gotColor;
    RwBool gotSize;
    RwBool gotMatrix;
    RwBool gotNormal;
    RwBool got2DRotate;
    RwBool gotVtxColor;
    RwBool gotVtx2TexCoords;
    RwBool gotVtx4TexCoords;
    RwBool gotCMatrix;
    RwBool gotC2DRotate;
    RwBool gotCVtxColor;
    RwBool gotCVtx2TexCoords;
    RwBool gotCVtx4TexCoords;

    RWFUNCTION("rpPTankValidateFlag");

    gotPosition = ((dataFlags & rpPTANKDFLAGPOSITION) == rpPTANKDFLAGPOSITION);
    gotColor = ((dataFlags & rpPTANKDFLAGCOLOR) == rpPTANKDFLAGCOLOR);
    gotSize = ((dataFlags & rpPTANKDFLAGSIZE) == rpPTANKDFLAGSIZE);
    gotMatrix = ((dataFlags & rpPTANKDFLAGMATRIX) == rpPTANKDFLAGMATRIX);
    gotNormal = ((dataFlags & rpPTANKDFLAGNORMAL) == rpPTANKDFLAGNORMAL);
    got2DRotate = ((dataFlags & rpPTANKDFLAG2DROTATE) == rpPTANKDFLAG2DROTATE);
    gotVtxColor = ((dataFlags & rpPTANKDFLAGVTXCOLOR) == rpPTANKDFLAGVTXCOLOR);
    gotVtx2TexCoords = ((dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) == rpPTANKDFLAGVTX2TEXCOORDS);
    gotVtx4TexCoords = ((dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) == rpPTANKDFLAGVTX4TEXCOORDS);

    gotCMatrix = ((dataFlags & rpPTANKDFLAGCNSMATRIX) == rpPTANKDFLAGCNSMATRIX);
    gotC2DRotate = ((dataFlags & rpPTANKDFLAGCNS2DROTATE) == rpPTANKDFLAGCNS2DROTATE);
    gotCVtxColor = ((dataFlags & rpPTANKDFLAGCNSVTXCOLOR) == rpPTANKDFLAGCNSVTXCOLOR);
    gotCVtx2TexCoords = ((dataFlags & rpPTANKDFLAGCNSVTX2TEXCOORDS) == rpPTANKDFLAGCNSVTX2TEXCOORDS);
    gotCVtx4TexCoords = ((dataFlags & rpPTANKDFLAGCNSVTX4TEXCOORDS) == rpPTANKDFLAGCNSVTX4TEXCOORDS);

    if (gotMatrix == TRUE && gotCMatrix == TRUE)
    {
        RWMESSAGE_L(793, ("rpPTANKDFLAGMATRIX and rpPTANKDFLAGCNSMATRIX conflict"));
        // BUG: drops every other flag
        dataFlags &= rpPTANKDFLAGCNSMATRIX;
    }

    if (got2DRotate == TRUE && gotC2DRotate == TRUE)
    {
        RWMESSAGE_L(799, ("rpPTANKDFLAG2DROTATE and rpPTANKDFLAGCNS2DROTATE conflict"));
        // BUG: drops every other flag
        dataFlags &= rpPTANKDFLAGCNS2DROTATE;
    }

    if (gotVtxColor == TRUE && gotCVtxColor == TRUE)
    {
        RWMESSAGE_L(805, ("rpPTANKDFLAGVTXCOLOR and rpPTANKDFLAGCNSVTXCOLOR conflict"));
        // BUG: drops every other flag
        dataFlags &= rpPTANKDFLAGCNSVTXCOLOR;
    }

    if (gotVtx2TexCoords == TRUE && gotCVtx2TexCoords == TRUE)
    {
        RWMESSAGE_L(812, ("rpPTANKDFLAGVTX2TEXCOORDS and rpPTANKDFLAGCNSVTX2TEXCOORDS conflict"));
        // BUG: drops every other flag
        dataFlags &= rpPTANKDFLAGCNSVTX2TEXCOORDS;
    }

    if (gotVtx4TexCoords == TRUE && gotCVtx4TexCoords == TRUE)
    {
        RWMESSAGE_L(819, ("rpPTANKDFLAGVTX4TEXCOORDS and rpPTANKDFLAGCNSVTX4TEXCOORDS conflict"));
        // BUG: drops every other flag
        dataFlags &= rpPTANKDFLAGCNSVTX4TEXCOORDS;
    }

    if (gotMatrix == TRUE && gotPosition == TRUE)
    {
        RWMESSAGE_L(829, ("rpPTANKDFLAGPOSITION and rpPTANKDFLAGMATRIX submited. rpPTANKDFLAGPOSITION is ignored"));
        dataFlags &= ~rpPTANKDFLAGPOSITION;
    }

    if (gotMatrix == TRUE && gotSize == TRUE)
    {
        RWMESSAGE_L(836, ("rpPTANKDFLAGSIZE and rpPTANKDFLAGMATRIX submited. rpPTANKDFLAGSIZE is ignored"));
        dataFlags &= ~rpPTANKDFLAGSIZE;
    }

    if (gotMatrix == TRUE && got2DRotate == TRUE)
    {
        RWMESSAGE_L(843, ("rpPTANKDFLAGROTATE and rpPTANKDFLAGMATRIX submited. rpPTANKDFLAGROTATE is ignored"));
        dataFlags &= ~rpPTANKDFLAG2DROTATE;
    }

    if (gotMatrix == FALSE && gotPosition == FALSE)
    {
        RWMESSAGE_L(854, ("No position specifed for PTank, rpPTANKDFLAGPOSITION added"));
        dataFlags |= rpPTANKDFLAGPOSITION;
    }

    if ((dataFlags & (rpPTANKDFLAGARRAY | rpPTANKDFLAGSTRUCTURE)) == 0)
    {
        dataFlags |= rpPTANKDFLAGSTRUCTURE;
    }

    result = dataFlags;

    RWRETURN(result);
}

static RpAtomic* rpPTankAtomicRenderCB(RpAtomic* atomic)
{
    RwBool callDefault = TRUE;
    RpPTankAtomicExtPrv* ptankGlobal;

    RWFUNCTION("rpPTankAtomicRenderCB");
    RWASSERT_L(881, atomic);
    RWASSERT_L(882, RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    if (ptankGlobal->actPCount > 0)
    {
        if (ptankGlobal->ptankCallBacks.instance != NULL)
        {
            ptankGlobal->ptankCallBacks.instance(atomic, &ptankGlobal->publicData,
                                                 ptankGlobal->actPCount, ptankGlobal->instFlags);

            ptankGlobal->instFlags = 0;
        }

        if (ptankGlobal->ptankCallBacks.render != NULL)
        {
            callDefault = ptankGlobal->ptankCallBacks.render(atomic, &ptankGlobal->publicData,
                                                             ptankGlobal->actPCount);
        }

        if (callDefault == TRUE)
        {
            ptankGlobal->defaultRenderCB(atomic);
        }
    }

    RWRETURN(atomic);
}

RpAtomic* RpPTankAtomicCreate(RwInt32 maxParticleNum, RwUInt32 dataFlags, RwUInt32 platFlags)
{
    RpAtomic* atomic;
    RWFUNCTION("RpPTankAtomicCreate");
    RWASSERT_L(948, maxParticleNum>0);

    atomic = _rpPTankAtomicCreateCustom(maxParticleNum, rpPTankValidateFlag(dataFlags), platFlags,
                                        &defaultCB);

    RWRETURN(atomic);
}

RpAtomic* _rpPTankAtomicCreateCustom(RwInt32 maxParticleNum, RwUInt32 dataFlags, RwUInt32 platFlags, RpPTankCallBacks* callbacks)
{
    RwBool aResult = FALSE;
    RpAtomic* atomic;
    RWFUNCTION("_rpPTankAtomicCreateCustom");
    RWASSERT_L(992, maxParticleNum>0);
    RWASSERT_L(993, callbacks);

    atomic = RpAtomicCreate();

    if (atomic != NULL)
    {
        RpPTankAtomicExtPrv* ptankGlobal = (RpPTankAtomicExtPrv*)RwMalloc_L(sizeof(RpPTankAtomicExtPrv),
                                                                            rwMEMHINTDUR_EVENT | rwID_PTANKPLUGIN, 1001);

        if (ptankGlobal != NULL)
        {
            ptankGlobal->defaultRenderCB = RpAtomicGetRenderCallBack(atomic);
            RpAtomicSetRenderCallBack(atomic, rpPTankAtomicRenderCB);
            ptankGlobal->maxPCount = maxParticleNum;
            ptankGlobal->actPCount = 0;

            ptankGlobal->publicData.format.dataFlags = dataFlags;

            ptankGlobal->platFlags = platFlags;
            ptankGlobal->instFlags = rpPTANKIFLAGALL;
            ptankGlobal->lockFlags = 0;

            ptankGlobal->rawdata = NULL;

            RPATOMICPTANKPLUGINDATA(atomic) = ptankGlobal;

            memcpy(&ptankGlobal->ptankCallBacks, callbacks, sizeof(RpPTankCallBacks));

            if (ptankGlobal->ptankCallBacks.alloc != NULL)
            {
                ptankGlobal->rawdata = ptankGlobal->ptankCallBacks.alloc(&ptankGlobal->publicData,
                                                                         ptankGlobal->maxPCount, dataFlags, platFlags);
            }
            else
            {
                if ((dataFlags & rpPTANKDFLAGSTRUCTURE) == rpPTANKDFLAGSTRUCTURE)
                {
                    aResult = rpPTankSStructAlloc(ptankGlobal, dataFlags, platFlags);
                }
                else
                {
                    aResult = rpPTankAStructAlloc(ptankGlobal, dataFlags, platFlags);
                }
            }

            if (aResult == TRUE || ptankGlobal->rawdata != NULL)
            {
                if (ptankGlobal->ptankCallBacks.create(atomic, &ptankGlobal->publicData,
                                                       ptankGlobal->maxPCount, dataFlags, platFlags) == TRUE)
                {
                    RwV2d center = { 0.0f, 0.0f };
                    RwV2d size = { 1.0f, 1.0f };
                    RwRGBA color = { 0, 0, 0, 255 };
                    RwTexCoords uv[4] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } };

                    RpPTankAtomicSetTexture(atomic, NULL);

                    RwV2dAssign(&ptankGlobal->publicData.cSize, &size);

                    ptankGlobal->publicData.cRotate = 0.0f;

                    RwV2dAssign(&ptankGlobal->publicData.cCenter, &center);

                    RwMatrixSetIdentity(&ptankGlobal->publicData.cMatrix);

                    ptankGlobal->publicData.cColor = color;
                    ptankGlobal->publicData.cVtxColor[0] = color;
                    ptankGlobal->publicData.cVtxColor[1] = color;
                    ptankGlobal->publicData.cVtxColor[2] = color;
                    ptankGlobal->publicData.cVtxColor[3] = color;

                    ptankGlobal->publicData.cUV[0] = uv[0];
                    ptankGlobal->publicData.cUV[1] = uv[1];
                    ptankGlobal->publicData.cUV[2] = uv[2];
                    ptankGlobal->publicData.cUV[3] = uv[3];

                    RwRenderStateGet(rwRENDERSTATESRCBLEND,
                                     (void*)&ptankGlobal->publicData.srcBlend);

                    RwRenderStateGet(rwRENDERSTATEDESTBLEND,
                                     (void*)&ptankGlobal->publicData.dstBlend);

                    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE,
                                     (void*)&ptankGlobal->publicData.vertexAlphaBlend);

                    RWRETURN(atomic);
                }
            }
        }
    }

    // BUG: atomic can be NULL
    RpAtomicDestroy(atomic);

    RWRETURN(NULL);
}

void RpPTankAtomicDestroy(RpAtomic* ptank)
{
    RWFUNCTION("RpPTankAtomicDestroy");
    RWASSERT_L(1122, ptank);
    RWASSERT_L(1123, RpAtomicIsPTank(ptank));

    RpAtomicDestroy(ptank);

    RWRETURNVOID();
}

RwBool RpAtomicIsPTank(RpAtomic* atomic)
{
    RwBool result = FALSE;
    RWFUNCTION("RpAtomicIsPTank");

    result = (NULL != atomic);

    if (result)
    {
        result = (NULL != RPATOMICPTANKPLUGINDATA(atomic));
    }

    RWRETURN(result);
}

const RpPTankFormatDescriptor* RpPTankAtomicGetDataFormat(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetDataFormat");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(&ptankGlobal->publicData.format);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RwInt32 RpPTankAtomicGetActiveParticlesCount(RpAtomic* atomic)
{
    RWFUNCTION("RpPTankAtomicGetActiveParticlesCount");
    RWASSERT_L(1208, atomic);
    RWASSERT_L(1209, RpAtomicIsPTank(atomic));

    RWRETURN(RpPTankAtomicGetActiveParticlesCountMacro(atomic));
}

RwInt32 RpPTankAtomicGetMaximumParticlesCount(RpAtomic* atomic)
{
    RWFUNCTION("RpPTankAtomicGetMaximumParticlesCount");
    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    RWRETURN(RPATOMICPTANKPLUGINDATA(atomic)->maxPCount);
}

void RpPTankAtomicSetActiveParticlesCount(RpAtomic* atomic, RwInt32 count)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetActiveParticlesCount");
    RWASSERT_L(1262, atomic);
    RWASSERT_L(1263, RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);
    RWASSERT_L(1266, count <= ptankGlobal->maxPCount);

    ptankGlobal->instFlags |= rpPTANKIFLAGACTNUMCHG;
    ptankGlobal->actPCount = count;

    RWRETURNVOID();
}

void RpPTankAtomicSetTexture(RpAtomic* atomic, RwTexture* texture)
{
    RpGeometry* geom;
    RpMaterial* material;

    RWFUNCTION("RpPTankAtomicSetTexture");

    RWASSERT_L(1296, atomic);
    RWASSERT_L(1297, RpAtomicIsPTank(atomic));

    if (texture)
    {
        RWASSERT_L(1305, (RPATOMICPTANKPLUGINDATA(atomic)->publicData.format.dataFlags &
                          (rpPTANKDFLAGVTX2TEXCOORDS | rpPTANKDFLAGVTX4TEXCOORDS |
                           rpPTANKDFLAGCNSVTX2TEXCOORDS | rpPTANKDFLAGCNSVTX4TEXCOORDS)) != 0);
    }

    geom = RpAtomicGetGeometry(atomic);
    material = RpGeometryGetMaterial(geom, 0);

    RpMaterialSetTexture(material, texture);

    RWRETURNVOID();
}

RwTexture* RpPTankAtomicGetTexture(RpAtomic* atomic)
{
    RpGeometry* geom;
    RpMaterial* material;

    RWFUNCTION("RpPTankAtomicGetTexture");

    RWASSERT_L(1337, atomic);
    RWASSERT_L(1338, RpAtomicIsPTank(atomic));

    geom = RpAtomicGetGeometry(atomic);
    material = RpGeometryGetMaterial(geom, 0);

    RWRETURN(RpMaterialGetTexture(material));
}

RpMaterial* RpPTankAtomicGetMaterial(RpAtomic* atomic)
{
    RpGeometry* geom;

    RWFUNCTION("RpPTankAtomicGetMaterial");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    geom = RpAtomicGetGeometry(atomic);

    RWRETURN(RpGeometryGetMaterial(geom, 0));
}

void RpPTankAtomicSetBlendModes(RpAtomic* atomic, RwBlendFunction srcBlendMode, RwBlendFunction dstBlendMode)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetBlendModes");

    RWASSERT_L(1400, atomic);
    RWASSERT_L(1401, RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    ptankGlobal->publicData.srcBlend = srcBlendMode;
    ptankGlobal->publicData.dstBlend = dstBlendMode;

    ptankGlobal->instFlags |= rpPTANKIFLAGALPHABLENDING;

    RWRETURNVOID();
}

void RpPTankAtomicGetBlendModes(RpAtomic* atomic, RwBlendFunction* srcBlendMode, RwBlendFunction* dstBlendMode)
{
    RpPTankAtomicExtPrv* ptankGlobal;

    RWFUNCTION("RpPTankAtomicGetBlendModes");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));
    RWASSERT(NULL != srcBlendMode);
    RWASSERT(NULL != dstBlendMode);

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    *srcBlendMode = (RwBlendFunction)ptankGlobal->publicData.srcBlend;
    *dstBlendMode = (RwBlendFunction)ptankGlobal->publicData.dstBlend;

    RWRETURNVOID();
}

void RpPTankAtomicSetVertexAlpha(RpAtomic* atomic, RwBool vtxAlphaState)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetVertexAlpha");

    RWASSERT_L(1474, atomic);
    RWASSERT_L(1475, RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    ptankGlobal->publicData.vertexAlphaBlend = vtxAlphaState;

    RWRETURNVOID();
}

RwBool RpPTankAtomicGetVertexAlpha(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal;

    RWFUNCTION("RpPTankAtomicGetVertexAlpha");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(ptankGlobal->publicData.vertexAlphaBlend);
}

void RpPTankAtomicSetConstantCenter(RpAtomic* atomic, RwV2d* center)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetConstantCenter");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    ptankGlobal->publicData.cCenter = *center;

    ptankGlobal->instFlags |= rpPTANKIFLAGCENTER;

    RWRETURNVOID();
}

const RwV2d* RpPTankAtomicGetConstantCenter(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantCenter");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(&ptankGlobal->publicData.cCenter);
}

void RpPTankAtomicSetConstantSize(RpAtomic* atomic, RwV2d* size)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetConstantSize");

    RWASSERT(atomic);
    RWASSERT(size);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    ptankGlobal->publicData.cSize = *size;

    ptankGlobal->instFlags |= rpPTANKIFLAGCNSSIZE;

    RWRETURNVOID();
}

const RwV2d* RpPTankAtomicGetConstantSize(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantSize");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(&ptankGlobal->publicData.cSize);
}

void RpPTankAtomicSetConstantRotate(RpAtomic* atomic, RwReal rotate)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetConstantRotate");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    ptankGlobal->publicData.cRotate = rotate;

    ptankGlobal->instFlags |= rpPTANKIFLAGCNS2DROTATE;

    RWRETURNVOID();
}

RwReal RpPTankAtomicGetConstantRotate(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantRotate");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(ptankGlobal->publicData.cRotate);
}

void RpPTankAtomicSetConstantMatrix(RpAtomic* atomic, RwMatrix* matrix)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetConstantMatrix");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RwMatrixCopy(&ptankGlobal->publicData.cMatrix, matrix);

    ptankGlobal->instFlags |= rpPTANKIFLAGCNSMATRIX;

    RWRETURNVOID();
}

const RwMatrix* RpPTankAtomicGetConstantMatrix(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantMatrix");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(&ptankGlobal->publicData.cMatrix);
}

void RpPTankAtomicSetConstantColor(RpAtomic* atomic, RwRGBA* color)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;
    RpGeometry* geom;
    RpMaterial* material;

    RWFUNCTION("RpPTankAtomicSetConstantColor");

    RWASSERT(atomic);
    RWASSERT(color);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    geom = RpAtomicGetGeometry(atomic);
    material = RpGeometryGetMaterial(geom, 0);

    ptankGlobal->publicData.cColor = *color;

    if (material)
    {
        RpMaterialSetColor(material, &ptankGlobal->publicData.cColor);
    }

    ptankGlobal->instFlags |= rpPTANKIFLAGCNSCOLOR;

    RWRETURNVOID();
}

const RwRGBA* RpPTankAtomicGetConstantColor(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantColor");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(&ptankGlobal->publicData.cColor);
}

void RpPTankAtomicSetConstantVtxColor(RpAtomic* atomic, RwRGBA* color)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetConstantVtxColor");

    RWASSERT(atomic);
    RWASSERT(color);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    memcpy(ptankGlobal->publicData.cVtxColor, color, sizeof(RwRGBA) * 4);

    ptankGlobal->instFlags |= rpPTANKIFLAGCNSVTXCOLOR;

    RWRETURNVOID();
}

const RwRGBA* RpPTankAtomicGetConstantVtxColor(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantVtxColor");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(ptankGlobal->publicData.cVtxColor);
}

void RpPTankAtomicSetConstantVtx2TexCoords(RpAtomic* atomic, RwTexCoords* UVs)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetConstantVtx2TexCoords");

    RWASSERT_L(1994, atomic);
    RWASSERT_L(1995, UVs);
    RWASSERT_L(1996, RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    memcpy(ptankGlobal->publicData.cUV, UVs, sizeof(RwTexCoords) * 2);

    ptankGlobal->instFlags |= rpPTANKIFLAGCNSVTX2TEXCOORDS;

    RWRETURNVOID();
}

const RwTexCoords* RpPTankAtomicGetConstantVtx2TexCoords(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantVtx2TexCoords");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(ptankGlobal->publicData.cUV);
}

void RpPTankAtomicSetConstantVtx4TexCoords(RpAtomic* atomic, RwTexCoords* UVs)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicSetConstantVtx4TexCoords");

    RWASSERT(atomic);
    RWASSERT(UVs);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    memcpy(ptankGlobal->publicData.cUV, UVs, sizeof(RwTexCoords) * 4);

    ptankGlobal->instFlags |= rpPTANKIFLAGCNSVTX4TEXCOORDS;

    RWRETURNVOID();
}

const RwTexCoords* RpPTankAtomicGetConstantVtx4TexCoords(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicGetConstantVtx4TexCoords");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    RWRETURN(ptankGlobal->publicData.cUV);
}
#endif

RwBool RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* dst, RwUInt32 dataFlags, RpPTankLockFlags lockFlag)
{
    RpPTankData* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicLock");
    RWASSERT_L(2146, atomic);
    RWASSERT_L(2147, RpAtomicIsPTank(atomic));
    RWASSERT_L(2148, 0 != dataFlags);
    RWASSERT_L(2149, 0 != lockFlag);
    RWASSERT_L(2150, dst);

    ptankGlobal = &RPATOMICPTANKPLUGINDATA(atomic)->publicData;

    if ((ptankGlobal->format.dataFlags & dataFlags) == 0)
    {
        dst->data = NULL;
        dst->stride = 0;
        RWRETURN(FALSE);
    }

    switch (dataFlags)
    {
        case rpPTANKLFLAGPOSITION:
            *dst = ptankGlobal->clusters[RPPTANKSIZEPOSITION];
            break;
        case rpPTANKLFLAGCOLOR:
            *dst = ptankGlobal->clusters[RPPTANKSIZECOLOR];
            break;
        case rpPTANKLFLAGSIZE:
            *dst = ptankGlobal->clusters[RPPTANKSIZESIZE];
            break;
        case rpPTANKLFLAGMATRIX:
            *dst = ptankGlobal->clusters[RPPTANKSIZEMATRIX];
            break;
        case rpPTANKLFLAGNORMAL:
            *dst = ptankGlobal->clusters[RPPTANKSIZENORMAL];
            break;
        case rpPTANKLFLAG2DROTATE:
            *dst = ptankGlobal->clusters[RPPTANKSIZE2DROTATE];
            break;
        case rpPTANKLFLAGVTXCOLOR:
            *dst = ptankGlobal->clusters[RPPTANKSIZEVTXCOLOR];
            break;
        case rpPTANKLFLAGVTX2TEXCOORDS:
            *dst = ptankGlobal->clusters[RPPTANKSIZEVTX2TEXCOORDS];
            break;
        case rpPTANKLFLAGVTX4TEXCOORDS:
            *dst = ptankGlobal->clusters[RPPTANKSIZEVTX4TEXCOORDS];
            break;
        default:
            RWMESSAGE_L(2192, ("Lock was aborted as data piece type is not supported"));
            break;
    }

    if (ptankGlobal->format.stride != 0)
    {
        dst->stride = ptankGlobal->format.stride;
    }

    RWASSERT_L(2201, dst->data);

    if (dst->data != NULL && (lockFlag & rpPTANKLOCKWRITE) == rpPTANKLOCKWRITE)
    {
        RPATOMICPTANKPLUGINDATA(atomic)->lockFlags |= (lockFlag | dataFlags);
    }

    RWRETURN(TRUE);
}

RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic)
{
    RpPTankAtomicExtPrv* ptankGlobal = NULL;

    RWFUNCTION("RpPTankAtomicUnlock");

    RWASSERT_L(2232, atomic);
    RWASSERT_L(2233, RpAtomicIsPTank(atomic));

    ptankGlobal = RPATOMICPTANKPLUGINDATA(atomic);

    ptankGlobal->instFlags |= ptankGlobal->lockFlags;
    ptankGlobal->lockFlags = 0;

    RWRETURN(atomic);
}

RpAtomic* RpPTankAtomicSetMaterial(RpAtomic* atomic, RpMaterial* material)
{
    RpAtomic* result = NULL;
    RpGeometry* geom;
    RpMaterial* oldMaterial;
    RxPipeline* pipeline;
    RwInt32 numTriangles;

    RWFUNCTION("RpPTankAtomicSetMaterial");

    RWASSERT(atomic);
    RWASSERT(RpAtomicIsPTank(atomic));

    geom = RpAtomicGetGeometry(atomic);
    oldMaterial = RpGeometryGetMaterial(geom, 0);

    RpMaterialGetPipeline(oldMaterial, &pipeline);
    RpMaterialSetPipeline(material, pipeline);

    if (geom->matList.numMaterials > 0)
    {
        geom->matList.materials[0] = material;
    }

    numTriangles = RpGeometryGetNumTriangles(geom);

    if (numTriangles)
    {
        if (RpGeometryLock(geom, rpGEOMETRYLOCKPOLYGONS))
        {
            RwInt32 i;
            RpTriangle* triangles = RpGeometryGetTriangles(geom);

            for (i = 0; i < numTriangles; i++)
            {
                RpGeometryTriangleSetMaterial(geom, triangles, material);
                triangles++;
            }

            RpGeometryUnlock(geom);
        }

        result = atomic;
    }
    else
    {
        // BUG: result stays NULL
        RpMeshHeader* meshHeader = geom->mesh;

        if (meshHeader && meshHeader->numMeshes > 0)
        {
            RpMesh* mesh = (RpMesh*)(meshHeader + 1);

            if (mesh->material)
            {
                RpMaterialDestroy(mesh->material);
            }

            mesh->material = material;

            if (material)
            {
                RpMaterialAddRef(material);
            }
        }
    }

    RWRETURN(result);
}
