#ifndef ZRENDERSTATE_H
#define ZRENDERSTATE_H

typedef enum _SDRenderState
{
    SDRS_Unknown,
    SDRS_Default,
    SDRS_OpaqueModels,
    SDRS_AlphaModels,
    SDRS_Bubble,
    SDRS_Projectile,
    SDRS_Font,
    SDRS_HUD,
    SDRS_Particles,
    SDRS_Lightning,
    SDRS_SkidMark,
    SDRS_Streak,
    SDRS_Tide,
    SDRS_SkyBack,
    SDRS_Environment,
    SDRS_NPCMatter,
    SDRS_NPCVisual,
    SDRS_NPCBossMeter,
    SDRS_Fill,
    SDRS_OOBFade,
    SDRS_OOBPlayerZ,
    SDRS_OOBPlayerAlpha,
    SDRS_OOBHand,
    SDRS_Glare,
    SDRS_Newsfish,
    SDRS_CruiseHUD,
    SDRS_DiscoFloorGlow,
    SDRS_FireCards,
    SDRS_SplashCones,
    SDRS_Water,
    SDRS_Grass,
    SDRS_WaterSkyDome,
    SDRS_LaserBeam,
    SDRS_Spotlight,
    SDRS_LightVolume,
    SDRS_Ribbon,
    SDRS_ScanLaser,
    SDRS_HDRBeginRender,
    SDRS_BlurAlpha,
    SDRS_ZParPTank,
    SDRS_XPTankPool,
    SDRS_UI,
    SDRS_IncrediBall,
    SDRS_Frozone,
    SDRS_SmashRing,
    SDRS_LaserBolt,
    SDRS_PatStunRings,
    SDRS_Decal,
    SDRS_UberLaser, // GUESSED NAME
    SDRS_GCWaterBumpGen, // GUESSED NAME
    SDRS_Total = -1
} SDRenderState; // GUESSED NAME

// sRSBits
// GUESSED NAMES
#define k_ZRENDERSTATE_TEXTUREFILTER 0x1
#define k_ZRENDERSTATE_TEXTUREADDRESS 0x2
#define k_ZRENDERSTATE_FOG 0x4
#define k_ZRENDERSTATE_VERTEXALPHA 0x8
#define k_ZRENDERSTATE_CULLMODE 0x10
#define k_ZRENDERSTATE_SRCBLEND 0x20
#define k_ZRENDERSTATE_DESTBLEND 0x40
#define k_ZRENDERSTATE_SHADEMODE 0x80
#define k_ZRENDERSTATE_ZWRITE 0x100
#define k_ZRENDERSTATE_ZTEST 0x200

void zRenderStateInit();
SDRenderState zRenderStateCurrent();
void zRenderStateBegin();
void zRenderState(SDRenderState next);

#endif
