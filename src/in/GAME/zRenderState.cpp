#include "xCommon.h"
#include "zRenderState.h"

#include "iCamera.h"
#include "xstransvc.h"

static SDRenderState sRS;
static U32 sRSBits = 0xFFFFFFFF;

void zRenderStateInit()
{
    sRS = SDRS_Unknown;
    sRSBits = 0xFFFFFFFF;
}

SDRenderState zRenderStateCurrent()
{
    return sRS;
}

void zRenderStateBegin()
{
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);

    iCameraSetFogRenderStates();

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);

    sRS = SDRS_Default;
    sRSBits = 0;

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEARMIPLINEAR);
}

void zRenderState(SDRenderState next)
{
    if (next == sRS) {
        return;
    }

    zRenderStateBegin();

    sRS = next; U32 customBits = 0;
    switch (sRS) {
    case SDRS_Default:
    case SDRS_OpaqueModels:
    case SDRS_AlphaModels:
    case SDRS_Projectile:
        break;
    case SDRS_UI:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        break;
    case SDRS_Tide:
    case SDRS_Environment:
        customBits = k_ZRENDERSTATE_CULLMODE;
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        break;
    case SDRS_Particles:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case SDRS_Lightning:
        customBits = k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_SkidMark:
    case SDRS_Streak:
        customBits = k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        break;
    case SDRS_Glare:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_NPCVisual:
        customBits = k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        break;
    case SDRS_NPCBossMeter:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        break;
    case SDRS_NPCMatter:
        customBits = k_ZRENDERSTATE_VERTEXALPHA;
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        break;
    case SDRS_Font:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_HUD:
        customBits = k_ZRENDERSTATE_FOG;
        iCameraSetFog(false);
        break;
    case SDRS_Bubble:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_CULLMODE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        break;
    case SDRS_SkyBack:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_Fill:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case SDRS_OOBFade:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        break;
    case SDRS_OOBPlayerZ:
        customBits = k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND |
                     k_ZRENDERSTATE_SHADEMODE;
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_OOBPlayerAlpha:
        customBits = k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_DESTBLEND;
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_OOBHand:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_Newsfish:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        break;
    case SDRS_CruiseHUD:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        break;
    case SDRS_DiscoFloorGlow:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_FireCards:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_SplashCones:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_Water:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA;
        iCameraSetFog(false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        break;
    case SDRS_Grass:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG;
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        iCameraSetFog(false);
        break;
    case SDRS_WaterSkyDome:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        iCameraSetFog(false);
        break;
    case SDRS_LaserBeam:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        iCameraSetFog(false);
        break;
    case SDRS_Spotlight:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        iCameraSetFog(false);
        break;
    case SDRS_LightVolume:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        iCameraSetFog(false);
        break;
    case SDRS_Ribbon:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_ScanLaser:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND |
                     k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        iCameraSetFog(false);
        break;
    case SDRS_HDRBeginRender:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_BlurAlpha:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
        iCameraSetFog(false);
        break;
    case SDRS_ZParPTank:
        customBits = k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_XPTankPool:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        break;
    case SDRS_IncrediBall:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        break;
    case SDRS_Frozone:
        customBits = k_ZRENDERSTATE_FOG;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        break;
#if !IN_JUL19
    case SDRS_SmashRing:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        break;
    case SDRS_LaserBolt:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_ZWRITE;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        iCameraSetFog(false);
        break;
    case SDRS_Decal:
        customBits = k_ZRENDERSTATE_TEXTUREADDRESS | k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA |
                     k_ZRENDERSTATE_CULLMODE | k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND |
                     k_ZRENDERSTATE_SHADEMODE | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
        break;
    case SDRS_PatStunRings:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_VERTEXALPHA | k_ZRENDERSTATE_SRCBLEND |
                     k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        break;
    case SDRS_UberLaser:
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        customBits |= k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND;
        break;
#if !IN_SEP12 && !IN_SEP13
    case SDRS_GCWaterBumpGen:
        customBits = k_ZRENDERSTATE_FOG | k_ZRENDERSTATE_DESTBLEND | k_ZRENDERSTATE_ZWRITE | k_ZRENDERSTATE_ZTEST;
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
        iCameraSetFog(false);
        break;
#endif
#endif
    case SDRS_Unknown:
    default:
        break;
    }

    U32 defBits = sRSBits & ~customBits;
    if (defBits) {
        if (defBits & k_ZRENDERSTATE_TEXTUREFILTER) {
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
        }

        if (defBits & k_ZRENDERSTATE_TEXTUREADDRESS) {
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);
        }

        if (defBits & k_ZRENDERSTATE_FOG) {
            iCameraSetFog(true);
        }

        if (defBits & k_ZRENDERSTATE_VERTEXALPHA) {
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        }

        if (defBits & k_ZRENDERSTATE_CULLMODE) {
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
        }

        if (defBits & k_ZRENDERSTATE_SRCBLEND) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        }

        if (defBits & k_ZRENDERSTATE_DESTBLEND) {
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        }

        if (defBits & k_ZRENDERSTATE_SHADEMODE) {
            RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
        }

        if (defBits & k_ZRENDERSTATE_ZWRITE) {
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
        }

        if (defBits & k_ZRENDERSTATE_ZTEST) {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        }
    }

    sRSBits = customBits;
}
