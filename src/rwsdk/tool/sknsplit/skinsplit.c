#include "skinsplit.h"
#include "rpdbgerr.h"

// GUESSED NAMES
#define rtSKINSPLITMAXBONES 256
#define rtSKINSPLITWEIGHT0 0x1
#define rtSKINSPLITWEIGHT1 0x2
#define rtSKINSPLITWEIGHT2 0x4
#define rtSKINSPLITWEIGHT3 0x8

typedef struct rtSkinSplitGlobalVars rtSkinSplitGlobalVars;

struct rtSkinSplitGlobalVars
{
    RwUInt32 boneStack[rtSKINSPLITMAXBONES];
};

RwUInt8 _rtSkinSplitBitTable[16] = { 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4 };

RwBool _rtSkinSplitTriClassify(rtSkinSplitGeomStat* geomStat, RpTriangle* tri, rtSkinSplitBoneFlag* boneFlag)
{
    RwBool result;
    RwUInt32 i, mtxIdx, idx;
    rtSkinSplitBoneFlag mtxFlag;
    const RwUInt32* skinBoneIndex;
    const RwMatrixWeights* skinBoneWeight;

    RWFUNCTION("_rtSkinSplitTriClassify");

    skinBoneIndex = RpSkinGetVertexBoneIndices(geomStat->skin);
    skinBoneWeight = RpSkinGetVertexBoneWeights(geomStat->skin);

    rtSkinSplitBoneFlagFill(&mtxFlag, 0);

    for (i = 0; i < 3; i++)
    {
        mtxIdx = skinBoneIndex[tri->vertIndex[i]];

        if (skinBoneWeight[tri->vertIndex[i]].w0 > 0.0f)
        {
            idx = mtxIdx & 0xFF;
            rtSkinSplitBoneFlagSetBone(&mtxFlag, idx);
        }
        if (skinBoneWeight[tri->vertIndex[i]].w1 > 0.0f)
        {
            mtxIdx >>= 8;
            idx = mtxIdx & 0xFF;
            rtSkinSplitBoneFlagSetBone(&mtxFlag, idx);
        }
        if (skinBoneWeight[tri->vertIndex[i]].w2 > 0.0f)
        {
            mtxIdx >>= 8;
            idx = mtxIdx & 0xFF;
            rtSkinSplitBoneFlagSetBone(&mtxFlag, idx);
        }
        if (skinBoneWeight[tri->vertIndex[i]].w3 > 0.0f)
        {
            mtxIdx >>= 8;
            idx = mtxIdx & 0xFF;
            rtSkinSplitBoneFlagSetBone(&mtxFlag, idx);
        }
    }

    result = rtSkinSplitBoneFlagTest(&mtxFlag, boneFlag);

    RWRETURN(result);
}

rtSkinSplitMatTriList* _rtSkinSplitMatTriListPush(rtSkinSplitMatTriList* triListHead, rtSkinSplitMatTriList* triList)
{
    RWFUNCTION("_rtSkinSplitMatTriListPush");

    triList->next = triListHead;

    RWRETURN(triList);
}

rtSkinSplitMatTriList* _rtSkinSplitMatTriListPop(rtSkinSplitMatTriList* triListHead, rtSkinSplitMatTriList** triListPtr)
{
    rtSkinSplitMatTriList* triListHeadNew;
    RWFUNCTION("_rtSkinSplitMatTriListPop");

    triListHeadNew = NULL;

    if (triListHead != NULL)
    {
        triListHeadNew = triListHead->next;
        *triListPtr = triListHead;
        triListHead->next = NULL;
    }
    else
    {
        *triListPtr = NULL;
    }

    RWRETURN(triListHeadNew);
}

