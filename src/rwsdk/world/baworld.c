#include "babinwor.h"
#include "baclump.h"
#include "bageomet.h"
#include "balight.h"
#include "bamateri.h"
#include "bapipew.h"
#include "basector.h"
#include "baworobj.h"
#include "rpdbgerr.h"

#define RWWORLDGLOBAL(_var) (RWPLUGINOFFSET(rpWorldGlobals, RwEngineInstance, worldModule.globalsOffset)->_var) // GUESSED NAME

typedef struct rpWorldGlobals rpWorldGlobals;
typedef struct RpListedWorld RpListedWorld;
typedef struct rpWorldFindSectorData rpWorldFindSectorData;

// GUESSED NAMES
struct rpWorldGlobals
{
    RwFreeList* worldListFreeList;
    RwLinkList worldList;
};

struct RpListedWorld
{
    RpWorld* world;
    RwUInt32 memorySize;
    RwLLLink nextEl;
};

struct rpWorldFindSectorData
{
    const RpWorldSector* sector;
    RwBool foundSector;
};

RwPluginRegistry worldTKList = { sizeof(RpWorld), sizeof(RpWorld), 0, 0, (RwPluginRegEntry*)NULL, (RwPluginRegEntry*)NULL };

static RwModuleInfo worldModule;

static RpWorldSector* WorldFindSector(RpWorldSector* sector, void* data)
{
    rpWorldFindSectorData* findSectorData = (rpWorldFindSectorData*)data;

    RWFUNCTION("WorldFindSector");
    RWASSERT_L(169, data);

    if (findSectorData->sector == sector)
    {
        findSectorData->foundSector = TRUE;
        RWRETURN(NULL);
    }

    RWRETURN(sector);
}

static void WorldSectorRenderAtomics(RpWorldSector* worldSector)
{
    RwLLLink* cur;
    RwLLLink* end;

    RWFUNCTION("WorldSectorRenderAtomics");
    RWASSERT_L(201, worldSector);

    cur = rwLinkListGetFirstLLLink(&worldSector->collAtomicsInWorldSector);
    end = rwLinkListGetTerminator(&worldSector->collAtomicsInWorldSector);
    while (cur != end)
    {
        RpTie* tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);
        RpAtomic* atomic = tie->apAtom;

        RWASSERTISTYPE_L(213, atomic, rpATOMIC);

        if (rwObjectTestFlags(atomic, rpATOMICRENDER))
        {
            if (atomic->renderFrame != RWSRCGLOBAL(renderFrame))
            {
                const RwSphere* atomicBoundingSphere;

                atomicBoundingSphere = RpAtomicGetWorldBoundingSphere(atomic);
                RWASSERT_L(224, atomicBoundingSphere);

                if (RwCameraFrustumTestSphere(RWSRCGLOBAL(curCamera), atomicBoundingSphere) != rwSPHEREOUTSIDE)
                {
                    RpAtomicRender(atomic);
                }

                atomic->renderFrame = RWSRCGLOBAL(renderFrame);
            }
        }

        cur = rwLLLinkGetNext(cur);
    }

    RWRETURNVOID();
}

static RpWorldSector* WorldSectorRender(RpWorldSector* sector, void* data)
{
    RWFUNCTION("WorldSectorRender");
    RWASSERT_L(262, sector);

    if (RpWorldSectorRender(sector))
    {
        WorldSectorRenderAtomics(sector);
    }

    RWRETURN(sector);
}

