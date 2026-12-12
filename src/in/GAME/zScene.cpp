#include "xCommon.h"
#include "zScene.h"

#include "iCamera.h"
#include "iFMV.h"
#include "iModel.h"
#include "iScrFX.h"
#include "iTRC.h"
#include "iWater.h"
#include "xCM.h"
#include "xCounter.h"
#include "xDebugGraph.h"
#include "xEntBoulder.h"
#include "xEvent.h"
#include "xFFX.h"
#include "xFog.h"
#include "xFunctionGenerator.h"
#include "xFXHighDynamicRange.h"
#include "xGlobals.h"
#include "xGroup.h"
#include "xHudFontMeter.h"
#include "xHudImage.h"
#include "xHudModel.h"
#include "xHudText.h"
#include "xHudUnitMeter.h"
#include "xMarkerAsset.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xModelWarp.h"
#include "xNavigationMeshAsset.h"
#include "xOutputMgr.h"
#include "xParEmitter.h"
#include "xParSys.h"
#include "xPartition.h"
#include "xpkrsvc.h"
#include "xRenderState.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xScreenFade.h"
#include "xScreenWarp.h"
#include "xScrFx.h"
#include "xScrPulseGlare.h"
#include "xserializer.h"
#include "xShadow.h"
#include "xSoundFX.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSurface.h"
#include "xTextAsset.h"
#include "xTimer.h"
#include "xTRC.h"
#include "zActionLine.h"
#include "zAnimCache.h"
#include "zAnimList.h"
#include "zBomb.h"
#include "zBulletMarkAsset.h"
#include "zBulletTime.h"
#include "zBulletTimeAsset.h"
#include "zCam.h"
#include "zCameraFly.h"
#include "zCameraRBand.h"
#include "zCameraTweak.h"
#include "zCamMarker.h"
#include "zCamPreset.h"
#include "zCheat.h"
#include "zCineFX.h"
#include "zCollGeom.h"
#include "zCombat.h"
#include "zCombatSystem.h"
#include "zCombo.h"
#include "zCommonPlayer.h"
#include "zConditional.h"
#include "zCutsceneMgr.h"
#include "zDashCam.h"
#include "zDashPlayer.h"
#include "zDispatcher.h"
#include "zDuplicator.h"
#include "zDust.h"
#include "zEGenerator.h"
#include "zEnt.h"
#include "zEntButton.h"
#include "zEntHangable.h"
#include "zEntSimpleObj.h"
#include "zEntTrigger.h"
#include "zEnv.h"
#include "zFlameEmitter.h"
#include "zFlameThrower.h"
#include "zFrozoneIce.h"
#include "zFX.h"
#include "zFXRibbonPool.h"
#include "zGame.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zGrapple.h"
#include "zGrass.h"
#include "zGrid.h"
#include "zHangable.h"
#include "zHashes.h"
#include "zHud.h"
#include "zHudDashMeter.h"
#include "zHudDiskIndicator.h"
#include "zIncrediSlam.h"
#include "zInteraction.h"
#include "zJSPExtraData.h"
#include "zLaserBeam.h"
#include "zLight.h"
#include "zLightning.h"
#include "zLOD.h"
#include "zMain.h"
#include "zMovePoint.h"
#include "zMusic.h"
#include "zNPC.h"
#include "zNPCCombat.h"
#include "zNPCCommon.h"
#include "zNPCGroup.h"
#include "zNPCMgr.h"
#include "zNPCNavigationMeshDriven.h"
#include "zOtherAsset.h"
#include "zParticleCustom.h"
#include "zParticleFXCommon.h"
#include "zParticleGenerator.h"
#include "zPendulum.h"
#include "zPickup.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zPlayerBase.h"
#include "zPortal.h"
#include "zProgressScript.h"
#include "zReactiveAnimation.h"
#include "zReference.h"
#include "zRenderState.h"
#include "zReticle.h"
#include "zRubbleGenerator.h"
#include "zScript.h"
#include "zShrapnel.h"
#include "zShrapnelEmitter.h"
#include "zSmashRing.h"
#include "zSmoke.h"
#include "zSparkEmitter.h"
#include "zSplash.h"
#include "zSpotlight.h"
#include "zSurface.h"
#include "zSymbol.h"
#include "zTalkBox.h"
#include "zTaskBox.h"
#include "zTextBox.h"
#include "zThrowableSystem.h"
#include "zTimeHandler.h"
#include "zTrainCar.h"
#include "zTrainPath.h"
#include "zTransient.h"
#include "zTransientModel.h"
#include "zTurret.h"
#include "zUberLaser.h"
#include "zUI.h"
#include "zUIBox.h"
#include "zUIController.h"
#include "zUIImage.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zUIModel.h"
#include "zUIText.h"
#include "zUIUserString.h"
#include "zVolume.h"
#include "zWater.h"
#include "zWaterhose.h"
#include "zZipLine.h"
#include "xLightVolume.h"

#include "decomp.h"

#include <cstring>

#define ZSCENE_PRINT

zHud::DiskIndicator* pDiskIndicator;
bool zPlayerGlobals::ENABLE_HUD = true;

static S32 bytesNeeded;
static S32 availOnDisk;
static S32 neededFiles;
static F32 offsetx;
static F32 offsety;
static U32 enableScreenAdj;
static F32 oldOffsetx;
static F32 oldOffsety;
static S32 sMemDepthSceneStart = -1;
static S32 sMemDepthJustHIPStart = -1;

static inline void IncrementTweakReloadIndex()
{
}

#if !IN_JUL19
static bool sLoadingPackFile;

bool zSceneIsLoadingPackFile()
{
    return sLoadingPackFile;
}
#endif

inline void add_scene_tweaks()
{
}
inline void model_poly_count_helper() {}

struct zSceneObjectInstanceDesc
{
    char* name;
    S32 baseType;
    U32 assetType;
    U32 sizeRuntime;
    U32 (*func)(zScene*, zSceneObjectInstanceDesc*, U32);
    void (*objectInitFunc)(void*, void*);
    U32 (*querySubObjects)(const void*);
};

