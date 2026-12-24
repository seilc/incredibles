#ifndef XMODEL_H
#define XMODEL_H

#include "iModel.h"
#include "xAnim.h"
#include "xModelBucket.h"

#include <rwcore.h>
#include <rpworld.h>

struct xSurface;
struct xModelPool;
struct xSphere;
struct xLightKit;
template <class T> struct basic_rect;

// xModelInstance::Flags
enum
{
    // GUESSED NAMES, except ModelInstance_ChildTransform
    ModelInstance_Render = 0x1,
    ModelInstance_Eval = 0x2,
    ModelInstance_UpdateAnim = 0x4,
    ModelInstance_ShareSkeleton = 0x8,
    ModelInstance_RemapSkeleton = 0x10,
    ModelInstance_AttachToBone = 0x20,
    ModelInstance_ChildTransform = 0x40,
    ModelInstance_Morph = 0x80,
    ModelInstance_ChooseTransition = 0x100,
    ModelInstance_NoRender = 0x400,
    ModelInstance_AnimColl = 0x800,
    ModelInstance_AnimCollValid = 0x1000,
    ModelInstance_NoMatrices = 0x2000,
    ModelInstance_ExternalColor = 0x4000
};

struct xModelInstance
{
    xModelInstance* Next;
    xModelInstance* Parent;
    xModelPool* Pool;
    xAnimPlay* Anim;
    RpAtomic* Data;
    xModelPipe Pipe;
    U8 InFrustum;
    U8 TrueClip;
    S8 sortBias;
    U8 modelpad;
    F32 RedMultiplier;
    F32 GreenMultiplier;
    F32 BlueMultiplier;
    F32 Alpha;
    F32 FadeStart;
    F32 FadeEnd;
    xSurface* Surf;
    xModelBucket** Bucket;
    xModelInstance* BucketNext;
    xLightKit* LightKit;
    void* Object;
    U16 Flags;
    U8 BoneCount;
    U8 BoneIndex;
    U8* BoneRemap;
    RwMatrix* Mat;
    xVec3 Scale;
    xBox animBound;
    xBox combinedAnimBound;
    U32 modelID;
    U32 shadowID;
#if PS2
    RpAtomic* shadowmapAtomic;
#endif
    struct
    {
        xVec3* verts;
    } anim_coll;
};

struct xModelPool
{
    xModelPool* Next;
    U32 NumMatrices;
    xModelInstance* List;
};

struct xModelPipeTable
{
    U32 ModelHashID;
    U32 SubObjectBits;
    xModelPipe Pipe;
};

struct xModelPipeLookup
{
    RpAtomic* model;
    xModelPipe Pipe;
};

extern S32 xModelPipeNumTables;
extern S32 xModelPipeCount[];
extern xModelPipeTable* xModelPipeData[];
extern S32 xModelLookupCount;
extern xModelPipeLookup* xModelLookupList;
extern S32 xModelInstStaticAlloc;
extern xModelPipe modelDefaultPipe;

struct xModelTag
{
    xVec3 v;
    U32 matidx;
    F32 wt[4];
};

xModelPipe xModelGetPipe(RpAtomic* model);
void xModelInit();
void xModelInitOnce();
void xModelPoolInit(U32 count, U32 numMatrices);
bool xModelInstanceAvailable(S32 bones, S32 need);
xModelInstance* xModelInstanceAllocReuse(RpAtomic* data, void* object, U16 flags, U8 boneIndex, U8* boneRemap, xModelInstance* reuse_instance);
void xModelInstanceFree(xModelInstance* modelInst);
void xModelInstanceAttach(xModelInstance* inst, xModelInstance* parent);
void xModelUpdate(xModelInstance* modelInst, F32 timeDelta);
void xModelEvalSingle(xModelInstance* modelInst, xBox* combinedAnimBound);
void xModelEval(xModelInstance* modelInst);
void xModelRenderSingle(xModelInstance* modelInst);
void xModelRender(xModelInstance* modelInst);
void xModelRender2D(const xModelInstance& model, const basic_rect<F32>& r, const xVec3& from, const xVec3& to);
void xModel_SceneEnter(RpWorld* world);
void xModel_SceneExit(RpWorld* world);

extern RpMorphTarget anim_coll_old_mt;