static RpWorld* WorldBuildMeshAtomicSector(RpWorld* world, RpBuildMesh* buildMesh, RpWorldSector* worldSector, RpMaterial** matBase)
{
    RpMeshHeader* mesh;
    RwInt32 i;
    RwTexture** textureArray;
    RwRaster** rasterArray;
    RxPipeline** pipelineArray;
    RwUInt16 numTex = 0;
    RwUInt16 numRas = 0;
    RwUInt16 numPip = 0;
    RwUInt32 numMaterials;

    RWFUNCTION("WorldBuildMeshAtomicSector");
    RWASSERT_L(289, world);
    RWASSERTISTYPE_L(290, world, rpWORLD);
    RWASSERT_L(291, worldSector);

    numMaterials = RpWorldGetNumMaterials(world);

    RWASSERTM_L(297, ( !((worldSector->numTriangles>0) && (0==numMaterials)) ), ("Must have materials assigned to triangles to unlock the world"));
    if (numMaterials)
    {
        textureArray = (RwTexture**)RwMalloc_L(sizeof(RwTexture*) * numMaterials, rwMEMHINTDUR_FUNCTION | rwID_TEXTURE, 301);
        rasterArray = (RwRaster**)RwMalloc_L(sizeof(RwRaster*) * numMaterials, rwMEMHINTDUR_FUNCTION | rwID_WORLDMODULE, 303);
        pipelineArray = (RxPipeline**)RwMalloc_L(sizeof(RxPipeline*) * numMaterials, rwMEMHINTDUR_FUNCTION | rwID_WORLDMODULE, 305);

        for (i = 0; i < worldSector->numTriangles; i++)
        {
            RpTriangle* tri;
            RpMaterial* material;
            RwUInt16 texIndex, rasIndex, pipIndex;
            RxPipeline* pipeline = NULL;
            RwTexture* texture = NULL;
            RwRaster* raster = NULL;

            RWASSERT_L(316, matBase);

            tri = &worldSector->triangles[i];
            material = matBase[tri->matIndex];

            RWASSERTM_L(322, NULL != material, ("All triangles in a world must have materials assigned to unlock the world"));

            texture = RpMaterialGetTexture(material);
            for (texIndex = 0; texIndex < numTex; texIndex++)
            {
                if (textureArray[texIndex] == texture)
                {
                    break;
                }
            }
            if (texIndex == numTex)
            {
                textureArray[texIndex] = texture;
                numTex++;
            }
            if (texture)
            {
                raster = RwTextureGetRaster(texture);
            }
            for (rasIndex = 0; rasIndex < numRas; rasIndex++)
            {
                if (rasterArray[rasIndex] == raster)
                {
                    break;
                }
            }
            if (rasIndex == numRas)
            {
                rasterArray[rasIndex] = raster;
                numRas++;
            }

            RpMaterialGetPipeline(material, &pipeline);
            for (pipIndex = 0; pipIndex < numPip; pipIndex++)
            {
                if (pipelineArray[pipIndex] == pipeline)
                {
                    break;
                }
            }
            if (pipIndex == numPip)
            {
                pipelineArray[pipIndex] = pipeline;
                numPip++;
            }

            _rpBuildMeshAddTriangle(buildMesh, material, tri->vertIndex[0], tri->vertIndex[1], tri->vertIndex[2], tri->matIndex, texIndex,
                                    rasIndex, pipIndex);
        }

        RwFree(textureArray);
        RwFree(rasterArray);
        RwFree(pipelineArray);
    }

    if (RpWorldGetFlags(world) & rpWORLDTRISTRIP)
    {
        mesh = _rpMeshOptimise(buildMesh, rpMESHHEADERTRISTRIP);
    }
    else
    {
        mesh = _rpMeshOptimise(buildMesh, 0);
    }

    if (mesh)
    {
        worldSector->mesh = mesh;
    }
    else
    {
        _rpBuildMeshDestroy(buildMesh);
        RWRETURN(NULL);
    }

    RWRETURN(world);
}

void _rpWorldSectorDeinstanceAll(RpSector* sector)
{
    RWFUNCTION("_rpWorldSectorDeinstanceAll");
    RWASSERT_L(420, sector);

    switch (sector->type)
    {
        case rwSECTORATOMIC:
        {
            RpWorldSector* worldSector = (RpWorldSector*)sector;
            RwLLLink* cur;
            RwLLLink* end;
            RpTie* tie;
            RpLightTie* lightTie;

            if (worldSector->repEntry)
            {
                RwResourcesFreeResEntry(worldSector->repEntry);
            }

            cur = rwLinkListGetFirstLLLink(&worldSector->collAtomicsInWorldSector);
            end = rwLinkListGetTerminator(&worldSector->collAtomicsInWorldSector);
            while (cur != end)
            {
                tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);
                cur = rwLLLinkGetNext(cur);
                _rpTieDestroy(tie);
            }

            cur = rwLinkListGetFirstLLLink(&worldSector->lightsInWorldSector);
            end = rwLinkListGetTerminator(&worldSector->lightsInWorldSector);
            while (cur != end)
            {
                lightTie = rwLLLinkGetData(cur, RpLightTie, lightInWorldSector);
                cur = rwLLLinkGetNext(cur);
                _rpLightTieDestroy(lightTie);
            }

            _rwPluginRegistryDeInitObject(&sectorTKList, worldSector);

            if (worldSector->mesh)
            {
                _rpMeshDestroy(worldSector->mesh);
                worldSector->mesh = (RpMeshHeader*)NULL;
            }
            break;
        }

        case rwSECTORBUILD:
        {
            break;
        }

        default:
        {
            RpPlaneSector* planeSector = (RpPlaneSector*)sector;

            if (planeSector->leftSubTree)
                _rpWorldSectorDeinstanceAll(planeSector->leftSubTree);
            if (planeSector->rightSubTree)
                _rpWorldSectorDeinstanceAll(planeSector->rightSubTree);
            break;
        }
    }

    RWRETURNVOID();
}