rtSkinSplitMatTriList* _rtSkinSplitMatTriListCreate(RwUInt32 count)
{
    rtSkinSplitMatTriList* matTriList;
    RwUInt32 size;
    RWFUNCTION("_rtSkinSplitMatTriListCreate");

    size = sizeof(rtSkinSplitMatTriList) + sizeof(RwUInt32) * count;

    matTriList = (rtSkinSplitMatTriList*)RwMalloc_L(size, rwMEMHINTDUR_EVENT | rwPLUGIN_ID, 189);

    // BUG: clears before the NULL check
    memset(matTriList, 0, size);

    if (matTriList != NULL)
    {
        matTriList->numBones = 0;
        matTriList->boneRoot = 0;

        rtSkinSplitBoneFlagFill(&matTriList->boneFlag, 0);
        rtSkinSplitBoneFlagFill(&matTriList->boneLockFlag, 0);

        matTriList->mat = NULL;
        matTriList->numTris = 0;
        matTriList->maxTris = count;

        matTriList->triList = (RwUInt32*)(matTriList + 1);
    }

    RWRETURN(matTriList);
}

RwBool _rtSkinSplitMatTriListDestroy(rtSkinSplitMatTriList* matTriList)
{
    RWFUNCTION("_rtSkinSplitMatTriListDestroy");

    if (matTriList->matIdx < 0)
        RpMaterialDestroy(matTriList->mat);

    RwFree(matTriList);

    RWRETURN(TRUE);
}

rtSkinSplitMatTriList* _rtSkinSplitMatTriListAddTriByMat(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList, RpMaterial* mat, RwUInt32 matIdx)
{
    RpTriangle* tri;
    RwUInt32 i, j;
    RWFUNCTION("_rtSkinSplitMatTriListAddTriByMat");

    tri = RpGeometryGetTriangles(geomStat->geom);

    matTriList->mat = mat;
    matTriList->matIdx = matIdx;
    matTriList->origMatIdx = matIdx;
    matTriList->numTris = 0;

    j = 0;
    for (i = 0; i < geomStat->numTris; i++)
    {
        if (tri->matIndex == (RwUInt16)matIdx)
        {
            matTriList->triList[j] = i;
            matTriList->numTris++;

            j++;
        }

        tri++;
    }

    RWRETURN(matTriList);
}

rtSkinSplitMatTriList* _rtSkinSplitMatTriListGetBoneFlag(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList)
{
    RpTriangle* tri;
    const RwUInt32* skinBoneIndex;
    const RwMatrixWeights* skinBoneWeight;
    RwUInt32 i, j, triIdx, mtxIdx, idx;
    RWFUNCTION("_rtSkinSplitMatTriListGetBoneFlag");

    tri = RpGeometryGetTriangles(geomStat->geom);

    skinBoneIndex = RpSkinGetVertexBoneIndices(geomStat->skin);
    skinBoneWeight = RpSkinGetVertexBoneWeights(geomStat->skin);

    rtSkinSplitBoneFlagFill(&matTriList->boneFlag, 0);
    matTriList->numBones = 0;
    matTriList->boneRoot = (RwUInt32)-1;

    for (i = 0; i < matTriList->numTris; i++)
    {
        triIdx = matTriList->triList[i];

        for (j = 0; j < 3; j++)
        {
            mtxIdx = skinBoneIndex[tri[triIdx].vertIndex[j]];

            if (skinBoneWeight[tri[triIdx].vertIndex[j]].w0 > 0.0f)
            {
                idx = mtxIdx & 0xFF;

                matTriList->boneRoot = (idx < matTriList->boneRoot) ? idx : matTriList->boneRoot;

                if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
                    matTriList->numBones++;

                rtSkinSplitBoneFlagSetBone(&matTriList->boneFlag, idx);
            }
            if (skinBoneWeight[tri[triIdx].vertIndex[j]].w1 > 0.0f)
            {
                mtxIdx >>= 8;
                idx = mtxIdx & 0xFF;

                matTriList->boneRoot = (idx < matTriList->boneRoot) ? idx : matTriList->boneRoot;

                if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
                    matTriList->numBones++;

                rtSkinSplitBoneFlagSetBone(&matTriList->boneFlag, idx);
            }
            if (skinBoneWeight[tri[triIdx].vertIndex[j]].w2 > 0.0f)
            {
                mtxIdx >>= 8;
                idx = mtxIdx & 0xFF;

                matTriList->boneRoot = (idx < matTriList->boneRoot) ? idx : matTriList->boneRoot;

                if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
                    matTriList->numBones++;

                rtSkinSplitBoneFlagSetBone(&matTriList->boneFlag, idx);
            }
            if (skinBoneWeight[tri[triIdx].vertIndex[j]].w3 > 0.0f)
            {
                mtxIdx >>= 8;
                idx = mtxIdx & 0xFF;

                matTriList->boneRoot = (idx < matTriList->boneRoot) ? idx : matTriList->boneRoot;

                if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, idx))
                    matTriList->numBones++;

                rtSkinSplitBoneFlagSetBone(&matTriList->boneFlag, idx);
            }
        }
    }

    RWRETURN(matTriList);
}

