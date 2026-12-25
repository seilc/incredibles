#include "rtskinsp.h"
#include "skinsplit.h"
#include "rpdbgerr.h"

static rtSkinSplitMatTriList* _rtSkinSplitMeshBoneRLEValidate(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList, RpMesh* mesh, RwUInt32 meshId)
{
    RwUInt32 i, j, idx;
    RwUInt8 *rle, *skinMeshRLECount, *skinMeshRLE;
    RwUInt32 skinBoneIdx;
    const RwMatrixWeights* skinBoneWeight;
    RwUInt32 numRLE, numMtx;
    rtSkinSplitBoneFlag boneFlag;

    RWFUNCTION("_rtSkinSplitMeshBoneRLEValidate");

    skinMeshRLECount = geomStat->skinMeshBoneRLECount;
    skinMeshRLE = geomStat->skinMeshBoneRLE;

    rtSkinSplitBoneFlagFill(&boneFlag, 0);

    numRLE = skinMeshRLECount[meshId * 2 + 1];
    rle = &skinMeshRLE[skinMeshRLECount[meshId * 2] * 2];

    for (i = 0; i < numRLE; i++)
    {
        idx = rle[i * 2];
        numMtx = rle[i * 2 + 1];

        for (j = 0; j < numMtx; j++)
        {
            rtSkinSplitBoneFlagSetBone(&boneFlag, idx);
            idx++;
        }
    }

    for (i = 0; i < mesh->numIndices; i++)
    {
        skinBoneIdx = geomStat->skinBoneIndex[mesh->indices[i]];
        skinBoneWeight = &geomStat->skinBoneWeight[mesh->indices[i]];

        if (skinBoneWeight->w0 > 0.0f)
        {
            idx = skinBoneIdx & 0xFF;
            if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
            {
                RWASSERT_L(138, FALSE);
            }
            if (!rtSkinSplitBoneFlagHasBone(&boneFlag, idx))
            {
                RWASSERT_L(143, FALSE);
            }
        }
        if (skinBoneWeight->w1 > 0.0f)
        {
            skinBoneIdx >>= 8;
            idx = skinBoneIdx & 0xFF;
            if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
            {
                RWASSERT_L(153, FALSE);
            }
            if (!rtSkinSplitBoneFlagHasBone(&boneFlag, idx))
            {
                RWASSERT_L(158, FALSE);
            }
        }
        if (skinBoneWeight->w2 > 0.0f)
        {
            skinBoneIdx >>= 8;
            idx = skinBoneIdx & 0xFF;
            if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
            {
                RWASSERT_L(168, FALSE);
            }
            if (!rtSkinSplitBoneFlagHasBone(&boneFlag, idx))
            {
                RWASSERT_L(173, FALSE);
            }
        }
        if (skinBoneWeight->w3 > 0.0f)
        {
            skinBoneIdx >>= 8;
            idx = skinBoneIdx & 0xFF;
            if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
            {
                RWASSERT_L(183, FALSE);
            }
            if (!rtSkinSplitBoneFlagHasBone(&boneFlag, idx))
            {
                RWASSERT_L(188, FALSE);
            }
        }
    }

    RWRETURN(matTriList);
}