void _rpWorldSectorDestroyRecurse(RpSector* sector)
{
    RWFUNCTION("_rpWorldSectorDestroyRecurse");
    RWASSERT_L(505, sector);

    switch (sector->type)
    {
        case rwSECTORATOMIC:
        {
            RpWorldSector* worldSector = (RpWorldSector*)sector;
            RwLLLink* cur;
            RwLLLink* end;
            RpTie* tie;
            RpLightTie* lightTie;
            RwInt32 i;

            if (worldSector->repEntry)
            {
                RwResourcesFreeResEntry(worldSector->repEntry);
            }

            cur = rwLinkListGetFirstLLLink(&worldSector->collAtomicsInWorldSector);
            end = rwLinkListGetTerminator(&worldSector->collAtomicsInWorldSector);
            while (cur != end)
            {
                tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);
                cur = rwLLLinkGetNext(cur);
                _rpTieDestroy(tie);
            }

            cur = rwLinkListGetFirstLLLink(&worldSector->lightsInWorldSector);
            end = rwLinkListGetTerminator(&worldSector->lightsInWorldSector);
            while (cur != end)
            {
                lightTie = rwLLLinkGetData(cur, RpLightTie, lightInWorldSector);
                cur = rwLLLinkGetNext(cur);
                _rpLightTieDestroy(lightTie);
            }

            _rwPluginRegistryDeInitObject(&sectorTKList, worldSector);

            if (worldSector->vertices)
            {
                RwFree(worldSector->vertices);
                worldSector->vertices = (RwV3d*)NULL;
            }
            if (worldSector->normals)
            {
                RwFree(worldSector->normals);
                worldSector->normals = (RpVertexNormal*)NULL;
            }
            if (worldSector->preLitLum)
            {
                RwFree(worldSector->preLitLum);
                worldSector->preLitLum = (RwRGBA*)NULL;
            }
            if (worldSector->triangles)
            {
                RwFree(worldSector->triangles);
                worldSector->triangles = (RpTriangle*)NULL;
            }

            for (i = 0; i < rwMAXTEXTURECOORDS; i++)
            {
                if (worldSector->texCoords[i])
                {
                    RwFree(worldSector->texCoords[i]);
                    worldSector->texCoords[i] = (RwTexCoords*)NULL;
                }
            }

            if (worldSector->mesh)
            {
                _rpMeshDestroy(worldSector->mesh);
                worldSector->mesh = (RpMeshHeader*)NULL;
            }

            RwFree(worldSector);
            break;
        }

        case rwSECTORBUILD:
        {
            RwFree(sector);
            break;
        }
        default:
        {
            RpPlaneSector* planeSector = (RpPlaneSector*)sector;

            if (planeSector->leftSubTree)
                _rpWorldSectorDestroyRecurse(planeSector->leftSubTree);
            planeSector->leftSubTree = (RpSector*)NULL;

            if (planeSector->rightSubTree)
                _rpWorldSectorDestroyRecurse(planeSector->rightSubTree);
            planeSector->rightSubTree = (RpSector*)NULL;

            RwFree(planeSector);
            break;
        }
    }

    RWRETURNVOID();
}

#ifdef RWDEBUG
static RpLight* WorldRemoveLight(RpLight* light, void* data)
{
    RWFUNCTION("WorldRemoveLight");
    RWASSERT_L(634, light);
    RWASSERTISTYPE_L(635, light, rpLIGHT);

    RpWorldRemoveLight((RpWorld*)data, light);

    RWRETURN(light);
}

static RpClump* WorldRemoveClump(RpClump* clump, void* data)
{
    RWFUNCTION("WorldRemoveClump");
    RWASSERT_L(656, clump);
    RWASSERTISTYPE_L(657, clump, rpCLUMP);

    RpWorldRemoveClump((RpWorld*)data, clump);

    RWRETURN(clump);
}
#endif

static void* WorldClose(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("WorldClose");

    if (RWWORLDGLOBAL(worldListFreeList))
    {
        RwFreeListDestroy(RWWORLDGLOBAL(worldListFreeList));
        RWWORLDGLOBAL(worldListFreeList) = (RwFreeList*)NULL;
    }

    _rpWorldPipelineClose();

    worldModule.numInstances--;

    RWRETURN(instance);
}

static RwFreeList _rpWorldListFreeList;

static void* WorldOpen(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("WorldOpen");

    worldModule.globalsOffset = offset;

    if (!_rpWorldPipelineOpen())
    {
        RWRETURN(NULL);
    }

    RWWORLDGLOBAL(worldListFreeList) =
        RwFreeListCreateAndPreallocateSpace(sizeof(RpListedWorld), 8, sizeof(RwUInt32), 1, &_rpWorldListFreeList, rwMEMHINTDUR_GLOBAL | rwID_WORLD);
    if (!RWWORLDGLOBAL(worldListFreeList))
    {
        RWRETURN(NULL);
    }

    rwLinkListInitialize(&RWWORLDGLOBAL(worldList));

    worldModule.numInstances++;

    RWRETURN(instance);
}