rtSkinSplitMatTriList* _rtSkinSplitMatTriListSplit(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList, RwUInt32 boneLimit)
{
    RwUInt32 i, triCount1, triCount2;
    RwInt32 boneSplit;
    rtSkinSplitBoneFlag boneSplitFlag, boneExcludeFlag;
    RpMaterial* matNew;
    RpTriangle* tri;
    rtSkinSplitMatTriList* matTriListNew;

    RWFUNCTION("_rtSkinSplitMatTriListSplit");

    tri = RpGeometryGetTriangles(geomStat->geom);

    rtSkinSplitBoneFlagFill(&boneSplitFlag, 0);
    rtSkinSplitBoneFlagFill(&boneExcludeFlag, 0);

    boneSplit = -1;
    triCount1 = 0;

    while (boneLimit > 0)
    {
        boneSplit = _rtSkinSplitMeshSplitSimple(geomStat, matTriList, boneLimit, &boneExcludeFlag);

        if (boneSplit < 0)
            break;

        rtSkinSplitBoneFlagCopy(&boneSplitFlag, &geomStat->boneBoneFlag[boneSplit]);

        triCount1 = 0;
        for (i = 0; i < matTriList->numTris; i++)
        {
            if (_rtSkinSplitTriClassify(geomStat, &tri[matTriList->triList[i]], &boneSplitFlag))
            {
                triCount1++;
            }
        }

        if (triCount1 != 0 && triCount1 != matTriList->numTris)
            break;
        else
            rtSkinSplitBoneFlagSetBone(&boneExcludeFlag, boneSplit);
    }

    if (boneSplit < 0 || boneLimit == 0)
        RWRETURN((rtSkinSplitMatTriList*)NULL);

    matNew = RpMaterialClone(matTriList->mat);
    if (matNew == NULL)
        RWRETURN((rtSkinSplitMatTriList*)NULL);

    matTriListNew = _rtSkinSplitMatTriListCreate(triCount1);
    // BUG: leaks matNew
    if (matTriListNew == NULL)
        RWRETURN((rtSkinSplitMatTriList*)NULL);

    matTriListNew->mat = matNew;
    matTriListNew->matIdx = _rpMaterialListFindMaterialIndex(&geomStat->geom->matList, matNew);

    matTriListNew->origMatIdx = matTriList->origMatIdx;

    geomStat->numMatTriLists++;

    triCount1 = 0;
    triCount2 = 0;
    for (i = 0; i < matTriList->numTris; i++)
    {
        if (_rtSkinSplitTriClassify(geomStat, &tri[matTriList->triList[i]], &boneSplitFlag))
        {
            matTriListNew->triList[triCount1] = matTriList->triList[i];
            triCount1++;
        }
        else
        {
            matTriList->triList[triCount2] = matTriList->triList[i];
            triCount2++;
        }
    }

    RWASSERT_L(503, triCount1 > 0);
    RWASSERT_L(504, triCount2 > 0);

    matTriList->numTris = triCount2;
    matTriListNew->numTris = triCount1;

    _rtSkinSplitMatTriListGetBoneFlag(geomStat, matTriList);
    _rtSkinSplitMatTriListGetBoneFlag(geomStat, matTriListNew);

    RWRETURN(matTriListNew);
}