static RpMesh* _rtSkinSplitMeshSetBoneRLE(RpMesh* mesh, RpMeshHeader* meshHeader, void* data)
{
    RwUInt32 i, meshId;
    RpMesh* meshHead;
    RwUInt8 *rle, *skinMeshRLECount, *skinMeshRLE;
    rtSkinSplitGeomStat* geomStat;
    rtSkinSplitMatTriList* matTriList;

    RWFUNCTION("_rtSkinSplitMeshSetBoneRLE");

    // BUG: firstMeshOffset is in bytes
    meshHead = (RpMesh*)(meshHeader + 1) + meshHeader->firstMeshOffset;
    meshId = mesh - meshHead;

    geomStat = (rtSkinSplitGeomStat*)data;
    matTriList = geomStat->matTriListDone;
    skinMeshRLECount = geomStat->skinMeshBoneRLECount;
    skinMeshRLE = geomStat->skinMeshBoneRLE;

    while (matTriList->mat != mesh->material)
    {
        matTriList = matTriList->next;
    }

    skinMeshRLECount[meshId * 2 + 1] = (RwUInt8)matTriList->numRLE;

    if (meshId == 0)
    {
        skinMeshRLECount[0] = 0;
    }
    else
    {
        skinMeshRLECount[meshId * 2] = (RwUInt8)(skinMeshRLECount[meshId * 2 - 1] + skinMeshRLECount[meshId * 2 - 2]);
    }

    rle = &skinMeshRLE[skinMeshRLECount[meshId * 2] * 2];

    for (i = 0; i < matTriList->numRLE * 2; i++)
    {
        rle[i] = (RwUInt8)matTriList->rleMap[i];
    }

    _rtSkinSplitMeshBoneRLEValidate(geomStat, matTriList, mesh, meshId);

    mesh->material = rpMaterialListGetMaterial(&geomStat->geom->matList, matTriList->origMatIdx);

    RWRETURN(mesh);
}

static RpGeometry* _rtSkinSplitGeomResetTriMat(rtSkinSplitGeomStat* geomStat, RpGeometry* geom)
{
    RwUInt32 i, j;
    RpTriangle* tri;
    rtSkinSplitMatTriList* matTriList;

    RWFUNCTION("_rtSkinSplitGeomResetTriMat");

    tri = RpGeometryGetTriangles(geom);

    matTriList = geomStat->matTriListDone;
    while (matTriList != NULL)
    {
        for (i = 0; i < matTriList->numTris; i++)
        {
            j = matTriList->triList[i];

            tri[j].matIndex = (RwUInt16)matTriList->origMatIdx;
        }

        matTriList = matTriList->next;
    }

    RWRETURN(geom);
}

static RpAtomic* _rtSkinSplitCreateGeometryMesh(rtSkinSplitGeomStat* geomStat, RpAtomic* atomic)
{
    RwUInt32 i, j;
    RpAtomic* result;
    RpGeometry* geom;
    RpTriangle* tri;
    rtSkinSplitMatTriList* matTriList;

    RWFUNCTION("_rtSkinSplitCreateGeometryMesh");

    geom = geomStat->geom;

    RpGeometryLock(geom, rpGEOMETRYLOCKPOLYGONS);

    tri = RpGeometryGetTriangles(geom);

    matTriList = geomStat->matTriListDone;
    while (matTriList != NULL)
    {
        for (i = 0; i < matTriList->numTris; i++)
        {
            j = matTriList->triList[i];

            RpGeometryTriangleSetMaterial(geom, &tri[j], matTriList->mat);
        }

        matTriList = matTriList->next;
    }

    RpGeometryUnlock(geom);

    i = 0;
    matTriList = geomStat->matTriListDone;
    while (matTriList != NULL)
    {
        i += matTriList->numRLE;

        matTriList = matTriList->next;
    }

    _rpSkinSplitDataDestroy(geomStat->skin);

    _rpSkinSplitDataCreate(geomStat->skin, geomStat->boneLimit, geomStat->numBones, geomStat->numMatTriLists, i);

    geomStat->skinBoneRemapIndices = _rpSkinGetMeshBoneRemapIndices(geomStat->skin);

    geomStat->skinMeshBoneRLECount = _rpSkinGetMeshBoneRLECount(geomStat->skin);

    geomStat->skinMeshBoneRLE = _rpSkinGetMeshBoneRLE(geomStat->skin);

    for (i = 0; i < geomStat->numBones; i++)
    {
        geomStat->skinBoneRemapIndices[i] = (RwUInt8)geomStat->boneRemapIndex[i];
    }

    RpGeometryForAllMeshes(geom, _rtSkinSplitMeshSetBoneRLE, geomStat);

    result = atomic;

    _rpSkinDeinitialize(geom);
    _rpSkinInitialize(geom);

    _rtSkinSplitGeomResetTriMat(geomStat, geom);

    RWRETURN(result);
}