RpWorldSector* _rpSectorDefaultRenderCallBack(RpWorldSector* sector)
{
    RxPipeline* pipeline = NULL;

    RWFUNCTION("_rpSectorDefaultRenderCallBack");
    RWASSERT_L(763, sector);

    if (!(sector->numTriangles > 0)) RWRETURN(sector);

    if (sector->pipeline != NULL)
    {
        pipeline = sector->pipeline;
    }
    else if (((RpWorld*)RWSRCGLOBAL(curWorld))->pipeline != NULL)
    {
        pipeline = ((RpWorld*)RWSRCGLOBAL(curWorld))->pipeline;
    }
    else
    {
        pipeline = RXPIPELINEGLOBAL(currentWorldSectorPipeline);
    }

    if (RxPipelineExecute(pipeline, (void*)sector, TRUE))
    {
        RWRETURN(sector);
    }

    RWRETURN(NULL);
}

RpWorld* _rpWorldSetupSectorBoundingBoxes(RpWorld* world)
{
    RwInt32 nStack;
    RpSector *sector, *sectorStack[rpWORLDMAXBSPDEPTH];
    RwBBox bbox, bboxStack[rpWORLDMAXBSPDEPTH];

    RWFUNCTION("_rpWorldSetupSectorBoundingBoxes");
    RWASSERT_L(979, world);

    nStack = 0;
    sector = world->rootSector;
    bbox = world->boundingBox;

    while (nStack >= 0)
    {
        if (sector->type < 0)
        {
            RpWorldSector* worldSector = (RpWorldSector*)sector;

            worldSector->boundingBox = bbox;

            sector = sectorStack[nStack];
            bbox = bboxStack[nStack];
            nStack--;
        }
        else
        {
            RpPlaneSector* plane = (RpPlaneSector*)sector;

            nStack++;
            sectorStack[nStack] = plane->rightSubTree;
            bboxStack[nStack] = bbox;
            SETCOORD(bboxStack[nStack].inf, plane->type, plane->rightValue);

            SETCOORD(bbox.sup, plane->type, plane->leftValue);
            sector = plane->leftSubTree;
        }
    }

    RWRETURN(world);
}

void _rpWorldRegisterWorld(RpWorld* world, RwUInt32 memorySize)
{
    RpListedWorld* listedWorld;

    RWFUNCTION("_rpWorldRegisterWorld");
    RWASSERT_L(1037, world);
    RWASSERTISTYPE_L(1038, world, rpWORLD);

    listedWorld = (RpListedWorld*)RwFreeListAlloc(RWWORLDGLOBAL(worldListFreeList), rwMEMHINTDUR_GLOBAL | rwID_WORLDMODULE);
    if (listedWorld)
    {
        listedWorld->world = world;
        listedWorld->memorySize = memorySize;

        rwLinkListAddLLLink(&RWWORLDGLOBAL(worldList), &listedWorld->nextEl);
    }

    RWRETURNVOID();
}

void _rpWorldUnregisterWorld(RpWorld* world)
{
    RwLLLink *cur, *end;

    RWFUNCTION("_rpWorldUnregisterWorld");
    RWASSERT_L(1068, world);
    RWASSERTISTYPE_L(1069, world, rpWORLD);

    cur = rwLinkListGetFirstLLLink(&RWWORLDGLOBAL(worldList));
    end = rwLinkListGetTerminator(&RWWORLDGLOBAL(worldList));
    while (cur != end)
    {
        RpListedWorld* listedWorld = rwLLLinkGetData(cur, RpListedWorld, nextEl);

        if (listedWorld->world == world)
        {
            rwLinkListRemoveLLLink(&listedWorld->nextEl);

            RwFreeListFree(RWWORLDGLOBAL(worldListFreeList), listedWorld);

            RWRETURNVOID();
        }

        cur = rwLLLinkGetNext(cur);
    }

    RWRETURNVOID();
}

RpWorld* RpWorldLock(RpWorld* world)
{
    RpSector* sector;
    RpSector* sectorStack[rpWORLDMAXBSPDEPTH];
    RwInt32 stack = 0;

    RWFUNCTION("RpWorldLock");
    RWASSERT_L(1140, world);
    RWASSERTISTYPE_L(1141, world, rpWORLD);

    sector = world->rootSector;
    if (!sector)
        RWRETURN(NULL);

    do
    {
        RWASSERT_L(1151, sector);

        if (sector->type < 0)
        {
            RpWorldSector* worldSector = (RpWorldSector*)sector;

            if (worldSector->mesh)
            {
                _rpMeshDestroy(worldSector->mesh);
                worldSector->mesh = (RpMeshHeader*)NULL;
            }

            sector = sectorStack[stack--];
        }
        else
        {
            RpPlaneSector* planeSector = (RpPlaneSector*)sector;

            sector = planeSector->leftSubTree;
            sectorStack[++stack] = planeSector->rightSubTree;
        }
    }
    while (stack >= 0);

    RWRETURN(world);
}

