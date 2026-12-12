#include "xCommon.h"
#include "iWater.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "xFX.h"
#include "xLightKit.h"
#include "xMath.h"
#include "xModel.h"
#include "xShadow.h"
#include "xstransvc.h"
#include "xutil.h"
#include "xVec3.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iModel.h"
#include "zHashes.h"
#include "zBase.h"
#include "zEntSimpleObj.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zScene.h"
#include "zWater.h"
#include "water/fxembm.h"
#include "water/texconv.h"
#include "water/textures.h"

#include <rwcore.h>
#include <rpworld.h>
#include <rpmatfx.h>

#define WATER_PRESET(width, shininess, height)  \
{                                               \
    BumpWidth = (width);                        \
    Shininess = (shininess);                    \
    BumpHeight = (height);                      \
}

#if IN_JUL19
// GUESSED NAMES
struct water_model
{
    U32 modelID;
    U32 unk;
};
#endif

struct bump_layer
{
    F32 u;
    F32 v;
    F32 us;
    F32 vs;
    F32 scale;
    U8 alpha;
    U8 pad[3];
};

S32 gGCwaterDisable;
RpLight* iWaterDirectionalLight;
FxParam* iWaterEMBM;
#if IN_JUL19
xTWEAKABLE F32 frameCountScale = 0.001f;
#else
xTWEAKABLE F32 frameCountScale = 0.0015f;
#endif
xTWEAKABLE S32 bump_mode = 1;
xTWEAKABLE U8 dff_alpha = 128;
xTWEAKABLE S32 override_width = TRUE;
xTWEAKABLE F32 yscale = 1.0f;
xTWEAKABLE bump_layer bump_layers[4] = {
#if IN_JUL19
    { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0x80 },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0x80 },
    { 0.25f, 0.1f, 1.0f, -1.0f, 2.0f, 0x80 },
    { 0.69f, 0.47f, 1.0f, 1.0f, 2.0f, 0x80 },
#elif IN_SEP12 || IN_SEP13
    { 0.0f, 0.0f, 1.0f, 0.0f, 0.25f, 0x60 },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0x40 },
    { 0.25f, 0.1f, 1.0f, -1.0f, 1.5f, 0x20 },
    { 0.69f, 0.47f, 1.0f, 1.0f, 3.0f, 0x40 },
#else
    { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0x60 },
    { 0.0f, 0.0f, 0.0f, 1.0f, 2.0f, 0x40 },
    { 0.25f, 0.1f, 1.0f, -1.0f, 3.0f, 0x20 },
    { 0.69f, 0.47f, 1.0f, 1.0f, 4.0f, 0x40 },
#endif
};
xTWEAKABLE S32 num_bump_layers = 4;
static RwTexture* bumpTex;
static RwRaster* bumpRaster;

static RpLight* CreateDirectionalLight()
{
    RpLight* light = RpLightCreate(rpLIGHTDIRECTIONAL);
    if (light) {
        RwFrame* frame = RwFrameCreate();
        if (frame) {
            RwRGBAReal color;

            color.red = color.green = color.blue = 1.0f;
            color.alpha = 1.0f;

            RpLightSetColor(light, &color);
            RpLightSetFrame(light, frame);

            return light;
        }

        RpLightDestroy(light);
    }

    return NULL;
}

static RwCamera* saveCamera;
static RwCamera* bumpCamera;
static RwCamera* clonedShadowCamera;

static void iWaterBumpGenRenderLayer(RwCamera* camera, RwTexture* texture, F32 u, F32 v, U8 alpha, F32 scale)
{
    RwIm2DVertex vx[4];
    F32 crw, crh;
    RwRaster* camRas;
    F32 recipZ;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)RwTextureGetRaster(texture));

    camRas = RwCameraGetRaster(camera);
    crw = RwRasterGetWidth(camRas);
    crh = RwRasterGetHeight(camRas);

    recipZ = 1.0f / RwCameraGetNearClipPlane(camera);

    RwIm2DVertexSetScreenX(&vx[0], 0.0f);
    RwIm2DVertexSetScreenY(&vx[0], 0.0f);
    RwIm2DVertexSetScreenZ(&vx[0], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&vx[0], recipZ);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
    RwIm2DVertexSetIntRGBA(&vx[0], 255, 255, 255, alpha);