rtSkinSplitGlobalVars rtSkinSplitGlobals;

rtSkinSplitGeomStat* _rtSkinSplitHierarchyGetChildFlag(rtSkinSplitGeomStat* geomStat, RpHAnimHierarchy* hierarchy, RwUInt32 currBone, RwUInt32* subHierarchyCount, rtSkinSplitBoneFlag* subHierarchyFlag)
{
    RwUInt32 stackIndex, boneCount, *boneStack;
    RWFUNCTION("_rtSkinSplitHierarchyGetChildFlag");

    rtSkinSplitBoneFlagFill(subHierarchyFlag, 0);

    boneStack = rtSkinSplitGlobals.boneStack;
    stackIndex = 0;
    boneCount = 0;

    do
    {
        boneStack[stackIndex] = currBone & 0xFF;

        rtSkinSplitBoneFlagSetBone(subHierarchyFlag, currBone);
        boneCount++;

        if (hierarchy->pNodeInfo[currBone].flags & rpHANIMPOPPARENTMATRIX)
        {
            while (!(hierarchy->pNodeInfo[boneStack[stackIndex]].flags & rpHANIMPUSHPARENTMATRIX) && stackIndex > 0)
            {
                stackIndex--;
            }

            stackIndex--;
        }

        currBone++;
        stackIndex++;
    } while (stackIndex != 0);

    *subHierarchyCount = boneCount;

    RWRETURN(geomStat);
}

rtSkinSplitGeomStat* _rtSkinSplitMatTriListGetBoneLockFlag(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList)
{
    rtSkinSplitBoneFlag boneFlag;
    rtSkinSplitMatTriList *matTriListA, *matTriListB;
    RWFUNCTION("_rtSkinSplitMatTriListGetBoneLockFlag");

    matTriListA = matTriList;

    while (matTriListA != NULL)
    {
        matTriListB = matTriListA->next;
        while (matTriListB != NULL)
        {
            rtSkinSplitBoneFlagAnd(&boneFlag, &matTriListA->boneFlag, &matTriListB->boneFlag);

            rtSkinSplitBoneFlagOr(&matTriListA->boneLockFlag, &matTriListA->boneLockFlag, &boneFlag);

            rtSkinSplitBoneFlagOr(&matTriListB->boneLockFlag, &matTriListB->boneLockFlag, &boneFlag);

            matTriListB = matTriListB->next;
        }

        matTriListA = matTriListA->next;
    }

    RWRETURN(geomStat);
}

