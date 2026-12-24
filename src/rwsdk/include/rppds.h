#ifndef RPPDS_H
#define RPPDS_H

#include "rpworld.h"

typedef struct RpPDSPipeDefinition RpPDSPipeDefinition;
typedef struct RpPDSRegister RpPDSRegister;
typedef struct RpPDSSkyMatCluster RpPDSSkyMatCluster;
typedef struct RpPDSSkyMatPrimitive RpPDSSkyMatPrimitive;
typedef struct RpPDSSkyMatTemplate RpPDSSkyMatTemplate;
typedef struct RpPDSSkyObjTemplate RpPDSSkyObjTemplate;
typedef struct RpPDSSkyVU1CodeTemplate RpPDSSkyVU1CodeTemplate;
typedef struct RxPS2AllPipeData RxPS2AllPipeData;

typedef RpPDSSkyMatTemplate RpPDSMatTemplate;
typedef RpPDSSkyObjTemplate RpPDSObjTemplate;

typedef RwBool (*RxPipelineNodePS2AllObjectSetupCallBack)(RxPS2AllPipeData* ps2AllPipeData, RwMatrix** transform);
typedef RwBool (*RxPipelineNodePS2AllObjectFinalizeCallBack)(RxPS2AllPipeData* ps2AllPipeData);
typedef RwBool (*RxPipelineNodePS2AllMatMeshInstanceTestCallBack)(RxPS2AllPipeData* ps2AllPipeData);
typedef RwResEntry* (*RxPipelineNodePS2AllMatResEntryAllocCallBack)(RxPS2AllPipeData* ps2AllPipeData, RwResEntry** repEntry, RwUInt32 size, RwResEntryDestroyNotify destroyNotify);
typedef RwBool (*RxPipelineNodePS2AllMatInstanceCallBack)(RxPS2AllPipeData* ps2AllPipeData, void** clusterData, RwUInt32 numClusters);
typedef RwBool (*RxPipelineNodePS2AllMatBridgeCallBack)(RxPS2AllPipeData* ps2AllPipeData);
typedef RwBool (*RxPipelineNodePS2AllMatPostMeshCallBack)(RxPS2AllPipeData* ps2AllPipeData);

enum RpPDSPipeType
{
    rpNAPDSPIPETYPE,
    rpPDSMATPIPE,
    rpPDSOBJPIPE,
    rpPDSPIPETYPEFORCEENUMSIZEINT = 0x7FFFFFFF
};
typedef enum RpPDSPipeType RpPDSPipeType;