#else
    RwIm2DVertexSetIntRGBA(&vx[0], alpha, alpha, alpha, 255);
#endif
    RwIm2DVertexSetU(&vx[0], u, recipZ);
    RwIm2DVertexSetV(&vx[0], v, recipZ);

    RwIm2DVertexSetScreenX(&vx[1], 0.0f);
    RwIm2DVertexSetScreenY(&vx[1], crh);
    RwIm2DVertexSetScreenZ(&vx[1], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&vx[1], recipZ);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
    RwIm2DVertexSetIntRGBA(&vx[1], 255, 255, 255, alpha);
#else
    RwIm2DVertexSetIntRGBA(&vx[1], alpha, alpha, alpha, 255);
#endif
    RwIm2DVertexSetU(&vx[1], u, recipZ);
    RwIm2DVertexSetV(&vx[1], v + scale, recipZ);

    RwIm2DVertexSetScreenX(&vx[2], crw);
    RwIm2DVertexSetScreenY(&vx[2], 0.0f);
    RwIm2DVertexSetScreenZ(&vx[2], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&vx[2], recipZ);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
    RwIm2DVertexSetIntRGBA(&vx[2], 255, 255, 255, alpha);
#else
    RwIm2DVertexSetIntRGBA(&vx[2], alpha, alpha, alpha, 255);
#endif
    RwIm2DVertexSetU(&vx[2], u + scale, recipZ);
    RwIm2DVertexSetV(&vx[2], v, recipZ);

    RwIm2DVertexSetScreenX(&vx[3], crw);
    RwIm2DVertexSetScreenY(&vx[3], crh);
    RwIm2DVertexSetScreenZ(&vx[3], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&vx[3], recipZ);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
    RwIm2DVertexSetIntRGBA(&vx[3], 255, 255, 255, alpha);
#else
    RwIm2DVertexSetIntRGBA(&vx[3], alpha, alpha, alpha, 255);
#endif
    RwIm2DVertexSetU(&vx[3], u + scale, recipZ);
    RwIm2DVertexSetV(&vx[3], v + scale, recipZ);

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vx, 4);
}

static S32 iWaterBumpGenBegin(RwCamera* bumpCamera, RwRGBA* bgColor)
{
    saveCamera = RwCameraGetCurrentCamera();
    if (saveCamera) {
        RwCameraEndUpdate(saveCamera);
    }

    if (bgColor) {
        RwCameraClear(bumpCamera, bgColor, rwCAMERACLEARIMAGE);
    }

    if (!RwCameraBeginUpdateWrapper(bumpCamera)) {
        return FALSE;
    }

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    GXSetDither(GX_FALSE);
#endif

    return TRUE;
}

static S32 iWaterUpdateEMBM(F32, S32 check);

static void iWaterBumpGenEnd()
{
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    GXSetDither(GX_TRUE);
#endif

    RwCameraEndUpdate(bumpCamera);

    RwGameCubeCameraTextureFlush(RwCameraGetRaster(bumpCamera), FALSE);
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    GXPixModeSync();
#endif

    if (saveCamera) {
        RwCameraBeginUpdateWrapper(saveCamera);
    }

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
#if !IN_JUL19
    TextureDiffBumpRGBA8(bumpTex);
#endif
#else
    iWaterUpdateEMBM(xglobals->update_dt, FALSE);
#endif
}

static RwTexture* iWaterBumpGen(RwTexture* bump, RwTexture* src)
{
    if (!bump) {
        return NULL;
    }

    F32 foo = xfmod(gFrameCount * frameCountScale, 1.0f);

    RwRGBA black = { 0, 0, 0, 255 };

    if (!clonedShadowCamera) {
        clonedShadowCamera = RwCameraClone(ShadowCamera);
        RwCameraSetRaster(clonedShadowCamera, bumpRaster);
    }

    bumpCamera = clonedShadowCamera;

    if (iWaterBumpGenBegin(bumpCamera, &black)) {
        xTWEAKABLE bump_layer* bp = bump_layers;
        for (S32 i = 0; i < num_bump_layers; i++, bp++) {
            if (bp->alpha) {
                iWaterBumpGenRenderLayer(bumpCamera, src, bp->u + bp->us * foo, bp->v + bp->vs * foo, bp->alpha, bp->scale);
            }
        }

        iWaterBumpGenEnd();
    }

    return bump;
}