static U32 zSceneInitFunc_DefaultEnt(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Default(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Duplicator(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_MovePoint(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_SBNPC(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Player(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Camera(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Surface(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Volume(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_LobMaster(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Dispatcher(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);

static zSceneObjectInstanceDesc sInitTable[] =
{
    { "Trig", eBaseTypeTrigger, 'TRIG', sizeof(zEntTrigger), zSceneInitFunc_DefaultEnt, zEntTriggerInit, NULL },
    { "Move Point", eBaseTypeMovePoint, 'MVPT', sizeof(zMovePoint), zSceneInitFunc_MovePoint, NULL, NULL },
    { "ParticleSystem", eBaseTypeParticleSystem, 'PARS', sizeof(xParSys), zSceneInitFunc_Default, xParSysInit, NULL },
    { "ParticleEmitter", eBaseTypeParticleEmitter, 'PARE', sizeof(xParEmitter), zSceneInitFunc_Default, xParEmitterInit, NULL },
    { "Simple", eBaseTypeStatic, 'SIMP', sizeof(zEntSimpleObj), zSceneInitFunc_DefaultEnt, zEntSimpleObj_Init, NULL },
    { "Track", eBaseTypeTrackPhysics, 'TRCK', sizeof(zEntSimpleObj), zSceneInitFunc_DefaultEnt, zEntTrackPhysics_Init, NULL },
    { "Platform", eBaseTypePlatform, 'PLAT', sizeof(zPlatform), zSceneInitFunc_DefaultEnt, zPlatform_Init, NULL },
    { "Pendulum", eBaseTypePendulum, 'PEND', sizeof(zPendulum), zSceneInitFunc_DefaultEnt, zPendulum_Init, NULL },
    { "Hanger", eBaseTypeHangable, 'HANG', sizeof(zEntHangable), zSceneInitFunc_DefaultEnt, zEntHangable_Init, NULL },
    { "Boulder", eBaseTypeBoulder, 'BOUL', sizeof(xEntBoulder), zSceneInitFunc_DefaultEnt, xEntBoulder_Init, NULL },
    { "Button", eBaseTypeButton, 'BUTN', sizeof(zEntButton), zSceneInitFunc_DefaultEnt, zEntButton_Init, NULL },
    { "EGenerator", eBaseTypeEGenerator, 'EGEN', sizeof(zEGenerator), zSceneInitFunc_DefaultEnt, zEGenerator_Init, NULL },
    { "Player", eBaseTypePlayer, 'PLYR', sizeof(zEnt), zSceneInitFunc_Player, NULL, NULL },
    { "Timer", eBaseTypeTimer, 'TIMR', sizeof(xTimer), zSceneInitFunc_Default, xTimerInit, NULL },
    { "Counter", eBaseTypeCounter, 'CNTR', sizeof(xCounter), zSceneInitFunc_Default, xCounterInit, NULL },
    { "SoundFX", eBaseTypeSoundFX, 'SDFX', sizeof(xSoundFX), zSceneInitFunc_Default, xSoundFXInit, NULL },
    { "Group", eBaseTypeGroup, 'GRUP', sizeof(xGroup), zSceneInitFunc_Default, xGroupInit, NULL },
    { "Portal", eBaseTypePortal, 'PORT', sizeof(zPortal), zSceneInitFunc_Default, zPortalInit, NULL },
    { "Camera", eBaseTypeCamera, 'CAM ', sizeof(zCamMarker), zSceneInitFunc_Camera, NULL, NULL },
    { "Surface", eBaseTypeSurface, 'SURF', sizeof(xSurface), zSceneInitFunc_Surface, NULL, NULL },
    { "Volume", eBaseTypeVolume, 'VOLU', sizeof(zVolume), zSceneInitFunc_Volume, NULL, NULL },
    { "Conditional", eBaseTypeCond, 'COND', sizeof(zConditional), zSceneInitFunc_Default, zConditionalInit, NULL },
    { "Lob Master", eBaseTypeLobMaster, 'LOBM', 0, zSceneInitFunc_LobMaster, NULL, NULL },
    { "Env", eBaseTypeEnv, 'ENV ', sizeof(zEnv), zSceneInitFunc_Default, zEnvInit, NULL },
    { "Dispatcher", eBaseTypeDispatcher, 'DPAT', 0, zSceneInitFunc_Dispatcher, NULL, NULL },
    { "Fog", eBaseTypeFog, 'FOG ', sizeof(xFog), zSceneInitFunc_Default, xFogInit, NULL },
    { "Light", eBaseTypeLight, 'LITE', sizeof(zLight), zSceneInitFunc_Default, zLightInit, NULL },
    { "CutSceneMgr", eBaseTypeCutsceneMgr, 'CSNM', sizeof(zCutsceneMgr), zSceneInitFunc_Default, zCutsceneMgrInit, NULL },
    { "Script", eBaseTypeScript, 'SCRP', sizeof(zScript), zSceneInitFunc_Default, zScriptInit, NULL },
    { "NPC", eBaseTypeNPC, 'VIL ', 0, zSceneInitFunc_SBNPC, NULL, NULL },
#if IN_JUL19
    { "Zip Line", eBaseTypeZipLine, 'ZLIN', sizeof(zZipLine), zSceneInitFunc_Default, zZipLineInit, NULL },
#endif
    { "Duplicator", eBaseTypeDuplicator, 'DUPC', sizeof(zDuplicator), zSceneInitFunc_Duplicator, NULL, zDuplicatorQuerySubObjects },
#if !IN_JUL19
    { "Zip Line", eBaseTypeZipLine, 'ZLIN', sizeof(zZipLine), zSceneInitFunc_Default, zZipLineInit, NULL },
#endif
    { "Progress Script", eBaseTypeProgressScript, 'PGRS', sizeof(zProgressScript), zSceneInitFunc_Default, zProgressScript_Init, NULL },
    { NULL }
};

namespace {
struct dynamic_type_data
{
    const char* name;
    S32 type;
    U32 size;
    bool is_ent;
    void (*load)(xBase&, xDynAsset&, size_t);
};

const dynamic_type_data dynamic_types[] =
{
    { "hud:model", eBaseTypeHUD_model, sizeof(xhud::model_widget::widget_chunk), false, xhud::model_widget::load },
    { "hud:meter:font", eBaseTypeHUD_font_meter, sizeof(xhud::font_meter_widget::widget_chunk), false, xhud::font_meter_widget::load },
    { "hud:meter:unit", eBaseTypeHUD_unit_meter, sizeof(xhud::unit_meter_widget::widget_chunk), false, xhud::unit_meter_widget::load },
    { "hud:text", eBaseTypeHUD_text, sizeof(xhud::text_widget::widget_chunk), false, xhud::text_widget::load },
    { "hud:image", eBaseTypeHUD_image, sizeof(xhud::image_widget::widget_chunk), false, xhud::image_widget::load },
    { "game_object:text_box", eBaseTypeTextBox, sizeof(ztextbox), false, ztextbox::load },
    { "game_object:talk_box", eBaseTypeTalkBox, sizeof(ztalkbox), false, ztalkbox::load },
    { "game_object:task_box", eBaseTypeTaskBox, sizeof(ztaskbox), false, ztaskbox::load },
    { "game_object:BoulderGenerator", eBaseTypeBoulderGenerator, sizeof(xBoulderGenerator), false, xBoulderGenerator_Init },
    { "game_object:Flythrough", eBaseTypeCameraFly, sizeof(zCameraFly), false, zCameraFly_Init },
    { "game_object:Camera_Tweak", eBaseTypeCameraTweak, sizeof(zCameraTweak), false, zCameraTweak_Init },
    { "effect:Rumble", eBaseTypeRumbleEffect, sizeof(xRumble::effect), false, xRumble::effect::Init },
    { "effect:Rumble Spherical Emitter", eBaseTypeRumbleSphericalEmitter, sizeof(xRumble::sphericalEmitter), false, xRumble::sphericalEmitter::Init },
    { "effect:Rumble Box Emitter", eBaseTypeRumbleBoxEmitter, sizeof(xRumble::boxEmitter), false, xRumble::boxEmitter::Init },
    { "ui:text", eBaseTypeUIText, sizeof(zUIText), false, zUIText_Init },
    { "ui:image", eBaseTypeUIImage, sizeof(zUIImage), false, zUIImage_Init },
    { "ui:model", eBaseTypeUIModel, sizeof(zUIModel), false, zUIModel_Init },
    { "ui:box", eBaseTypeUIBox, sizeof(zUIBox), false, zUIBox_Init },
    { "ui:text:user string", eBaseTypeUIUserString, sizeof(zUIUserString), false, zUIUserString_Init },
    { "ui:controller", eBaseTypeUIController, sizeof(zUIController), false, zUIController_Init },
    { "effect:ScreenFade", eBaseTypeScreenFade, sizeof(xScreenFade), false, xScreenFade::load },
    { "game_object:flame_emitter", eBaseTypeFlameEmitter, sizeof(zFlameEmitter), false, zFlameEmitter::load },
    { "effect:smoke_emitter", eBaseTypeSmokeEmitter, sizeof(zSmokeEmitter), false, zSmokeEmitter::load },
    { "JSP Extra Data", eBaseTypeJSPExtraData, sizeof(zJSPExtraData), false, zJSPExtraData::Load },
#if !IN_JUL19
    { "effect:water_body", eBaseTypeWaterBody, sizeof(zWaterBody), false, zWaterBody::load },
#endif
    { "effect:Lightning", eBaseTypeLightning, sizeof(zLightningWidget), false, zLightningWidget::Init },
    { "effect:spotlight", eBaseTypeSpotlight, sizeof(zSpotlight), false, zSpotlight::load },
    { "effect:spark_emitter", eBaseTypeSparkEmitter, sizeof(zSparkEmitter), false, zSparkEmitter::Load },
    { "game_object:Turret", eBaseTypeTurret, sizeof(zTurret), false, zTurret_Init },
    { "game_object:Grapple", eBaseTypeGrapple, sizeof(zGrapple), false, zGrapple_Init },
    { "game_object:Hangable", eBaseTypeHangableObj, sizeof(zHangable), false, zHangable_Init },
    { "interaction:Turn", eBaseTypeTurn, sizeof(zTurn), false, zTurn_Init },
    { "interaction:Launch", eBaseTypeLaunch, sizeof(zLaunch), false, zLaunch_Init },
    { "interaction:Lift", eBaseTypeLift, sizeof(zLift), false, zLift_Init },
    { "Incredibles:Icon", eBaseTypeIcon, sizeof(zIcon), false, zIcon_Init },
    { "npc:group", eBaseTypeNPCGroup, sizeof(zNPC::group), false, zNPC::group::init },
    { "game_object:train_car", eBaseTypeTrainCar, sizeof(zTrainCar), true, zTrainCar::Init },
    { "game_object:train_junction", eBaseTypeTrainPathJunction, sizeof(zTrainPathJunction), false, zTrainPathJunction::Init },
    { "effect:Waterhose", eBaseTypeWaterhose, sizeof(zWaterhoseWidget), false, zWaterhoseWidget::Init },
    { "effect:Flamethrower", eBaseTypeFlamethrower, sizeof(zFlameThrowerWidget), false, zFlameThrowerWidget::Init },
#if !IN_JUL19
    { "effect:Splash", eBaseTypeTimedSplash, sizeof(zTimedSplash), false, zTimedSplash::Init },
#endif
    { "effect:uber_laser", eBaseTypeUberLaser, sizeof(zUberLaser), false, zUberLaser::load },
    { "game_object:laser_beam", eBaseTypeLaserBeam, sizeof(zLaserBeam), false, zLaserBeam::load },
    { "game_object:camera_param_asset", eBaseTypeStaticCameraAsset, sizeof(zStaticCameraObject), false, zStaticCameraAsset_Init },
    { "game_object:rband_camera_asset", eBaseTypeCameraRBandAsset, sizeof(zCameraRBandObject), false, zCameraRBandAsset_Init },
    { "game_object:bullet_mark", eBaseTypeBulletMarkAsset, sizeof(zBulletMarkAsset), false, zBulletMarkAsset_Init },
    { "game_object:bullet_time", eBaseTypeBulletTimeAsset, sizeof(zBulletTimeAsset), false, zBulletTimeAsset_Init },
    { "game_object:dash_camera_spline", eBaseTypeDashCameraSpline, sizeof(zDash::camera_spline), false, zDash::camera_spline::init },
    { "game_object:IN_Pickup", eBaseTypeInPickup, sizeof(zPickup), false, zPickup::InitDynamic },
    { "game_object:RubbleGenerator", eBaseTypeRubbleGenerator, sizeof(zRubbleGenerator), false, zRubbleGenerator::InitDynamic },
    { "effect:grass", eBaseTypeGrass, sizeof(zGrass::base_widget), false, zGrass::load },
    { "camera:preset", eBaseTypeCamPreset, sizeof(zCamPreset), false, zCamPreset::load },
    { "logic:Function Generator", eBaseTypeFunctionGenerator, sizeof(xFunctionGenerator), false, xFunctionGenerator_Init },
    { "logic:reference", eBaseTypeReference, sizeof(zReference), false, zReferenceInit },
};

U32 count_dynamic_types(const char* name)
{
    U32 type = xStrHash(name);
    S32 dyn_size = xSTAssetCountByType('DYNA');
    U32 total = 0;

    for (S32 i = 0; i < dyn_size; i++) {
        U32 asset_size;
        const xDynAsset* a = (const xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (a && a->type == type)
            total++;
    }

    return total;
}

void add_dynamic_types(zScene& s)
{
    for (size_t i = 0; i < ARRAY_LENGTH(dynamic_types); i++) {
        const dynamic_type_data& d = dynamic_types[i];

        S32 count = count_dynamic_types(d.name);
        s.baseCount[d.type] = count;

        if (d.size) {
            s.num_base += count;
        }
    }
}

U32 init_dynamic_type(zScene& s, U32 index, const dynamic_type_data& d)
{
    s.baseList[d.type] = NULL;
    S32 count = s.baseCount[d.type];
    if (count == 0)
        return index;

    if (d.size) {
        s.baseList[d.type] = (xBase*)xMEMALLOC(count * d.size, 0);
    }

    U32 type = xStrHash(d.name);
    S32 dyn_size = xSTAssetCountByType('DYNA'), i = 0, cnt = 0;

    for (; i < dyn_size; i++) {
        U32 asset_size;
        xDynAsset* a = (xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (!a) {
            continue;
        }

        if (a->type != type) {
            continue;
        }

        a->baseType = d.type;

        xBase* b = NULL;
        if (d.size) {
            b = (xBase*)((U8*)s.baseList[d.type] + cnt * d.size);
            zSceneSet(b, index);
        }

        if (d.load) {
            d.load(*b, *a, asset_size);
        }

        if (d.size) {
            if (d.is_ent) {
                xSceneAddEnt(&s, (xEnt*)s.base[index]);
            }

            zSceneObjHashtableAdd(b->id, b);

            index++;
            cnt++;
        }
    }

    return index;
}

U32 init_dynamic_types(zScene& s, U32 index)
{
    for (size_t i = 0; i < ARRAY_LENGTH(dynamic_types); i++) {
        const dynamic_type_data& d = dynamic_types[i];
        if (d.load) {
            index = init_dynamic_type(s, index, d);
        }
    }

    return index;
}
} // namespace

static U32 zSceneInitFunc_DefaultEnt(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = 0;
    U32 assetSize = 0, offset;
    xBase* b = NULL;

    offset = desc->sizeRuntime;
    count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC(count * offset, 0);

        s->baseList[desc->baseType] = (xBase*)block;
    }

    for (S32 i = 0; i < count; i++) {
        void* asset = xSTFindAssetByType(desc->assetType, i, &assetSize);
        if (!asset) {
        }

        b = (xBase*)(block + i * offset);

        zSceneSet(b, base_idx);

        if (desc->objectInitFunc) {
            desc->objectInitFunc(b, asset);
        }

        xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

        zSceneObjHashtableAdd(b->id, b);

        base_idx++;
    }

    return base_idx;
}

static U32 zSceneInitFunc_Default(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = 0;
    U32 assetSize = 0, offset;
    xBase* b = NULL;

    offset = desc->sizeRuntime;
    count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC(count * offset, 0);

        s->baseList[desc->baseType] = (xBase*)block;
    }

    for (S32 i = 0; i < count; i++) {
        void* asset = xSTFindAssetByType(desc->assetType, i, &assetSize);
        if (!asset) {
        }

        b = (xBase*)(block + i * offset);
        zSceneSet(b, base_idx);

        if (desc->objectInitFunc) {
            desc->objectInitFunc(b, asset);
        }

        zSceneObjHashtableAdd(b->id, b);

        base_idx++;
    }

    return base_idx;
}

static U32 zSceneInitFunc_Duplicator(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC(count * sizeof(zDuplicator), 0);

        s->baseList[desc->baseType] = (xBase*)block;
    }

    for (S32 i = 0; i < count; i++) {
        zDuplicatorAsset* asset = (zDuplicatorAsset*)xSTFindAssetByType(desc->assetType, i, NULL);

        zDuplicator* dup = new (block + i * sizeof(zDuplicator)) zDuplicator;
        base_idx = dup->init(s, asset, base_idx);

        zSceneSet(dup, base_idx);

        xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

        zSceneObjHashtableAdd(asset->id, dup);

        base_idx++;
    }

    return base_idx;
}

static U32 zSceneInitFunc_MovePoint(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;
    U32 assetSize = 0;

    count = s->baseCount[desc->baseType];

    zMovePoint* movpBlock = zMovePoint_GetMemPool(count);
    if (movpBlock) {
        s->baseList[desc->baseType] = movpBlock;

        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = zMovePoint_GetInst(idx);

            xBaseAsset* basset = (xBaseAsset*)xSTFindAssetByType('MVPT', idx, &assetSize);

            zSceneSet(b, base_idx);

            zMovePointInit(zMovePoint_GetInst(idx), (xMovePointAsset*)basset);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_SBNPC(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = s->baseCount[desc->baseType];
    if (!count) {
        return base_idx;
    }

    s->baseList[desc->baseType] = NULL;
    for (S32 i = 0; i < count; i++) {
        xEntAsset* assdat = (xEntAsset*)xSTFindAssetByType('VIL ', i, NULL);
        xEnt* npc = zNPCMgr_createNPCInst(i, assdat);

        zSceneSet(npc, base_idx);

        xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

        zSceneObjHashtableAdd(npc->id, npc);

        base_idx++;
    }

    return base_idx;
}

static U32 zSceneInitFunc_Player(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = s->baseCount[desc->baseType];

    if (count) {
        zEnt* entBlock = (zEnt*)xMEMALLOC(count * sizeof(zEnt), 0);
        s->baseList[desc->baseType] = entBlock;
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = ZPLAYER;

            zSceneSet(b, base_idx);
            b->baseType = eBaseTypePlayer;

            b->baseFlags |= k_XBASE_IS_ENTITY;
            if (idx == count - 1) {
                xSceneAddEnt(s, (xEnt*)s->base[base_idx]);
            }

            xEntAsset* asset = (xEntAsset*)xSTFindAssetByType('PLYR', idx, NULL);
            b->id = asset->id;

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    } else {
    }

    return base_idx;
}

static U32 zSceneInitFunc_Camera(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        zCamMarker* camBlock = (zCamMarker*)xMEMALLOC(count * sizeof(zCamMarker), 0);
        s->baseList[desc->baseType] = camBlock;
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = &camBlock[idx];

            xCamAsset* assetCam = (xCamAsset*)xSTFindAssetByType('CAM ', idx, NULL);

            zSceneSet(b, base_idx);

            zCamMarkerInit(b, assetCam);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_Surface(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        s->baseList[desc->baseType] = xSurfaceGetByIdx(0);
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = xSurfaceGetByIdx(idx);

            zSceneSet(b, base_idx);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_Volume(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    zVolumeInit();

    if (count) {
        s->baseList[desc->baseType] = zVolumeGetVolume(0);
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = zVolumeGetVolume(idx);

            zLightSetVolume((zVolume*)b);

            zSceneSet(b, base_idx);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_LobMaster(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    return base_idx;
}

static U32 zSceneInitFunc_Dispatcher(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        st_ZDISPATCH_DATA* dpat_pool;
        S32 idx;
        xBase* b;

        dpat_pool = zDispatcher_memPool(count);
        DECOMP_FORCEVREGS(dpat_pool);
        s->baseList[desc->baseType] = dpat_pool;
        for (idx = 0; idx < count; idx++) {
            b = zDispatcher_getInst(dpat_pool, idx);

            xEntAsset* asset = (xEntAsset*)xSTFindAssetByType('DPAT', idx, NULL);

            zSceneSet(b, base_idx);

            zDispatcher_Init((st_ZDISPATCH_DATA*)b, asset);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

void zSceneSet(xBase* b, S32 idx)
{
    globals.sceneCur->base[idx] = b;
}

zEnv* gCurEnv;
static U32 sPipeSceneAssetID;

static void PipeCountStuffCB(RpAtomic* data, xModelPipe& pipe, U32)
{
    pipe.Flags = xModelBucket_HackPipeFlags(data, pipe.Flags, sPipeSceneAssetID);
    xModelLookupCount++;
}

static void PipeAddStuffCB(RpAtomic* data, xModelPipe& pipe, U32)
{
    xModelLookupList[xModelLookupCount].model = data;
    xModelLookupList[xModelLookupCount].Pipe = pipe;
    xModelLookupCount++;
}

static void PipeForAllSceneModels(void (*pipeCB)(RpAtomic*, xModelPipe&, U32))
{
    S32 i, j, k;

    S32 numModels = xSTAssetCountByType('MODL');
    for (i = 0; i < numModels; i++) {
        RpAtomic* model = (RpAtomic*)xSTFindAssetByType('MODL', i, NULL);
        if (model) {
            PKRAssetTOCInfo ainfo;
            U32 numSubObjects, remainSubObjBits, currSubObjBits;
            RpAtomic* tempmodel;
#if IN_JUL19
            static xModelPipe zeroPipe = { 0 };
#endif

            xSTGetAssetInfoByType('MODL', i, &ainfo);
            sPipeSceneAssetID = ainfo.aid;

            numSubObjects = 0;
            tempmodel = model;
            do {
                numSubObjects++;
                tempmodel = iModelFile_RWMultiAtomic(tempmodel);
            } while (tempmodel);

            remainSubObjBits = (1 << numSubObjects) - 1;

            for (j = 0; j < xModelPipeNumTables; j++) {
                for (k = 0; k < xModelPipeCount[j]; k++) {
                    if (ainfo.aid == xModelPipeData[j][k].ModelHashID || ainfo.aid == xStrHashCat(xModelPipeData[j][k].ModelHashID, ".dff")) {
                        currSubObjBits = remainSubObjBits & xModelPipeData[j][k].SubObjectBits;
                        if (currSubObjBits) {
                            pipeCB(model, xModelPipeData[j][k].Pipe, currSubObjBits);

                            if ((xModelPipeData[j][k].Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE) {
                                if (iModelNumBones(model)) {
                                    xModelPipeData[j][k].Pipe.Flags &= ~(xModelPipeData[j][k].Pipe.Flags & ePIPELINE_CLONE);
                                    xModelPipeData[j][k].Pipe.Flags |= ePIPELINE_CLIP;
                                }
                            }
                        }

                        remainSubObjBits &= ~currSubObjBits;
                        if (!remainSubObjBits) {
                            goto next_model;
                        }
                    }
                }
            }

            if (remainSubObjBits) {
#if IN_JUL19
                pipeCB(model, zeroPipe, remainSubObjBits);
#else
                pipeCB(model, modelDefaultPipe, remainSubObjBits);
#endif
            }
        }
    next_model:;
    }
}

static U32 BaseTypeNeedsUpdate(U8 baseType)
{
    if (baseType == eBaseTypeUnknown || baseType == eBaseTypePlayer || baseType == eBaseTypeEnv ||
        baseType == eBaseTypeCamera || baseType == eBaseTypeStatic || baseType == eBaseTypeMovePoint ||
        baseType == eBaseTypeBubble || baseType == eBaseTypePortal || baseType == eBaseTypeGroup ||
        baseType == eBaseTypeSFX || baseType == eBaseTypeFFX || baseType == eBaseTypeVFX ||
        baseType == eBaseTypeCounter || baseType == eBaseTypeProj || baseType == eBaseTypeHUD_image ||
        baseType == eBaseTypeVolume || baseType == eBaseTypeDispatcher || baseType == eBaseTypeCond ||
        baseType == eBaseTypeUI || baseType == eBaseTypeProjectileType || baseType == eBaseTypeLobMaster ||
        baseType == eBaseTypeCutsceneMgr || baseType == eBaseTypeHud || baseType == eBaseTypeNPCProps ||
        baseType == eBaseTypeParticleEmitterProps || baseType == eBaseTypeCruiseBubble ||
        baseType == eBaseTypeTextBox || baseType == eBaseTypeTalkBox || baseType == eBaseTypeTaskBox ||
        baseType == eBaseTypeBoulderGenerator || baseType == eBaseTypeNPCSettings || baseType == eBaseTypeTurret) {
        return FALSE;
    }

    return TRUE;
}

struct iAnimFile;

U32 gTransitionSceneID;
#if !IN_JUL19
bool gInSceneResetOrInit;
#endif

#define SCOBJ_HASHTABLE_SIZE (1 << 12)

static void zSceneObjHashtableInit(S32 nobj);
static S32 zSceneObjHashtableUsage();
#if IN_JUL19
static void zSceneAutoSave();
#endif
static void zSceneObjHashtableExit();
static xBase* zSceneExitSoundIteratorCB(xBase* b, zScene*, void*);

void zSceneInit(U32 theSceneID, S32 reloadInProgress)
{
#if !IN_JUL19
    gInSceneResetOrInit = true;
#endif

    xDebugGraphSceneEnter();

    IncrementTweakReloadIndex();

    zPlayerLoadHIP(theSceneID);

    F32 pdone;
    zScene* s;
    S32 i;
    U8 rgba_bkgrd[4] = { 0xF, 0xF, 0xF, 0x0 };

    gTransitionSceneID = theSceneID;
    gOccludeCount = 0;

    char* pSceneId = (char*)&theSceneID;
    pSceneId[0] = xToUpper(pSceneId[0]);
    pSceneId[1] = xToUpper(pSceneId[1]);
    pSceneId[2] = xToUpper(pSceneId[2]);
    pSceneId[3] = xToUpper(pSceneId[3]);

    ZSCENE_PRINT(xUtil_idtag2string(theSceneID));

    xFogClearFog();

    if (!reloadInProgress) {
        sMemDepthSceneStart = xMemPushBase();
    }

    zGameScreenTransitionBegin();

    zNPCMgr_sceneInit();
    zNPC::navigation_mesh_driven::reset();
    zTrainCar::Reset();
    zTrainPathJunction::Reset();

    xModelBlur::scene_enter();

    F32 percentageInc = 2.0f;
    pdone = percentageInc;

    if (!reloadInProgress) {
        zGameScreenTransitionUpdate(pdone, "... scene preload ...\n");

        zSceneLoadPackFile(theSceneID, 2, false);
    }

    sMemDepthJustHIPStart = xMemPushBase();

    s = globals.sceneCur = (zScene*)xMEMALLOC(sizeof(zScene), 0);
    xSceneInit(s, 200, 2048, 2068, 384);
    s->env = (xEnv*)xMEMALLOC(sizeof(xEnv), 0);

    s->sceneID = theSceneID;

    iTime time = iTimeGet();
    xOutInfo(__FILE__, "zScene: PreLoading scene %s at %f (%ld)\n", xUtil_idtag2string(theSceneID), iTimeDiffSec(time), time);

    zSceneLoadPackFile(theSceneID, 1, false);

    pdone += percentageInc;
    zGameScreenTransitionUpdate(pdone, "...initializing scene - sound\n");

    s->parameters = NULL;
    S32 numDynAsset = xSTAssetCountByType('DYNA');
    for (i = 0; i < numDynAsset; i++) {
#if IN_JUL19
        xDynAsset* asset = (xDynAsset*)xSTFindAssetByType('DYNA', i, NULL);
#else
        U32 asset_size;
        xDynAsset* asset = (xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
#endif
        if (asset->type == HASH_Property_Scene) {
            s->parameters = (zSceneParameters*)asset;
            break;
        }
    }

    if (!s->parameters) {
        s->parameters = (zSceneParameters*)xMEMALLOC(sizeof(zSceneParameters), 0);
        memset(s->parameters, 0, sizeof(zSceneParameters));
        s->parameters->bombCount = 20;
        s->parameters->extraIdleDelay = 5;
        s->parameters->hdrGlow = 10;
        s->parameters->hdrDarken = 80;
        s->parameters->uDefaultMusicHash = 0;
        s->parameters->flags = 0;
#if !IN_JUL19
        s->parameters->lodFadeDistance = 4.0f;
#endif
    }

    s->parameters->idle03Extras = (xAnimFile**)((U32)s->parameters + sizeof(xDynAsset) + (U32)s->parameters->idle03Extras);

    U32 idleWrite = 0;
    for (U32 j = 0; j < s->parameters->idle03ExtraCount; j++) {
        iAnimFile* raw = (iAnimFile*)xSTFindAsset((U32)s->parameters->idle03Extras[j]);

        if (raw)
            s->parameters->idle03Extras[idleWrite++] = xAnimFileNew(raw, "");
    }
    s->parameters->idle03ExtraCount = idleWrite;

    s->parameters->idle04Extras = (xAnimFile**)((U32)s->parameters + sizeof(xDynAsset) + (U32)s->parameters->idle04Extras);

    idleWrite = 0;
    for (U32 j = 0; j < s->parameters->idle04ExtraCount; j++) {
        iAnimFile* raw = (iAnimFile*)xSTFindAsset((U32)s->parameters->idle04Extras[j]);

        if (raw)
            s->parameters->idle04Extras[idleWrite++] = xAnimFileNew(raw, "");
    }
    s->parameters->idle04ExtraCount = idleWrite;

    iSndInitSceneLoaded();

    xSndMgrSceneInit();

    xPadRumbleEnable(globals.currentActivePad, globals.option_vibration);

    zHud::hud_system::instance().init();
    xtextbox::clear_layout_cache();

    xSTSwitchScene(theSceneID, NULL, NULL);

    globals.sceneCur->resolvID = zSceneFindObject;
    globals.sceneCur->id2Name = zSceneGetName;
    globals.sceneCur->base2Name = zSceneGetName;

    g_xSceneCur = globals.sceneCur;

    xModelPipeNumTables = xSTAssetCountByType('PIPT');
    for (S32 i = 0; i < xModelPipeNumTables; i++) {
        void* data = xSTFindAssetByType('PIPT', i, NULL);
        xModelPipeCount[i] = *(S32*)data;
        xModelPipeData[i] = (xModelPipeTable*)((S32*)data + 1);
    }

    xModelLookupCount = 0;
    PipeForAllSceneModels(PipeCountStuffCB);
    if (xModelLookupCount) {
        xModelLookupList = (xModelPipeLookup*)xMEMALLOC(xModelLookupCount * sizeof(xModelPipeLookup), 0);
        xModelLookupCount = 0;
        PipeForAllSceneModels(PipeAddStuffCB);
    }

    add_scene_tweaks();

#if !IN_JUL19
    iTRC_CHECK();
#endif

    xModelBucket_PreCountReset();
    PipeForAllSceneModels(xModelBucket_PreCountBucket);
    xModelBucket_PreCountAlloc(512);
    PipeForAllSceneModels(xModelBucket_InsertBucket);
    xModelBucket_Init();
#if !IN_JUL19
    iTRC_CHECK();
#endif

    xRenderSceneEnter();
    xScrFX_PulseGlaresReset();
    xFXHighDynamicRangeSceneEnter();

    xPTankPoolSceneEnter();
    xParticleBatchSceneEnter();
#if !IN_JUL19
    zParticleCustomSceneEnter();
#endif

    xhud::widget::scene_enter();

    xDecal::scene_enter();
    xDecalInit();

    xScreenWarp::scene_enter();

    xShadowSimple_Reset();

    zDispatcher_scenePrepare();

    zAnimListInit();

    xModelWarpSceneEnter();

    zGameScreenTransitionUpdate(100.0f, "...initializing scene - base types\n");

    for (i = 0; i < eBaseTypeCount; i++) {
        s->baseCount[i] = 0;
        s->baseList[i] = NULL;
    }

    zCollGeom_Init();

    ztextbox::init();
    ztalkbox::init();
    ztaskbox::init();
    z::symbol::init();

    zTurret_SceneEnter();

    bulletmark_mgr.init();

    zPickup::SceneSetup();
    zGrass::scene_enter();
    zUIIncrediblesSceneSetup();

    zDustSceneEnter();

    zLaserBeam::scene_enter();
#if !IN_JUL19
    zSmashRingSceneEnter();
    zShrapnelEmitterSceneEnter();
    zTransientModelSceneEnter();
#endif
    zFrozoneIceSceneEnter();

    xCounterInit();
    zSurfaceInit();

    xDrawTextInit(0, 0);

#if !IN_JUL19
    iTRC_CHECK();
#endif

    xModelInstStaticAlloc = TRUE;

    s->num_base = 0;
    i = 0;
    while (sInitTable[i].name) {
        S32 typeCount = xSTAssetCountByType(sInitTable[i].assetType);

        s->baseCount[sInitTable[i].baseType] = typeCount;
        s->num_base += typeCount;

        if (sInitTable[i].querySubObjects) {
            for (S32 j = 0; j < typeCount; j++) {
                s->num_base += sInitTable[i].querySubObjects(xSTFindAssetByType(sInitTable[i].assetType, j, NULL));
            }
        }

        i++;
    }

    add_dynamic_types(*s);
#if !IN_JUL19
    iTRC_CHECK();
#endif

    zAnimCacheClear();

    z::lightweight_manager::setup();

#if !IN_JUL19
    iTRC_CHECK();
#endif

    S32 total_npcs = xSTAssetCountByType('VIL ');
    S32 duplicator_number = xSTAssetCountByType('DUPC');
    for (S32 i = 0; i < duplicator_number; i++) {
        zDuplicatorAsset* asset = (zDuplicatorAsset*)xSTFindAssetByType('DUPC', i, NULL);
        total_npcs += asset->maximum_in_game;
        if (((xEntNPCAssetIN*)(asset + 1))->npcModel) {
            total_npcs++;
        }
    }

    zNPCMgr_scenePrepare(total_npcs);

#if !IN_JUL19
    iTRC_CHECK();
#endif

    xAnimTempTransitionInit(total_npcs * 2 + 16);
    xAnimTempStateInit(total_npcs * 2 + 16);

    if (s->num_base)
        s->base = (xBase**)xMEMALLOC(s->num_base * sizeof(xBase*), 0);
    else
        s->base = NULL;

    zSceneObjHashtableInit(SCOBJ_HASHTABLE_SIZE);

    zPlatform_ScenePrepare();

    zParticleSceneEnter();

    xFFXPoolInit(12);
    xFFXShakePoolInit(3);
    xFFXRotMatchPoolInit(1);

    xEntSceneInit();

    zLightSetVolume(NULL);

    xPartitionReset();

    xFXRibbon::scene_enter();
#if !IN_JUL19
    zSmokeSceneEnter();
#endif

    zCamMarkerSceneEnter();

    S32 base_idx = 0;

#if !IN_JUL19
    iTRC_CHECK();
#endif

    i = 0;
    while (sInitTable[i].name) {
        if (sInitTable[i].func) {
            base_idx = sInitTable[i].func(s, &sInitTable[i], base_idx);
        }

        i++;
    }
#if !IN_JUL19
    iTRC_CHECK();
#endif

    base_idx = init_dynamic_types(*s, base_idx);
#if !IN_JUL19
    iTRC_CHECK();
#endif

    s->num_update_base = 0;
    for (i = 0; i < s->num_base; i++) {
        if (s->base[i] && BaseTypeNeedsUpdate(s->base[i]->baseType)) {
            s->num_update_base++;
        }
    }

    s->update_base = (xBase**)xMEMALLOC(s->num_update_base * sizeof(xBase*), 0);
    S32 curidx = 0;
    for (i = 0; i < s->num_base; i++) {
        if (s->base[i] && BaseTypeNeedsUpdate(s->base[i]->baseType)) {
            s->update_base[curidx++] = s->base[i];
        }
    }

    xModelInstStaticAlloc = FALSE;

#if !IN_JUL19
    iTRC_CHECK();
#endif

    zGameScreenTransitionEnd();

    zSceneObjHashtableUsage();

    zLightResolveLinks();

    zRenderStateInit();

    zLightningInit();

    zShrapnel_SceneInit(globals.sceneCur);

    static xTWEAKABLE U32 num_ribbons = 16;
    zFXRibbonPoolInit(num_ribbons);

    zGrapple_SceneInit(globals.sceneCur);

    zInteraction_SceneInit(globals.sceneCur);

    zParticleFXCommon_SceneInit();

    zCombo_Setup();

#if !IN_JUL19
    zBulletTime_Init();
#endif

    xScrFxLensFlare_SceneEnter();

    zCameraTweakGlobal_Reset();

    zActionLineInit();

#if IN_JUL19
    xShadowManager_Init(total_npcs + 10);
#else
    xScrFxLetterboxReset();

    S32 maxPolys, maxCaches;
    switch (globals.sceneCur->sceneID) {
    case IDTAG('H','S','0','1'):
        maxPolys = 0x580;
        break;
    case IDTAG('N','I','0','3'):
        maxPolys = 0x200;
        break;
    case IDTAG('N','J','0','3'):
        maxPolys = 0x180;
        break;
    default:
        maxPolys = 0x100;
        break;
    }

#if IN_SEP12 || IN_SEP13
    xShadowManager_Init(total_npcs + 10, maxPolys);
#else
    switch (globals.sceneCur->sceneID) {
    case IDTAG('H','S','0','1'):
        maxCaches = 6;
        break;
    default:
        maxCaches = 3;
        break;
    }

    xShadowManager_Init(total_npcs + 10, maxPolys, maxCaches);
#endif

    iTRC_CHECK();
#endif

    xQuickCullInit(xEntGetAllEntsBox());
    zGridInit(s);
#if !IN_JUL19
    iTRC_CHECK();
#endif
    zTransient::scene_enter();
    xLightVolume::scene_enter();
#if IN_JUL19
    zSmokeSceneEnter();
#endif
    zSplashSceneEnter();
    zFlameEmitter::scene_enter();
    zSpotlight::scene_enter();
    zSparkSceneEnter();

    zCombatInit();
    zCombatSystemReset();
    zNPCCombatReset();

    zReticle_Init();

    S32 lkitCount = xSTAssetCountByType('LKIT');
    void* lkitData;
    for (S32 i = 0; i < lkitCount; i++) {
        lkitData = xSTFindAssetByType('LKIT', i, NULL);
        xLightKit_Prepare(lkitData);
    }

    xFXHighDynamicRangeSetBackgroundDefault(s->parameters->hdrGlow, s->parameters->hdrDarken, true);

    pDiskIndicator = new (eMemStaticType_0, 0) zHud::DiskIndicator;
    zHud::hud_system::instance().add(pDiskIndicator);

#if !IN_JUL19
    globals.timeMultiplier = 1.0f;
#endif

    for (i = 0; i < s->baseCount[eBaseTypePlatform]; i++) {
        zPlatform* pobj = (zPlatform*)s->baseList[eBaseTypePlatform];
        zPlatform_ReReset(pobj, s);
    }

#if !IN_JUL19
    zScene_SetMinVSync();
#endif

    globals.sceneCur->enableDrawing = true;

    iSndSuspendCD(FALSE);

#if !IN_JUL19
    iTRC_CHECK();
    gInSceneResetOrInit = false;
#endif
}

#if !IN_JUL19
void zScene_SetMinVSync()
{
    if (zGameIsPaused()) {
        globals.minVSyncCnt = 1;
        return;
    }

    switch (globals.sceneCur->sceneID) {
    case IDTAG('B','M','0','1'):
    case IDTAG('C','I','0','3'):
    case IDTAG('F','T','0','1'):
    case IDTAG('F','T','0','3'):
    case IDTAG('F','T','0','4'):
    case IDTAG('H','S','0','1'):
    case IDTAG('L','D','0','1'):
    case IDTAG('L','D','0','4'):
    case IDTAG('N','I','0','1'):
    case IDTAG('N','I','0','3'):
    case IDTAG('N','J','0','1'):
    case IDTAG('N','J','0','2'):
    case IDTAG('N','J','0','3'):
    case IDTAG('O','M','0','1'):
    case IDTAG('O','M','0','3'):
    case IDTAG('O','M','0','4'):
    case IDTAG('R','S','0','1'):
        globals.minVSyncCnt = 2;
        break;
    default:
        globals.minVSyncCnt = 1;
        break;
    }
}
#endif

void zSceneExit(S32 beginReload)
{
#if !IN_JUL19
    if (globals.cmgr) {
        zCutsceneMgrFinishExit(globals.cmgr);
    }
#endif

    xLightKit_Enable(NULL, xglobals->currWorld);

    zLaserBeam::additional_lasers = NULL;
    zScene* s = globals.sceneCur;
#if !IN_JUL19
    zHud::DashMeter::pDashMeter = NULL;
#endif

    zGridExit(s);

    zSceneForAllBase(zSceneExitSoundIteratorCB, (void*)NULL);

    z::lightweight_manager::exit();

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    iFMVSceneExit();
#endif

    xSndMgrSceneExit();

    iSndSuspendCD(TRUE);

    iFuncProfileDump();

    RpWorld* world = s->env->geom->world;

    xModel_SceneExit(world);
    zFX_SceneExit(world);
    zFXRibbonPool_SceneReset();

    xFXHighDynamicRangeSceneExit();

    zEntEventAll(NULL, 0, eEventRoomEnd);

    zEntEventAll(NULL, 0, eEventSceneEnd);

    if (globals.sceneCur->pendingPortal) {
        char nextScene[8], curScene[8];

        strcpy(nextScene, xUtil_idtag2string(globals.sceneCur->pendingPortal->passet->sceneID));
        strcpy(curScene, xUtil_idtag2string(globals.sceneCur->sceneID));
        if (curScene[0] == nextScene[3]) {
            DECOMP_FORCEVREGS(0);
        }
    }

    gOccludeCount = 0;

    if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
        zSceneSave(s);
    }

    zSurfaceExit();
    zLightDestroyAll();
    xEntSceneExit();

    zUIMgrExit(s);

    zSceneObjHashtableExit();

    xModelBucket_Deinit();

    zHud::hud_system::instance().destroy();
    zAnimListExit();

    zNPCMgr_sceneFinish();

    zDispatcher_sceneFinish();
    zFlameEmitter::scene_exit();
    zSpotlight::scene_exit();

    zLaserBeam::scene_exit();
    zFrozoneIceSceneExit();
#if !IN_JUL19
    zSmashRingSceneExit();
    zShrapnelEmitterSceneExit();
    zTransientModelSceneExit();
#endif
    xModelWarpSceneExit();
    xModelBlur::scene_exit();
    zSplashSceneExit();
    zSmokeSceneExit();
    xLightVolume::scene_exit();
    zSparkSceneExit();
    zGrass::scene_exit();
    zWaterhoseMgr::Remove();
    zFlameThrowerMgr::Remove();
    timehandler_mgr.clear();

    iWaterSceneExit();

    zTransient::scene_exit();

    xDecalDestroy();
    xDecal::scene_exit();

    xScreenWarp::scene_exit();

    xScrFxLensFlare_SceneExit();

    zParticleSceneExit();
    xParticleBatchSceneExit();
    xPTankPoolSceneExit();

    xRenderSceneExit();

    xDebugGraphSceneExit();

    if (beginReload) {
        xSTUnLoadSceneMany(globals.sceneCur->sceneID, 5);
        xMemPopBase(sMemDepthJustHIPStart);

        sMemDepthJustHIPStart = -1;
    } else {
        xSTUnLoadSceneMany(globals.sceneCur->sceneID, 7);

        globals.screen = NULL;

        xMemPopBase(sMemDepthSceneStart);

        sMemDepthSceneStart = -1;
        sMemDepthJustHIPStart = -1;
    }

    zPlayerUnloadHIP();

    xSndMgrSceneExit();

    ZSCENE_PRINT(xUtil_idtag2string(globals.sceneCur->sceneID));

    globals.sceneCur = NULL;

    xSceneExit(s);
}

#if IN_JUL19
void zSceneUpdateSFXWidgets()
{
    zScene* s = globals.sceneCur;
    xSoundFXUpdateEnvironmentalStreamSounds((xSoundFX*)s->baseList[eBaseTypeSoundFX], s->baseCount[eBaseTypeSoundFX]);
}
#endif

void zSceneSwitch(zPortal* p, S32 forceSameScene)
{
    globals.sceneCur->pendingPortal = p;

#if !IN_JUL19
    globals.sceneFirst = 0;
#endif

    xPortalAsset* passet = globals.sceneCur->pendingPortal->passet;

#if !IN_JUL19
    if (globals.sceneCur->sceneID != globals.sceneCur->pendingPortal->passet->sceneID || forceSameScene) {
        zUIIncrediblesSetPauseType(PAUSE_STATS);
        zGamePause();
    }
#endif

    if (zSceneLeavingLevel()) {
        gLevelChanged = TRUE;
    } else {
        gLevelChanged = FALSE;
    }

    U32 nextSceneID = passet->sceneID;
    if (!forceSameScene && nextSceneID == globals.sceneCur->sceneID) {
        U32 PlayerMarkerStartID = passet->assetMarkerID;
        U32 PlayerMarkerStartCamID = passet->assetCameraID;
        F32 PlayerStartAngle = passet->ang;
        globals.player.checkpoint.initCamID = PlayerMarkerStartCamID;

        if (PlayerStartAngle >= 1000.0f) {
            pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID);
            if (pointer && pointer->valid()) {
                ZPLAYER->frame->mat.pos = pointer->loc;
            } else {
                xMarkerAsset* marker = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID);
                if (marker) {
                    xEnt& player = *ZPLAYER;
                    xVec3& loc = *(xVec3*)&player.model->Mat->pos;
                    loc = player.frame->mat.pos = marker->pos;
                }
            }
        } else {
            pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID);
            if (pointer && pointer->valid()) {
                xEntFrame* frame = ZPLAYER->frame;
                frame->mat.pos = pointer->loc;
                frame->rot.angle = DEG2RAD(pointer->yaw);
                frame->rot.axis = xVec3::m_UnitAxisY;
                xMat3x3Euler(&ZPLAYER->frame->mat, frame->rot.angle, 0.0f, 0.0f);
                xMat4x3Copy((xMat4x3*)ZPLAYER->model->Mat, &frame->mat);

                zCamReset(frame->mat);
#if IN_JUL19
                ZPLAYER->SetCamera();
#endif
            } else {
                U32 size;
                xMarkerAsset* m = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID, &size);
                if (m) {
                    xVec3Copy(&ZPLAYER->frame->mat.pos, &m->pos);
                    xVec3Copy((xVec3*)&ZPLAYER->model->Mat->pos, &m->pos);

                    zCamReset(*xEntGetFrame(ZPLAYER));
                }

                xEntFrame* frame = ZPLAYER->frame;
                frame->rot.angle = DEG2RAD(PlayerStartAngle);
                frame->rot.axis = xVec3::m_UnitAxisY;
                xMat3x3Euler(&frame->mat, frame->rot.angle, 0.0f, 0.0f);
                *(xMat3x3*)ZPLAYER->model->Mat = frame->mat;

                zCamReset(frame->mat);
#if IN_JUL19
                ZPLAYER->SetCamera();
#endif
            }
        }

        globals.sceneCur->pendingPortal = NULL;
    }
}

namespace DBG_Persist
{
    inline void Reset() {}
    inline void IncTypeCount(const xSerial*, S32) {}
    inline void LogEachItem(const xSerial*, U32) {}
    inline void LogFinalStats(const xSerial*, U32, S32) {}
    inline void AddTweaks() {}
} // namespace DBG_Persist

void zSceneSave(zScene* ent)
{
    xSerial xser;
    xSerial* s = &xser;

    DBG_Persist::AddTweaks();
    DBG_Persist::Reset();

    s->setClient(IDTAG('P','L','Y','R'));

    s->Write_b1(1);

    zCutsceneMgrSave(NULL, s);

    s->setClient(IDTAG('C','N','T','R'));

    s->Write_b1(1);

#if !IN_JUL19
    zUIIncrediblesSave(s);
#endif

    zGameExtras_Save(s);

    U32 serialSceneID = ent->sceneID;
    s->setClient(serialSceneID);

    s->Write_b1(1);

    xSceneSave(ent, s);

    s->Write(offsetx);
    s->Write(offsety);

    for (S32 i = 0; i < globals.sceneCur->num_base; i++) {
        xBase* b = globals.sceneCur->base[i];

        if (b) {
            if (b->baseFlags & k_XBASE_IS_PERSISTENT) {
                DBG_Persist::IncTypeCount(s, b->baseType);

                switch (b->baseType) {
                case eBaseTypeTrigger:
                    zEntTriggerSave((zEntTrigger*)b, s);
                    break;
                case eBaseTypePlayer:
                    break;
                case eBaseTypeEnv:
                    zEnvSave((zEnv*)b, s);
                    break;
                case eBaseTypeFog:
                    xFogSave((xFog*)b, s);
                    break;
                case eBaseTypeLight:
                    zLightSave((zLight*)b, s);
                    break;
                case eBaseTypePlatform:
                    zPlatform_Save((zPlatform*)b, s);
                    break;
                case eBaseTypeCamera:
                    zCamMarkerSave((zCamMarker*)b, s);
                    break;
                case eBaseTypeDoor:
                    break;
                case eBaseTypeSavePoint:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeItem:
                    break;
                case eBaseTypeStatic:
                    zEntSimpleObj_Save((zEntSimpleObj*)b, s);
                    break;
                case eBaseTypeDynamic:
                    break;
                case eBaseTypeMovePoint:
                    zMovePointSave((zMovePoint*)b, s);
                    break;
                case eBaseTypeTimer:
                    xTimerSave((xTimer*)b, s);
                    break;
                case eBaseTypeBubble:
                    break;
                case eBaseTypePortal:
                    zPortalSave((zPortal*)b, s);
                    break;
                case eBaseTypeGroup:
                    xGroupSave((xGroup*)b, s);
                    break;
                case eBaseTypePendulum:
                    zPendulum_Save((zPendulum*)b, s);
                    break;
                case eBaseTypeFFX:
                case eBaseTypeVFX:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeCounter:
                    xCounterSave((xCounter*)b, s);
                    break;
                case eBaseTypeHangable:
                    zEntHangable_Save((zEntHangable*)b, s);
                    break;
                case eBaseTypeButton:
                    zEntButton_Save((zEntButton*)b, s);
                    break;
                case eBaseTypeProj:
                    break;
                case eBaseTypeSurface:
                    zSurfaceSave((xSurface*)b, s);
                    break;
                case eBaseTypeDestructObj:
                    break;
                case eBaseTypeScript:
                    zScriptSave((zScript*)b, s);
                    break;
                case eBaseTypeProgressScript:
                    zProgressScript_Save((zProgressScript*)b, s);
                    break;
                case eBaseTypeVolume:
                    ((xVolume*)b)->Save(s);
                    break;
                case eBaseTypeDispatcher:
                    zDispatcher_Save((st_ZDISPATCH_DATA*)b, s);
                    break;
                case eBaseTypeCond:
                    zConditionalSave((zConditional*)b, s);
                    break;
                case eBaseTypeProjectileType:
                case eBaseTypeNPC:
                    break;
                case eBaseTypeLobMaster:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeEGenerator:
                    zEGenerator_Save((zEGenerator*)b, s);
                    break;
                case eBaseTypeTaskBox:
                    ((ztaskbox*)b)->write(*s);
                    break;
                case eBaseTypeCameraFly:
                    zCameraFly_Save((zCameraFly*)b, s);
                    break;
                case eBaseTypeCameraTweak:
                    zCameraTweak_Save((zCameraTweak*)b, s);
                    break;
                case eBaseTypeTrainCar:
                    ((zTrainCar*)b)->Save(s);
                    break;
                case eBaseTypeCutsceneMgr:
                    DECOMP_FORCEVREGS(0);
                    break;
                default:
                    break;
                }

                DBG_Persist::LogEachItem(s, b->id);
            }
        }
    }

#if IN_JUL19
    zUIIncrediblesSave(s);
#endif

    DBG_Persist::LogFinalStats(s, serialSceneID, 1);
}

void zSceneLoad(zScene* ent)
{
#if IN_JUL19
    zBulletTime_Init();
#endif

    xSerial xser;
    xSerial* s = &xser;

    s->setClient(IDTAG('P','L','Y','R'));

    DBG_Persist::AddTweaks();
    DBG_Persist::Reset();

    S32 sceneExist = 0;
    s->Read_b1(&sceneExist);
    if (sceneExist) {
        zCutsceneMgrLoad(NULL, s);
    }

    s->setClient(IDTAG('C','N','T','R'));

    sceneExist = 0;
    s->Read_b1(&sceneExist);

    if (sceneExist) {
#if !IN_JUL19
        zUIIncrediblesLoad(s);
#endif

        zGameExtras_Load(s);
    }

    U32 serialSceneID = ent->sceneID;
    s->setClient(serialSceneID);

    sceneExist = 0;
    s->Read_b1(&sceneExist);

    if (sceneExist) {
        xSceneLoad(ent, s);

        s->Read(&offsetx);
        s->Read(&offsety);

        for (U16 i = 0; i < globals.sceneCur->num_base; i++) {
            xBase* b = globals.sceneCur->base[i];

            if (b->baseFlags & k_XBASE_IS_PERSISTENT) {
                DBG_Persist::IncTypeCount(s, b->baseType);

                switch (b->baseType) {
                case eBaseTypeTrigger:
                    zEntTriggerLoad((zEntTrigger*)b, s);
                    break;
                case eBaseTypePlayer:
                    break;
                case eBaseTypePickup:
                    break;
                case eBaseTypeEnv:
                    zEnvLoad((zEnv*)b, s);
                    break;
                case eBaseTypeFog:
                    xFogLoad((xFog*)b, s);
                    break;
                case eBaseTypeLight:
                    zLightLoad((zLight*)b, s);
                    break;
                case eBaseTypePlatform:
                    zPlatform_Load((zPlatform*)b, s);
                    break;
                case eBaseTypeCamera:
                    zCamMarkerLoad((zCamMarker*)b, s);
                    break;
                case eBaseTypeDoor:
                    break;
                case eBaseTypeSavePoint:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeItem:
                    break;
                case eBaseTypeStatic:
                    zEntSimpleObj_Load((zEntSimpleObj*)b, s);
                    break;
                case eBaseTypeDynamic:
                    break;
                case eBaseTypeMovePoint:
                    zMovePointLoad((zMovePoint*)b, s);
                    break;
                case eBaseTypeTimer:
                    xTimerLoad((xTimer*)b, s);
                    break;
                case eBaseTypeBubble:
                    break;
                case eBaseTypePortal:
                    zPortalLoad((zPortal*)b, s);
                    break;
                case eBaseTypeGroup:
                    xGroupLoad((xGroup*)b, s);
                    break;
                case eBaseTypePendulum:
                    zPendulum_Load((zPendulum*)b, s);
                    break;
                case eBaseTypeFFX:
                case eBaseTypeVFX:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeCounter:
                    xCounterLoad((xCounter*)b, s);
                    break;
                case eBaseTypeHangable:
                    zEntHangable_Load((zEntHangable*)b, s);
                    break;
                case eBaseTypeButton:
                    zEntButton_Load((zEntButton*)b, s);
                    break;
                case eBaseTypeProj:
                    break;
                case eBaseTypeSurface:
                    zSurfaceLoad((xSurface*)b, s);
                    break;
                case eBaseTypeDestructObj:
                    break;
                case eBaseTypeScript:
                    zScriptLoad((zScript*)b, s);
                    break;
                case eBaseTypeProgressScript:
                    zProgressScript_Load((zProgressScript*)b, s);
                    break;
                case eBaseTypeVolume:
                    ((xVolume*)b)->Load(s);
                    break;
                case eBaseTypeDispatcher:
                    zDispatcher_Load((st_ZDISPATCH_DATA*)b, s);
                    break;
                case eBaseTypeCond:
                    zConditionalLoad((zConditional*)b, s);
                    break;
                case eBaseTypeProjectileType:
                case eBaseTypeNPC:
                    break;
                case eBaseTypeLobMaster:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeEGenerator:
                    zEGenerator_Load((zEGenerator*)b, s);
                    break;
                case eBaseTypeTaskBox:
                    ((ztaskbox*)b)->read(*s);
                    break;
                case eBaseTypeCameraFly:
                    zCameraFly_Load((zCameraFly*)b, s);
                    break;
                case eBaseTypeCameraTweak:
                    zCameraTweak_Load((zCameraTweak*)b, s);
                    break;
                case eBaseTypeCutsceneMgr:
                    DECOMP_FORCEVREGS(0);
                    break;
                default:
                    break;
                }

                DBG_Persist::LogEachItem(s, b->id);
            }
        }

#if IN_JUL19
        zUIIncrediblesLoad(s);
#endif
    }

    DBG_Persist::LogFinalStats(s, serialSceneID, 0);
}

void zSceneReset()
{
#if !IN_JUL19
    gInSceneResetOrInit = true;
#endif

    zScene* s = globals.sceneCur;

    zLaserBeam::additional_lasers = NULL;

    gOccludeCount = 0;

#if !IN_JUL19
    if (!zHud::hud_system::instance().is_shown()) {
        zHud::hud_system::instance().show();
    }
#endif

    globals.player.ControlOff = 0;

    xFXHighDynamicRangeReset();
    xScrFX_PulseGlaresReset();
    xScreenWarp::reset();

#if !IN_JUL19
    xDecal::reset();

    xScrFxLetterboxReset();
#endif

    zParticleReset();
    xParticleBatchReset();

    zFXRibbonPool_SceneReset();
#if !IN_JUL19
    zFX_SceneReset();
#endif

    zMusicKill();

    xModelBlur::reset_all();

#if !IN_JUL19
    zPickup::ResetAll();
#endif
    zThrowableSystemReset();
#if !IN_JUL19
    zSmashRingReset();
#endif

    zShrapnel_Reset();

#if !IN_JUL19
    zShrapnelEmitterReset();
    zTransientModelReset();
#endif

    ztalkbox::reset_all();

    z::lightweight_manager::reset();

    zCameraTweakGlobal_Reset();

    zCamMarkerReset();

    zTransient::reset();

#if !IN_JUL19
    if (globals.cmgr) {
        zCutsceneMgrReset(globals.cmgr);
    }
#endif
    globals.cmgr = NULL;

    zEntEventAll(NULL, 0, eEventRoomEnd);

    zEntEventAll(NULL, 0, eEventSceneEnd);

    zSceneSave(s);

#if IN_JUL19
    zSceneAutoSave();

    xSndMgrStopSounds(-3);
#else
    xSndMgrStopSounds(-3, false);
#endif
    xSndMgrUpdate();

#if !IN_JUL19
    xRumble::Manager::Get().Reset();

    zPlayerReset(ZPLAYER);
#endif
    zPlayer_LoadCheckPoint();

#if !IN_JUL19
    zCamReset(*xEntGetFrame(ZPLAYER));
#endif

    for (S32 i = 0; i < s->num_base; i++)
        if (s->base[i]) {
            switch (s->base[i]->baseType) {
            default:
                zEntEvent(NULL, 0, s->base[i], eEventReset, NULL, NULL, 0, FE_YES);
                break;
            case eBaseTypeGroup:
                break;
            case eBaseTypeCounter:
                xCounterReset(s->base[i]);
                break;
#if IN_JUL19
            case eBaseTypePlayer:
                zPlayerReset((zEnt*)s->base[i]);
                break;
#endif
            case eBaseTypePlatform:
                zPlatform_Reset((zPlatform*)s->base[i], globals.sceneCur);
                break;
            case eBaseTypePendulum:
                zPendulum_Reset((zPendulum*)s->base[i], globals.sceneCur);
                break;
            case eBaseTypeHangable:
                zEntHangable_Reset((zEntHangable*)s->base[i]);
                break;
            case eBaseTypeLobMaster:
                zEntEvent(s->base[i], eEventReset);
                break;
            case eBaseTypeEGenerator:
                zEGenerator_Reset((zEGenerator*)s->base[i], globals.sceneCur);
                break;
            case eBaseTypeDuplicator:
                ((zDuplicator*)s->base[i])->reset();
                break;
            case eBaseTypeEnv: {
                zEnv* env = (zEnv*)s->base[i];
                if (env)
                break;
            }
            }
        }

    zSceneResetLightKits();

    zReactiveReset();

    zSpotlight::reset_all();
    zLaserBeam::reset_all();
    zGrass::reset();

    iWaterReset();

    zDustReset();

    zInteraction_SceneReset(globals.sceneCur);
    zIcon_Reset();
#if !IN_JUL19
    zCheatReset();
#endif
    zHangable_Reset();
    zGrapple_Reset();
    zCombo_Setup();

#if !IN_JUL19
    zFlameThrowerMgr::Reset();
    zIncrediSlamMgr::Reset();
    zWaterhoseMgr::Reset();
#endif

    xLightVolume::reset_all();

    zLightningReset();

    zNPCMgr_sceneReset();

    zSceneLoad(globals.sceneCur);

    zSceneEnableVisited(s);

    xSerialTraverse(zSceneSetup_serialTraverseCB);

    xUpdateCull_Reset(globals.updateMgr);
    xUpdateCull_Update(globals.updateMgr);

    zGridReset(s);

    zRubbleGeneratorReset(s);

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    zEntEventAll(NULL, 0, eEventSceneReset);

    xUpdateCull_Update(globals.updateMgr);

    zLOD_Update(100);

    zGameExtras_SceneReset();

#if IN_JUL19
    zPlayer_LoadCheckPoint();
#endif
    xEntLoadCheckPoint();
#if IN_JUL19
    zPlayer_LoadCheckPoint();
#endif
    zCamPreset::apply_on_reset();

#if !IN_JUL19
    gInSceneResetOrInit = false;
#endif
}

void zSceneStoreCheckPoint(U32 initialCameraID)
{
    zSceneStoreCheckPoint(ZPLAYER->frame->mat.pos, xatan2(ZPLAYER->frame->mat.at.x, ZPLAYER->frame->mat.at.z), initialCameraID);
}

void zSceneStoreCheckPoint(const xVec3& pos, F32 rot, U32 initialCameraID)
{
    zPlayer_StoreCheckPoint(pos, rot, initialCameraID);

    xEntStoreCheckPoint();
}

void zSceneDiskSpin(F32 fSeconds)
{
    pDiskIndicator->spin(fSeconds);
}

static void ActivateCB(xBase* base)
{
    base->baseFlags &= (U8)~k_XBASE_IS_UPDATE_CULLED;
    if (base->baseType == eBaseTypeNPC) {
        ((zNPC::common*)base)->culling_changed();
    }
}

static void DeactivateCB(xBase* base)
{
    base->baseFlags |= k_XBASE_IS_UPDATE_CULLED;

    if (base->baseType == eBaseTypeNPC) {
        ((zNPC::common*)base)->culling_changed();
    }
}

void zSceneSetup()
{
    zScene* s = globals.sceneCur;

    globals.cmgr = NULL;

    xSceneSetup(s);

    xModelInstStaticAlloc = TRUE;

    zThrowableSystemStartScenePrepare();

#if !IN_JUL19
    zCheatReset();
#endif

    zUIMgrInit(s);

    s->gravity = -50.0f;
    s->drag = 0.08f;
    s->flags = 5;

    zNPCMgr_scenePostInit();

    if (s->baseCount[eBaseTypeVolume]) {
        zVolumeSetup();
    }

#if IN_JUL19
    U32 dontcaresize;
    xCutscene_Init(xSTFindAssetByType('CTOC', 0, &dontcaresize));
#else
#if !IN_SEP12 && !IN_SEP13
    iFMVScenePostInit();
#endif

    xCutscene_InitBegin();

    U32 dontcaresize;
    S32 CutsceneTocCount = xSTAssetCountByType('CTOC');
    for (S32 i = 0; i < CutsceneTocCount; i++) {
        xCutscene_InitTOC(xSTFindAssetByType('CTOC', i, &dontcaresize));
    }
    xCutscene_InitEnd();
#endif

    gCurEnv = NULL;
    for (S32 i = 0; i < s->num_base; i++) {
        xBase* b = s->base[i];
        if (b) {
            switch (b->baseType) {
            case eBaseTypeEnv:
                gCurEnv = (zEnv*)b;
                zEnvSetup(gCurEnv);
                break;
            case eBaseTypeNPC:
                ((zNPC::base*)b)->setup();
                break;
            case eBaseTypeDuplicator:
                ((zDuplicator*)b)->setup();
                break;
            case eBaseTypePlatform:
                zPlatform_Reset((zPlatform*)b, s);
                zPlatform_Setup((zPlatform*)b, s);
                break;
            case eBaseTypeMovePoint:
                zMovePointSetup((zMovePoint*)b, s);
                break;
            case eBaseTypePendulum:
                zPendulum_Reset((zPendulum*)b, s);
                zPendulum_Setup((zPendulum*)b, s);
                break;
            case eBaseTypeButton:
                zEntButton_Reset((zEntButton*)b, s);
                zEntButton_Setup((zEntButton*)b, s);
                break;
            case eBaseTypeStatic:
                zEntSimpleObj_Setup((zEntSimpleObj*)b);
                break;
            case eBaseTypeTrackPhysics:
                zEntSimpleObj_Setup((zEntSimpleObj*)b);
                break;
            case eBaseTypeDispatcher:
                zDispatcher_InitDep((st_ZDISPATCH_DATA*)b, s);
                break;
            case eBaseTypeEGenerator:
                zEGenerator_Setup((zEGenerator*)b, s);
                zEGenerator_Reset((zEGenerator*)b, s);
                break;
            case eBaseTypeSurface:
                zSurfaceSetup((xSurface*)b);
                break;
            case eBaseTypeGroup:
                xGroupSetup((xGroup*)b);
                break;
            case eBaseTypeCameraFly:
                zCameraFly_Setup((zCameraFly*)b);
                break;
            case eBaseTypeDestructObj:
                break;
            case eBaseTypeBoulder:
                xEntBoulder_Setup((xEntBoulder*)b);
                break;
            case eBaseTypeZipLine:
                zZipLineSetup((zZipLine*)b, s);
                break;
            case eBaseTypeTrainCar:
                ((zTrainCar*)b)->Setup();
                break;
            case eBaseTypeUnknown:
            case eBaseTypePickup:
            case eBaseTypeTeleportBox:
            case eBaseTypeBusStop:
            case eBaseTypeDiscoFloor:
            case eBaseTypeTaxi:
            case eBaseTypeHUD_text:
            case eBaseTypeVolume:
            case eBaseTypeHangable:
            case eBaseTypeProgressScript:
                break;
            }
        }
    }

    zTransient::setup();
    zFlameEmitter::setup_all();
    zSpotlight::setup_all();

    zLaserBeam::setup_all();
    zGrass::setup();
    zEntHangable_SetupFX();

    ZPLAYER->SceneSetup();

    for (S32 i = 0; i < s->num_base; i++) {
        if (s->base[i]) {
            switch (s->base[i]->baseType) {
            case eBaseTypeMovePoint:
                xMovePointSplineSetup((xMovePoint*)s->base[i]);
                break;
            case eBaseTypeNPC:
                ((zNPC::base*)s->base[i])->scene_setup();
                break;
            }
        }
    }
    z::lightweight_manager::scene_setup();

    zCineFXSceneSetup();

    iWaterSceneEnter(globals.currWorld);

    zParticleSetup();

    zSceneEnableVisited(s);

    xSerialTraverse(zSceneSetup_serialTraverseCB);

    zUIIncrediblesInit();

    enableScreenAdj = 0;

#if IN_JUL19
    zLOD_Setup();
#else
    zLOD_Setup(s->parameters->lodFadeDistance);
#endif

    for (S32 i = 0; i < s->num_base; i++) {
        if (s->base[i] && s->base[i]->baseType == eBaseTypeNPC) {
            xEnt* ent = (xEnt*)s->base[i];
            zLODTable* lod = zLOD_Get(ent);
            if (lod) {
                if (lod->lodBucket[2]) {
                    ent->entShadow->shadowModel = lod->lodBucket[2][0]->Data;
                } else if (lod->lodBucket[1]) {
                    ent->entShadow->shadowModel = lod->lodBucket[1][0]->Data;
                }
            }
        }
    }

    zHangable_SceneInit(globals.sceneCur);

    S32 max_drivensort_iters = 256;
    U32 driven_swapped = 0, i, j;
    do {
        driven_swapped = 0;
        for (i = 0; i < s->num_update_base; i++) {
            xEnt* bdriven = (xEnt*)s->update_base[i];
            if ((bdriven->baseFlags & k_XBASE_IS_ENTITY) && bdriven->driver) {
                for (j = i + 1; j < s->num_update_base; j++) {
                    if (bdriven->driver == s->update_base[j]) {
                        xBase* btmp = s->update_base[i];
                        s->update_base[i] = s->update_base[j];
                        s->update_base[j] = btmp;
                        driven_swapped = 1;
                    }
                }
            }
        }

        max_drivensort_iters--;
        if (!max_drivensort_iters) {
            break;
        }
    } while (driven_swapped);

    zSceneResetLightKits();

    zEntSimpleObj** entList = (zEntSimpleObj**)&s->act_ents[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup]];
    U32 entCount = s->baseCount[eBaseTypeStatic];
    zReactiveSceneEnter();
    zRubbleGeneratorSceneSetup(s);
    zEntSimpleObj_MgrInit(entList, entCount);

    {
        xEnt** entList = &s->act_ents[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup]];
#if IN_JUL19
        S32 entCount = s->baseCount[eBaseTypeStatic] + s->baseCount[eBaseTypePlatform] + s->baseCount[eBaseTypePendulum] +
                       s->baseCount[eBaseTypeHangable] + s->baseCount[eBaseTypeDestructObj] + s->baseCount[eBaseTypeBoulder] +
                       s->baseCount[eBaseTypeNPC] + s->baseCount[eBaseTypeButton] + s->baseCount[eBaseTypeEGenerator];
#else
        S32 entCount = s->num_act_ents - s->baseCount[eBaseTypeTrigger] - s->baseCount[eBaseTypePickup];
#endif
        S32 i, j;
        U32 k, numPrimeMovers = 0, numDriven = 0;

        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                ent->_isCulled = 0;
            }
        }

        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                if (ent->driver) {
                    if (!ent->_isCulled) {
                        ent->_isCulled = 2;
                        numDriven++;
                    }

                    while (ent->driver) {
                        ent = ent->driver;
                    }

                    if (!ent->_isCulled) {
                        ent->_isCulled = 1;
                        numPrimeMovers++;
                    }
                }
            }
        }

        U32 numGroups = 0;
        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && s->base[i]->baseType == eBaseTypeGroup) {
                xGroup* grp = (xGroup*)s->base[i];
                for (j = 0; j < grp->linkCount; j++) {
                    if (grp->link->srcEvent == eEventSceneBegin && grp->link->dstEvent == eEventGroupUpdateTogether) {
                        numGroups++;
                        U32 gcnt = xGroupGetCount(grp);
                        for (k = 0; k < gcnt; k++) {
                            xBase* gbase = xGroupGetItemPtr(grp, k);
                            if (gbase && (gbase->baseFlags & k_XBASE_IS_ENTITY)) {
                                xEnt* gent = (xEnt*)gbase;
                                if (gent->_isCulled) {
                                    if (gent->_isCulled == 1) {
                                        numPrimeMovers--;
                                    } else {
                                        numDriven--;
                                    }
                                    gent->_isCulled = 0;
                                }
                            }
                        }
                    }
                }
            }
        }

        xGroup* driveGroupList = NULL;
        if (numPrimeMovers) {
            U32 currMover = 0;
            U32 allocsize = numPrimeMovers * sizeof(xGroup) + numPrimeMovers * sizeof(xGroupAsset) +
                            (numPrimeMovers + numDriven) * sizeof(xBase*);
            driveGroupList = (xGroup*)RwMallocL(allocsize, rwMEMHINTDUR_NADURATION, 4442);
            memset(driveGroupList, 0, allocsize);
            xGroupAsset* grpAssetList = (xGroupAsset*)&driveGroupList[numPrimeMovers];
            xBase** grpBaseList = (xBase**)&grpAssetList[numPrimeMovers];
            for (U32 i = 0; i < numPrimeMovers; i++) {
                driveGroupList[i].baseType = eBaseTypeGroup;
                driveGroupList[i].asset = &grpAssetList[i];
                driveGroupList[i].flg_group |= 1;
            }
            for (S32 i = 0; i < s->num_base; i++) {
                if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                    xEnt* ent = (xEnt*)s->base[i];
                    if (ent->_isCulled == 1) {
                        xGroupAsset* gasset = driveGroupList[currMover].asset;
                        driveGroupList[currMover].item = grpBaseList;
                        *grpBaseList = ent;
                        grpBaseList++;
                        gasset->itemCount++;

                        for (j = 0; j < s->num_base; j++) {
                            if (s->base[j] && (s->base[j]->baseFlags & k_XBASE_IS_ENTITY)) {
                                xEnt* other = (xEnt*)s->base[j];
                                if (other->_isCulled == 2) {
                                    while (other->driver) {
                                        other = other->driver;
                                    }
                                    if (ent == other) {
                                        *grpBaseList = s->base[j];
                                        grpBaseList++;
                                        gasset->itemCount++;
                                    }
                                }
                            }
                        }

                        if (gasset->itemCount > 1) {
                            numGroups++;
                        }

                        currMover++;
                    }
                }
            }
        }

        xGroup** tempGrpList = NULL;
        if (numGroups) {
            tempGrpList = (xGroup**)RwMallocL(numGroups * sizeof(xGroup*), rwMEMHINTDUR_NADURATION, 4508);
            xGroup** tempGrpCurr = tempGrpList;
            for (i = 0; i < s->num_base; i++) {
                if (s->base[i] && s->base[i]->baseType == eBaseTypeGroup) {
                    xGroup* grp = (xGroup*)s->base[i];
                    for (j = 0; j < grp->linkCount; j++) {
                        if (grp->link->srcEvent == eEventSceneBegin && grp->link->dstEvent == eEventGroupUpdateTogether) {
                            *tempGrpCurr = grp;
                            tempGrpCurr++;
                        }
                    }
                }
            }

            for (U32 i = 0; i < numPrimeMovers; i++) {
                if (driveGroupList[i].asset->itemCount > 1) {
                    *tempGrpCurr = &driveGroupList[i];
                    tempGrpCurr++;
                }
            }
        }

        globals.updateMgr = xUpdateCull_Init((void**)entList, entCount, tempGrpList, numGroups);
        globals.updateMgr->activateCB = (xUpdateCullMgrCallback)ActivateCB;
        globals.updateMgr->deactivateCB = (xUpdateCullMgrCallback)DeactivateCB;

        FloatAndVoid defaultDist, lodDist;
        defaultDist.f = xsqr(70.0f), lodDist.f = 0.0f;
        for (i = 0; i < entCount; i++) {
            zLODTable* lod = zLOD_Get(entList[i]);
            if (lod) {
                if (0.0f == lod->noRenderDist) {
                    lod = NULL;
                } else {
                    lodDist.f = xsqr(10.0f + xsqrt(lod->noRenderDist));
                }
            }
            xUpdateCull_SetCB(globals.updateMgr, entList[i], xUpdateCull_DistanceSquaredCB, lod ? lodDist.v : defaultDist.v);
        }

        if (tempGrpList) {
            RwFree(tempGrpList);
        }

        if (driveGroupList) {
            RwFree(driveGroupList);
        }

        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                ent->_isCulled = 0;
            }
        }
    }

    zNPC::set_update_cull();
    z::bomb::scene_setup();

    xScrFxFade(&g_BLACK, &g_CLEAR, 1.0f, 0);

    zThrowableSystemFinishScenePrepare();

    xModelInstStaticAlloc = FALSE;

    zUIMgrEnableHDR(false);
}

void zSceneSetObjectLightKit(xLightKit* objLightKit)
{
    if (objLightKit) {
        S32 f;
        zScene* zsc = globals.sceneCur;
        for (f = 0; f < zsc->num_base; f++) {
            if (zsc->base[f] && (zsc->base[f]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* tgtent = (xEnt*)zsc->base[f];
                if (tgtent->model) {
                    xModelSetLightKit(tgtent->model, objLightKit);
                }
            }
        }
    }
}

void zSceneResetLightKits()
{
    S32 i;
    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;
    if (easset->bspLightKit) {
        globals.sceneCur->env->lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit);
    }

    if (easset->objectLightKit) {
        xLightKit* objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
        zSceneSetObjectLightKit(objLightKit);
    }
    S32 lkitCount = xSTAssetCountByType('LKIT');
    for (i = 0; i < lkitCount; i++) {
        xLightKit* lkit = (xLightKit*)xSTFindAssetByType('LKIT', i, NULL);
        if (lkit->groupID) {
            xGroup* group = (xGroup*)zSceneFindObject(lkit->groupID);
            if (group) {
                U32 j;
                U32 nitam = xGroupGetCount(group);
                for (j = 0; j < nitam; j++) {
                    xBase* itamz = xGroupGetItemPtr(group, j);
                    if (itamz && (itamz->baseFlags & k_XBASE_IS_ENTITY)) {
                        xEnt* entitam = (xEnt*)itamz;
                        if (entitam->model) {
                            xModelSetLightKit(entitam->model, lkit);
                        }
                    }
                }
            }
        }
    }
}

S32 zSceneSetup_serialTraverseCB(U32 clientID, xSerial* xser)
{
    char uiName[16];
    S32 val = 0;

    xser->Read_b1(&val);
    if (!val) {
        return 1;
    }

    sprintf(uiName, "%s", xUtil_idtag2string(clientID));
    uiName[1] = ' ';
    strcat(uiName, " VISITED");

    xBase* UIptr = zSceneFindObject(xStrHash(uiName));
    if (UIptr) {
        UIptr->baseFlags |= k_XBASE_IS_ENABLED;
    }

    return 1;
}

#define NUM_PAUSE_TIMERS 10

F32 gSceneUpdateTime;
static xVec3 sOldPosPlayer;
static xVec3 sOldPosCamera;
static U32 sSuddenMove;

void zSceneUpdate(F32 elapsedSec)
{
    if (0.0f == elapsedSec) {
        return;
    }

    S32 i;

    S32 isPaused = zGameIsPaused();

    gSceneUpdateTime = elapsedSec;

#if !IN_JUL19
    zScene_SetMinVSync();
#endif

    ZPLAYER->SetEnemyIsNear(false);
    zCombatSystemFrameStart();

    if (globals.cmgr) {
        zCutsceneMgrUpdate(globals.cmgr, globals.sceneCur, elapsedSec);
    } else {
        zHud::hud_system::instance().update(elapsedSec);
    }

    if (globals.DisabledCutsceneDoneMgr) {
        zEntEvent(globals.DisabledCutsceneDoneMgr, globals.DisabledCutsceneDoneMgr, eEventDone);
        globals.DisabledCutsceneDoneMgr = NULL;
    }

    F32 apadx = 0.0f, apady = 0.0f;

    if (enableScreenAdj) {
        if (globals.pad0->pressed & k_XPAD_C) {
            offsetx = oldOffsetx;
            offsety = oldOffsety;
        }

        if (globals.pad0->pressed & k_XPAD_B) {
            offsetx = 0.0f;
            offsety = 0.0f;
        }

        if (globals.pad0->analog1.x > 45.0f) {
            apadx = globals.pad0->analog1.x - 45.0f;
            apadx = apadx > 90.0f ? 90.0f : apadx;
        }

        if (globals.pad0->analog1.x < -45.0f) {
            apadx = 45.0f + globals.pad0->analog1.x;
            apadx = apadx < -90.0f ? -90.0f : apadx;
        }

        if (globals.pad0->analog1.y > 45.0f) {
            apady = globals.pad0->analog1.y - 45.0f;
            apady = apady > 90.0f ? 90.0f : apady;
        }

        if (globals.pad0->analog1.y < -45.0f) {
            apady = 45.0f + globals.pad0->analog1.y;
            apady = apady < -90.0f ? -90.0f : apady;
        }

        if (globals.pad0->on & k_XPAD_UP) {
            offsety -= 0.001f;
        } else if (globals.pad0->on & k_XPAD_DOWN) {
            offsety += 0.001f;
        } else if (globals.pad0->on & k_XPAD_LEFT) {
            offsetx -= 0.001f;
        } else if (globals.pad0->on & k_XPAD_RIGHT) {
            offsetx += 0.001f;
        }

        if (globals.pad0->pressed & (k_XPAD_UP | k_XPAD_RIGHT | k_XPAD_DOWN | k_XPAD_LEFT)) {
            xSndMgrPlay(xSndMgrGetSoundGroup("mnu4_dial_click"), 0, NULL);
        }

        offsetx += 0.00006f * apadx;
        offsety += 0.00006f * apady;

        if (offsetx > 0.2f) {
            offsetx = 0.2f;
        }

        if (offsetx < -0.2f) {
            offsetx = -0.2f;
        }

        if (offsety > 0.2f) {
            offsety = 0.2f;
        }

        if (offsety < -0.2f) {
            offsety = -0.2f;
        }
    }

    zScene* pScene = globals.sceneCur;
    xBase** ppBaseObjs = pScene->update_base;

    ztextbox::update_all(*pScene, elapsedSec);
    ztalkbox::update_all(*pScene, elapsedSec);
    zUIMgrUpdate(elapsedSec);

    if (!isPaused) {
#if IN_JUL19
        zHangable_Update(elapsedSec);
#else
        zCheatUpdate(elapsedSec);
#endif

        zInteraction_Update(elapsedSec);

        zIcon_Update(elapsedSec);

        zRubbleGeneratorUpdate(pScene, elapsedSec);

        zCombo_Update(elapsedSec);
    } else {
        zCombo_Paused();
    }

    if (ZPLAYER->model) {
        if (xVec3Dist(&sOldPosPlayer, (xVec3*)&ZPLAYER->model->Mat->pos) > 5.0f ||
            xVec3Dist(&sOldPosCamera, &globals.cam->mat.pos) > 5.0f) {
            sSuddenMove = TRUE;
        } else {
            sSuddenMove = FALSE;
        }
    }

    sOldPosPlayer = *(xVec3*)&ZPLAYER->model->Mat->pos;
    sOldPosCamera = globals.cam->mat.pos;

    xUpdateCull_Update(globals.updateMgr, sSuddenMove ? 100 : 5);

    for (i = 0; i < pScene->num_update_base; i++) {
        xBase* bob = ppBaseObjs[i];

        if (!(bob->baseFlags & k_XBASE_IS_ENABLED)) {
            continue;
        }

        if (bob->baseFlags & k_XBASE_IS_UPDATE_CULLED) {
            continue;
        }

        switch (bob->baseType) {
        case eBaseTypeUIFont:
            if (((xEnt*)bob)->update) {
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            }
            break;
#if IN_JUL19
        case eBaseTypeZipLine:
            if (((xEnt*)bob)->update && !isPaused)
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            break;
#endif
        case eBaseTypeTrigger:
        case eBaseTypePickup:
        case eBaseTypePlatform:
        case eBaseTypeDoor:
        case eBaseTypeSavePoint:
        case eBaseTypeItem:
        case eBaseTypeStatic:
        case eBaseTypeDynamic:
        case eBaseTypePendulum:
        case eBaseTypeHangable:
        case eBaseTypeButton:
        case eBaseTypeDestructObj:
        case eBaseTypeEGenerator:
        case eBaseTypeNPC:
        case eBaseTypeBoulder:
        case eBaseTypeTeleportBox:
        case eBaseTypeDuplicator:
            if (((xEnt*)bob)->update && !isPaused)
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            break;
        case eBaseTypeTrainCar:
        {
            xEnt* ent = (xEnt*)bob;
            if (ent->update && !isPaused) {
                ent->update(ent, pScene, elapsedSec);
            }
            break;
        }
        case eBaseTypeTimer:
            if (isPaused) {
                static U32 sUITimers[NUM_PAUSE_TIMERS];
                static U32 init = FALSE;
                if (!init) {
                    for (S32 timer = 0; timer < NUM_PAUSE_TIMERS; timer++) {
                        char str[32];
                        sprintf(str, "pause_timer%d", timer);
                        sUITimers[timer] = xStrHash(str);
                    }
                    init = TRUE;
                }

                for (S32 timer = 0; timer < NUM_PAUSE_TIMERS; timer++)
                    if (bob->id == sUITimers[timer]) {
                        xTimerUpdate(bob, pScene, elapsedSec);
                        break;
                    }
            } else {
                xTimerUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeScript:
            if (!isPaused) {
                zScriptUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeFog:
            if (!isPaused) {
                xFogUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeLight:
            if (!isPaused) {
                zLightUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeSurface:
            if (!isPaused || ((xSurface*)bob)->type == 3)
                zSurfaceUpdate(bob, pScene, elapsedSec);
            break;
        case eBaseTypeCameraFly:
            if (!isPaused)
                zCameraFly_Update(bob, pScene, elapsedSec);
            break;
        case eBaseTypeFunctionGenerator:
            if (!isPaused) {
                xFunctionGenerator* fg = (xFunctionGenerator*)bob;
                fg->Update(elapsedSec);
            }
            break;
        }
    }

#if !IN_JUL19
    if (ZPLAYER->Get_nearEnemy()) {
        zBulletTime_Stop();
    }
#endif

    if (!isPaused) {
        zEntSimpleObj_MgrCustomUpdate(pScene, elapsedSec);
    }

#if !IN_JUL19
    xCMupdate(elapsedSec);
#endif

    if (!isPaused) {
        xFXHighDynamicRangeUpdate(elapsedSec);

        zReactiveUpdate(elapsedSec);
        zSpotlight::update_all(elapsedSec);

        zFrozoneIceUpdate(elapsedSec);
#if !IN_JUL19
        zSmashRingUpdate(elapsedSec);
        zShrapnelEmitterUpdate(elapsedSec);
        zTransientModelUpdate(elapsedSec);
#endif
        zLaserBeam::update_all(elapsedSec);
#if !IN_JUL19
        zHangable_Update(elapsedSec);
#endif
        zFlameEmitter::update_all(elapsedSec);

        zSmokeUpdate(elapsedSec);
        zSplashUpdate(elapsedSec);
        zSparkUpdate(pScene, elapsedSec);
        zGrass::update(elapsedSec);
        zDustUpdate(elapsedSec);

        zPickup::UpdateAll(elapsedSec);

        iWaterUpdate(elapsedSec);

        zActionLineUpdate(elapsedSec);

        zLightningUpdate(elapsedSec);

        zShrapnel_Update(elapsedSec);

        zTransient::update(elapsedSec);

        zFXUpdate(elapsedSec);

        zLOD_Update(sSuddenMove ? 100 : 5);

        zParticleUpdate(elapsedSec);
#if !IN_JUL19
        zParticleCustomUpdate(elapsedSec);
#endif

        xDecal::update(elapsedSec);
        xDecalUpdate(elapsedSec);

        zWaterhoseMgr::Update(elapsedSec);
        zFlameThrowerMgr::Update(elapsedSec);
        zIncrediSlamMgr::Update(elapsedSec);

        timehandler_mgr.update(elapsedSec);
        xScreenWarp::update(elapsedSec);
#if IN_JUL19
        xCMupdate(elapsedSec);
#endif

        z::lightweight_manager::update(elapsedSec);

        if (pScene->pendingPortal) {
#if IN_JUL19
            zGameStateSwitch(eGameState_SceneSwitch);
#else
            if (pScene->pendingPortal->passet->sceneID == SCENE_ID_MNU_START) {
                zGameStateSwitch(eGameState_Exit);
            } else {
                zGameStateSwitch(eGameState_SceneSwitch);
            }
#endif
        }
    }
}

#if !IN_JUL19
#define NUM_CALLBACKS 2

static void (*zSceneSpecialRender_curFunc[NUM_CALLBACKS])() = { NULL, NULL };
static S32 zSceneSpecialRender_numFuncs;

void zSceneSpecialRenderSet(void (*callback)())
{
    if (!callback) {
        return;
    }

    if (zSceneSpecialRender_numFuncs >= NUM_CALLBACKS) {
        return;
    }

    zSceneSpecialRender_curFunc[zSceneSpecialRender_numFuncs] = callback;
    zSceneSpecialRender_numFuncs++;
}

static void zSceneSpecialRenderGo()
{
    if (zSceneSpecialRender_numFuncs >= 1) {
        for (S32 i = 0; i < zSceneSpecialRender_numFuncs; i++) {
            zSceneSpecialRender_curFunc[i]();
        }

        zSceneSpecialRender_numFuncs = 0;
    }
}
#endif

void zSceneRenderPreFX()
{
    zScene* s = globals.sceneCur;
    globals.currWorld = s->env->geom->world;

    if (!s->enableDrawing) {
        return;
    }

    iDrawSetDisplayOffset(offsetx, offsety);

    xLightKit_Enable(NULL, globals.currWorld);

    if (!gGCwaterDisable) {
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
        zRenderState(SDRS_GCWaterBumpGen);
#endif
        iWaterBumpGen();
    }

    zRenderState(SDRS_SkyBack);
    xSkyDome_Render();

    zRenderState(SDRS_Environment);

    zLightAddLocalEnv();

    zEnvRender(s->env);
    zLightRemoveLocalEnv();

    xScene* sc = s;

    zRenderState(SDRS_OpaqueModels);

    U32 shadowHackCase = 0;
    xEnt** entptr = &sc->act_ents[sc->num_act_ents - 1];
    xEnt** entlast = &sc->act_ents[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup] + s->baseCount[eBaseTypeStatic]];

    xModelBucket_Begin();

    zEntSimpleObj_MgrUpdateRender(globals.currWorld, sTimeElapsed);

    zEntSimpleObj_MgrCustomRender();

    zReactiveRender();

    while (entptr >= entlast) {
        xEnt* ent = *entptr;

        if (ent->collType != k_XENT_COLLTYPE_TRIG) {
            if (ent->collType == k_XENT_COLLTYPE_PC) {
                shadowHackCase = 1;
            }
            else if (ent->render) {
                ent->render(ent);
            }
        }

        entptr--;
    }

    zRubbleGeneratorRender();
#if !IN_JUL19
    zShrapnelEmitterRender();
    zTransientModelRender();

    z::lightweight_manager::render();
#endif

    zShrapnel_Render();

    if (shadowHackCase == 1) {
        ZPLAYER->render(ZPLAYER);

        xLightKit_Enable(NULL, globals.currWorld);
    }

#if IN_JUL19
    z::lightweight_manager::render();
#endif

    xModelBucket_RenderOpaqueBegin();
    xModelBucket_RenderOpaque(-1);

    zGrass::render();
    zDustRender();

#if !IN_JUL19
    zPickup::RenderAll();
#endif

    xModelBucket_RenderAlphaBegin();

    if (xModelBucket_RenderAny(1)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(1);
    }

    xLightKit_Enable(NULL, globals.currWorld);

#if IN_JUL19
    zPickup::RenderAll();
#endif

    if (xModelBucket_RenderAny(5)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(5);
    }

    if (globals.cmgr && globals.cmgr->csn->Ready) {
        if (!globals.sceneCur->env->lightKit) {
            xLightKit* objLightKit = NULL;
            zEnv* zen = globals.sceneCur->zen;
            xEnvAsset* easset = zen->easset;
            if (easset->objectLightKit) {
                objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
            }
            if (objLightKit) {
                xLightKit_Enable(objLightKit, globals.currWorld);
            }
        } else {
            xLightKit_Enable(globals.sceneCur->env->lightKit, globals.currWorld);
        }

        xCutscene_Render(globals.cmgr->csn, NULL, NULL, NULL);

        xLightKit_Enable(NULL, globals.currWorld);
    }

    if (xModelBucket_RenderAny(9)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(9);
    }

    zSpotlight::early_render();

    xShadowManager_Render();

    xShadowSimple_Render();

    xFXHighDynamicRangeStartRender();

    xLightVolume::render_all();

    xDecal::render_all();
    xDecalRender();

    if (xModelBucket_RenderAny(11)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(11);
    }

    zFrozoneIceRender();

    zRenderState(SDRS_Lightning);
    zLightningRender();

    zActionLineRender();

    xFXRibbon::render_all();

    zCombatSystemRenderEffects();

#if IN_JUL19
    zLaserBeam::render_all();
#endif
    zSpotlight::render_all();
    zSplashRender();

#if !IN_JUL19
    if (globals.cmgr && globals.cmgr->csn->Ready) {
        xModelBucket_RenderAlphaBegin();
    }
#endif

    if (xModelBucket_RenderAny(13)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(13);
    }

    zRenderState(SDRS_AlphaModels);

#if !IN_JUL19
    zRenderState(SDRS_Environment);
#endif

    xEnvRender(s->env, true);

#if IN_JUL19
    xModelBucket_RenderAlphaLayer(24);
#else
    zRenderState(SDRS_AlphaModels);
    xModelBucket_RenderAlphaLayer(23);
#endif

    xLightKit_Enable(NULL, globals.currWorld);

    if (xModelBucket_RenderAny(7)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(7);
    }

    zInteraction_Render();
    zReticle_Render();

    zNPCMgr_scenePostRender();

#if !IN_JUL19
    zLaserBeam::render_all();
#endif
    zFlameEmitter::render_all();

    zTransient::render();

    if (xModelBucket_RenderAny(24)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(24);
    }

    zParticleRender();

    xPTankPoolRender();

    if (xModelBucket_RenderAny(26)) {
        zRenderState(SDRS_AlphaModels);
#if IN_JUL19
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
#endif
        xModelBucket_RenderAlphaLayer(26);
    }

    if (xModelBucket_RenderAny(28)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(28);
    }

#if IN_JUL19
    z::lightweight_manager::post_render_3d();
#endif

    zWaterhoseMgr::Render();

    zIncrediSlamMgr::Render();
#if !IN_JUL19
    zSmashRingRender();
#endif
    xModelBlur::render_all();

#if !IN_JUL19
    z::lightweight_manager::post_render_3d();
    z::lightweight_manager::post_render_2d();
#endif

    ZPLAYER->RenderEffects();

    if (xModelBucket_RenderAny(31)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(31);
    }

#if !IN_JUL19
    zSceneSpecialRenderGo();
#endif

    xModelBucket_RenderAlphaEnd();
}

static void zSceneRenderPlayerAgain()
{
    if (globals.draw_player_after_fx) {
#if !IN_JUL19
        ZPLAYER->Set_wasUpdated(true);
#endif

        zRenderState(SDRS_OpaqueModels);

        ZPLAYER->Render();
        xLightKit_Enable(NULL, globals.currWorld);
    }
}

static void zSceneRenderPostFX()
{
#if IN_JUL19
    if (globals.sceneCur->enableDrawing) {
        zRenderState(SDRS_Glare);
        xScrFXGlareRender(globals.cam->mat);
        xScrFX_PulseGlaresRender(globals.cam->mat);
        z::lightweight_manager::post_render_2d();
        xScrFXFullScreenGlareRender();
    }
#endif

    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_Sony || zGameStateGet() == eIntroState_Publisher) {
            render_mem_card_no_space(bytesNeeded, availOnDisk, neededFiles, zGameStateGet() == eIntroState_Sony);
        }
    }

    if (globals.sceneCur->enableDrawing) {
        xScreenWarp::render(globals.screen->icam);

        xFXHighDynamicRangeRender(globals.screen->icam);

        xScrFxLensFlare_Render(globals.screen->icam);
    }

    iScrFxBegin();

    xScrFxRenderLetterBox(globals.screen->icam);
    iScrFxEnd();

    RwCameraEndUpdate(globals.screen->icam);

#if !IN_JUL19
    if (gGameMode != eGameMode_Game) {
        RwCameraClear(globals.screen->icam, NULL, rwCAMERACLEARZ);
    }
#endif

    RwCameraBeginUpdateWrapper(globals.screen->icam);
    zRenderState(SDRS_Font);
    ztextbox::render_all();
    xDrawTextRender();
    ztalkbox::render_all();

    ZPLAYER->RenderCustomUI();

    zUIMgrRender();

    if (zPlayerGlobals::ENABLE_HUD) {
        eGameMode mode = (eGameMode)zGameModeGet();

#if IN_JUL19
        if (mode != eGameMode_Game) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
#endif

        switch (mode) {
        case eGameMode_Load:
            break;
        case eGameMode_Options:
        case eGameMode_Save:
        case eGameMode_Pause:
        case eGameMode_MonsterGallery:
        case eGameMode_Game:
            zRenderState(SDRS_HUD);

            zHud::hud_system::instance().render();
            break;
        }
    }

    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_Sony || zGameStateGet() == eIntroState_Publisher) {
            render_mem_card_no_space(bytesNeeded, availOnDisk, neededFiles, zGameStateGet() == eIntroState_Sony);
        }
    }

    xCMrender();
    xTRCRender();

    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_License) {
            xScrFxDrawScreenSizeRectangle();
        }
    }

    model_poly_count_helper();
}

