#ifndef SKINSPLIT_H
#define SKINSPLIT_H

#include "rwcore.h"
#include "rpworld.h"
#include "rphanim.h"
#include "rpskin.h"

typedef struct rtSkinSplitBoneFlag rtSkinSplitBoneFlag;
typedef struct rtSkinSplitGeomStat rtSkinSplitGeomStat;
typedef struct rtSkinSplitMatTriList rtSkinSplitMatTriList;

struct rtSkinSplitBoneFlag
{
    RwUInt32 flag[8];
};

struct rtSkinSplitMatTriList
{
    rtSkinSplitMatTriList* next;
    RwUInt32 numBones;
    RwUInt32 boneRoot;
    rtSkinSplitBoneFlag boneFlag;
    rtSkinSplitBoneFlag boneLockFlag;
    rtSkinSplitBoneFlag boneFreeFlag;
    RwUInt32* boneRemapIndex;
    RwUInt32 numRLE;
    RwUInt32* rleMap;
    RpMaterial* mat;
    RwInt32 matIdx;
    RwInt32 origMatIdx;
    RwUInt32 maxTris;
    RwUInt32 numTris;
    RwUInt32* triList;
};

struct rtSkinSplitGeomStat
{
    RwUInt32 flag;
    RpAtomic* atomic;
    RpGeometry* geom;
    RpMaterialList* matList;
    RpSkin* skin;
    RpHAnimHierarchy* hierarchy;
    const RwMatrixWeights* skinBoneWeight;
    const RwUInt32* skinBoneIndex;
    RwUInt32* boneRemapIndex;
    RwUInt32* rleMap;
    RwUInt32 boneLimit;
    RwUInt32 maxTriBones;
    RwUInt32 numTris;
    RwUInt32 numMats;
    RwUInt32 numVerts;
    RwUInt32 numBones;
    RwUInt32 numMatTriLists;
    RwUInt32 numWeights;
    RwUInt32* meshBoneCount;
    RwUInt32* boneMeshCount;
    RwUInt32* boneVertCount;
    RwUInt32* meshTriCount;
    RwUInt32* boneBoneCount;
    rtSkinSplitBoneFlag* boneBoneFlag;
    rtSkinSplitMatTriList* matTriListStack;
    rtSkinSplitMatTriList* matTriListDone;
    RwUInt8* skinBoneRemapIndices;
    RwUInt8* skinMeshBoneRLECount;
    RwUInt8* skinMeshBoneRLE;
};

// GUESSED NAME
#define rtSkinSplitBoneFlagFill(_dst, _value)  \
    MACRO_START                                \
    {                                          \
        (_dst)->flag[0] = (_value);            \
        (_dst)->flag[1] = (_value);            \
        (_dst)->flag[2] = (_value);            \
        (_dst)->flag[3] = (_value);            \
        (_dst)->flag[4] = (_value);            \
        (_dst)->flag[5] = (_value);            \
        (_dst)->flag[6] = (_value);            \
        (_dst)->flag[7] = (_value);            \
    }                                          \
    MACRO_STOP

// GUESSED NAME
#define rtSkinSplitBoneFlagCopy(_dst, _src)  \
    MACRO_START                              \
    {                                        \
        (_dst)->flag[0] = (_src)->flag[0];   \
        (_dst)->flag[1] = (_src)->flag[1];   \
        (_dst)->flag[2] = (_src)->flag[2];   \
        (_dst)->flag[3] = (_src)->flag[3];   \
        (_dst)->flag[4] = (_src)->flag[4];   \
        (_dst)->flag[5] = (_src)->flag[5];   \
        (_dst)->flag[6] = (_src)->flag[6];   \
        (_dst)->flag[7] = (_src)->flag[7];   \
    }                                        \
    MACRO_STOP

// GUESSED NAME
#define rtSkinSplitBoneFlagAnd(_dst, _a, _b)              \
    MACRO_START                                           \
    {                                                     \
        (_dst)->flag[0] = (_a)->flag[0] & (_b)->flag[0];  \
        (_dst)->flag[1] = (_a)->flag[1] & (_b)->flag[1];  \
        (_dst)->flag[2] = (_a)->flag[2] & (_b)->flag[2];  \
        (_dst)->flag[3] = (_a)->flag[3] & (_b)->flag[3];  \
        (_dst)->flag[4] = (_a)->flag[4] & (_b)->flag[4];  \
        (_dst)->flag[5] = (_a)->flag[5] & (_b)->flag[5];  \
        (_dst)->flag[6] = (_a)->flag[6] & (_b)->flag[6];  \
        (_dst)->flag[7] = (_a)->flag[7] & (_b)->flag[7];  \
    }                                                     \
    MACRO_STOP

// GUESSED NAME
#define rtSkinSplitBoneFlagOr(_dst, _a, _b)               \
    MACRO_START                                           \
    {                                                     \
        (_dst)->flag[0] = (_a)->flag[0] | (_b)->flag[0];  \
        (_dst)->flag[1] = (_a)->flag[1] | (_b)->flag[1];  \
        (_dst)->flag[2] = (_a)->flag[2] | (_b)->flag[2];  \
        (_dst)->flag[3] = (_a)->flag[3] | (_b)->flag[3];  \
        (_dst)->flag[4] = (_a)->flag[4] | (_b)->flag[4];  \
        (_dst)->flag[5] = (_a)->flag[5] | (_b)->flag[5];  \
        (_dst)->flag[6] = (_a)->flag[6] | (_b)->flag[6];  \
        (_dst)->flag[7] = (_a)->flag[7] | (_b)->flag[7];  \
    }                                                     \
    MACRO_STOP