rtSkinSplitGeomStat* _rtSkinSplitMatTriListRemapBoneIndex(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriListHead)
{
    RwUInt32 i, j, k, l, size;
    rtSkinSplitBoneFlag boneLockFlag, boneFreeFlag;
    rtSkinSplitMatTriList* matTriList;
    RWFUNCTION("_rtSkinSplitMatTriListRemapBoneIndex");

    rtSkinSplitBoneFlagFill(&boneLockFlag, 0);

    i = 0;
    matTriList = matTriListHead;
    while (matTriList != NULL)
    {
        rtSkinSplitBoneFlagOr(&boneLockFlag, &boneLockFlag, &matTriList->boneLockFlag);

        rtSkinSplitBoneFlagFill(&matTriList->boneFreeFlag, (RwUInt32)-1);

        i++;
        matTriList = matTriList->next;
    }

    size = sizeof(RwUInt32) * (geomStat->numMatTriLists * geomStat->numBones) +
           sizeof(RwUInt32) * (2 * geomStat->numMatTriLists * geomStat->numBones) +
           sizeof(RwUInt32) * geomStat->numBones;

    geomStat->boneRemapIndex = (RwUInt32*)RwMalloc_L(size, rwMEMHINTDUR_EVENT | rwPLUGIN_ID, 675);

    if (geomStat->boneRemapIndex == NULL)
        RWRETURN((rtSkinSplitGeomStat*)NULL);

    memset(geomStat->boneRemapIndex, 0xFF, size);

    geomStat->rleMap = geomStat->boneRemapIndex + geomStat->numMatTriLists * geomStat->numBones;

    i = 0;
    matTriList = matTriListHead;
    while (matTriList != NULL)
    {
        matTriList->boneRemapIndex = geomStat->boneRemapIndex + (i + 1) * geomStat->numBones;

        matTriList->rleMap = geomStat->rleMap + (i + 1) * geomStat->numBones;

        i++;
        matTriList = matTriList->next;
    }

    for (i = 0; i < geomStat->numBones; i++)
    {
        if (rtSkinSplitBoneFlagHasBone(&boneLockFlag, i))
        {
            rtSkinSplitBoneFlagFill(&boneFreeFlag, (RwUInt32)-1);

            matTriList = matTriListHead;
            while (matTriList != NULL)
            {
                if (rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, i))
                {
                    rtSkinSplitBoneFlagAnd(&boneFreeFlag, &boneFreeFlag, &matTriList->boneFreeFlag);
                }

                matTriList = matTriList->next;
            }

            j = 0;
            while (!rtSkinSplitBoneFlagHasBone(&boneFreeFlag, j))
            {
                j++;
            }

            if (j >= geomStat->boneLimit)
            {
                RWRETURN((rtSkinSplitGeomStat*)NULL);
            }

            matTriList = matTriListHead;
            while (matTriList != NULL)
            {
                if (rtSkinSplitBoneFlagHasBone(&matTriList->boneLockFlag, i))
                {
                    matTriList->boneRemapIndex[i] = j;

                    rtSkinSplitBoneFlagClearBone(&matTriList->boneFreeFlag, j);
                }

                matTriList = matTriList->next;
            }
        }
    }

    matTriList = matTriListHead;
    while (matTriList != NULL)
    {
        k = 0;
        for (i = 0; i < geomStat->numBones; i++)
        {
            if (rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, i))
            {
                if (!rtSkinSplitBoneFlagHasBone(&matTriList->boneLockFlag, i))
                {
                    while (!rtSkinSplitBoneFlagHasBone(&matTriList->boneFreeFlag, k))
                    {
                        k++;
                    }

                    matTriList->boneRemapIndex[i] = k;
                    rtSkinSplitBoneFlagClearBone(&matTriList->boneFreeFlag, k);

                    k++;
                }
            }
        }

        matTriList = matTriList->next;
    }

    matTriList = matTriListHead;
    while (matTriList != NULL)
    {
        for (i = 0; i < geomStat->numBones; i++)
        {
            k = matTriList->boneRemapIndex[i];

            if (k != (RwUInt32)-1)
            {
                if (geomStat->boneRemapIndex[i] == (RwUInt32)-1)
                {
                    geomStat->boneRemapIndex[i] = k;
                }
                else if (geomStat->boneRemapIndex[i] != k)
                {
                    RWASSERT_L(817, FALSE);
                }
            }
        }

        matTriList = matTriList->next;
    }

    matTriList = matTriListHead;
    while (matTriList != NULL)
    {
        j = 0;
        k = 0;
        l = 0;
        for (i = 0; i < geomStat->numBones; i++)
        {
            if (rtSkinSplitBoneFlagHasBone(&matTriList->boneFlag, i))
            {
                k++;
            }
            else
            {
                if (k > 0)
                {
                    matTriList->rleMap[l * 2] = j;
                    matTriList->rleMap[l * 2 + 1] = k;
                    l++;
                }

                j = i + 1;
                k = 0;
            }
        }

        if (k > 0)
        {
            matTriList->rleMap[l * 2] = j;
            matTriList->rleMap[l * 2 + 1] = k;
            l++;
        }

        matTriList->numRLE = l;

        matTriList = matTriList->next;
    }

    RWRETURN(geomStat);
}