void zSceneRender()
{
    zRenderStateBegin();

    if (globals.sceneCur->enableDrawing) {
        zSceneRenderPreFX();

#if !IN_JUL19
        zRenderState(SDRS_Glare);
        xScrFXGlareRender(globals.cam->mat);
        xScrFX_PulseGlaresRender(globals.cam->mat);
        xScrFXFullScreenGlareRender();
#endif

        xScrFxRender(globals.screen->icam);
    }

#if IN_JUL19
    if (globals.sceneCur->enableDrawing) {
#else
    if (globals.sceneCur->enableDrawing && ZPLAYER->Get_wasRendered()) {
#endif
        zSceneRenderPlayerAgain();
    }

    zSceneRenderPostFX();

    if (ZPLAYER->WasRendered()) {
        ZPLAYER->PostRenderCleanup();
    }
}

struct IDBasePair
{
    U32 id;
    xBase* base;
};

static IDBasePair* scobj_idbps;
static S32 scobj_size = -1;
static S32 nidbps = -1;

static void zSceneObjHashtableInit(S32 nobj)
{
    scobj_idbps = (IDBasePair*)xMEMALLOC(nobj * sizeof(IDBasePair), 0);
    memset(scobj_idbps, 0, nobj * 8);

    scobj_size = nobj;
    nidbps = 0;
}

static void zSceneObjHashtableExit()
{
    scobj_idbps = NULL;
    scobj_size = -1;
    nidbps = -1;
}

static S32 zSceneObjHashtableUsage() { return nidbps; }

void zSceneObjHashtableAdd(U32 id, xBase* base)
{
    S32 k = id & (scobj_size - 1);
    S32 chkd = 0;
    while (chkd < scobj_size) {
        IDBasePair* idbp = &scobj_idbps[k];
        if (!idbp->id) {
            idbp->id = id;
            idbp->base = base;
            nidbps++;
            return;
        }

        if (++k == scobj_size) {
            k = 0;
        }

        chkd++;
    }
}

static xBase* zSceneObjHashtableGet(U32 id)
{
    S32 k = id & (scobj_size - 1);
    S32 chkd = 0;
    while (chkd < scobj_size) {
        IDBasePair* idbp = &scobj_idbps[k];
        if (idbp->id == id) {
            return idbp->base;
        }
        if (!idbp->id) {
            return NULL;
        }

        if (++k == scobj_size) {
            k = 0;
        }

        chkd++;
    }

    return NULL;
}

xBase* zSceneFindObject(U32 gameID)
{
    return zSceneObjHashtableGet(gameID);
}

char* zSceneGetName(U32 gameID)
{
    xBase* b = zSceneFindObject(gameID);
    if (b) {
        return zSceneGetName(b);
    }

    const char* n = xSTAssetName(gameID);
    if (n) {
        return (char*)n;
    }

    return "";
}

char* zSceneGetName(xBase* b)
{
    if (b) {
        const char* n = xSTAssetName(b->id);
        if (n) {
            return (char*)n;
        }
    }

    return "";
}

void zSceneForAllBase(zSceneCallback func, void* data)
{
    zScene* s = globals.sceneCur;

    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            if (!func(s->base[i], s, data)) {
                break;
            }
        }
    }
}

