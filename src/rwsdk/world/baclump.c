#include "baclump.h"
#include "rpdbgerr.h"

#define RWCLUMPGLOBAL(_var) (RWPLUGINOFFSET(rpClumpGlobals, RwEngineInstance, clumpModule.globalsOffset)->_var)

// GUESSED NAMES
#define RPCLUMPCAMERAEXTFROMCAMERA(_camera) RWPLUGINOFFSET(RpClumpCameraExt, _camera, _rpClumpCameraExtOffset)
#define RPCLUMPCAMERAEXTFROMCONSTCAMERA(_camera) RWPLUGINOFFSET(const RpClumpCameraExt, _camera, _rpClumpCameraExtOffset)
#define RPCLUMPLIGHTEXTFROMLIGHT(_light) RWPLUGINOFFSET(RpClumpLightExt, _light, _rpClumpLightExtOffset)
#define RPCLUMPLIGHTEXTFROMCONSTLIGHT(_light) RWPLUGINOFFSET(const RpClumpLightExt, _light, _rpClumpLightExtOffset)

// GUESSED NAMES
#define RPCAMERAFROMCLUMPLINK(_link) \
    ((RwCamera*)(((RwUInt8*)rwLLLinkGetData(_link, RpClumpCameraExt, inClumpLink)) - _rpClumpCameraExtOffset))
#define RPLIGHTFROMCLUMPLINK(_link) \
    ((RpLight*)(((RwUInt8*)rwLLLinkGetData(_link, RpClumpLightExt, inClumpLink)) - _rpClumpLightExtOffset))

typedef struct RpClumpCameraExt RpClumpCameraExt;
typedef struct RpClumpLightExt RpClumpLightExt;
typedef struct rpAtomicBinary rpAtomicBinary;
typedef struct rpGeometryList rpGeometryList;
typedef struct RpClumpStreamWriteStatus RpClumpStreamWriteStatus;

struct RpClumpCameraExt
{
    RpClump* clump;
    RwLLLink inClumpLink;
};

struct RpClumpLightExt
{
    RpClump* clump;
    RwLLLink inClumpLink;
};

struct rpAtomicBinary
{
    RwInt32 frameIndex;
    RwInt32 geomIndex;
    RwInt32 flags;
    RwInt32 unused;
};

struct rpGeometryList
{
    RpGeometry** geometries;
    RwInt32 numGeoms;
};

struct RpClumpStreamWriteStatus
{
    RwStream* stream;
    rwFrameList fl;
    rpGeometryList gl;
    RwBool success;
};

static RwPluginRegistry atomicTKList = { sizeof(RpAtomic), sizeof(RpAtomic), 0, 0, (RwPluginRegEntry*)NULL, (RwPluginRegEntry*)NULL };
static RwPluginRegistry clumpTKList = { sizeof(RpClump), sizeof(RpClump), 0, 0, (RwPluginRegEntry*)NULL, (RwPluginRegEntry*)NULL };

static RwModuleInfo clumpModule;

static RwUInt32 lastSeenRightsPluginId;
static RwUInt32 lastSeenExtraData;

static RwInt32 _rpClumpCameraExtOffset = 0;
static RwInt32 _rpClumpLightExtOffset = 0;

static void ClumpTidyDestroyClump(void* object, void* data)
{
    RWFUNCTION("ClumpTidyDestroyClump");
    RWASSERT_L(222, object);

    RpClumpDestroy((RpClump*)object);

    RWRETURNVOID();
}

static void ClumpTidyDestroyAtomic(void* object, void* data)
{
    RWFUNCTION("ClumpTidyDestroyAtomic");
    RWASSERT_L(243, object);

    RpAtomicDestroy((RpAtomic*)object);

    RWRETURNVOID();
}