RpWorld* RpWorldUnlock(RpWorld* world)
{
    RpSector* sector;
    RpSector* sectorStack[rpWORLDMAXBSPDEPTH];
    RwInt32 stack = 0;

    RWFUNCTION("RpWorldUnlock");
    RWASSERT_L(1216, world);
    RWASSERTISTYPE_L(1217, world, rpWORLD);

    sector = world->rootSector;
    if (!sector)
        RWRETURN(NULL);

    do
    {
        if (sector->type < 0)
        {
            RpWorldSector* worldSector = (RpWorldSector*)sector;
            RpMaterial** matBase = world->matList.materials + worldSector->matListWindowBase;

            if (!worldSector->mesh)
            {
                RpBuildMesh* buildMesh;

                buildMesh = _rpBuildMeshCreate(worldSector->numTriangles);
                if (buildMesh)
                {
                    world = WorldBuildMeshAtomicSector(world, buildMesh, worldSector, matBase);
                    if (!world)
                        RWRETURN(NULL);
                }
                else
                {
                    RWRETURN(NULL);
                }
            }

            sector = sectorStack[stack--];
        }
        else
        {
            RpPlaneSector* planeSector = (RpPlaneSector*)sector;

            sector = planeSector->leftSubTree;
            sectorStack[++stack] = planeSector->rightSubTree;
        }
    }
    while (stack >= 0);

    RWRETURN(world);
}