rtSkinSplitGeomStat* _rtSkinSplitGeomGetStat(rtSkinSplitGeomStat* geomStat)
{
    RpGeometry* geom;
    RpTriangle* tri;
    RpHAnimHierarchy* hierarchy;
    RpSkin* skin;
    const RwMatrixWeights *skinBoneWeight, *skinMtxWeight;
    const RwUInt32* skinBoneIndex;
    RwUInt32 i, j, k, idx;
    RwUInt32 skinMtxIndex, meshBoneIndexStart;
    RwUInt32 numBones, maxTriBones;
    RwUInt32 triBoneIdx[3 * 4];

    RWFUNCTION("_rtSkinSplitGeomGetStat");

    geom = geomStat->geom;
    skin = geomStat->skin;
    hierarchy = geomStat->hierarchy;

    numBones = RpSkinGetNumBones(skin);

    skinBoneIndex = geomStat->skinBoneIndex;
    skinBoneWeight = geomStat->skinBoneWeight;

    geomStat->numWeights = 0;
    geomStat->maxTriBones = 0;

    tri = RpGeometryGetTriangles(geom);
    for (i = 0; i < geomStat->numTris; i++)
    {
        meshBoneIndexStart = tri->matIndex * numBones;

        geomStat->meshTriCount[tri->matIndex]++;

        maxTriBones = 0;
        memset(triBoneIdx, 0, sizeof(triBoneIdx));

        for (j = 0; j < 3; j++)
        {
            skinMtxIndex = skinBoneIndex[tri->vertIndex[j]];
            skinMtxWeight = &skinBoneWeight[tri->vertIndex[j]];

            if (skinMtxWeight->w0 > 0.0f)
            {
                idx = skinMtxIndex & 0xFF;
                geomStat->boneVertCount[meshBoneIndexStart + idx]++;

                if (geomStat->boneVertCount[meshBoneIndexStart + idx] == 1)
                {
                    geomStat->meshBoneCount[tri->matIndex]++;
                    geomStat->boneMeshCount[idx]++;
                }

                geomStat->numWeights |= rtSKINSPLITWEIGHT0;

                for (k = 0; k < maxTriBones; k++)
                {
                    if (triBoneIdx[k] == idx)
                        break;
                }
                if (k == maxTriBones)
                {
                    triBoneIdx[k] = idx;
                    maxTriBones++;
                }
            }

            if (skinMtxWeight->w1 > 0.0f)
            {
                skinMtxIndex >>= 8;
                idx = skinMtxIndex & 0xFF;
                geomStat->boneVertCount[meshBoneIndexStart + idx]++;

                if (geomStat->boneVertCount[meshBoneIndexStart + idx] == 1)
                {
                    geomStat->meshBoneCount[tri->matIndex]++;
                    geomStat->boneMeshCount[idx]++;
                }

                geomStat->numWeights |= rtSKINSPLITWEIGHT1;

                for (k = 0; k < maxTriBones; k++)
                {
                    if (triBoneIdx[k] == idx)
                        break;
                }
                if (k == maxTriBones)
                {
                    triBoneIdx[k] = idx;
                    maxTriBones++;
                }
            }

            if (skinMtxWeight->w2 > 0.0f)
            {
                skinMtxIndex >>= 8;
                idx = skinMtxIndex & 0xFF;
                geomStat->boneVertCount[meshBoneIndexStart + idx]++;

                if (geomStat->boneVertCount[meshBoneIndexStart + idx] == 1)
                {
                    geomStat->meshBoneCount[tri->matIndex]++;
                    geomStat->boneMeshCount[idx]++;
                }

                geomStat->numWeights |= rtSKINSPLITWEIGHT2;

                for (k = 0; k < maxTriBones; k++)
                {
                    if (triBoneIdx[k] == idx)
                        break;
                }
                if (k == maxTriBones)
                {
                    triBoneIdx[k] = idx;
                    maxTriBones++;
                }
            }

            if (skinMtxWeight->w3 > 0.0f)
            {
                skinMtxIndex >>= 8;
                idx = skinMtxIndex & 0xFF;
                geomStat->boneVertCount[meshBoneIndexStart + idx]++;

                if (geomStat->boneVertCount[meshBoneIndexStart + idx] == 1)
                {
                    geomStat->meshBoneCount[tri->matIndex]++;
                    geomStat->boneMeshCount[idx]++;
                }

                geomStat->numWeights |= rtSKINSPLITWEIGHT3;

                for (k = 0; k < maxTriBones; k++)
                {
                    if (triBoneIdx[k] == idx)
                        break;
                }
                if (k == maxTriBones)
                {
                    triBoneIdx[k] = idx;
                    maxTriBones++;
                }
            }
        }

        if (maxTriBones > geomStat->maxTriBones)
            geomStat->maxTriBones = maxTriBones;

        tri++;
    }

    if (geomStat->numWeights & rtSKINSPLITWEIGHT3)
    {
        geomStat->numWeights = 4;
    }
    else if (geomStat->numWeights & rtSKINSPLITWEIGHT2)
    {
        geomStat->numWeights = 3;
    }
    else if (geomStat->numWeights & rtSKINSPLITWEIGHT1)
    {
        geomStat->numWeights = 2;
    }
    else if (geomStat->numWeights & rtSKINSPLITWEIGHT0)
    {
        geomStat->numWeights = 1;
    }
    else
    {
        RWASSERT_L(1093, (geomStat->numWeights != 0));
    }

    for (i = 0; i < geomStat->numBones; i++)
    {
        _rtSkinSplitHierarchyGetChildFlag(geomStat, hierarchy, i, &geomStat->boneBoneCount[i], &geomStat->boneBoneFlag[i]);
    }

    RWRETURN(geomStat);
}