void iWaterBumpGen()
{
    if (bump_mode == 1)
        iWaterBumpGen(bumpTex, iWaterBumpTex);
}

void iWaterCreateMTEffect()
{
    if (!gGCwaterDisable)
        FxOpen();
}

static xLightKit* waterLightKit;
#if !IN_JUL19
static xTWEAKABLE RwRGBAReal waterHackColor = { 1.0f, 1.0f, 1.0f, 1.0f };
#endif

static void iWaterObjectRender(xEnt* ent)
{
    if (!ent->model || !xEntIsVisible(ent)) {
        return;
    }

#if IN_JUL19
    xModelSetLightKit(ent->model, waterLightKit);
#else
    if (waterLightKit)
        xModelSetLightKit(ent->model, waterLightKit);
    ent->model->RedMultiplier = waterHackColor.red;
    ent->model->GreenMultiplier = waterHackColor.green;
    ent->model->BlueMultiplier = waterHackColor.blue;
    ent->model->Alpha = waterHackColor.alpha;
#endif

    xModelRender(ent->model);
}

#if IN_JUL19
#define MAX_WATER_OBJECTS 4 // GUESSED NAME
#else
#define MAX_WATER_OBJECTS 8 // GUESSED NAME
#endif

xEnt* waterObjects[MAX_WATER_OBJECTS];
U32 numWaterObjects;
#if IN_JUL19
U32 num_water_models = 1;
water_model water_models[] = { { HASH_gc_water, 0 } };
#endif
#if IN_JUL19 || IN_SEP12 || IN_SEP13
F32 bw_factor = 0.001f;
#endif
#if IN_JUL19
F32 waterObjectY[3] = { -1.86f, 2.2f, 6.84f };
F32 waterObjectScale = 125.0f;
static S32 sUpdateBumpTexture;
#endif
static RpAtomicCallBackRender defaultRenderCB;

static RpAtomic* iWaterAtomicRender(RpAtomic* atomic)
{
#if IN_JUL19
    if (sUpdateBumpTexture) {
        sUpdateBumpTexture = FALSE;
    }
#endif

    return defaultRenderCB(atomic);
}

#if !IN_JUL19
U32 waterTexID = HASH_water_blue_green_NJ;

#pragma push
#pragma optimization_level 0
static void iWaterObjectSetup(xEnt* ent)
{
    RpAtomic* atomic = ent->model->Data;
    RpGeometry* geom = RpAtomicGetGeometry(atomic);

    RwTexture* newtex = (RwTexture*)xSTFindAsset(waterTexID);
    if (newtex) {
        for (S32 i = 0; i < geom->matList.numMaterials; i++) {
            RpMaterial* material = geom->matList.materials[i];
            RwTexture* tex = RpMaterialGetTexture(material);
            if (tex != newtex) {
                PKRAssetTOCInfo ainfo;
                xSTRandMemToAsset(&ainfo, tex);

                RpMaterialSetTexture(material, newtex);
            }
        }
    }
}
#pragma pop
#endif