RpWorld* RpWorldSectorGetWorld(const RpWorldSector* sector)
{
    RwLLLink *cur, *end;

    RWFUNCTION("RpWorldSectorGetWorld");
    RWASSERT_L(1310, worldModule.numInstances);
    RWASSERT_L(1311, sector);

    cur = rwLinkListGetFirstLLLink(&RWWORLDGLOBAL(worldList));
    end = rwLinkListGetTerminator(&RWWORLDGLOBAL(worldList));
    while (cur != end)
    {
        const RpListedWorld* listedWorld = rwLLLinkGetData(cur, RpListedWorld, nextEl);

        if (rwObjectTestPrivateFlags(listedWorld->world, rpWORLDSINGLEMALLOC))
        {
            if ((const void*)sector >= (const void*)listedWorld->world)
            {
                void* endOfWorld = (RwUInt8*)listedWorld->world + listedWorld->memorySize;

                if ((const void*)sector < endOfWorld)
                {
                    RWRETURN(listedWorld->world);
                }
            }
        }
        else
        {
            rpWorldFindSectorData findSectorData;

            findSectorData.sector = sector;
            findSectorData.foundSector = FALSE;
            RpWorldForAllWorldSectors(listedWorld->world, WorldFindSector, (void*)&findSectorData);

            if (findSectorData.foundSector)
            {
                RWRETURN(listedWorld->world);
            }
        }

        cur = rwLLLinkGetNext(cur);
    }

    RWRETURN(NULL);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
const RwBBox* RpWorldGetBBox(const RpWorld* world)
{
    RWFUNCTION("RpWorldGetBBox");
    RWASSERT(worldModule.numInstances);
    RWASSERT(world);
    RWASSERTISTYPE(world, rpWORLD);

    RWRETURN(RpWorldGetBBoxMacro(world));
}

RwInt32 RpWorldGetNumMaterials(const RpWorld* world)
{
    RWFUNCTION("RpWorldGetNumMaterials");
    RWASSERT_L(1457, worldModule.numInstances);
    RWASSERT_L(1458, world);
    RWASSERTISTYPE_L(1459, world, rpWORLD);

    RWASSERT_L(1461, 0 <= RpWorldGetNumMaterialsMacro(world));

    RWRETURN(RpWorldGetNumMaterialsMacro(world));
}

RpMaterial* RpWorldGetMaterial(const RpWorld* world, RwInt32 matNum)
{
    RWFUNCTION("RpWorldGetMaterial");
    RWASSERT_L(1496, worldModule.numInstances);
    RWASSERT_L(1497, world);
    RWASSERTISTYPE_L(1498, world, rpWORLD);

    RWASSERT_L(1500, world->matList.materials);
    RWASSERT_L(1501, (matNum >= 0) && (matNum < world->matList.numMaterials));

    RWRETURN(RpWorldGetMaterialMacro(world, matNum));
}

RpWorld* RpWorldSetRenderOrder(RpWorld* world, RpWorldRenderOrder renderOrder)
{
    RWFUNCTION("RpWorldSetRenderOrder");
    RWASSERT_L(1580, worldModule.numInstances);
    RWASSERT_L(1581, world);
    RWASSERTISTYPE_L(1582, world, rpWORLD);

    RWRETURN(RpWorldSetRenderOrderMacro(world, renderOrder));
}
#endif

RpWorld* RpWorldRender(RpWorld* world)
{
    RwCamera* camera;

    RWFUNCTION("RpWorldRender");
    RWASSERT_L(1671, worldModule.numInstances);
    RWASSERT_L(1672, world);
    RWASSERTISTYPE_L(1673, world, rpWORLD);

    camera = (RwCamera*)RWSRCGLOBAL(curCamera);
    _rwCameraAssertWorld(camera, world);

    RwCameraForAllSectorsInFrustum(camera, WorldSectorRender, world);

    RWRETURN(world);
}

RwBool RpWorldDestroy(RpWorld* world)
{
    RWFUNCTION("RpWorldDestroy");
    RWASSERT_L(1714, worldModule.numInstances);
    RWASSERT_L(1715, world);
    RWASSERTISTYPE_L(1716, world, rpWORLD);

#ifdef RWDEBUG
    if (!rwLinkListEmpty(&world->directionalLightList) || !rwLinkListEmpty(&world->lightList))
    {
        RWMESSAGE_L(1724, ("Lights still exist in the world when world was destroyed"));
        RpWorldForAllLights(world, WorldRemoveLight, world);
    }
    if (!rwLinkListEmpty(&world->clumpList))
    {
        RWMESSAGE_L(1729, ("Clumps still exist in the world when world was destroyed"));
        RpWorldForAllClumps(world, WorldRemoveClump, world);
    }
#endif

    _rpWorldUnregisterWorld(world);

    RpWorldLock(world);

    _rpMaterialListDeinitialize(&world->matList);

    if (rwObjectTestPrivateFlags(world, rpWORLDSINGLEMALLOC))
    {
        if (world->rootSector)
            _rpWorldSectorDeinstanceAll(world->rootSector);

        _rwPluginRegistryDeInitObject(&worldTKList, world);
        RwFree(world);
    }
    else
    {
        if (world->rootSector)
            _rpWorldSectorDestroyRecurse(world->rootSector);

        _rwPluginRegistryDeInitObject(&worldTKList, world);
        RwFree(world);
    }

    RWRETURN(TRUE);
}

RpWorld* RpWorldSetSectorRenderCallBack(RpWorld* world, RpWorldSectorCallBackRender fpCallBack)
{
    RWFUNCTION("RpWorldSetSectorRenderCallBack");
    RWASSERT_L(1804, worldModule.numInstances);
    RWASSERT_L(1805, world);
    RWASSERTISTYPE_L(1806, world, rpWORLD);

    if (!fpCallBack)
    {
        fpCallBack = _rpSectorDefaultRenderCallBack;
    }

    world->renderCallBack = fpCallBack;

    RWRETURN(world);
}

RpWorld* RpWorldCreate(RwBBox* boundingBox)
{
    RpWorld* world;
    RpWorldSector* worldSector;

    RWFUNCTION("RpWorldCreate");
    RWASSERT_L(1888, worldModule.numInstances);
    RWASSERT_L(1889, boundingBox);
    RWASSERT_L(1890, boundingBox->sup.x >= boundingBox->inf.x);
    RWASSERT_L(1891, boundingBox->sup.y >= boundingBox->inf.y);
    RWASSERT_L(1892, boundingBox->sup.z >= boundingBox->inf.z);

    world = (RpWorld*)RwMalloc_L(worldTKList.sizeOfStruct, rwMEMHINTDUR_EVENT | rwID_WORLD, 1895);
    if (!world)
    {
        RWERROR_L(1898, (E_RW_NOMEM, worldTKList.sizeOfStruct));
        RWRETURN(NULL);
    }

    rwObjectInitialize(world, rpWORLD, 0);
    _rpMaterialListInitialize(&world->matList);

    RpWorldSetRenderOrder(world, rpWORLDRENDERBACK2FRONT);

    RpWorldSetFlags(world, 0);

    worldSector = (RpWorldSector*)RwMalloc_L(sectorTKList.sizeOfStruct, rwMEMHINTDUR_EVENT | rwID_WORLD, 1916);
    if (!worldSector)
    {
        // BUG: reports the pointer's size
        RWERROR_L(1920, (E_RW_NOMEM, sizeof(worldSector)));
        RwFree(world);
        RWRETURN(NULL);
    }

    worldSector->type = rwSECTORATOMIC;

    worldSector->repEntry = (RwResEntry*)NULL;
    worldSector->mesh = (RpMeshHeader*)NULL;

    rwLinkListInitialize(&worldSector->collAtomicsInWorldSector);
    rwLinkListInitialize(&worldSector->lightsInWorldSector);

    worldSector->numVertices = 0;
    worldSector->numTriangles = 0;
    worldSector->vertices = (RwV3d*)NULL;
    worldSector->triangles = (RpTriangle*)NULL;
    worldSector->normals = (RpVertexNormal*)NULL;

    memset(worldSector->texCoords, 0, sizeof(worldSector->texCoords));
    worldSector->preLitLum = (RwRGBA*)NULL;
    worldSector->boundingBox.inf = boundingBox->inf;
    worldSector->boundingBox.sup = boundingBox->sup;
    worldSector->tightBoundingBox.inf = boundingBox->inf;
    worldSector->tightBoundingBox.sup = boundingBox->sup;

    worldSector->pipeline = (RxPipeline*)NULL;

    world->rootSector = (RpSector*)worldSector;

    world->numTexCoordSets = 0;

    world->worldOrigin.x = world->worldOrigin.y = world->worldOrigin.z = 0.0f;

    world->boundingBox.inf = boundingBox->inf;
    world->boundingBox.sup = boundingBox->sup;

    rwLinkListInitialize(&world->clumpList);
    world->numClumpsInWorld = 0;
    world->currentClumpLink = rwLinkListGetTerminator(&world->clumpList);

    rwLinkListInitialize(&world->lightList);

    rwLinkListInitialize(&world->directionalLightList);

    RpWorldSetSectorRenderCallBack(world, (RpWorldSectorCallBackRender)NULL);

    world->pipeline = (RxPipeline*)NULL;

    _rpWorldRegisterWorld(world, worldTKList.sizeOfStruct);

    _rwPluginRegistryInitObject(&worldTKList, world);
    _rwPluginRegistryInitObject(&sectorTKList, worldSector);

    if (!RpWorldUnlock(world))
    {
        RpWorldDestroy(world);
        RWRETURN(NULL);
    }

    RWRETURN(world);
}

RpWorld* RpWorldForAllClumps(RpWorld* world, RpClumpCallBack fpCallBack, void* pData)
{
    RWFUNCTION("RpWorldForAllClumps");
    RWASSERT_L(2178, worldModule.numInstances);
    RWASSERT_L(2179, world);
    RWASSERTISTYPE_L(2180, world, rpWORLD);

    if (!rwLinkListEmpty(&world->clumpList))
    {
        RwLLLink *cur, *term;

        cur = rwLinkListGetFirstLLLink(&world->clumpList);
        term = rwLinkListGetTerminator(&world->clumpList);
        while (term != cur)
        {
            RwLLLink* next;
            RpClump* clump = rwLLLinkGetData(cur, RpClump, inWorldLink);

            next = rwLLLinkGetNext(cur);
            if (!fpCallBack(clump, pData))
            {
                RWRETURN(world);
            }

            cur = next;
        }
    }

    RWRETURN(world);
}

RpWorld* RpWorldForAllLights(RpWorld* world, RpLightCallBack fpCallBack, void* pData)
{
    RwLLLink *cur, *term, *next;

    RWFUNCTION("RpWorldForAllLights");
    RWASSERT_L(2308, worldModule.numInstances);
    RWASSERT_L(2309, world);
    RWASSERTISTYPE_L(2310, world, rpWORLD);

    if (!rwLinkListEmpty(&world->directionalLightList))
    {
        cur = rwLinkListGetFirstLLLink(&world->directionalLightList);
        term = rwLinkListGetTerminator(&world->directionalLightList);
        while (term != cur)
        {
            RpLight* light = rwLLLinkGetData(cur, RpLight, inWorld);

            next = rwLLLinkGetNext(cur);
            if (!fpCallBack(light, pData))
            {
                RWRETURN(world);
            }

            cur = next;
        }
    }

    if (!rwLinkListEmpty(&world->lightList))
    {
        cur = rwLinkListGetFirstLLLink(&world->lightList);
        term = rwLinkListGetTerminator(&world->lightList);
        while (term != cur)
        {
            RpLight* light = rwLLLinkGetData(cur, RpLight, inWorld);

            next = rwLLLinkGetNext(cur);
            if (!fpCallBack(light, pData))
            {
                RWRETURN(world);
            }

            cur = next;
        }
    }

    RWRETURN(world);
}

RpWorld* RpWorldForAllWorldSectors(RpWorld* world, RpWorldSectorCallBack fpCallBack, void* pData)
{
    RpSector* spSect;
    RpSector* spaStack[rpWORLDMAXBSPDEPTH];
    RwInt32 nStack = 0;

    RWFUNCTION("RpWorldForAllWorldSectors");
    RWASSERT_L(2397, world);
    RWASSERT_L(2398, fpCallBack);

    spSect = world->rootSector;

    do
    {
        if (spSect->type < 0)
        {
            if (!fpCallBack((RpWorldSector*)spSect, pData))
            {
                RWRETURN(world);
            }
            spSect = spaStack[nStack--];
        }
        else
        {
            RpPlaneSector* pspPlane = (RpPlaneSector*)spSect;

            spSect = pspPlane->leftSubTree;
            spaStack[++nStack] = pspPlane->rightSubTree;
        }
    }
    while (nStack >= 0);

    RWRETURN(world);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RpWorld* RpWorldSetFlags(RpWorld* world, RwUInt32 flags)
{
    RWFUNCTION("RpWorldSetFlags");
    RWASSERT_L(2470, worldModule.numInstances);
    RWASSERT_L(2471, world);
    RWASSERTISTYPE_L(2472, world, rpWORLD);

    RWRETURN(RpWorldSetFlagsMacro(world, flags));
}

RwUInt32 RpWorldGetFlags(const RpWorld* world)
{
    RWFUNCTION("RpWorldGetFlags");
    RWASSERT_L(2512, worldModule.numInstances);
    RWASSERT_L(2513, world);
    RWASSERTISTYPE_L(2514, world, rpWORLD);

    RWRETURN(RpWorldGetFlagsMacro(world));
}
#endif

RwInt32 RpWorldRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB, RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    RwInt32 plug;

    RWFUNCTION("RpWorldRegisterPlugin");
    RWASSERT_L(2560, !worldModule.numInstances);
    RWASSERT_L(2561, size >= 0);

    plug = _rwPluginRegistryAddPlugin(&worldTKList, size, pluginID, constructCB, destructCB, copyCB);
    RWRETURN(plug);
}

RwInt32 RpWorldRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB, RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    RwInt32 plug;

    RWFUNCTION("RpWorldRegisterPluginStream");
    RWASSERT_L(2610, readCB);
    RWASSERT_L(2611, writeCB);
    RWASSERT_L(2612, getSizeCB);

    plug = _rwPluginRegistryAddPluginStream(&worldTKList, pluginID, readCB, writeCB, getSizeCB);
    RWRETURN(plug);
}