RwStream* _rpReadAtomicRights(RwStream* s, RwInt32 len, void* obj, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("_rpReadAtomicRights");

    RWASSERT_L(268, (len == 4) || (len == 8));

    if (!RwStreamReadInt32(s, (RwInt32*)&lastSeenRightsPluginId, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }
    if (len == 8)
    {
        if (!RwStreamReadInt32(s, (RwInt32*)&lastSeenExtraData, sizeof(RwInt32)))
        {
            RWRETURN(NULL);
        }
    }
    RWRETURN(s);
}

RwStream* _rpWriteAtomicRights(RwStream* s, RwInt32 len, const void* obj, RwInt32 offset, RwInt32 size)
{
    const RpAtomic* at;

    RWFUNCTION("_rpWriteAtomicRights");
    RWASSERT_L(296, obj);

    at = (const RpAtomic*)obj;
    RWASSERT_L(299, at->pipeline);
    RWASSERT_L(300, at->pipeline->pluginId);

    if (!RwStreamWriteInt32(s, (const RwInt32*)&at->pipeline->pluginId, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }
    if (!RwStreamWriteInt32(s, (const RwInt32*)&at->pipeline->pluginData, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }

    RWRETURN(s);
}

RwInt32 _rpSizeAtomicRights(const void* obj, RwInt32 offset, RwInt32 size)
{
    const RpAtomic* at;

    RWFUNCTION("_rpSizeAtomicRights");
    RWASSERT_L(324, obj);

    at = (const RpAtomic*)obj;
    if (at->pipeline && at->pipeline->pluginId)
    {
        RWRETURN(sizeof(RwInt32) * 2);
    }
    else
    {
        RWRETURN(0);
    }
}

static RpAtomic* CountAtomic(RpAtomic* atomic, void* pData)
{
    RWFUNCTION("CountAtomic");
    RWASSERT_L(357, atomic);
    RWASSERT_L(358, pData);
    RWASSERTISTYPE_L(359, atomic, rpATOMIC);

    (*(RwInt32*)pData)++;

    RWRETURN(atomic);
}

static RpLight* CountLight(RpLight* light, void* pData)
{
    RWFUNCTION("CountLight");
    RWASSERT_L(381, light);
    RWASSERT_L(382, pData);
    RWASSERTISTYPE_L(383, light, rpLIGHT);

    (*(RwInt32*)pData)++;

    RWRETURN(light);
}

static RwCamera* CountCamera(RwCamera* camera, void* pData)
{
    RWFUNCTION("CountCamera");
    RWASSERT_L(405, camera);
    RWASSERT_L(406, pData);
    RWASSERTISTYPE_L(407, camera, rwCAMERA);

    (*(RwInt32*)pData)++;

    RWRETURN(camera);
}

static RwObjectHasFrame* AtomicSync(RwObjectHasFrame* object)
{
    RpAtomic* atomic = (RpAtomic*)object;
    RpInterpolator* interpolator;

    RWFUNCTION("AtomicSync");
    RWASSERT_L(428, object);
    RWASSERTISTYPE_L(429, object, rpATOMIC);

    interpolator = &atomic->interpolator;
    if (interpolator->flags & rpINTERPOLATORDIRTYSPHERE)
    {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }

    rwObjectSetPrivateFlags(object, rwObjectGetPrivateFlags(object) | rpATOMICPRIVATEWORLDBOUNDDIRTY);

    RWRETURN(object);
}

RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic)
{
    RxPipeline* pipeline = atomic->pipeline;

    RWFUNCTION("AtomicDefaultRenderCallBack");
    RWASSERT_L(462, atomic);

    if (pipeline == NULL)
    {
        pipeline = RXPIPELINEGLOBAL(currentAtomicPipeline);
    }

    if (RxPipelineExecute(pipeline, (void*)atomic, TRUE))
    {
        RWRETURN(atomic);
    }

    RWRETURN(NULL);
}

static rpGeometryList* GeometryListDeinitialize(rpGeometryList* geomList)
{
    RwInt32 i;

    RWFUNCTION("GeometryListDeinitialize");
    RWASSERT_L(544, geomList);

    for (i = 0; i < geomList->numGeoms; i++)
    {
        RpGeometryDestroy(geomList->geometries[i]);
    }

    if (geomList->geometries)
    {
        RwFree(geomList->geometries);
        geomList->geometries = (RpGeometry**)NULL;
    }

    RWRETURN(geomList);
}

static RwBool GeometryListFindGeometry(const rpGeometryList* geomList, const RpGeometry* geom, RwInt32* npIndex)
{
    RwInt32 i;

    RWFUNCTION("GeometryListFindGeometry");
    RWASSERT_L(578, geomList);
    RWASSERT_L(579, geom);

    for (i = 0; i < geomList->numGeoms; i++)
    {
        if (geomList->geometries[i] == geom)
        {
            if (npIndex)
                *npIndex = i;
            RWRETURN(TRUE);
        }
    }

    RWRETURN(FALSE);
}

static RwUInt32 GeometryListStreamGetSize(const rpGeometryList* geomList)
{
    RwUInt32 size;
    RwInt32 i;
    RpGeometry* geom;
    RWFUNCTION("GeometryListStreamGetSize");
    RWASSERT_L(608, geomList);

    size = sizeof(RwInt32) + rwCHUNKHEADERSIZE;

    for (i = 0; i < geomList->numGeoms; i++)
    {
        geom = geomList->geometries[i];

        size += RpGeometryStreamGetSize(geom) + rwCHUNKHEADERSIZE;
    }

    RWRETURN(size);
}

static rpGeometryList* GeometryListInitialize(rpGeometryList* geomList, RpClump* clump)
{
    RwInt32 numGeoms;
    RpGeometry** fppCur;
    RwLLLink *cur, *end;

    RWFUNCTION("GeometryListInitialize");
    RWASSERT_L(634, geomList);
    RWASSERT_L(635, clump);
    RWASSERTISTYPE_L(636, clump, rpCLUMP);

    numGeoms = RpClumpGetNumAtomics(clump);
    if (numGeoms > 0)
    {
        geomList->geometries = (RpGeometry**)RwMalloc_L(sizeof(RpGeometry*) * numGeoms, rwMEMHINTDUR_EVENT | rwID_GEOMETRY, 643);
        if (geomList->geometries == NULL)
        {
            RWERROR_L(646, (E_RW_NOMEM, sizeof(RpGeometry*) * numGeoms));
            RWRETURN(NULL);
        }
    }
    else
    {
        geomList->geometries = (RpGeometry**)NULL;
    }
    geomList->numGeoms = 0;

    fppCur = geomList->geometries;
    cur = rwLinkListGetFirstLLLink(&clump->atomicList);
    end = rwLinkListGetTerminator(&clump->atomicList);
    while (cur != end)
    {
        RpAtomic* apAtom = rwLLLinkGetData(cur, RpAtomic, inClumpLink);
        RpGeometry* geom;

        geom = RpAtomicGetGeometry(apAtom);

        if (!GeometryListFindGeometry(geomList, geom, NULL))
        {
            RpGeometryAddRef(geom);
            *fppCur++ = geom;
            geomList->numGeoms++;
        }

        cur = rwLLLinkGetNext(cur);
    }

    RWRETURN(geomList);
}

static const rpGeometryList* GeometryListStreamWrite(const rpGeometryList* geomList, RwStream* stream)
{
    RwInt32 gl;
    RwInt32 i;

    RWFUNCTION("GeometryListStreamWrite");
    RWASSERT_L(695, geomList);
    RWASSERT_L(696, stream);

    if (!RwStreamWriteChunkHeader(stream, rwID_GEOMETRYLIST, GeometryListStreamGetSize(geomList)))
    {
        RWRETURN(NULL);
    }

    if (!RwStreamWriteChunkHeader(stream, rwID_STRUCT, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }

    gl = geomList->numGeoms;

    RwMemLittleEndian32(&gl, sizeof(gl));

    if (!RwStreamWrite(stream, &gl, sizeof(gl)))
    {
        RWRETURN(NULL);
    }

    for (i = 0; i < geomList->numGeoms; i++)
    {
        RpGeometry* geom = geomList->geometries[i];

        if (!RpGeometryStreamWrite(geom, stream))
        {
            RWRETURN(NULL);
        }
    }

    RWRETURN(geomList);
}

static rpGeometryList* GeometryListStreamRead(RwStream* stream, rpGeometryList* geomList)
{
    RwInt32 gl;
    RwInt32 i;
    RwUInt32 size;
    RwUInt32 version;

    RWFUNCTION("GeometryListStreamRead");
    RWASSERT_L(752, stream);

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version))
    {
        RWRETURN(NULL);
    }

    if ((version >= rwLIBRARYBASEVERSION) && (version <= rwLIBRARYCURRENTVERSION))
    {
        if (RwStreamRead(stream, &gl, sizeof(gl)) != sizeof(gl))
        {
            RWRETURN(NULL);
        }

        RwMemNative32(&gl, sizeof(gl));

        geomList->numGeoms = 0;

        if (gl > 0)
        {
            geomList->geometries = (RpGeometry**)RwMalloc_L(sizeof(RpGeometry*) * gl, rwMEMHINTDUR_EVENT | rwID_GEOMETRY, 778);
            if (geomList->geometries == NULL)
            {
                RWERROR_L(781, (E_RW_NOMEM, sizeof(RpGeometry*) * gl));
                RWRETURN(NULL);
            }
        }
        else
        {
            geomList->geometries = (RpGeometry**)NULL;
        }

        for (i = 0; i < gl; i++)
        {
            if (!RwStreamFindChunk(stream, rwID_GEOMETRY, (RwUInt32*)NULL, &version))
            {
                GeometryListDeinitialize(geomList);
                RWRETURN(NULL);
            }

            if ((version >= rwLIBRARYBASEVERSION) && (version <= rwLIBRARYCURRENTVERSION))
            {
                if (!(geomList->geometries[i] = RpGeometryStreamRead(stream)))
                {
                    GeometryListDeinitialize(geomList);
                    RWRETURN(NULL);
                }

                geomList->numGeoms++;
            }
            else
            {
                GeometryListDeinitialize(geomList);
                RWRETURN(NULL);
            }
        }

        RWASSERT_L(819, geomList->numGeoms == gl);
    }
    else
    {
        RWERROR_L(823, (E_RW_BADVERSION));
        RWRETURN(NULL);
    }

    RWRETURN(geomList);
}

static void* ClumpInitCameraExt(void* object, RwInt32 offset, RwInt32 size)
{
    RpClumpCameraExt* cameraExt = RPCLUMPCAMERAEXTFROMCAMERA(object);

    RWFUNCTION("ClumpInitCameraExt");
    RWASSERT_L(851, object);

    rwLLLinkInitialize(&cameraExt->inClumpLink);
    cameraExt->clump = (RpClump*)NULL;

    RWRETURN(object);
}

static void* ClumpDeInitCameraExt(void* object, RwInt32 offset, RwInt32 size)
{
#ifdef RWDEBUG
    RpClumpCameraExt* cameraExt = RPCLUMPCAMERAEXTFROMCAMERA(object);
#endif

    RWFUNCTION("ClumpDeInitCameraExt");
    RWASSERT_L(877, object);

    RWASSERT_L(881, !rwLLLinkAttached(&cameraExt->inClumpLink));
    RWASSERT_L(882, !(cameraExt->clump));

    RWRETURN(object);
}

static void* ClumpInitLightExt(void* object, RwInt32 offset, RwInt32 size)
{
    RpClumpLightExt* lightExt = RPCLUMPLIGHTEXTFROMLIGHT(object);

    RWFUNCTION("ClumpInitLightExt");
    RWASSERT_L(903, object);

    rwLLLinkInitialize(&lightExt->inClumpLink);
    lightExt->clump = (RpClump*)NULL;

    RWRETURN(object);
}

static void* ClumpDeInitLightExt(void* object, RwInt32 offset, RwInt32 size)
{
#ifdef RWDEBUG
    RpClumpLightExt* lightExt = RPCLUMPLIGHTEXTFROMLIGHT(object);
#endif

    RWFUNCTION("ClumpDeInitLightExt");
    RWASSERT_L(929, object);

    RWASSERT_L(933, !rwLLLinkAttached(&(lightExt)->inClumpLink));
    RWASSERT_L(934, !(lightExt->clump));

    RWRETURN(object);
}

static RpLight* DestroyClumpLight(RpLight* light, void* data)
{
    const RpClumpLightExt* lightExt = RPCLUMPLIGHTEXTFROMCONSTLIGHT(light);

    RWFUNCTION("DestroyClumpLight");
    RWASSERT_L(954, light);
    RWASSERTISTYPE_L(955, light, rpLIGHT);

    RpClumpRemoveLight(lightExt->clump, light);
    RpLightDestroy(light);

    RWRETURN(light);
}

static RwCamera* DestroyClumpCamera(RwCamera* camera, void* data)
{
    const RpClumpCameraExt* cameraExt = RPCLUMPCAMERAEXTFROMCONSTCAMERA(camera);

    RWFUNCTION("DestroyClumpCamera");
    RWASSERT_L(979, camera);
    RWASSERTISTYPE_L(980, camera, rwCAMERA);

    RpClumpRemoveCamera(cameraExt->clump, camera);
    RwCameraDestroy(camera);

    RWRETURN(camera);
}

static RpLight* ClumpLightStreamWrite(RpLight* light, void* pData)
{
    RpClumpStreamWriteStatus* status = (RpClumpStreamWriteStatus*)pData;
    RwInt32 frameIndex;

    RWFUNCTION("ClumpLightStreamWrite");
    RWASSERT_L(1004, light);
    RWASSERTISTYPE_L(1005, light, rpLIGHT);
    RWASSERT_L(1006, status);
    RWASSERT_L(1007, status->fl.numFrames);
    RWASSERT_L(1008, RpLightGetFrame(light));

    if (!_rwFrameListFindFrame(&status->fl, RpLightGetFrame(light), &frameIndex) ||
        !RwStreamWriteChunkHeader(status->stream, rwID_STRUCT, sizeof(frameIndex)) ||
        !RwStreamWriteInt32(status->stream, &frameIndex, sizeof(frameIndex)) ||
        !RpLightStreamWrite(light, status->stream))
    {
        status->success = FALSE;
        RWRETURN(NULL);
    }

    RWRETURN(light);
}

static RwCamera* ClumpCameraStreamWrite(RwCamera* camera, void* pData)
{
    RpClumpStreamWriteStatus* status = (RpClumpStreamWriteStatus*)pData;
    RwInt32 frameIndex;

    RWFUNCTION("ClumpCameraStreamWrite");
    RWASSERT_L(1038, camera);
    RWASSERTISTYPE_L(1039, camera, rwCAMERA);
    RWASSERT_L(1040, status);
    RWASSERT_L(1041, status->stream);
    RWASSERT_L(1042, status->fl.numFrames);
    RWASSERT_L(1043, RwCameraGetFrame(camera));

    if (!_rwFrameListFindFrame(&status->fl, RwCameraGetFrame(camera), &frameIndex) ||
        !RwStreamWriteChunkHeader(status->stream, rwID_STRUCT, sizeof(frameIndex)) ||
        !RwStreamWriteInt32(status->stream, &frameIndex, sizeof(frameIndex)) ||
        !RwCameraStreamWrite(camera, status->stream))
    {
        status->success = FALSE;
        RWRETURN(NULL);
    }

    RWRETURN(camera);
}

static RpLight* ClumpLightAddSize(RpLight* light, void* pData)
{
    RwUInt32* size = (RwUInt32*)pData;

    RWFUNCTION("ClumpLightAddSize");
    RWASSERT_L(1071, light);
    RWASSERTISTYPE_L(1072, light, rpLIGHT);
    RWASSERT_L(1073, size);

    *size += sizeof(RwInt32) + rwCHUNKHEADERSIZE;

    *size += RpLightStreamGetSize(light) + rwCHUNKHEADERSIZE;

    RWRETURN(light);
}

static RwCamera* ClumpCameraAddSize(RwCamera* camera, void* pData)
{
    RwUInt32* size = (RwUInt32*)pData;

    RWFUNCTION("ClumpCameraAddSize");
    RWASSERT_L(1097, camera);
    RWASSERTISTYPE_L(1098, camera, rwCAMERA);
    RWASSERT_L(1099, size);

    *size += sizeof(RwInt32) + rwCHUNKHEADERSIZE;

    *size += RwCameraStreamGetSize(camera) + rwCHUNKHEADERSIZE;

    RWRETURN(camera);
}

static RpClump* ClumpCallBack(RpClump* clump, void* data)
{
    RWFUNCTION("ClumpCallBack");
    RWASSERT_L(1128, clump);

    RWRETURN(clump);
}

static RpAtomic* DestroyClumpAtomic(RpAtomic* atomic, void* data)
{
    RWFUNCTION("DestroyClumpAtomic");
    RWASSERT_L(1146, atomic);
    RWASSERTISTYPE_L(1147, atomic, rpATOMIC);

    RpAtomicDestroy(atomic);

    RWRETURN(atomic);
}

static RwUInt32 AtomicStreamGetSizeActual(RpAtomic* atomic)
{
    RwUInt32 size;

    RWFUNCTION("AtomicStreamGetSizeActual");
    RWASSERT_L(1166, clumpModule.numInstances);
    RWASSERT_L(1167, atomic);
    RWASSERTISTYPE_L(1168, atomic, rpATOMIC);

    size = sizeof(rpAtomicBinary);

    RWRETURN(size);
}

static RpAtomic* ClumpAtomicAddSize(RpAtomic* atomic, void* pData)
{
    RwUInt32* size = (RwUInt32*)pData;

    RWFUNCTION("ClumpAtomicAddSize");
    RWASSERT_L(1182, atomic);
    RWASSERTISTYPE_L(1183, atomic, rpATOMIC);
    RWASSERT_L(1184, size);

    *size += rwCHUNKHEADERSIZE;

    *size += AtomicStreamGetSizeActual(atomic) + rwCHUNKHEADERSIZE;

    *size += _rwPluginRegistryGetSize(&atomicTKList, atomic) + rwCHUNKHEADERSIZE;

    RWRETURN(atomic);
}

static RwUInt32 ClumpAtomicStreamGetSize(RpAtomic* atomic)
{
    RwUInt32 size = 0;

    RWFUNCTION("ClumpAtomicStreamGetSize");
    RWASSERT_L(1207, atomic);
    RWASSERTISTYPE_L(1208, atomic, rpATOMIC);

    size += AtomicStreamGetSizeActual(atomic) + rwCHUNKHEADERSIZE;

    size += _rwPluginRegistryGetSize(&atomicTKList, atomic) + rwCHUNKHEADERSIZE;

    RWRETURN(size);
}

static RpAtomic* ClumpAtomicStreamWrite(RpAtomic* atomic, void* pData)
{
    RpClumpStreamWriteStatus* status = (RpClumpStreamWriteStatus*)pData;
    rpAtomicBinary a;

    RWFUNCTION("ClumpAtomicStreamWrite");
    RWASSERT_L(1235, atomic);
    RWASSERTISTYPE_L(1236, atomic, rpATOMIC);
    RWASSERT_L(1237, status);

    if (status->gl.numGeoms == 0)
    {
        if (!RwStreamWriteChunkHeader(status->stream, rwID_ATOMIC, RpAtomicStreamGetSize(atomic)))
        {
            status->success = FALSE;
            RWRETURN(NULL);
        }
    }
    else
    {
        if (!RwStreamWriteChunkHeader(status->stream, rwID_ATOMIC, ClumpAtomicStreamGetSize(atomic)))
        {
            status->success = FALSE;
            RWRETURN(NULL);
        }
    }

    if (!RwStreamWriteChunkHeader(status->stream, rwID_STRUCT, sizeof(a)))
    {
        RWRETURN(NULL);
    }

    a.flags = RpAtomicGetFlags(atomic);
    a.unused = 0;

    if (status->fl.numFrames)
    {
        if (!_rwFrameListFindFrame(&status->fl, RpAtomicGetFrameMacro(atomic), &a.frameIndex))
        {
            status->success = FALSE;
            RWRETURN(NULL);
        }
    }

    if (status->gl.numGeoms)
    {
        if (!GeometryListFindGeometry(&status->gl, atomic->geometry, &a.geomIndex))
        {
            status->success = FALSE;
            RWRETURN(NULL);
        }
    }

    RwMemLittleEndian32(&a, sizeof(a));

    if (!RwStreamWrite(status->stream, &a, sizeof(a)))
    {
        status->success = FALSE;
        RWRETURN(NULL);
    }

    if (status->gl.numGeoms == 0)
    {
        if (!RpGeometryStreamWrite(atomic->geometry, status->stream))
        {
            status->success = FALSE;
            RWRETURN(NULL);
        }
    }

    if (!_rwPluginRegistryWriteDataChunks(&atomicTKList, status->stream, atomic))
    {
        status->success = FALSE;
        RWRETURN(NULL);
    }

    RWRETURN(atomic);
}

static RpAtomic* ClumpAtomicStreamRead(RwStream* stream, rwFrameList* fl, rpGeometryList* gl)
{
    RwBool status;
    RwUInt32 size;
    RwUInt32 version;

    RWFUNCTION("ClumpAtomicStreamRead");
    RWASSERT_L(1334, stream);
    RWASSERT_L(1335, fl);
    RWASSERT_L(1336, gl);

    status = RwStreamFindChunk(stream, rwID_STRUCT, &size, &version);
    if (!status)
    {
        RWERROR_L(1342, (E_RW_READ));
        RWRETURN(NULL);
    }

    if ((version >= rwLIBRARYBASEVERSION) && (version <= rwLIBRARYCURRENTVERSION))
    {
        RpAtomic* atom;
        rpAtomicBinary a;
        RpGeometry* geom;

        RWASSERT_L(1354, size <= sizeof(a));
        memset(&a, 0, sizeof(a));

        status = (size == RwStreamRead(stream, &a, size));
        if (!status)
        {
            RWERROR_L(1360, (E_RW_READ));
            RWRETURN(NULL);
        }
        RwMemNative32(&a, sizeof(a));

        atom = RpAtomicCreate();
        if (!atom)
        {
            RWRETURN(NULL);
        }

        RpAtomicSetFlags(atom, a.flags);
        if (fl->numFrames)
        {
            RpAtomicSetFrame(atom, fl->frames[a.frameIndex]);
        }

        if (gl->numGeoms)
        {
            RpAtomicSetGeometry(atom, gl->geometries[a.geomIndex], 0);
        }
        else
        {
            status = RwStreamFindChunk(stream, rwID_GEOMETRY, (RwUInt32*)NULL, &version);
            if (!status)
            {
                RpAtomicDestroy(atom);
                RWERROR_L(1390, (E_RW_READ));
                RWRETURN(NULL);
            }

            if ((version >= rwLIBRARYBASEVERSION) && (version <= rwLIBRARYCURRENTVERSION))
            {
                geom = RpGeometryStreamRead(stream);
                status = (NULL != geom);
                if (!status)
                {
                    RpAtomicDestroy(atom);
                    RWERROR_L(1403, (E_RW_READ));
                    RWRETURN(NULL);
                }
            }
            else
            {
                RpAtomicDestroy(atom);
                RWERROR_L(1410, (E_RW_BADVERSION));
                RWRETURN(NULL);
            }
            RpAtomicSetGeometry(atom, geom, 0);

            RpGeometryDestroy(geom);
        }

        lastSeenRightsPluginId = 0;
        lastSeenExtraData = 0;

        status = (NULL != _rwPluginRegistryReadDataChunks(&atomicTKList, stream, atom));
        if (!status)
        {
            RWERROR_L(1432, (E_RW_READ));
            RWRETURN(NULL);
        }

        if (lastSeenRightsPluginId)
        {
            _rwPluginRegistryInvokeRights(&atomicTKList, lastSeenRightsPluginId, atom, lastSeenExtraData);
        }

        RWRETURN(atom);
    }
    else
    {
        RWERROR_L(1447, (E_RW_BADVERSION));
        RWRETURN(NULL);
    }
}

void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic)
{
    RpGeometry* geom;

    RWFUNCTION("_rpAtomicResyncInterpolatedSphere");
    RWASSERT_L(1470, atomic);

    geom = atomic->geometry;
    if (geom)
    {
        RpInterpolator* interpolator = &atomic->interpolator;

        if ((interpolator->startMorphTarget == interpolator->endMorphTarget) ||
            (interpolator->startMorphTarget >= geom->numMorphTargets) ||
            (interpolator->endMorphTarget >= geom->numMorphTargets))
        {
            if ((interpolator->startMorphTarget >= geom->numMorphTargets) ||
                (interpolator->endMorphTarget >= geom->numMorphTargets))
            {
                RwSphereAssign(&atomic->boundingSphere, &geom->morphTarget[0].boundingSphere);
            }
            else
            {
                RwSphereAssign(&atomic->boundingSphere, &geom->morphTarget[interpolator->startMorphTarget].boundingSphere);
            }
        }
        else
        {
            RpMorphTarget* startMorphTarget = &geom->morphTarget[interpolator->startMorphTarget];
            RpMorphTarget* endMorphTarget = &geom->morphTarget[interpolator->endMorphTarget];
            RwReal scale = (interpolator->recipTime) * (interpolator->position);

            atomic->boundingSphere.radius =
                (((endMorphTarget->boundingSphere.radius) - (startMorphTarget->boundingSphere.radius)) * (scale)) + (startMorphTarget->boundingSphere.radius);

            RwV3dSub(&atomic->boundingSphere.center, &endMorphTarget->boundingSphere.center, &startMorphTarget->boundingSphere.center);
            RwV3dScale(&atomic->boundingSphere.center, &atomic->boundingSphere.center, scale);
            RwV3dAdd(&atomic->boundingSphere.center, &atomic->boundingSphere.center, &startMorphTarget->boundingSphere.center);
        }

        interpolator->flags &= ~rpINTERPOLATORDIRTYSPHERE;

        rwObjectSetPrivateFlags(atomic, rwObjectGetPrivateFlags(atomic) | rpATOMICPRIVATEWORLDBOUNDDIRTY);
    }

    RWRETURNVOID();
}

const RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic)
{
    RwMatrix* matrix;
    RwFrame* frame = RpAtomicGetFrameMacro(atomic);

    RWFUNCTION("RpAtomicGetWorldBoundingSphere");
    RWASSERT_L(1583, atomic);

    if (atomic->interpolator.flags & rpINTERPOLATORDIRTYSPHERE)
    {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }

    if (RwFrameDirty(frame) || rwObjectTestPrivateFlags(atomic, rpATOMICPRIVATEWORLDBOUNDDIRTY))
    {
        matrix = RwFrameGetLTM(frame);
        RwV3dTransformPoint(&atomic->worldBoundingSphere.center, &atomic->boundingSphere.center, matrix);

        if ((rwMatrixGetFlags(matrix) & rwMATRIXTYPEMASK) != rwMATRIXTYPEORTHONORMAL)
        {
            RwReal atomicXScale2, atomicYScale2, atomicZScale2;
            RwReal atomicScale, atomicScale2;
            RwV3d* right = RwMatrixGetRight(matrix);
            RwV3d* up = RwMatrixGetUp(matrix);
            RwV3d* at = RwMatrixGetAt(matrix);
            atomicXScale2 = RwV3dDotProduct(right, right);
            atomicYScale2 = RwV3dDotProduct(up, up);
            atomicZScale2 = RwV3dDotProduct(at, at);

            atomicScale2 = RwRealMax2(atomicXScale2, RwRealMax2(atomicYScale2, atomicZScale2));

            rwSqrt(&atomicScale, atomicScale2);

            atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius * atomicScale;
        }
        else
        {
            atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius;
        }

        rwObjectSetPrivateFlags(atomic, rwObjectGetPrivateFlags(atomic) & ~rpATOMICPRIVATEWORLDBOUNDDIRTY);
    }

    RWRETURN(&atomic->worldBoundingSphere);
}