enum RpPDSPipeID
{
    rpNAPDSPIPEID,
    rwPDS_G3_Generic_MatPipeID,
    rwPDS_G3_Generic_AtmPipeID,
    rwPDS_G3_Generic_SctPipeID,
    rwPDS_G3_Im3D_TriPipeID,
    rwPDS_G3_Im3D_SegPipeID,
    rwPDS_G3_Im3D_TriObjPipeID,
    rwPDS_G3_Im3D_SegObjPipeID,
    rwPDS_G3_Generic_GrpMatPipeID = 0x1001,
    rwPDS_G3_Generic_GrpAtmPipeID,
    rwPDS_G3_Generic_GrpSctPipeID,
    rwPDS_G3_Skin_MatPipeID = 0x10001,
    rwPDS_G3_Skin_AtmPipeID,
    rwPDS_G3_Emb_MatPipeID,
    rwPDS_G3_Gem_MatPipeID,
    rwPDS_G3_Bem_MatPipeID,
    rwPDS_G3_Dup_MatPipeID,
    rwPDS_G3_Toon_MatPipeID,
    rwPDS_G3_SkinEmb_MatPipeID,
    rwPDS_G3_SkinGem_MatPipeID,
    rwPDS_G3_SkinBem_MatPipeID,
    rwPDS_G3_SkinDup_MatPipeID,
    rwPDS_G3_SkinToon_MatPipeID,
    rwPDS_G2_BPatch_AtmPipeID,
    rwPDS_G2_BPatch_MatPipeID,
    rwPDS_G2_SkinBPatch_AtmPipeID,
    rwPDS_G2_SkinBPatch_MatPipeID,
    rwPDS_G2_EmbBPatch_MatPipeID,
    rwPDS_G2_GemBPatch_MatPipeID,
    rwPDS_G2_BemBPatch_MatPipeID,
    rwPDS_G2_DupBPatch_MatPipeID,
    rwPDS_G2_SkinEmbBPatch_MatPipeID,
    rwPDS_G2_SkinGemBPatch_MatPipeID,
    rwPDS_G2_SkinBemBPatch_MatPipeID,
    rwPDS_G2_SkinDupBPatch_MatPipeID,
    rwPDS_G3_2DStroke_MatPipeID,
    rwPDS_G3_2DStroke_ObjPipeID,
    rwPDS_G3_2DFont_MatPipeID,
    rwPDS_G3_2DFont_ObjPipeID,
    rwPDS_G3_2DFill_MatPipeID,
    rwPDS_G3_2DFill_ObjPipeID,
    rwPDS_G3_SkSpt_AtmPipeID,
    rwPDS_G3_SkSpt_MatPipeID,
    rwPDS_G3_SkSptEmb_MatPipeID,
    rwPDS_G3_SkSptGem_MatPipeID,
    rwPDS_G3_SkSptBem_MatPipeID,
    rwPDS_G3_SkSptDup_MatPipeID,
    rwPDS_G3_SkSptToon_MatPipeID,
    rwPDS_G3_Uva_MatPipeID,
    rwPDS_G3_DupUva_MatPipeID,
    rwPDS_G3_SkinUva_MatPipeID,
    rwPDS_G3_SkinDupUva_MatPipeID,
    rwPDS_G3_SkSptUva_MatPipeID,
    rwPDS_G3_SkSptDupUva_MatPipeID,
    rwPDS_G3_Prj_MatPipeID,
    rwPDS_G3_SkinPrj_MatPipeID,
    rwPDS_G3_DMorph_MatPipeID,
    rwPDS_G3_Skin_GrpMatPipeID = 0x11001,
    rwPDS_G3_Skin_GrpAtmPipeID,
    rwPDS_G2_DarkMaps_GrpMatPipeID,
    rwPDS_G2_DarkMaps_GrpAtmPipeID,
    rwPDS_G2_DarkMaps_GrpSctPipeID,
    rwPDS_G3_Toon_GrpMatPipeID,
    rwPDS_G3_Toon_GrpAtmPipeID,
    rwPDS_G3_Toon_GrpSctPipeID,
    rwPDS_G3_SkinToon_GrpMatPipeID,
    rwPDS_G3_SkinToon_GrpAtmPipeID,
    rwPDS_G3_MatfxUV1_GrpMatPipeID,
    rwPDS_G3_MatfxUV2_GrpMatPipeID,
    rwPDS_G3_MatfxUV1_GrpAtmPipeID,
    rwPDS_G3_MatfxUV2_GrpAtmPipeID,
    rwPDS_G3_MatfxUV1_GrpSctPipeID,
    rwPDS_G3_MatfxUV2_GrpSctPipeID,
    rwPDS_G3_SkinfxUV1_GrpMatPipeID,
    rwPDS_G3_SkinfxUV2_GrpMatPipeID,
    rwPDS_G3_SkinfxUV1_GrpAtmPipeID,
    rwPDS_G3_SkinfxUV2_GrpAtmPipeID,
    rwPDS_G2_BPatch_GrpAtmPipeID,
    rwPDS_G2_BPatch_GrpMatPipeID,
    rwPDS_G2_SkinBPatch_GrpAtmPipeID,
    rwPDS_G2_SkinBPatch_GrpMatPipeID,
    rwPDS_G2_MatfxUV1BPatch_GrpMatPipeID,
    rwPDS_G2_MatfxUV2BPatch_GrpMatPipeID,
    rwPDS_G2_MatfxUV1BPatch_GrpAtmPipeID,
    rwPDS_G2_MatfxUV2BPatch_GrpAtmPipeID,
    rwPDS_G2_SkinfxUV1BPatch_GrpMatPipeID,
    rwPDS_G2_SkinfxUV2BPatch_GrpMatPipeID,
    rwPDS_G2_SkinfxUV1BPatch_GrpAtmPipeID,
    rwPDS_G2_SkinfxUV2BPatch_GrpAtmPipeID,
    rwPDS_VCL_Uva_MatPipeID = 0x12000,
    rwPDS_VCL_DupUva_MatPipeID,
    rwPDS_VCL_SkinUva_MatPipeID,
    rwPDS_VCL_SkinDupUva_MatPipeID,
    rwPDS_VCL_Prj_MatPipeID,
    rwPDS_VCL_SkinPrj_MatPipeID,
    rwPDS_G3x_Generic_AtmPipeID = 0x50001,
    rwPDS_G3x_APL_MatPipeID,
    rwPDS_G3x_ADL_MatPipeID,
    rwPDS_G3x_A4D_MatPipeID,
    rwPDS_G3x_APLDup_MatPipeID,
    rwPDS_G3x_ADLDup_MatPipeID,
    rwPDS_G3x_A4DDup_MatPipeID,
    rwPDS_G3x_APLGem_MatPipeID,
    rwPDS_G3x_ADLGem_MatPipeID,
    rwPDS_G3x_A4DGem_MatPipeID,
    rwPDS_G3x_Skin_AtmPipeID,
    rwPDS_G3x_APLSkin_MatPipeID,
    rwPDS_G3x_ADLSkin_MatPipeID,
    rwPDS_G3x_A4DSkin_MatPipeID,
    rwPDS_G3x_APLSkinDup_MatPipeID,
    rwPDS_G3x_ADLSkinDup_MatPipeID,
    rwPDS_G3x_A4DSkinDup_MatPipeID,
    rwPDS_G3x_APLSkinGem_MatPipeID,
    rwPDS_G3x_ADLSkinGem_MatPipeID,
    rwPDS_G3x_A4DSkinGem_MatPipeID,
    rwPDS_G3x_ADLClone_MatPipeID,
    rwPDS_G3x_ADLClone_AtmPipeID,
    rwPDS_G3x_OPLClone_MatPipeID,
    rwPDS_G3x_OPLClone_AtmPipeID,
    rwPDS_G3x_Team_MatPipeID,
    rwPDS_G3x_DupTeam_MatPipeID,
    rwPDS_G3x_GemTeam_MatPipeID,
    rwPDS_G3x_SkinTeam_MatPipeID,
    rwPDS_G3x_SkinDupTeam_MatPipeID,
    rwPDS_G3x_SkinGemTeam_MatPipeID,
    rwPDS_G3x_Team_AtmPipeID,
    rwPDS_G3x_SkinTeam_AtmPipeID,
    rwPDS_G3x_APLUva_MatPipeID,
    rwPDS_G3x_ADLUva_MatPipeID,
    rwPDS_G3x_A4DUva_MatPipeID,
    rwPDS_G3x_APLDupUva_MatPipeID,
    rwPDS_G3x_ADLDupUva_MatPipeID,
    rwPDS_G3x_A4DDupUva_MatPipeID,
    rwPDS_G3x_APLSkinUva_MatPipeID,
    rwPDS_G3x_ADLSkinUva_MatPipeID,
    rwPDS_G3x_A4DSkinUva_MatPipeID,
    rwPDS_G3x_APLSkDupUva_MatPipeID,
    rwPDS_G3x_ADLSkDupUva_MatPipeID,
    rwPDS_G3x_A4DSkDupUva_MatPipeID,
    rwPDS_G3xd_APL_MatPipeID,
    rwPDS_G3xd_ADL_MatPipeID,
    rwPDS_G3xd_A4D_MatPipeID,
    rwPDS_G3xd_APLDup_MatPipeID,
    rwPDS_G3xd_ADLDup_MatPipeID,
    rwPDS_G3xd_A4DDup_MatPipeID,
    rwPDS_G3xd_APLGem_MatPipeID,
    rwPDS_G3xd_ADLGem_MatPipeID,
    rwPDS_G3xd_A4DGem_MatPipeID,
    rwPDS_G3xd_APLUva_MatPipeID,
    rwPDS_G3xd_ADLUva_MatPipeID,
    rwPDS_G3xd_A4DUva_MatPipeID,
    rwPDS_G3xd_APLDupUva_MatPipeID,
    rwPDS_G3xd_ADLDupUva_MatPipeID,
    rwPDS_G3xd_A4DDupUva_MatPipeID,
    rwPDS_G3xd_APLSkin_MatPipeID,
    rwPDS_G3xd_ADLSkin_MatPipeID,
    rwPDS_G3xd_A4DSkin_MatPipeID,
    rwPDS_G3xd_APLSkinDup_MatPipeID,
    rwPDS_G3xd_ADLSkinDup_MatPipeID,
    rwPDS_G3xd_A4DSkinDup_MatPipeID,
    rwPDS_G3xd_APLSkinGem_MatPipeID,
    rwPDS_G3xd_ADLSkinGem_MatPipeID,
    rwPDS_G3xd_A4DSkinGem_MatPipeID,
    rwPDS_G3xd_APLSkinUva_MatPipeID,
    rwPDS_G3xd_ADLSkinUva_MatPipeID,
    rwPDS_G3xd_A4DSkinUva_MatPipeID,
    rwPDS_G3xd_APLSkDupUva_MatPipeID,
    rwPDS_G3xd_ADLSkDupUva_MatPipeID,
    rwPDS_G3xd_A4DSkDupUva_MatPipeID,
    rwPDS_G3x_SkinShd_AtmPipeID,
    rwPDS_G3x_SkinShd_MatPipeID,
    rwPDS_G3x_ADLDMorph_MatPipeID = 0x1004D,
    rwPDS_G3x_APLDMorph_MatPipeID,
    rwPDS_G3x_A4DDMorph_MatPipeID,
    rwPDS_VCL_Generic_AtmPipeID = 0x51000,
    rwPDS_VCL_ADLDot3_MatPipeID,
    rwPDS_VCL_APLDot3_MatPipeID,
    rwPDS_VCL_ADLSpec_MatPipeID,
    rwPDS_VCL_APLSpec_MatPipeID,
    rwPDS_VCL_Skin_AtmPipeID,
    rwPDS_VCL_ADLSkinDot3_MatPipeID,
    rwPDS_VCL_APLSkinDot3_MatPipeID,
    rwPDS_VCL_ADLSkinSpec_MatPipeID,
    rwPDS_VCL_APLSkinSpec_MatPipeID,
    rpPDSMAXPIPEID,
    rpPDSPIPEIDFORCEENUMSIZEINT = 0x7FFFFFFF
};
typedef enum RpPDSPipeID RpPDSPipeID;