RwInt32 _rtSkinSplitMeshSplitSimple(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList, RwUInt32 boneLimit, rtSkinSplitBoneFlag* boneExcludeFlag)
{
    RpHAnimHierarchy* hierarchy;
    RwUInt32 stackIndex, currBone, *boneStack, boneCount;
    RwInt32 boneIdx;
    rtSkinSplitBoneFlag boneFlag;

    RWFUNCTION("_rtSkinSplitMeshSplitSimple");

    hierarchy = geomStat->hierarchy;

    boneStack = rtSkinSplitGlobals.boneStack;
    stackIndex = 0;
    boneIdx = -1;
    currBone = 0;

    do
    {
        boneStack[stackIndex] = currBone & 0xFF;

        if (currBone >= matTriList->boneRoot)
        {
            if (!rtSkinSplitBoneFlagHasBone(boneExcludeFlag, currBone))
            {
                rtSkinSplitBoneFlagAnd(&boneFlag, &matTriList->boneFlag, &geomStat->boneBoneFlag[currBone]);

                if (rtSkinSplitBoneFlagAny(&boneFlag))
                {
                    if (geomStat->boneBoneCount[currBone] <= boneLimit)
                    {
                        boneIdx = currBone;

                        break;
                    }

                    rtSkinSplitBoneFlagCount(&boneFlag, boneCount);

                    if (boneCount <= boneLimit)
                    {
                        boneIdx = currBone;

                        break;
                    }
                }
            }
        }

        if (hierarchy->pNodeInfo[currBone].flags & rpHANIMPOPPARENTMATRIX)
        {
            while (!(hierarchy->pNodeInfo[boneStack[stackIndex]].flags & rpHANIMPUSHPARENTMATRIX) && stackIndex > 0)
            {
                stackIndex--;
            }

            stackIndex--;
        }

        currBone++;
        stackIndex++;
    } while (stackIndex != 0);

    RWRETURN(boneIdx);
}