void* _rpClumpClose(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("_rpClumpClose");

    RwFreeListForAllUsed(RWCLUMPGLOBAL(clumpFreeList), ClumpTidyDestroyClump, NULL);
    RwFreeListForAllUsed(RWCLUMPGLOBAL(atomicFreeList), ClumpTidyDestroyAtomic, NULL);

    RwFreeListDestroy(RWCLUMPGLOBAL(atomicFreeList));
    RwFreeListDestroy(RWCLUMPGLOBAL(clumpFreeList));
    RWCLUMPGLOBAL(atomicFreeList) = (RwFreeList*)NULL;
    RWCLUMPGLOBAL(clumpFreeList) = (RwFreeList*)NULL;

    clumpModule.numInstances--;

    RWRETURN(instance);
}

static RwInt32 _rpAtomicFreeListBlockSize = 128;
static RwInt32 _rpAtomicFreeListPreallocBlocks = 1;
static RwFreeList _rpAtomicFreeList;

static RwInt32 _rpClumpFreeListBlockSize = 128;
static RwInt32 _rpClumpFreeListPreallocBlocks = 1;
static RwFreeList _rpClumpFreeList;

void* _rpClumpOpen(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("_rpClumpOpen");

    clumpModule.globalsOffset = offset;

    // BUG: the two memory hints are swapped
    RWCLUMPGLOBAL(atomicFreeList) = RwFreeListCreateAndPreallocateSpace(atomicTKList.sizeOfStruct, _rpAtomicFreeListBlockSize, sizeof(RwUInt32),
                                                                        _rpAtomicFreeListPreallocBlocks, &_rpAtomicFreeList, rwMEMHINTDUR_GLOBAL | rwID_CLUMP);
    if (RWCLUMPGLOBAL(atomicFreeList))
    {
        RWCLUMPGLOBAL(clumpFreeList) = RwFreeListCreateAndPreallocateSpace(clumpTKList.sizeOfStruct, _rpClumpFreeListBlockSize, sizeof(RwUInt32),
                                                                           _rpClumpFreeListPreallocBlocks, &_rpClumpFreeList, rwMEMHINTDUR_GLOBAL | rwID_ATOMIC);
        if (RWCLUMPGLOBAL(clumpFreeList))
        {
            clumpModule.numInstances++;

            RWRETURN(instance);
        }

        RwFreeListDestroy(RWCLUMPGLOBAL(atomicFreeList));
        RWCLUMPGLOBAL(atomicFreeList) = (RwFreeList*)NULL;
    }

    RWRETURN(NULL);
}