void iWaterSceneEnter(RpWorld*)
{
#if IN_JUL19
    if (!xSTFindAsset(water_models[0].modelID)) {
        gGCwaterDisable = TRUE;
        return;
    }
#else
    zScene& scene = *globals.sceneCur;
    zWaterBody* it = (zWaterBody*)scene.baseList[eBaseTypeWaterBody];
    zWaterBody* end = it + scene.baseCount[eBaseTypeWaterBody];
    numWaterObjects = 0;
    for (; it < end; ++it) {
        U32 body = it->get_bodyID();
        zEntSimpleObj* ent = (zEntSimpleObj*)zSceneFindObject(it->get_bodyID());
        OSReport("iWaterSceneEnter:  water body %08X (%s)\n", body, xSTAssetName(body));
        if (ent) {
            waterObjects[numWaterObjects] = ent;
            numWaterObjects++;
        }
    }

    if (numWaterObjects == 0) {
        gGCwaterDisable = TRUE;
        return;
    }
#endif

#if IN_JUL19
    S32 flags = rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT1555;
#else
    S32 flags = rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATAUTOMIPMAP | rwRASTERFORMATMIPMAP;
#endif

    bumpRaster = RwRasterCreate(64, 64, 32, flags);
    if (bumpRaster)
        bumpTex = RwTextureCreate(bumpRaster);

    iWaterDirectionalLight = CreateDirectionalLight();
    if (!iWaterDirectionalLight) {
        return;
    }

    iWaterCreateMTEffect();

    for (S32 i = 0; i < numWaterObjects; i++) {
#if IN_JUL19
        // BUG: indexed by the count
        xEnt* ent = waterObjects[numWaterObjects];
#else
        xEnt* ent = waterObjects[i];
#endif

        if (!ent || !ent->model || !ent->model->Mat) {
            continue;
        }

        RwMatrix newMat;
#if !IN_JUL19
        RwMatrixSetIdentity(&newMat);
#endif
        // BUG: arguments swapped (Rat: RwMatrixOrthoNormalize(&newMat, Mat))
        RwMatrixOrthoNormalize(ent->model->Mat, &newMat);
        *ent->model->Mat = newMat;

#if IN_JUL19
        RpGeometry* geom = RpAtomicGetGeometry(ent->model->Data); // GUESSED NAME
        if (geom && RpGeometryLock(geom, rpGEOMETRYLOCKVERTICES)) {
            RpMorphTarget* mt = RpGeometryGetMorphTarget(geom, 0); // GUESSED NAME
            RwV3d* vert = RpMorphTargetGetVertices(mt); // GUESSED NAME
            // BUG: vertices, not normals
            RwV3d* norm = RpMorphTargetGetVertices(mt); // GUESSED NAME

            for (i = 0; i < RpGeometryGetNumVertices(geom); i++) {
                vert->x *= waterObjectScale;
                vert->y *= waterObjectScale;
                vert->z *= waterObjectScale;
                vert++;

                norm->x = 0.0f;
                norm->y = 1.0f;
                norm->z = 0.0f;
                norm++;
            }

            RpGeometryUnlock(geom);
        }
#else
        iWaterObjectSetup(ent);
#endif
    }

    iWaterReset();

#if !IN_JUL19
    switch (globals.sceneCur->sceneID) {
    case IDTAG('N','J','0','1'):
#if IN_SEP12 || IN_SEP13
        WATER_PRESET(0.07f, 0.2f, 1.0f);
#else
        WATER_PRESET(0.105f, 0.2f, 1.0f);
#endif
        break;
    case IDTAG('N','J','0','2'):
#if IN_SEP12 || IN_SEP13
        WATER_PRESET(0.2f, 0.12f, 1.0f);
#else
        WATER_PRESET(0.3f, 0.12f, 1.0f);
#endif
        break;
    case IDTAG('H','S','0','1'):
    case IDTAG('F','T','0','4'):
    default:
#if !IN_SEP12 && !IN_SEP13
        WATER_PRESET(0.045f, 0.4f, 1.0f);
        break;
#endif
    case IDTAG('F','T','0','1'):
    case IDTAG('N','I','0','3'):
#if IN_SEP12 || IN_SEP13
        WATER_PRESET(0.03f, 0.4f, 1.0f);
#else
        WATER_PRESET(0.045f, 0.15f, 1.0f);
#endif
        break;
    }
#endif
}

void iWaterSceneExit()
{
    if (!gGCwaterDisable) {
        FxClose();
    }

    gGCwaterDisable = FALSE;
    waterLightKit = NULL;
    numWaterObjects = 0;

    if (clonedShadowCamera) {
        RwCameraDestroy(clonedShadowCamera);
        clonedShadowCamera = NULL;
        bumpCamera = NULL;
    }

    if (bumpTex) {
        RwTextureDestroy(bumpTex);
        bumpTex = NULL;
    }

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    if (iWaterDirectionalLight) {
        RwFrame* frame = RpLightGetFrame(iWaterDirectionalLight);

        if (frame) {
            RwFrameDestroy(frame);
        }

        RpLightDestroy(iWaterDirectionalLight);
        iWaterDirectionalLight = NULL;
    }
#endif
}

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
xTWEAKABLE xVec3 camscale = { 0.0f, 0.0f, 0.0f };
#endif