void zSceneForAllBase(zSceneCallback func, S32 baseType, void* data)
{
    zScene* s = globals.sceneCur;
    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            if (baseType == s->base[i]->baseType) {
                if (!func(s->base[i], s, data)) {
                    break;
                }
            }
        }
    }
}

static xBase* zSceneExitSoundIteratorCB(xBase* b, zScene*, void*)
{
    xSndMgrStopChildren((xEnt*)b);
    return b;
}

void zSceneMemLvlChkCB()
{
}

U32 zSceneLeavingLevel()
{
    char c;
    char d;
    char current[4] = { 0 };
    char dest[4] = { 0 };
    strncpy(current, xStrupr(xUtil_idtag2string(globals.sceneCur->sceneID)), 4);
    strncpy(dest, xStrupr(xUtil_idtag2string(globals.sceneCur->pendingPortal->passet->sceneID)), 4);
    c = current[0];
    d = dest[0];
    if (c == d) {
        return FALSE;
    }

    return TRUE;
}

const char* zSceneGetLevelName(U32 sceneID)
{
    S32 world, task;

    zDispatcher_FindWorldTask(sceneID, world, task);

    char c1 = sceneID >> 24;
    char c2 = (sceneID >> 16) & 0xFF;
    char c3 = (sceneID >> 8) & 0xFF;
    char c4 = sceneID & 0xFF;
    char name[32];
    sprintf(name, "UI TXT SCENE %c%c%c%c", c1, c2, c3, c4);
    const char* text = xTextFindString(name);
    if (text)
        return text;
    return "????";
}