// GUESSED NAME
#define rtSkinSplitBoneFlagTest(_a, _b)  \
    (((_a)->flag[0] & (_b)->flag[0]) ||  \
     ((_a)->flag[1] & (_b)->flag[1]) ||  \
     ((_a)->flag[2] & (_b)->flag[2]) ||  \
     ((_a)->flag[3] & (_b)->flag[3]) ||  \
     ((_a)->flag[4] & (_b)->flag[4]) ||  \
     ((_a)->flag[5] & (_b)->flag[5]) ||  \
     ((_a)->flag[6] & (_b)->flag[6]) ||  \
     ((_a)->flag[7] & (_b)->flag[7]))

// GUESSED NAME
#define rtSkinSplitBoneFlagAny(_boneFlag)  \
    (((_boneFlag)->flag[0] != 0) ||        \
     ((_boneFlag)->flag[1] != 0) ||        \
     ((_boneFlag)->flag[2] != 0) ||        \
     ((_boneFlag)->flag[3] != 0) ||        \
     ((_boneFlag)->flag[4] != 0) ||        \
     ((_boneFlag)->flag[5] != 0) ||        \
     ((_boneFlag)->flag[6] != 0) ||        \
     ((_boneFlag)->flag[7] != 0))

// GUESSED NAME
#define rtSkinSplitBoneFlagSetBone(_boneFlag, _bone) \
    ((_boneFlag)->flag[(_bone) >> 5] |= (1 << ((_bone) & 0x1F)))

// GUESSED NAME
#define rtSkinSplitBoneFlagClearBone(_boneFlag, _bone) \
    ((_boneFlag)->flag[(_bone) >> 5] &= ~(1 << ((_bone) & 0x1F)))

// GUESSED NAME
#define rtSkinSplitBoneFlagHasBone(_boneFlag, _bone) \
    ((_boneFlag)->flag[(_bone) >> 5] & (1 << ((_bone) & 0x1F)))

// GUESSED NAME
#define rtSkinSplitBoneFlagCount(_boneFlag, _count)                                         \
    MACRO_START                                                                             \
    {                                                                                       \
        RwUInt32 _i;                                                                        \
                                                                                            \
        (_count) = 0;                                                                       \
        for (_i = 0; _i < 8; _i++)                                                          \
        {                                                                                   \
            (_count) += _rtSkinSplitBitTable[(_boneFlag)->flag[_i] & 0x0000000F] +          \
                        _rtSkinSplitBitTable[((_boneFlag)->flag[_i] & 0x000000F0) >> 4] +   \
                        _rtSkinSplitBitTable[((_boneFlag)->flag[_i] & 0x00000F00) >> 8] +   \
                        _rtSkinSplitBitTable[((_boneFlag)->flag[_i] & 0x0000F000) >> 12] +  \
                        _rtSkinSplitBitTable[((_boneFlag)->flag[_i] & 0x000F0000) >> 16] +  \
                        _rtSkinSplitBitTable[((_boneFlag)->flag[_i] & 0x00F00000) >> 20] +  \
                        _rtSkinSplitBitTable[((_boneFlag)->flag[_i] & 0x0F000000) >> 24] +  \
                        _rtSkinSplitBitTable[((_boneFlag)->flag[_i] & 0xF0000000) >> 28];   \
        }                                                                                   \
    }                                                                                       \
    MACRO_STOP

#ifdef __cplusplus
extern "C" {
#endif

rtSkinSplitGeomStat* _rtSkinSplitGeomGetStat(rtSkinSplitGeomStat* geomStat);
rtSkinSplitGeomStat* _rtSkinSplitHierarchyGetChildFlag(rtSkinSplitGeomStat* geomStat, RpHAnimHierarchy* hierarchy, RwUInt32 currBone, RwUInt32* subHierarchyCount, rtSkinSplitBoneFlag* subHierarchyFlag);
rtSkinSplitMatTriList* _rtSkinSplitMatTriListAddTriByMat(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList, RpMaterial* mat, RwUInt32 matIdx);
rtSkinSplitMatTriList* _rtSkinSplitMatTriListCreate(RwUInt32 count);
RwBool _rtSkinSplitMatTriListDestroy(rtSkinSplitMatTriList* matTriList);
rtSkinSplitMatTriList* _rtSkinSplitMatTriListGetBoneFlag(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList);
rtSkinSplitGeomStat* _rtSkinSplitMatTriListGetBoneLockFlag(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList);
rtSkinSplitMatTriList* _rtSkinSplitMatTriListPop(rtSkinSplitMatTriList* triListHead, rtSkinSplitMatTriList** triListPtr);
rtSkinSplitMatTriList* _rtSkinSplitMatTriListPush(rtSkinSplitMatTriList* triListHead, rtSkinSplitMatTriList* triList);
rtSkinSplitGeomStat* _rtSkinSplitMatTriListRemapBoneIndex(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriListHead);
rtSkinSplitMatTriList* _rtSkinSplitMatTriListSplit(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList, RwUInt32 boneLimit);
RwInt32 _rtSkinSplitMeshSplitSimple(rtSkinSplitGeomStat* geomStat, rtSkinSplitMatTriList* matTriList, RwUInt32 boneLimit, rtSkinSplitBoneFlag* boneExcludeFlag);
RwBool _rtSkinSplitTriClassify(rtSkinSplitGeomStat* geomStat, RpTriangle* tri, rtSkinSplitBoneFlag* boneFlag);

#ifdef __cplusplus
}
#endif

#endif