// GUESSED NAMES: dt
static S32 iWaterUpdateEMBM(F32 dt, S32 check)
{
    if (!check) {
#if IN_JUL19
        sUpdateBumpTexture = TRUE;
#endif

        RpMultiTexture* mt;
        RpGameCubeMTConfig* config;
        U32 rasSize;
        F32 scale;

        RwTexture* bump = NULL;
        RwTexture* env = iWaterEnvTex;
        if (bump_mode == 1) {
            bump = bumpTex;
        }

        static xTWEAKABLE F32 uvscale = 1280.0f;
        static xTWEAKABLE F32 range_scale = 1.0f;

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
        if (bump == bumpTex) {
            TextureDiffBumpRGBA8(bumpTex, range_scale);
        } else {
            TextureDiffBumpRGBA8(bump, bumpTex);
            bump = bumpTex;
        }

        if (!env || !bump)
            return FALSE;
#endif
        RwTextureSetFilterMode(bump, rwFILTERLINEARMIPLINEAR);
        RwTextureSetAddressing(bump, rwTEXTUREADDRESSWRAP);
        RwTextureSetFilterMode(env, rwFILTERLINEARMIPLINEAR);
#if IN_JUL19
        RwTextureSetAddressing(env, rwTEXTUREADDRESSCLAMP);
#else
        RwTextureSetAddressing(env, rwTEXTUREADDRESSWRAP);
#endif

        mt = RpMaterialGetMultiTexture(EMBM.material, rwID_GAMECUBE);
        config = RpGameCubeMTEffectGetConfig(EMBM.effect);
        RpMultiTextureSetTexture(mt, 1, bump);
        RpMultiTextureSetTexture(mt, 2, env);
        rasSize = RwRasterGetWidth(RwTextureGetRaster(bump));

#if IN_JUL19 || IN_SEP12 || IN_SEP13
        static F32 bw_angle = 0.0f;
        bw_angle += dt;
        if (bw_angle > M_PI) {
            bw_angle -= 2.0f * M_PI;
        }

        scale = (uvscale / rasSize) * (BumpWidth * (1.0f - bw_factor) + bw_factor * (BumpWidth * icos(bw_angle)));
#else
        scale = BumpWidth * (uvscale / rasSize);
#endif

        config->texMtx[0].data[0][0] = scale;
        config->texMtx[0].data[1][1] = scale;
        config->texMtx[1].data[0][0] = 0.5f * -BumpHeight;
        config->texMtx[1].data[1][1] = 0.5f * -BumpHeight;
        config->kreg[0].alpha = 255.0f * Shininess;

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
        RwFrame* frame = RpLightGetFrame(iWaterDirectionalLight);

        xVec3 at;
        at = g_O3;
        xVec3AddScaled(&at, &g_Y3, yscale);
        xVec3AddScaled(&at, (xVec3*)&xglobals->screen->icam->viewMatrix.right, camscale.x);
        xVec3AddScaled(&at, (xVec3*)&xglobals->screen->icam->viewMatrix.up, camscale.y);
        xVec3AddScaled(&at, (xVec3*)&xglobals->screen->icam->viewMatrix.at, camscale.z);
        xVec3Normalize(&at, &at);
        xMat3x3LookVec((xMat3x3*)RwFrameGetLTM(frame), &at);
        FxFrameArray[0] = frame;
        config->texMtx[1].refFrame = rpGAMECUBETEXFRAME_MISC0;
        config->texMtx[2].refFrame = rpGAMECUBETEXFRAME_MISC0;

        FxFrameArray[1] = NULL;
        RpGameCubeMTSetMiscFrameArray(FxFrameArray, NUM_FX_FRAMES);
#endif

        if (EnvMode == 0) {
            config->tevStages[3].op.colorA = rpGX_CC_CPREV;
            config->tevStages[3].op.colorB = rpGX_CC_TEXC;
            config->tevStages[3].op.colorC = rpGX_CC_KONST;
            config->tevStages[3].op.colorD = rpGX_CC_ZERO;

            config->tevStages[2].op.colorSel = rpGX_TEV_KCSEL_1;
            config->tevStages[2].op.colorScale = rpGX_CS_SCALE_1;
        } else {
            config->tevStages[3].op.colorA = rpGX_CC_ZERO;
            config->tevStages[3].op.colorB = rpGX_CC_TEXC;
            config->tevStages[3].op.colorC = rpGX_CC_CPREV;
            config->tevStages[3].op.colorD = rpGX_CC_ZERO;

            config->tevStages[2].op.colorSel = rpGX_TEV_KCSEL_K0_A;
            config->tevStages[2].op.colorScale = rpGX_CS_SCALE_4;
        }
    }

    return TRUE;
}