const char* zSceneGetAreaName(U32 sceneID)
{
    S32 world, task;

    zDispatcher_FindWorldTask(sceneID, world, task);

    if (world > 0 && task > 0) {
        char name[32];

        sprintf(name, "TASK TXT %d-%d", world, task);
        const char* text = xTextFindString(name);
        if (text)
            return text;
    }

    return "????";
}

U32 zSceneGetLevelIndex()
{
    S32 world, task;

    zDispatcher_FindWorldTask(globals.sceneCur->sceneID, world, task);
    return world > 0 ? world - 1 : 0;
}

U32 zSceneCalcProgress()
{
#if IN_JUL19
    return 0;
#else
    return zUIIncrediblesGetGameProgress();
#endif
}

void zScene_UpdateFlyToInterface(F32 dt)
{
    zPickup::UpdateFlyToInterfaceAll(dt);
}

void zSceneCardCheckStartup_set(S32 needed, S32 available, S32 files)
{
    bytesNeeded = needed;
    availOnDisk = available;
    neededFiles = files;
}

void zSceneEnableVisited(zScene* s)
{
    U32 uiNameID;
    char uiName[64];
    const char* sceneName;

    sceneName = xUtil_idtag2string(s->sceneID);
    strcpy(uiName, sceneName);

    uiName[1] = ' ';
    strcat(uiName, " VISITED");
    uiNameID = xStrHash(uiName);
    for (S32 i = 0; i < s->num_base; i++)
        if (s->base[i] && s->base[i]->baseType == eBaseTypeUI) {
            if (uiNameID == s->base[i]->id)
                s->base[i]->baseFlags |= k_XBASE_IS_ENABLED;
        }
}