RwBool _rpClumpRegisterExtensions(void)
{
    RWFUNCTION("_rpClumpRegisterExtensions");

    _rpClumpCameraExtOffset = RwCameraRegisterPlugin(sizeof(RpClumpCameraExt), rwID_CLUMP, ClumpInitCameraExt, ClumpDeInitCameraExt, NULL);
    if (_rpClumpCameraExtOffset < 0)
    {
        RWRETURN(FALSE);
    }

    _rpClumpLightExtOffset = RpLightRegisterPlugin(sizeof(RpClumpLightExt), rwID_CLUMP, ClumpInitLightExt, ClumpDeInitLightExt, NULL);
    if (_rpClumpLightExtOffset < 0)
    {
        RWRETURN(FALSE);
    }

    RWRETURN(TRUE);
}

RwInt32 RpClumpGetNumAtomics(RpClump* clump)
{
    RwInt32 nNumAtomics = 0;

    RWFUNCTION("RpClumpGetNumAtomics");
    RWASSERT_L(1863, clumpModule.numInstances);
    RWASSERT_L(1864, clump);
    RWASSERTISTYPE_L(1865, clump, rpCLUMP);

    RpClumpForAllAtomics(clump, CountAtomic, (void*)&nNumAtomics);
    RWRETURN(nNumAtomics);
}

RwInt32 RpClumpGetNumLights(RpClump* clump)
{
    RwInt32 nNumLights = 0;

    RWFUNCTION("RpClumpGetNumLights");
    RWASSERT_L(1895, clumpModule.numInstances);
    RWASSERT_L(1896, clump);
    RWASSERTISTYPE_L(1897, clump, rpCLUMP);

    RpClumpForAllLights(clump, CountLight, (void*)&nNumLights);
    RWRETURN(nNumLights);
}

RwInt32 RpClumpGetNumCameras(RpClump* clump)
{
    RwInt32 nNumCameras = 0;

    RWFUNCTION("RpClumpGetNumCameras");
    RWASSERT_L(1927, clumpModule.numInstances);
    RWASSERT_L(1928, clump);
    RWASSERTISTYPE_L(1929, clump, rpCLUMP);

    RpClumpForAllCameras(clump, CountCamera, (void*)&nNumCameras);
    RWRETURN(nNumCameras);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RpAtomic* RpAtomicRender(RpAtomic* atomic)
{
    RWFUNCTION("RpAtomicRender");
    RWASSERT_L(2078, clumpModule.numInstances);
    RWASSERT_L(2079, atomic);
    RWASSERTISTYPE_L(2080, atomic, rpATOMIC);

    if (RpAtomicRenderMacro(atomic))
    {
        RWRETURN(atomic);
    }

    RWRETURN(NULL);
}
#endif

RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomicCallBack callback, void* pData)
{
    RwLLLink *cur, *end, *next;

    RWFUNCTION("RpClumpForAllAtomics");
    RWASSERT_L(2208, clumpModule.numInstances);
    RWASSERT_L(2209, clump);
    RWASSERT_L(2210, callback);
    RWASSERTISTYPE_L(2211, clump, rpCLUMP);

    cur = rwLinkListGetFirstLLLink(&clump->atomicList);
    end = rwLinkListGetTerminator(&clump->atomicList);
    while (cur != end)
    {
        RpAtomic* atomic = rwLLLinkGetData(cur, RpAtomic, inClumpLink);
        RWASSERTISTYPE_L(2220, atomic, rpATOMIC);

        next = rwLLLinkGetNext(cur);

        if (!callback(atomic, pData))
        {
            RWRETURN(clump);
        }

        cur = next;
    }

    RWRETURN(clump);
}

RpClump* RpClumpForAllCameras(RpClump* clump, RwCameraCallBack callback, void* pData)
{
    RwLLLink *cur, *end, *next;

    RWFUNCTION("RpClumpForAllCameras");
    RWASSERT_L(2272, clumpModule.numInstances);
    RWASSERT_L(2273, clump);
    RWASSERT_L(2274, callback);
    RWASSERTISTYPE_L(2275, clump, rpCLUMP);

    cur = rwLinkListGetFirstLLLink(&clump->cameraList);
    end = rwLinkListGetTerminator(&clump->cameraList);
    while (cur != end)
    {
        RwCamera* camera = RPCAMERAFROMCLUMPLINK(cur);

        RWASSERTISTYPE_L(2286, camera, rwCAMERA);

        next = rwLLLinkGetNext(cur);

        if (!callback(camera, pData))
        {
            RWRETURN(clump);
        }

        cur = next;
    }

    RWRETURN(clump);
}

RpClump* RpClumpForAllLights(RpClump* clump, RpLightCallBack callback, void* pData)
{
    RwLLLink *cur, *end, *next;

    RWFUNCTION("RpClumpForAllLights");
    RWASSERT_L(2338, clumpModule.numInstances);
    RWASSERT_L(2339, clump);
    RWASSERT_L(2340, callback);
    RWASSERTISTYPE_L(2341, clump, rpCLUMP);

    cur = rwLinkListGetFirstLLLink(&clump->lightList);
    end = rwLinkListGetTerminator(&clump->lightList);
    while (cur != end)
    {
        RpLight* light = RPLIGHTFROMCLUMPLINK(cur);

        RWASSERTISTYPE_L(2352, light, rpLIGHT);

        next = rwLLLinkGetNext(cur);

        if (!callback(light, pData))
        {
            RWRETURN(clump);
        }

        cur = next;
    }

    RWRETURN(clump);
}

RpAtomic* RpAtomicCreate(void)
{
    RpAtomic* atomic;

    RWFUNCTION("RpAtomicCreate");
    RWASSERT_L(2431, clumpModule.numInstances);

    RWASSERT_L(2433, RWCLUMPGLOBAL(atomicFreeList));
    atomic = (RpAtomic*)RwFreeListAlloc(RWCLUMPGLOBAL(atomicFreeList), rwMEMHINTDUR_EVENT | rwID_ATOMIC);
    if (!atomic)
    {
        RWRETURN(NULL);
    }

    rwObjectHasFrameInitialize(atomic, rpATOMIC, 0, AtomicSync);

    atomic->repEntry = (RwResEntry*)NULL;

    RpAtomicSetFlags(atomic, rpATOMICCOLLISIONTEST | rpATOMICRENDER);
    rwObjectSetPrivateFlags(atomic, rpATOMICPRIVATEWORLDBOUNDDIRTY);

    RpAtomicSetFrame(atomic, (RwFrame*)NULL);

    atomic->geometry = (RpGeometry*)NULL;

    atomic->boundingSphere.radius = 0.0f;
    atomic->boundingSphere.center.x = 0.0f;
    atomic->boundingSphere.center.y = 0.0f;
    atomic->boundingSphere.center.z = 0.0f;

    atomic->worldBoundingSphere.radius = 0.0f;
    atomic->worldBoundingSphere.center.x = 0.0f;
    atomic->worldBoundingSphere.center.y = 0.0f;
    atomic->worldBoundingSphere.center.z = 0.0f;

    RpAtomicSetRenderCallBack(atomic, AtomicDefaultRenderCallBack);

    atomic->interpolator.startMorphTarget = 0;
    atomic->interpolator.endMorphTarget = 0;
    atomic->interpolator.time = 1.0f;
    atomic->interpolator.recipTime = 1.0f;
    atomic->interpolator.position = 0.0f;
    atomic->interpolator.flags = rpINTERPOLATORDIRTYINSTANCE | rpINTERPOLATORDIRTYSPHERE;

    rwLLLinkInitialize(&atomic->inClumpLink);
    atomic->clump = (RpClump*)NULL;

    atomic->pipeline = (RxPipeline*)NULL;

    rwLinkListInitialize(&atomic->llWorldSectorsInAtomic);

    _rwPluginRegistryInitObject(&atomicTKList, atomic);

    RWRETURN(atomic);
}

RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic, RpGeometry* geometry, RwUInt32 flags)
{
    RWFUNCTION("RpAtomicSetGeometry");
    RWASSERT_L(2564, clumpModule.numInstances);
    RWASSERT_L(2565, atomic);
    RWASSERTISTYPE_L(2566, atomic, rpATOMIC);

    if (geometry != atomic->geometry)
    {
        RwFrame* frame;

        if (geometry)
        {
            RpGeometryAddRef(geometry);
        }

        if (atomic->geometry)
        {
            RpGeometryDestroy(atomic->geometry);
        }

        atomic->geometry = geometry;

        if (!(flags & rpATOMICSAMEBOUNDINGSPHERE))
        {
            if (geometry)
            {
                RwSphereAssign(&atomic->boundingSphere, &geometry->morphTarget[0].boundingSphere);
            }

            frame = RpAtomicGetFrameMacro(atomic);
            if (frame && RpAtomicGetWorld(atomic))
            {
                RwFrameUpdateObjects(frame);
            }
        }
    }

    RWRETURN(atomic);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RpGeometry* RpAtomicGetGeometry(const RpAtomic* atomic)
{
    RWFUNCTION("RpAtomicGetGeometry");
    RWASSERT_L(2652, clumpModule.numInstances);
    RWASSERT_L(2653, atomic);
    RWASSERTISTYPE_L(2654, atomic, rpATOMIC);

    RWRETURN(RpAtomicGetGeometryMacro(atomic));
}
#endif

RwBool RpAtomicDestroy(RpAtomic* atomic)
{
    RWFUNCTION("RpAtomicDestroy");
    RWASSERT_L(2693, clumpModule.numInstances);
    RWASSERT_L(2694, atomic);
    RWASSERTISTYPE_L(2695, atomic, rpATOMIC);

    _rwPluginRegistryDeInitObject(&atomicTKList, atomic);

    if (atomic->repEntry)
    {
        RwResourcesFreeResEntry(atomic->repEntry);
    }

    RpAtomicSetGeometry(atomic, (RpGeometry*)NULL, 0);

    rwObjectHasFrameReleaseFrame(atomic);

    RwFreeListFree(RWCLUMPGLOBAL(atomicFreeList), atomic);

    RWRETURN(TRUE);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
void RpAtomicSetRenderCallBack(RpAtomic* atomic, RpAtomicCallBackRender callback)
{
    RWFUNCTION("RpAtomicSetRenderCallBack");
    RWASSERT_L(2766, clumpModule.numInstances);
    RWASSERT_L(2767, atomic);
    RWASSERTISTYPE_L(2768, atomic, rpATOMIC);

    RpAtomicSetRenderCallBackMacro(atomic, callback);

    RWRETURNVOID();
}

RpAtomicCallBackRender RpAtomicGetRenderCallBack(const RpAtomic* atomic)
{
    RWFUNCTION("RpAtomicGetRenderCallBack");
    RWASSERT_L(2820, clumpModule.numInstances);
    RWASSERT_L(2821, atomic);
    RWASSERTISTYPE_L(2822, atomic, rpATOMIC);

    RWRETURN(RpAtomicGetRenderCallBackMacro(atomic));
}

RpClump* RpAtomicGetClump(const RpAtomic* atomic)
{
    RWFUNCTION("RpAtomicGetClump");
    RWASSERT_L(3376, clumpModule.numInstances);
    RWASSERT_L(3377, atomic);
    RWASSERTISTYPE_L(3378, atomic, rpATOMIC);

    RWRETURN(RpAtomicGetClumpMacro(atomic));
}

RwSphere* RpAtomicGetBoundingSphere(RpAtomic* atomic)
{
    RWFUNCTION("RpAtomicGetBoundingSphere");
    RWASSERT_L(3431, clumpModule.numInstances);
    RWASSERT_L(3432, atomic);
    RWASSERTISTYPE_L(3433, atomic, rpATOMIC);

    if (atomic->interpolator.flags & rpINTERPOLATORDIRTYSPHERE)
    {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }

    RWRETURN(&atomic->boundingSphere);
}
#endif

RpClump* RpClumpSetCallBack(RpClump* clump, RpClumpCallBack callback)
{
    RWFUNCTION("RpClumpSetCallBack");
    RWASSERT_L(3720, clumpModule.numInstances);
    RWASSERT_L(3721, clump);
    RWASSERTISTYPE_L(3722, clump, rpCLUMP);

    if (callback)
    {
        clump->callback = callback;
    }
    else
    {
        clump->callback = ClumpCallBack;
    }

    RWRETURN(clump);
}

RpClump* RpClumpCreate(void)
{
    RpClump* clump;

    RWFUNCTION("RpClumpCreate");
    RWASSERT_L(3804, clumpModule.numInstances);

    RWASSERT_L(3806, RWCLUMPGLOBAL(clumpFreeList));
    clump = (RpClump*)RwFreeListAlloc(RWCLUMPGLOBAL(clumpFreeList), rwMEMHINTDUR_EVENT | rwID_CLUMP);
    if (!clump)
    {
        RWRETURN(clump);
    }

    rwObjectInitialize(clump, rpCLUMP, 0);
    RpClumpSetFrame(clump, (RwFrame*)NULL);

    rwLinkListInitialize(&clump->atomicList);
    rwLinkListInitialize(&clump->lightList);
    rwLinkListInitialize(&clump->cameraList);

    rwLLLinkInitialize(&clump->inWorldLink);

    RpClumpSetCallBack(clump, (RpClumpCallBack)NULL);

    _rwPluginRegistryInitObject(&clumpTKList, clump);

    RWRETURN(clump);
}

RwBool RpClumpDestroy(RpClump* clump)
{
    RwFrame* frame;

    RWFUNCTION("RpClumpDestroy");
    RWASSERT_L(3871, clumpModule.numInstances);
    RWASSERT_L(3872, clump);
    RWASSERTISTYPE_L(3873, clump, rpCLUMP);

    _rwPluginRegistryDeInitObject(&clumpTKList, clump);

    RpClumpForAllAtomics(clump, DestroyClumpAtomic, NULL);
    RpClumpForAllLights(clump, DestroyClumpLight, NULL);
    RpClumpForAllCameras(clump, DestroyClumpCamera, NULL);

    frame = RpClumpGetFrame(clump);
    if (frame)
    {
        RwFrameDestroyHierarchy(frame);
    }

    RwFreeListFree(RWCLUMPGLOBAL(clumpFreeList), clump);

    RWRETURN(TRUE);
}

RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic)
{
    RWFUNCTION("RpClumpAddAtomic");
    RWASSERT_L(3923, clumpModule.numInstances);
    RWASSERT_L(3924, clump);
    RWASSERTISTYPE_L(3925, clump, rpCLUMP);
    RWASSERT_L(3926, atomic);
    RWASSERTISTYPE_L(3927, atomic, rpATOMIC);

    rwLinkListAddLLLink(&clump->atomicList, &atomic->inClumpLink);
    atomic->clump = clump;

    RWRETURN(clump);
}

RpClump* RpClumpRemoveAtomic(RpClump* clump, RpAtomic* atomic)
{
    RWFUNCTION("RpClumpRemoveAtomic");
    RWASSERT_L(3967, clumpModule.numInstances);
    RWASSERT_L(3968, clump);
    RWASSERTISTYPE_L(3969, clump, rpCLUMP);
    RWASSERT_L(3970, atomic);
    RWASSERTISTYPE_L(3971, atomic, rpATOMIC);

    rwLinkListRemoveLLLink(&atomic->inClumpLink);
    atomic->clump = (RpClump*)NULL;

    RWRETURN(clump);
}

RpClump* RpClumpAddLight(RpClump* clump, RpLight* light)
{
    RpClumpLightExt* lightExt = RPCLUMPLIGHTEXTFROMLIGHT(light);

    RWFUNCTION("RpClumpAddLight");
    RWASSERT_L(4009, clumpModule.numInstances);
    RWASSERT_L(4010, clump);
    RWASSERTISTYPE_L(4011, clump, rpCLUMP);
    RWASSERT_L(4012, light);
    RWASSERTISTYPE_L(4013, light, rpLIGHT);

    rwLinkListAddLLLink(&clump->lightList, &lightExt->inClumpLink);
    lightExt->clump = clump;

    RWRETURN(clump);
}

RpClump* RpClumpRemoveLight(RpClump* clump, RpLight* light)
{
    RpClumpLightExt* lightExt = RPCLUMPLIGHTEXTFROMLIGHT(light);

    RWFUNCTION("RpClumpRemoveLight");
    RWASSERT_L(4055, clumpModule.numInstances);
    RWASSERT_L(4056, clump);
    RWASSERTISTYPE_L(4057, clump, rpCLUMP);
    RWASSERT_L(4058, light);
    RWASSERTISTYPE_L(4059, light, rpLIGHT);

    rwLinkListRemoveLLLink(&lightExt->inClumpLink);
    rwLLLinkInitialize(&lightExt->inClumpLink);
    lightExt->clump = (RpClump*)NULL;

    RWRETURN(clump);
}

RpClump* RpClumpAddCamera(RpClump* clump, RwCamera* camera)
{
    RpClumpCameraExt* cameraExt = RPCLUMPCAMERAEXTFROMCAMERA(camera);

    RWFUNCTION("RpClumpAddCamera");
    RWASSERT_L(4102, clumpModule.numInstances);
    RWASSERT_L(4103, clump);
    RWASSERTISTYPE_L(4104, clump, rpCLUMP);
    RWASSERT_L(4105, camera);
    RWASSERTISTYPE_L(4106, camera, rwCAMERA);

    rwLinkListAddLLLink(&clump->cameraList, &cameraExt->inClumpLink);
    cameraExt->clump = clump;

    RWRETURN(clump);
}

RpClump* RpClumpRemoveCamera(RpClump* clump, RwCamera* camera)
{
    RpClumpCameraExt* cameraExt = RPCLUMPCAMERAEXTFROMCAMERA(camera);

    RWFUNCTION("RpClumpRemoveCamera");
    RWASSERT_L(4148, clumpModule.numInstances);
    RWASSERT_L(4149, clump);
    RWASSERTISTYPE_L(4150, clump, rpCLUMP);
    RWASSERT_L(4151, camera);
    RWASSERTISTYPE_L(4152, camera, rwCAMERA);

    rwLinkListRemoveLLLink(&cameraExt->inClumpLink);
    rwLLLinkInitialize(&cameraExt->inClumpLink);
    cameraExt->clump = (RpClump*)NULL;

    RWRETURN(clump);
}

RwUInt32 RpAtomicStreamGetSize(RpAtomic* atomic)
{
    RwUInt32 size;

    RWFUNCTION("RpAtomicStreamGetSize");
    RWASSERT_L(4187, clumpModule.numInstances);
    RWASSERT_L(4188, atomic);
    RWASSERTISTYPE_L(4189, atomic, rpATOMIC);

    size = AtomicStreamGetSizeActual(atomic) + rwCHUNKHEADERSIZE;

    size += RpGeometryStreamGetSize(atomic->geometry) + rwCHUNKHEADERSIZE;

    size += _rwPluginRegistryGetSize(&atomicTKList, atomic) + rwCHUNKHEADERSIZE;

    RWRETURN(size);
}

RwUInt32 RpClumpStreamGetSize(RpClump* clump)
{
    RwUInt32 size;
    rwFrameList fl;
    rpGeometryList gl;

    RWFUNCTION("RpClumpStreamGetSize");
    RWASSERT_L(4229, clumpModule.numInstances);
    RWASSERT_L(4230, clump);
    RWASSERTISTYPE_L(4231, clump, rpCLUMP);

    size = sizeof(RpClumpChunkInfo) + rwCHUNKHEADERSIZE;

    if (!_rwFrameListInitialize(&fl, RpClumpGetFrame(clump)))
    {
        RWRETURN(0);
    }
    size += _rwFrameListStreamGetSize(&fl) + rwCHUNKHEADERSIZE;
    _rwFrameListDeinitialize(&fl);

    gl.numGeoms = 0;

    if (!GeometryListInitialize(&gl, clump))
    {
        RWRETURN(0);
    }
    size += GeometryListStreamGetSize(&gl) + rwCHUNKHEADERSIZE;
    GeometryListDeinitialize(&gl);

    RpClumpForAllAtomics(clump, ClumpAtomicAddSize, (void*)&size);
    RpClumpForAllLights(clump, ClumpLightAddSize, (void*)&size);
    RpClumpForAllCameras(clump, ClumpCameraAddSize, (void*)&size);

    size += _rwPluginRegistryGetSize(&clumpTKList, clump) + rwCHUNKHEADERSIZE;

    RWRETURN(size);
}

RpAtomic* RpAtomicStreamWrite(RpAtomic* atomic, RwStream* stream)
{
    RpClumpStreamWriteStatus status;

    RWFUNCTION("RpAtomicStreamWrite");
    RWASSERT(clumpModule.numInstances);
    RWASSERT(atomic);
    RWASSERTISTYPE(atomic, rpATOMIC);
    RWASSERT(stream);

    status.success = TRUE;
    status.stream = stream;
    status.fl.numFrames = 0;
    status.gl.numGeoms = 0;

    RWRETURN(ClumpAtomicStreamWrite(atomic, &status));
}

RpClump* RpClumpStreamWrite(RpClump* clump, RwStream* stream)
{
    RpClumpChunkInfo cl;
    RpClumpStreamWriteStatus streamStatus;

    RWFUNCTION("RpClumpStreamWrite");
    RWASSERT_L(4331, clumpModule.numInstances);
    RWASSERT_L(4332, clump);
    RWASSERTISTYPE_L(4333, clump, rpCLUMP);
    RWASSERT_L(4334, stream);

    if (!RwStreamWriteChunkHeader(stream, rwID_CLUMP, RpClumpStreamGetSize(clump)))
    {
        RWRETURN(NULL);
    }

    if (!RwStreamWriteChunkHeader(stream, rwID_STRUCT, sizeof(cl)))
    {
        RWRETURN(NULL);
    }

    cl.numAtomics = RpClumpGetNumAtomics(clump);
    cl.numLights = RpClumpGetNumLights(clump);
    cl.numCameras = RpClumpGetNumCameras(clump);

    RwMemLittleEndian32(&cl, sizeof(cl));

    if (!RwStreamWrite(stream, &cl, sizeof(cl)))
    {
        RWRETURN(NULL);
    }

    if (!_rwFrameListInitialize(&streamStatus.fl, RpClumpGetFrame(clump)))
    {
        RWRETURN(NULL);
    }

    if (!_rwFrameListStreamWrite(&streamStatus.fl, stream))
    {
        _rwFrameListDeinitialize(&streamStatus.fl);
        RWRETURN(NULL);
    }

    streamStatus.gl.numGeoms = 0;

    if (!GeometryListInitialize(&streamStatus.gl, clump))
    {
        RWRETURN(NULL);
    }

    if (!GeometryListStreamWrite(&streamStatus.gl, stream))
    {
        GeometryListDeinitialize(&streamStatus.gl);
        RWRETURN(NULL);
    }

    streamStatus.success = TRUE;
    streamStatus.stream = stream;

    RpClumpForAllAtomics(clump, ClumpAtomicStreamWrite, (void*)&streamStatus);

    if ((cl.numLights > 0) && streamStatus.success)
    {
        RpClumpForAllLights(clump, ClumpLightStreamWrite, (void*)&streamStatus);
    }

    if ((cl.numCameras > 0) && streamStatus.success)
    {
        RpClumpForAllCameras(clump, ClumpCameraStreamWrite, (void*)&streamStatus);
    }

    GeometryListDeinitialize(&streamStatus.gl);

    _rwFrameListDeinitialize(&streamStatus.fl);

    if (!streamStatus.success)
    {
        RWRETURN(NULL);
    }

    if (!_rwPluginRegistryWriteDataChunks(&clumpTKList, stream, clump))
    {
        RWRETURN(NULL);
    }

    RWRETURN(clump);
}

RpAtomic* RpAtomicStreamRead(RwStream* stream)
{
    rwFrameList fl;
    rpGeometryList gl;

    RWFUNCTION("RpAtomicStreamRead");
    RWASSERT(clumpModule.numInstances);
    RWASSERT(stream);

    fl.numFrames = 0;
    gl.numGeoms = 0;

    RWRETURN(ClumpAtomicStreamRead(stream, &fl, &gl));
}

RpClump* RpClumpStreamRead(RwStream* stream)
{
    RwBool status;
    RwUInt32 size;
    RwUInt32 version;

    RWFUNCTION("RpClumpStreamRead");
    RWASSERT_L(4534, clumpModule.numInstances);
    RWASSERT_L(4535, stream);

    status = RwStreamFindChunk(stream, rwID_STRUCT, &size, &version);
    if (!status)
    {
        RWERROR_L(4541, (E_RW_READ));
        RWRETURN(NULL);
    }

    if ((version >= rwLIBRARYBASEVERSION) && (version <= rwLIBRARYCURRENTVERSION))
    {
        RpClump* clump;
        RpAtomic* atom;
        RpClumpChunkInfo cl;
        rwFrameList fl;
        rpGeometryList gl;
        RwInt32 i;
        RwUInt32 chunkversion;

        status = (sizeof(cl) == RwStreamRead(stream, &cl, sizeof(cl)));
        if (!status)
        {
            RWERROR_L(4559, (E_RW_READ));
            RWRETURN(NULL);
        }
        RwMemNative32(&cl, sizeof(cl));

        clump = RpClumpCreate();
        if (!clump)
        {
            RWRETURN(NULL);
        }

        status = RwStreamFindChunk(stream, rwID_FRAMELIST, (RwUInt32*)NULL, &chunkversion);
        if (!status)
        {
            RpClumpDestroy(clump);
            RWERROR_L(4577, (E_RW_READ));
            RWRETURN(NULL);
        }

        status = (NULL != _rwFrameListStreamRead(stream, &fl));
        if (!status)
        {
            RpClumpDestroy(clump);
            RWERROR_L(4585, (E_RW_READ));
            RWRETURN(NULL);
        }

        RpClumpSetFrame(clump, fl.frames[0]);

        status = RwStreamFindChunk(stream, rwID_GEOMETRYLIST, (RwUInt32*)NULL, &chunkversion);
        if (!status)
        {
            _rwFrameListDeinitialize(&fl);
            RpClumpDestroy(clump);
            RWERROR_L(4599, (E_RW_READ));
            RWRETURN(NULL);
        }

        status = (NULL != GeometryListStreamRead(stream, &gl));
        if (!status)
        {
            _rwFrameListDeinitialize(&fl);
            RpClumpDestroy(clump);
            RWERROR_L(4608, (E_RW_READ));
            RWRETURN(NULL);
        }

        for (i = 0; i < cl.numAtomics; i++)
        {
            status = RwStreamFindChunk(stream, rwID_ATOMIC, (RwUInt32*)NULL, &version);
            if (status)
            {
                atom = ClumpAtomicStreamRead(stream, &fl, &gl);
                status = (NULL != atom);
            }

            if (!status)
            {
                GeometryListDeinitialize(&gl);
                _rwFrameListDeinitialize(&fl);
                RpClumpDestroy(clump);
                RWERROR_L(4628, (E_RW_READ));
                RWRETURN(NULL);
            }

            RpClumpAddAtomic(clump, atom);
        }

        for (i = 0; i < cl.numLights; i++)
        {
            RpLight* light;
            RwInt32 frameIndex;

            status = RwStreamFindChunk(stream, rwID_STRUCT, (RwUInt32*)NULL, (RwUInt32*)NULL) &&
                RwStreamReadInt32(stream, &frameIndex, sizeof(frameIndex));

            if (status)
            {
                status = RwStreamFindChunk(stream, rwID_LIGHT, (RwUInt32*)NULL, (RwUInt32*)NULL);
            }

            if (status)
            {
                light = RpLightStreamRead(stream);
                status = (light != NULL);
            }

            if (!status)
            {
                GeometryListDeinitialize(&gl);
                _rwFrameListDeinitialize(&fl);
                RpClumpDestroy(clump);
                RWERROR_L(4666, (E_RW_READ));
                RWRETURN(NULL);
            }

            RpLightSetFrame(light, fl.frames[frameIndex]);
            RpClumpAddLight(clump, light);
        }

        for (i = 0; i < cl.numCameras; i++)
        {
            RwCamera* camera;
            RwInt32 frameIndex;

            status = RwStreamFindChunk(stream, rwID_STRUCT, (RwUInt32*)NULL, (RwUInt32*)NULL) &&
                RwStreamReadInt32(stream, &frameIndex, sizeof(frameIndex));

            if (status)
            {
                status = RwStreamFindChunk(stream, rwID_CAMERA, (RwUInt32*)NULL, (RwUInt32*)NULL);
            }

            if (status)
            {
                camera = RwCameraStreamRead(stream);
                status = (camera != NULL);
            }

            if (!status)
            {
                GeometryListDeinitialize(&gl);
                _rwFrameListDeinitialize(&fl);
                RpClumpDestroy(clump);
                RWERROR_L(4705, (E_RW_READ));
                RWRETURN(NULL);
            }

            RwCameraSetFrame(camera, fl.frames[frameIndex]);
            RpClumpAddCamera(clump, camera);
        }

        GeometryListDeinitialize(&gl);

        _rwFrameListDeinitialize(&fl);

        status = (NULL != _rwPluginRegistryReadDataChunks(&clumpTKList, stream, clump));
        if (!status)
        {
            RpClumpDestroy(clump);
            RWERROR_L(4727, (E_RW_READ));
            RWRETURN(NULL);
        }

        RWRETURN(clump);
    }
    else
    {
        RWERROR_L(4735, (E_RW_BADVERSION));
        RWRETURN(NULL);
    }
}

RwInt32 RpAtomicRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB, RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    RwInt32 plug;

    RWFUNCTION("RpAtomicRegisterPlugin");
    RWASSERT_L(4824, !clumpModule.numInstances);
    RWASSERT_L(4825, size >= 0);

    plug = _rwPluginRegistryAddPlugin(&atomicTKList, size, pluginID, constructCB, destructCB, copyCB);
    RWRETURN(plug);
}