#if !IN_JUL19
U32 enableWater = TRUE;
#endif

void iWaterEnable(RpAtomic* atomic)
{
    if (gGCwaterDisable) {
        return;
    }

#if IN_JUL19
    AtomicSetupEffect(atomic, iWaterEMBM->material);
#else
    if (enableWater) {
        AtomicSetupEffect(atomic, iWaterEMBM->material);
    } else {
        AtomicDisableMatFX(atomic);
    }
#endif
}

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
xTWEAKABLE xVec3 NJ02start = { -269.0f, 6.8f, -162.0f };
#endif

// GUESSED NAMES: args
void iWaterUpdate(F32 dt)
{
    if (gGCwaterDisable) {
        return;
    }

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    iWaterUpdateEMBM(dt, FALSE);
#else
    if (override_width) {
        switch (globals.sceneCur->sceneID) {
        case IDTAG('N','J','0','2'):
            if (xVec3Dist2(xEntGetPos(ZPLAYER), &NJ02start) < 625.0f) {
                WATER_PRESET(0.3f, 0.12f, 1.0f);
            } else {
                WATER_PRESET(0.045f, 0.15f, 1.0f);
            }
            break;
        }
    }
#endif

#if IN_JUL19
    for (S32 i = 0; i < num_water_models; i++) {
#else
    for (S32 i = 0; i < numWaterObjects; i++) {
#endif
        iModelSetMaterialAlpha(waterObjects[i]->model->Data, dff_alpha);
#if IN_JUL19
        RpAtomic* atomic = (RpAtomic*)xSTFindAsset(water_models[i].modelID); // GUESSED NAME
        if (atomic) {
            iWaterEnable(atomic);
        }
#else
        iWaterEnable(waterObjects[i]->model->Data);
        iWaterObjectSetup(waterObjects[i]);
#endif
    }
}

void iWaterReset()
{
    if (gGCwaterDisable) {
        return;
    }

#if IN_JUL19
    RpAtomic* atomic = (RpAtomic*)xSTFindAsset(water_models[0].modelID); // GUESSED NAME
#endif
    waterLightKit = (xLightKit*)xSTFindAsset(HASH_gc_water_lightkit);
    if (!waterLightKit)
        return;

#if IN_JUL19
    zEntSimpleObj* ent;
    zScene* s = globals.sceneCur;
    if (!s) {
        return;
    }

    for (S32 i = 0; i < s->num_base; i++) {
        ent = (zEntSimpleObj*)s->base[i];

        if (ent->baseType == eBaseTypeStatic && ent && ent->model && ent->model->Data == atomic) {
            iprintf("Setting water light kit on object %08X (%s)\n", ent->id, xSTAssetName(ent->id)); // GUESSED TEXT

            xModelSetLightKit(ent->model, waterLightKit);
            ent->sflags |= 0x8;
            ent->render = iWaterObjectRender;

            if (numWaterObjects < MAX_WATER_OBJECTS) {
                waterObjects[numWaterObjects] = ent;

                if (!defaultRenderCB) {
                    defaultRenderCB = RpAtomicGetRenderCallBack(ent->model->Data);
                }

                RpAtomicSetRenderCallBack(ent->model->Data, iWaterAtomicRender);

                ent->model->Mat->pos.y = waterObjectY[numWaterObjects];
                numWaterObjects++;
            }
        }
    }
#else
    for (S32 i = 0; i < numWaterObjects; i++) {
        zEntSimpleObj* ent = (zEntSimpleObj*)waterObjects[i];

        zScene* s = globals.sceneCur;

        iprintf("Setting water light kit on object %08X (%s) model %08X (%s)\n", ent->id, xSTAssetName(ent->id), ent->model->modelID, xSTAssetName(ent->model->modelID));

        xModelSetLightKit(ent->model, waterLightKit);
        ent->sflags |= 0x8;
        ent->render = iWaterObjectRender;

        if (!defaultRenderCB) {
            defaultRenderCB = RpAtomicGetRenderCallBack(ent->model->Data);
        }

        RpAtomicSetRenderCallBack(ent->model->Data, iWaterAtomicRender);
    }
#endif
}