RwBool RpWorldValidatePlugins(RpWorld* world)
{
    RwBool valid = TRUE;
    RWFUNCTION("RpWorldValidatePlugins");
    RWASSERT_L(2779, worldModule.numInstances);
    RWASSERT_L(2780, world);
    RWASSERTISTYPE_L(2781, world, rpWORLD);

#ifdef RWDEBUG
    valid = _rwPluginRegistryValidateObject(&worldTKList, world);
#endif

    RWRETURN(valid);
}

RwBool RpWorldPluginAttach(void)
{
    RwInt32 state;

    RWFUNCTION("RpWorldPluginAttach");

    state = 0;
    state |= RwEngineRegisterPlugin(sizeof(rpMaterialGlobals), rwID_MATERIALMODULE, _rpMaterialOpen, _rpMaterialClose);
    state |= RwEngineRegisterPlugin(sizeof(rpMeshGlobals), rwID_MESHMODULE, _rpMeshOpen, _rpMeshClose);
    state |= RwEngineRegisterPlugin(sizeof(rpGeometryGlobals), rwID_GEOMETRYMODULE, _rpGeometryOpen, _rpGeometryClose);
    state |= RwEngineRegisterPlugin(sizeof(rpClumpGlobals), rwID_CLUMPMODULE, _rpClumpOpen, _rpClumpClose);
    state |= RwEngineRegisterPlugin(sizeof(rpLightGlobals), rwID_LIGHTMODULE, _rpLightOpen, _rpLightClose);
    state |= RwEngineRegisterPlugin(0, rwID_SECTORMODULE, _rpSectorOpen, _rpSectorClose);
    state |= RwEngineRegisterPlugin(sizeof(rpWorldGlobals), rwID_WORLDMODULE, WorldOpen, WorldClose);
    state |= RwEngineRegisterPlugin(0, rwID_BINWORLDMODULE, _rpBinaryWorldOpen, _rpBinaryWorldClose);

    if (state < 0)
    {
        RWRETURN(FALSE);
    }

    if (!_rpWorldObjRegisterExtensions())
    {
        RWRETURN(FALSE);
    }

    if (!_rpClumpRegisterExtensions())
    {
        RWRETURN(FALSE);
    }

    if (!_rxWorldDevicePluginAttach())
    {
        RWRETURN(FALSE);
    }

    RWRETURN(TRUE);
}