void zSceneEnableScreenAdj(U32 enable)
{
    enableScreenAdj = enable;
}

void zSceneSetOldScreenAdj()
{
    oldOffsetx = offsetx;
    oldOffsety = offsety;
}

U32 zScene_ScreenAdjustMode() { return enableScreenAdj; }

#if IN_JUL19
static void zSceneAutoSave()
{
}
#endif

#define HIP_ASSET_VERSION 0xA000F

bool zSceneLoadPackFile(U32 id, S32 options, bool noLocalized, const char* filename)
{
#if !IN_JUL19
    sLoadingPackFile = true;
#endif

    S32 versionNumber;
    if (filename)
        versionNumber = xSTPreLoadScene(id, NULL, options, 4, filename);
    else
        versionNumber = xSTPreLoadScene(id, NULL, options, 0, NULL);

    if (!versionNumber && (options & XST_OPTS_MASKHH)) {
#if !IN_JUL19
        sLoadingPackFile = false;
#endif
        return false;
    }

    xSTQueueSceneAssets(id, options);

    F32 pdone;

    while ((pdone = xSTLoadStep(id)) < 1.0f) {
    }

    xSTDisconnect(id, options);

    if (!noLocalized && (options & XST_OPTS_MASKHH) == XST_OPTS_HIP) {
        S32 versionNumber;
        char buffer[256];
        if (filename) {
            char* token = strtok((char*)filename, ".");
            if (token)
                sprintf(buffer, "%s%s.HIP", token, xSTGetLocalizationCode());
            else
                sprintf(buffer, "%s%s.HIP", filename, xSTGetLocalizationCode());
            versionNumber = xSTPreLoadScene(id, NULL, XST_OPTS_LOCAL, 4, buffer);
        } else {
            versionNumber = xSTPreLoadScene(id, NULL, XST_OPTS_LOCAL, 0, NULL);
        }

        if (versionNumber >= HIP_ASSET_VERSION) {
            xSTQueueSceneAssets(id, XST_OPTS_LOCAL);

            F32 pdone;

            while ((pdone = xSTLoadStep(id)) < 1.0f) {
            }

            xSTDisconnect(id, XST_OPTS_LOCAL);
        }
    }

#if !IN_JUL19
    sLoadingPackFile = false;
#endif
    return true;
}