RpAtomic* RtSkinSplitAtomicSplitGeometry(RpAtomic* atomic, RwUInt32 boneLimit)
{
    rtSkinSplitGeomStat geomStat;
    rtSkinSplitMatTriList *matTriList, *matTriListNew, *matTriListNext;
    RpAtomic* result;
    RpMaterial* mat;
    RwUInt32 i, size;

    RWFUNCTION("RtSkinSplitAtomicSplitGeometry");

    RWASSERT_L(441, atomic);
    result = atomic;

    memset(&geomStat, 0, sizeof(rtSkinSplitGeomStat));

    geomStat.atomic = atomic;
    geomStat.boneLimit = boneLimit;

    geomStat.hierarchy = RpSkinAtomicGetHAnimHierarchy(geomStat.atomic);
    geomStat.geom = RpAtomicGetGeometry(geomStat.atomic);

    geomStat.skin = RpSkinGeometryGetSkin(geomStat.geom);
    // BUG: uses skin before its NULL check
    geomStat.numBones = RpSkinGetNumBones(geomStat.skin);

    if (geomStat.skin == NULL)
    {
        RWMESSAGE_L(459, ("Unable to split geometry. No skin data found."));
        RWASSERT_L(460, geomStat.skin);

        RWRETURN((RpAtomic*)NULL);
    }

    if (geomStat.hierarchy == NULL)
    {
        RWMESSAGE_L(467, ("Unable to split geometry. No hierarchical animation found."));
        RWASSERT_L(468, geomStat.hierarchy);

        RWRETURN((RpAtomic*)NULL);
    }

    if (RpGeometryGetFlags(geomStat.geom) & rpGEOMETRYNATIVE)
    {
        RWMESSAGE_L(476, ("Unable to split geometry. Geometry is in native format."));
        RWASSERT_L(477, !(RpGeometryGetFlags(geomStat.geom) & rpGEOMETRYNATIVE));

        RWRETURN((RpAtomic*)NULL);
    }

    if (geomStat.numBones <= boneLimit)
        RWRETURN(atomic);

    geomStat.skinBoneIndex = RpSkinGetVertexBoneIndices(geomStat.skin);
    geomStat.skinBoneWeight = RpSkinGetVertexBoneWeights(geomStat.skin);

    geomStat.numTris = RpGeometryGetNumTriangles(geomStat.geom);
    geomStat.numMats = RpGeometryGetNumMaterials(geomStat.geom);
    geomStat.numVerts = RpGeometryGetNumVertices(geomStat.geom);

    geomStat.matList = &geomStat.geom->matList;

    size = sizeof(RwUInt32) * geomStat.numMats +
           sizeof(RwUInt32) * geomStat.numBones +
           sizeof(RwUInt32) * geomStat.numMats +
           sizeof(RwUInt32) * (geomStat.numMats * geomStat.numBones) +
           sizeof(RwUInt32) * geomStat.numBones +
           sizeof(rtSkinSplitBoneFlag) * geomStat.numBones;

    geomStat.meshBoneCount = (RwUInt32*)RwMalloc_L(size, rwMEMHINTDUR_FUNCTION | rwPLUGIN_ID, 512);

    if (geomStat.meshBoneCount == NULL)
        RWRETURN((RpAtomic*)NULL);

    memset(geomStat.meshBoneCount, 0, size);

    geomStat.boneMeshCount = geomStat.meshBoneCount + geomStat.numMats;
    geomStat.meshTriCount = geomStat.boneMeshCount + geomStat.numBones;
    geomStat.boneVertCount = geomStat.meshTriCount + geomStat.numMats;
    geomStat.boneBoneCount = geomStat.boneVertCount + geomStat.numMats * geomStat.numBones;
    geomStat.boneBoneFlag = (rtSkinSplitBoneFlag*)(geomStat.boneBoneCount + geomStat.numBones);

    _rtSkinSplitGeomGetStat(&geomStat);

    if (boneLimit < geomStat.numWeights)
    {
        RWMESSAGE_L(537, ("Unable to split geometry. Max number of weights used by a vertex is higher than the bone limit."));
        RwFree(geomStat.meshBoneCount);

        RWRETURN((RpAtomic*)NULL);
    }

    if (boneLimit < geomStat.maxTriBones)
    {
        RWMESSAGE_L(547, ("Unable to split geometry. Max number of bones used by a triangle is higher than bone the limit."));
        RwFree(geomStat.meshBoneCount);

        RWRETURN((RpAtomic*)NULL);
    }

    for (i = 0; i < geomStat.numMats; i++)
    {
        matTriList = _rtSkinSplitMatTriListCreate(geomStat.meshTriCount[i]);

        geomStat.numMatTriLists++;

        if (matTriList != NULL)
        {
            mat = rpMaterialListGetMaterial(geomStat.matList, i);

            _rtSkinSplitMatTriListAddTriByMat(&geomStat, matTriList, mat, i);

            _rtSkinSplitMatTriListGetBoneFlag(&geomStat, matTriList);

            if (matTriList->numBones > boneLimit)
            {
                geomStat.matTriListStack = _rtSkinSplitMatTriListPush(geomStat.matTriListStack, matTriList);
            }
            else
            {
                geomStat.matTriListDone = _rtSkinSplitMatTriListPush(geomStat.matTriListDone, matTriList);
            }
        }
        else
        {
            RWMESSAGE_L(591, ("Unable to split geometry. Memory allocation failure."));
            result = NULL;
        }
    }

    if (result != NULL)
    {
        geomStat.matTriListStack = _rtSkinSplitMatTriListPop(geomStat.matTriListStack, &matTriList);

        while (matTriList != NULL)
        {
            if (matTriList->numBones > boneLimit)
            {
                matTriListNew = _rtSkinSplitMatTriListSplit(&geomStat, matTriList, boneLimit);

                if (matTriListNew != NULL)
                {
                    geomStat.matTriListStack = _rtSkinSplitMatTriListPush(geomStat.matTriListStack, matTriList);

                    geomStat.matTriListStack = _rtSkinSplitMatTriListPush(geomStat.matTriListStack, matTriListNew);
                }
                else
                {
                    RWMESSAGE_L(621, ("Unable to split geometry. Memory allocation failure."));
                    result = NULL;
                }
            }
            else
            {
                geomStat.matTriListDone = _rtSkinSplitMatTriListPush(geomStat.matTriListDone, matTriList);
            }

            geomStat.matTriListStack = _rtSkinSplitMatTriListPop(geomStat.matTriListStack, &matTriList);
        }
    }

    if (result != NULL)
    {
        if (_rtSkinSplitMatTriListGetBoneLockFlag(&geomStat, geomStat.matTriListDone) != &geomStat)
        {
            result = NULL;
        }
    }

    if (result != NULL)
    {
        if (_rtSkinSplitMatTriListRemapBoneIndex(&geomStat, geomStat.matTriListDone) != &geomStat)
        {
            result = NULL;
        }
    }

    if (result != NULL)
    {
        if (_rtSkinSplitCreateGeometryMesh(&geomStat, atomic) != atomic)
        {
            result = NULL;
        }
    }

    RwFree(geomStat.meshBoneCount);
    RwFree(geomStat.boneRemapIndex);

    matTriList = geomStat.matTriListDone;
    while (matTriList != NULL)
    {
        matTriListNext = matTriList->next;

        _rtSkinSplitMatTriListDestroy(matTriList);

        matTriList = matTriListNext;
    }

    RWRETURN(result);
}