RwInt32 RpClumpRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB, RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    RwInt32 plug;

    RWFUNCTION("RpClumpRegisterPlugin");
    RWASSERT_L(4867, !clumpModule.numInstances);
    RWASSERT_L(4868, size >= 0);

    plug = _rwPluginRegistryAddPlugin(&clumpTKList, size, pluginID, constructCB, destructCB, copyCB);
    RWRETURN(plug);
}

RwInt32 RpAtomicRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB, RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    RwInt32 plug;

    RWFUNCTION("RpAtomicRegisterPluginStream");
    RWASSERT_L(4913, readCB);
    RWASSERT_L(4914, writeCB);
    RWASSERT_L(4915, getSizeCB);

    plug = _rwPluginRegistryAddPluginStream(&atomicTKList, pluginID, readCB, writeCB, getSizeCB);
    RWRETURN(plug);
}

RwInt32 RpAtomicSetStreamAlwaysCallBack(RwUInt32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB)
{
    RwInt32 plug;

    RWFUNCTION("RpAtomicSetStreamAlwaysCallBack");
    RWASSERT_L(4954, alwaysCB);

    plug = _rwPluginRegistryAddPlgnStrmlwysCB(&atomicTKList, pluginID, alwaysCB);
    RWRETURN(plug);
}