void xModelAnimCollStart(xModelInstance& m);
void xModelAnimCollRefresh(const xModelInstance& cm);
void xModelGetBoneLocation(xVec3& loc, const xModelInstance& model, size_t index);
void xModelGetBoneMat(xMat3x3& mat, const xModelInstance& model, size_t index);
void xModelGetBoneMat(xMat4x3& mat, const xModelInstance& model, size_t index);
void xModelGetBoneLocationScaled(xVec3& loc, const xModelInstance& model, size_t index);
void xModelGetBoneMatScaled(xMat4x3& mat, const xModelInstance& model, size_t index);
S32 xModelSphereCull(xSphere* sphere);
S32 xModelSphereCullPlusShadow(xSphere* sphere, xVec3* shadowVec, S32* shadowOutside);
S32 xModelBoxCull(xBox* box);
S32 xModelBoxCullPlusShadow(xBox* box, xVec3* shadowVec, S32* shadowOutside);
S32 xModelCullGroup(xModelInstance* minst);
S32 xModelCullGroupPlusShadow(xModelInstance* minst, F32 shadowDepth, S32* shadowOutside);
S32 xModelCullSingle(xModelInstance* minst);
void xModelSetLightKit(xModelInstance* minst, xLightKit* lightKit);
void xModelCloneAtomic(RpAtomic** out, S32 out_size, RpAtomic* in);
RpAtomic* xModelFindAtomic(U32 id, U32* actual_id = NULL);

inline xMat4x3* xModelGetFrame(xModelInstance* model)
{
    return (xMat4x3*)model->Mat;
}
inline void xModelSetFrame(xModelInstance* model, const xMat4x3* frame)
{
    xMat4x3Copy((xMat4x3*)model->Mat, frame);
}
inline xSphere* xModelGetLocalSBound(xModelInstance* model)
{
    return (xSphere*)RpAtomicGetBoundingSphere(model->Data);
}

inline void xModelAnimCollStop(xModelInstance& m) { m.Flags &= (U16)~(ModelInstance_AnimColl | ModelInstance_AnimCollValid); }

inline bool xModelAnimCollDirty(const xModelInstance& m)
{
    return (m.Flags & (ModelInstance_AnimColl | ModelInstance_AnimCollValid)) == ModelInstance_AnimColl;
}

inline void xModelAnimCollApply(const xModelInstance& cm)
{
    xModelInstance& m = (xModelInstance&)cm;
    if (xModelAnimCollDirty(m)) xModelAnimCollRefresh(m);
    RpGeometry* geom = RpAtomicGetGeometry(m.Data);
    RpMorphTarget* mt = RpGeometryGetMorphTarget(geom, 0);

    anim_coll_old_mt.verts = mt->verts;
    mt->verts = (RwV3d*)m.anim_coll.verts;
}

inline void xModelAnimCollRestore(const xModelInstance& cm)
{
    xModelInstance& m = (xModelInstance&)cm;
    RpGeometry* geom = RpAtomicGetGeometry(m.Data);
    RpMorphTarget* mt = RpGeometryGetMorphTarget(geom, 0);
    mt->verts = anim_coll_old_mt.verts;
}

inline xModelInstance* xModelInstanceAlloc(RpAtomic* data, void* object, U16 flags, U8 boneIndex = 0, U8* boneRemap = NULL)
{
    return xModelInstanceAllocReuse(data, object, flags, boneIndex, boneRemap, NULL);
}

inline void xModelSetMaterialAlpha(xModelInstance* modelInst, U8 alpha)
{
    iModelSetMaterialAlpha(modelInst->Data, alpha);
}

inline void xModelMaterialMul(xModelInstance* modelInst, F32 rm, F32 gm, F32 bm)
{
    iModelMaterialMul(modelInst->Data, rm, gm, bm);
}

inline void xModelResetMaterial(xModelInstance* modelInst)
{
    iModelResetMaterial(modelInst->Data);
}

inline U32 xModelTagSetup(xModelTag* tag, const xModelInstance* model, const xVec3* pos)
{
    return iModelTagSetup(tag, model->Data, pos->x, pos->y, pos->z);
}

inline void xModelTagEval(xModelInstance* model, const xModelTag* tag, xVec3* dest)
{
    iModelTagEval(model->Data, tag, model->Mat, dest);
}

extern S32 xModelBucketEnabled;

#endif