struct RpPDSSkyVU1CodeTemplate
{
    void** array;
    RwUInt32 slots;
};

struct RpPDSSkyMatCluster
{
    RxClusterDefinition* definition;
    RwUInt32 type;
};

struct RpPDSSkyMatPrimitive
{
    RwPrimitiveType type;
    RwInt32 clusterStride;
    RwInt32 vertexCount;
    RwInt32 primCount;
    RwInt32 vifOffset;
};

struct RpPDSSkyMatTemplate
{
    RwUInt32 pluginId;
    RwUInt32 pluginData;
    RpPDSSkyMatCluster clusters[10];
    RpPDSSkyMatPrimitive primitive;
    RpPDSSkyVU1CodeTemplate* vu1code;
    RxPipelineNodePS2AllMatMeshInstanceTestCallBack meshInstanceTestCallBack;
    RxPipelineNodePS2AllMatResEntryAllocCallBack resEntryAllocCallBack;
    RxPipelineNodePS2AllMatInstanceCallBack instanceCallBack;
    RxPipelineNodePS2AllMatBridgeCallBack bridgeCallBack;
    RxPipelineNodePS2AllMatPostMeshCallBack postMeshCallBack;
};

struct RpPDSSkyObjTemplate
{
    RwUInt32 pluginId;
    RwUInt32 pluginData;
    RxPipelineNodePS2AllObjectSetupCallBack objectSetupCallBack;
    RxPipelineNodePS2AllObjectFinalizeCallBack objectFinalizeCallBack;
    RxPipeline* matGroup;
};