RwInt32 RpAtomicSetStreamRightsCallBack(RwUInt32 pluginID, RwPluginDataChunkRightsCallBack rightsCB)
{
    RwInt32 plug;

    RWFUNCTION("RpAtomicSetStreamRightsCallBack");
    RWASSERT_L(4995, rightsCB);

    plug = _rwPluginRegistryAddPlgnStrmRightsCB(&atomicTKList, pluginID, rightsCB);
    RWRETURN(plug);
}

RwInt32 RpAtomicGetPluginOffset(RwUInt32 pluginID)
{
    RwInt32 offset;

    RWFUNCTION("RpAtomicGetPluginOffset");

    offset = _rwPluginRegistryGetPluginOffset(&atomicTKList, pluginID);
    RWRETURN(offset);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RwFrame* RpAtomicGetFrame(const RpAtomic* atomic)
{
    RwFrame* frameRet;

    RWFUNCTION("RpAtomicGetFrame");
    RWASSERT_L(5275, clumpModule.numInstances);
    RWASSERT_L(5276, atomic);
    RWASSERTISTYPE_L(5277, atomic, rpATOMIC);

    frameRet = RpAtomicGetFrameMacro(atomic);
    RWRETURN(frameRet);
}
#endif

RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame)
{
    RWFUNCTION("RpAtomicSetFrame");
    RWASSERT_L(5321, clumpModule.numInstances);
    RWASSERT_L(5322, atomic);
    RWASSERTISTYPE_L(5323, atomic, rpATOMIC);

    rwObjectHasFrameSetFrame(atomic, frame);

    rwObjectSetPrivateFlags(atomic, rwObjectGetPrivateFlags(atomic) | rpATOMICPRIVATEWORLDBOUNDDIRTY);

    RWRETURN(atomic);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RpClump* RpClumpSetFrame(RpClump* clump, RwFrame* frame)
{
    RWFUNCTION("RpClumpSetFrame");
    RWASSERT_L(5365, clumpModule.numInstances);
    RWASSERT_L(5366, clump);
    RWASSERTISTYPE_L(5367, clump, rpCLUMP);

    if (frame)
    {
        RWASSERTISTYPE_L(5371, frame, rwFRAME);
    }

    RWRETURN(RpClumpSetFrameMacro(clump, frame));
}

RwFrame* RpClumpGetFrame(const RpClump* clump)
{
    RWFUNCTION("RpClumpGetFrame");
    RWASSERT_L(5404, clumpModule.numInstances);
    RWASSERT_L(5405, clump);
    RWASSERTISTYPE_L(5406, clump, rpCLUMP);

    RWRETURN(RpClumpGetFrameMacro(clump));
}

RpAtomic* RpAtomicSetFlags(RpAtomic* atomic, RwUInt32 flags)
{
    RWFUNCTION("RpAtomicSetFlags");
    RWASSERT_L(5455, clumpModule.numInstances);
    RWASSERT_L(5456, atomic);
    RWASSERTISTYPE_L(5457, atomic, rpATOMIC);

    rwObjectSetFlags(atomic, flags);

    RWRETURN(atomic);
}

RwUInt32 RpAtomicGetFlags(const RpAtomic* atomic)
{
    RWFUNCTION("RpAtomicGetFlags");
    RWASSERT_L(5498, clumpModule.numInstances);
    RWASSERT_L(5499, atomic);
    RWASSERTISTYPE_L(5500, atomic, rpATOMIC);

    RWRETURN(RpAtomicGetFlagsMacro(atomic));
}
#endif