struct RpPDSPipeDefinition
{
    union
    {
        void* ptr;
        RpPDSMatTemplate* mat;
        RpPDSObjTemplate* obj;
    };
};

struct RpPDSRegister
{
    RpPDSPipeDefinition def;
    RpPDSPipeID attachId;
    RpPDSPipeID id;
    RpPDSPipeType type;
    RxPipeline* pipe;
};

#define RpPDSRegisterMatPipe(_definition, _id)                \
    MACRO_START                                               \
    {                                                         \
        RpPDSRegister _matPipe;                               \
        _matPipe.def.mat = (RpPDSMatTemplate*)(_definition);  \
        _matPipe.id = (RpPDSPipeID)(_id);                     \
        _matPipe.type = rpPDSMATPIPE;                         \
        _matPipe.attachId = rpNAPDSPIPEID;                    \
        _matPipe.pipe = (RxPipeline*)NULL;                    \
        RpPDSRegisterPipe(&_matPipe);                         \
    }                                                         \
    MACRO_STOP

#define rwPDS_VCL_Prj_MatPipeRegister() RpPDSRegisterMatPipe(&rwPDS_VCL_Prj_MatPipe, rwPDS_VCL_Prj_MatPipeID)
#define rwPDS_VCL_SkinPrj_MatPipeRegister() RpPDSRegisterMatPipe(&rwPDS_VCL_SkinPrj_MatPipe, rwPDS_VCL_SkinPrj_MatPipeID)

#ifdef __cplusplus
extern "C" {
#endif

extern RpPDSSkyMatTemplate rwPDS_VCL_Prj_MatPipe;
extern RpPDSSkyMatTemplate rwPDS_VCL_SkinPrj_MatPipe;

RpPDSRegister* RpPDSRegisterPipe(RpPDSRegister* pipe);
RxPipeline* RpPDSGetPipe(RpPDSPipeID id);

#ifdef __cplusplus
}
#endif

#endif
