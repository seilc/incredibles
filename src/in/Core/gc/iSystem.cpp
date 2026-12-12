#include "xCommon.h"
#include "iSystem.h"

#include "xFX.h"
#include "xMath.h"
#include "xPad.h"
#include "xShadow.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "iAsync.h"
#include "iCamera.h"
#include "iFile.h"
#include "iFMV.h"
#include "iMemMgr.h"
#include "iPad.h"
#include "iSnd.h"
#include "iTime.h"
#include "iTRC.h"
#include "water/texcache.h"
#include "zMain.h"

#include <rwcore.h>
#include <rpworld.h>
#include <rpcollis.h>
#include <rpmatfx.h>
#include <rpskin.h>
#include <rphanim.h>
#include <rpusrdat.h>
#include <rpptank.h>
#include <dolphin.h>
#include <stdio.h>
#include <string.h>

#define MAX_ARAM_BLOCKS 32

struct AramAllocNode
{
    U32 pAramAddress;
    U32 uAllocByteCount;
    U32 uFlags;
};

struct GCAlarm
{
    OSAlarm alarm;
    OSThread* thread;
};

static U32 iRenderWareInit1();
static U32 iRenderWareInit2();
#if IN_JUL19
static void RenderWareExit();
#endif
static RwTexture* TextureRead(const RwChar* name, const RwChar* maskName);

static RwDebugHandler oldDebugHandler;
RwVideoMode sVideoMode;

S32 iRwResourcesEmptyArena()
{
    RwInt32 arena_size = RwResourcesGetArenaSize();
    RwResEntry* entry = RwResourcesAllocateResEntry(NULL, NULL, arena_size, NULL);
    while (entry == NULL && arena_size > 0) {
        arena_size -= 1024;
        entry = RwResourcesAllocateResEntry(NULL, NULL, arena_size, NULL);
    }
    if (entry) {
        U32* p = (U32*)(entry + 1);
        for (S32 i = 0; i < arena_size / sizeof(U32); i++) {
            p[i] = 0xDEADBEEF;
        }
        RwResourcesFreeResEntry(entry);
        return 1;
    }
    return 0;
}

void iVSync()
{
    VIWaitForRetrace();
}

S32 spew_warnings;

// UNUSED: needed to match (code from Rat GC)
static void myvcb(GXWarningLevel level, u32 id, const char* msg)
{
    if (spew_warnings) {
        OSReport("Level %d, Warning $03d: %s\n", level, id, msg);
    }
}

GXDrawSyncCallback old_dsc;

void my_dsc(U16 token)
{
}

static void FloatingPointErrorHandler(OSError error, OSContext* context, u32 dsisr, u32 dar)
{
    u32 fpscr = context->fpscr;

    fpscr &= ((fpscr & (FPSCR_VE | FPSCR_OE | FPSCR_UE | FPSCR_ZE | FPSCR_XE)) << 22) | FPSCR_VXSNAN | FPSCR_VXISI |
             FPSCR_VXIDI | FPSCR_VXZDZ | FPSCR_VXIMZ | FPSCR_VXVC | FPSCR_VXSOFT | FPSCR_VXSQRT | FPSCR_VXCVI;
    if (fpscr & FPSCR_VX) {
        OSReport("FPE: Invalid operation: ");
        if (fpscr & FPSCR_VXSNAN) {
            OSReport("SNaN\n");
        }
        if (fpscr & FPSCR_VXISI) {
            OSReport("Infinity - Infinity\n");
        }
        if (fpscr & FPSCR_VXIDI) {
            OSReport("Infinity / Infinity\n");
        }
        if (fpscr & FPSCR_VXZDZ) {
            OSReport("0 / 0\n");
        }
        if (fpscr & FPSCR_VXIMZ) {
            OSReport("Infinity * 0\n");
        }
        if (fpscr & FPSCR_VXVC) {
            OSReport("Invalid compare\n");
        }
        if (fpscr & FPSCR_VXSOFT) {
            OSReport("Software request\n");
        }
        if (fpscr & FPSCR_VXSQRT) {
            OSReport("Invalid square root\n");
        }
        if (fpscr & FPSCR_VXCVI) {
            OSReport("Invalid integer convert\n");
        }
    }
    if (fpscr & FPSCR_OX) {
        OSReport("FPE: Overflow\n");
    }
    if (fpscr & FPSCR_UX) {
        OSReport("FPE: Underflow\n");
    }
    if (fpscr & FPSCR_ZX) {
        OSReport("FPE: Zero division\n");
    }
    if (fpscr & FPSCR_XX) {
        OSReport("FPE: Inexact result\n");
    }
    context->srr0 += 4;
}

#if IN_JUL19
OSError last_error;
OSContext* last_context;

static void MemoryProtectionErrorHandler(OSError error, OSContext* context, u32 dsisr, u32 dar)
{
    last_error = error;
    last_context = context;
    if (context->fpscr) {
        null_func();
    }
}
#endif

#if !IN_JUL19
static U32 sNoOnscreenError;
static const GXColor skFatalBg = { 0x80, 0, 0, 0 };
static const GXColor skFatalFg = { 0xFF, 0xFF, 0xFF, 0 };
static char sDebuggerBuf[4096];

#pragma global_optimizer off
// GUESSED NAMES: locals
static void MyErrorHandler(OSError error, OSContext* context, u32 dsisr, u32 dar)
{
    u32 i;
    u32* p;
    S32 len = 0;

    if (error == OS_ERROR_PROTECTION && ((dsisr & 0x10) || dar > 0x1800000)) {
        return;
    }
    OSProtectRange(OS_PROTECT_CHAN3, NULL, 0, OS_PROTECT_CONTROL_RDWR);
    OSReport("Unhandled exception %d\n", error);
    OSReport("------------------------- Context 0x%08X -------------------------\n", context);
    for (i = 0; i < 16; i++) {
        OSReport("r%-2d  = 0x%08X (%14d)  r%-2d  = 0x%08X (%14d)\n", i, context->gpr[i], context->gpr[i], i + 16,
                 context->gpr[i + 16], context->gpr[i + 16]);
    }
    OSReport("LR   = 0x%08X                   CR   = 0x%08X\n", context->lr, context->cr);
    OSReport("SRR0 = 0x%08X                   SRR1 = 0x%08X\n", context->srr0, context->srr1);
    OSReport("DSISR= 0x%08X                   DAR  = 0x%08X\n", dsisr, dar);
    len += sprintf(sDebuggerBuf + len, "Exception %d\n", error);
    len += sprintf(sDebuggerBuf + len, "IP: 0x%8.8x  Mem: 0x%8.8x", context->srr0, dar);
    if (error == OS_ERROR_PROTECTION) {
        len += sprintf(sDebuggerBuf + len, " - %d", dsisr);
    }
    len += sprintf(sDebuggerBuf + len, "\n\n");
    OSReport("\nAddress:      Back Chain    LR Save\n");
    for (i = 0, p = (u32*)context->gpr[1]; p && (u32)p != 0xFFFFFFFF && i++ < 16; p = (u32*)*p) {
        if (p > (u32*)0x80000400 && p < (u32*)0x81800000) {
            OSReport("0x%08X:   0x%08X    0x%08X\n", p, p[0], p[1]);
            len += sprintf(sDebuggerBuf + len, "0x%08X: 0x%08X 0x%08X\n", p, p[0], p[1]);
        } else {
            OSReport("0x%08X:   BAD PTR\n", p);
            len += sprintf(sDebuggerBuf + len, "0x%08X: BAD PTR\n", p);
            break;
        }
    }
    OSReport("\nInstruction at 0x%X (read from SRR0) attempted to access invalid address 0x%X (read from DAR)\n",
             context->srr0, dar);
    if (!sNoOnscreenError) {
        OSFatal(skFatalFg, skFatalBg, sDebuggerBuf);
    }
}
#pragma global_optimizer reset

static void iSystemRegisterErrorHandlers()
{
    OSSetErrorHandler(OS_ERROR_DSI, (OSErrorHandler)MyErrorHandler);
    OSSetErrorHandler(OS_ERROR_ISI, (OSErrorHandler)MyErrorHandler);
    OSSetErrorHandler(OS_ERROR_ALIGNMENT, (OSErrorHandler)MyErrorHandler);
    OSSetErrorHandler(OS_ERROR_PROTECTION, (OSErrorHandler)MyErrorHandler);
}
#endif

static void TRCInit()
{
    iTRCDisk::Init();
    iTRCDisk::SetPadStopRumblingFunction(iPadStopRumble);
#if IN_JUL19
    iTRCDisk::SetSndKillFunction(iSndDIEDIEDIE);
    ResetButton::SetSndKillFunction(iSndDIEDIEDIE);
#else
    iTRCDisk::SetSndSuspendFunction(iSndSuspend);
    iTRCDisk::SetSndResumeFunction(iSndResume);
    iTRCDisk::SetMovieSuspendFunction(iFMVSuspend);
    iTRCDisk::SetMovieResumeFunction(iFMVResume);
    iTRCDisk::SetAsyncLoadSuspendFunction(iAsyncSuspend);
    iTRCDisk::SetAsyncLoadResumeFunction(iAsyncResume);
    ResetButton::SetSndKillFunction(iSndKill);
    ResetButton::SetMovieKillFunction(iFMVKill);
#endif
}

void iSystemGetWidthHeight(U32& uWidth, U32& uHeight, bool bPALMode)
{
    if (bPALMode) {
        uWidth = 512;
        uHeight = 528;
    } else {
        uWidth = 512;
        uHeight = 480;
    }
}

void iSystemInit(U32)
{
    GXSetMisc(GX_MT_XF_FLUSH, 8);
    OSInit();
    DVDInit();
    VIInit();
#if IN_JUL19
    __OSFpscrEnableBits = FPSCR_ZE;
    OSSetErrorHandler(OS_ERROR_FPE, (OSErrorHandler)FloatingPointErrorHandler);
    OSSetErrorHandler(OS_ERROR_PROTECTION, (OSErrorHandler)MemoryProtectionErrorHandler);
#endif
#if IN_SEP12 || IN_SEP13
    iSystemRegisterErrorHandlers();
#endif
    xDebugInit();
    xMemInit();
    iFileInit();
    iTimeInit();
    xPadInit();
    iRenderWareInit1();
    xSndMgrInit();
    TRCInit();
    xMathInit();
    xMath3Init();
}

void iSystemInitGraphics()
{
    iRenderWareInit2();
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    TexCacheInit();
#endif
    xShadowInit();
    xFXInit();
    old_dsc = GXSetDrawSyncCallback(my_dsc);
}

void iSystemExit()
{
    xDebugExit();
    xMathExit();
#if IN_JUL19
    RenderWareExit();
#else
    iSystemRWExit();
#endif
    xSndMgrExit();
    xPadKill();
    iFileExit();
    iTimeExit();
    xMemExit();
#if IN_JUL19
    OSHalt_L("(With apologies to Jim Morrison) This the end, my only friend, The End.", 480);
#else
    OSHalt_L("bye", (IN_SEP12 || IN_SEP13) ? 702 : 705);
#endif
}

static U32 RWAttachPlugins()
{
    if (!RpWorldPluginAttach()) {
        return 1;
    }
    if (!RpCollisionPluginAttach()) {
        return 1;
    }
    if (!RpMatFXPluginAttach()) {
        return 1;
    }
    if (!RpSkinPluginAttach()) {
        return 1;
    }
    if (!RpHAnimPluginAttach()) {
        return 1;
    }
    if (!RpUserDataPluginAttach()) {
        return 1;
    }
    if (!RpPTankPluginAttach()) {
        return 1;
    }
    return 0;
}

static U32 iRenderWareInit1()
{
    RwMemoryFunctions* pMemFuncs = NULL;
    RwMemoryFunctions newMemFuncs = { iMemMgrMalloc, iMemMgrFree, iMemMgrRealloc, iMemMgrCalloc };

    pMemFuncs = &newMemFuncs;
    if (!RwEngineInit(pMemFuncs, rwENGINEINITNOFREELISTS, 0x80000)) {
        return 1;
    }
    RwResourcesSetArenaSize(0x80000);
    if (RWAttachPlugins()) {
        return 1;
    }
    return 0;
}

RwGameCubeDeviceConfig deviceConfig;
GXRenderModeObj renderObject;

GXRenderModeObj myGXNtsc480IntDf = {
    VI_TVMODE_NTSC_INT,
    640,
    480,
    480,
    40,
    0,
    640,
    480,
    VI_XFBMODE_DF,
    GX_FALSE,
    GX_FALSE,
    { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 },
    { 8, 8, 10, 12, 10, 8, 8 },
};

GXRenderModeObj myGXPal528IntDf = {
    VI_TVMODE_PAL_INT,
    640,
    528,
    528,
    40,
    23,
    640,
    528,
    VI_XFBMODE_DF,
    GX_FALSE,
    GX_FALSE,
    { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 },
    { 8, 8, 10, 12, 10, 8, 8 },
};

static U32 iRenderWareInit2()
{
#if !IN_JUL19
    VISetBlack(TRUE);
    VIFlush();
    VIWaitForRetrace();
#endif
    renderObject = myGXNtsc480IntDf;
    if (zMainIsNTSC())
        renderObject = myGXNtsc480IntDf;
    else if (zMainIsPAL())
        renderObject = myGXPal528IntDf;
    renderObject.fbWidth = FB_XRES;
    renderObject.efbHeight = FB_YRES;
    renderObject.xfbHeight = FB_YRES;
    deviceConfig.renderMode = &renderObject;
    deviceConfig.pixFmt = 1;
    deviceConfig.fifoSize = 0x20000;
    RwEngineOpenParams openParams;
    openParams.displayID = &deviceConfig;
    if (!RwEngineOpen(&openParams)) {
#if !IN_JUL19
        VISetBlack(FALSE);
        VIFlush();
        VIWaitForRetrace();
#endif
        RwEngineTerm();
        return 1;
    }
    RwInt32 idx = RwEngineGetCurrentVideoMode();
    RwEngineGetVideoModeInfo(&sVideoMode, idx);
    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
#if !IN_JUL19
        VISetBlack(FALSE);
        VIFlush();
#endif
        return 1;
    }
    RwTextureSetReadCallBack(TextureRead);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
    xShadowInit();
    xFXInit();
    RwTextureSetMipmapping(TRUE);
    RwTextureSetAutoMipmapping(TRUE);
#if !IN_JUL19
    RwCamera* cam = iCameraCreate(FB_XRES, FB_YRES);
    RwRGBA bg = { 0, 0, 0, 0 };
    RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    RwCameraShowRaster(cam, NULL, 1);
    RwCameraShowRaster(cam, NULL, 1);
    iCameraDestroy(cam);
    VIWaitForRetrace();
    VISetBlack(FALSE);
    VIFlush();
#endif
    return 0;
}

#if IN_JUL19
static void RenderWareExit()
#else
void iSystemRWExit()
#endif
{
    RwBool ret;

    ret = RwEngineStop();
    ret = RwEngineClose();
    ret = RwEngineTerm();
}

void iSystemExitRWFailSafe()
{
    RwBool ret;

    ret = RwEngineStop();
    ret = RwEngineClose();
}

static RwTexture* TextureRead(const RwChar* name, const RwChar* maskName)
{
    char tmpname[256];
    S32 npWidth = 0, npHeight = 0, npDepth = 0, npFormat = 0;
    RwImage* img = NULL;
    RwRaster* rast = NULL;
    RwTexture* result;
    RwGameCubeRasterExtension* ext = NULL;
    U32 assetid;
    U32 tmpsize;

    sprintf(tmpname, "%s.rw3", name);
    assetid = xStrHash(tmpname);
    result = (RwTexture*)xSTFindAsset(assetid, &tmpsize);
    if (result && result->raster && result->raster->depth < 8) {
        ext = RwGameCubeRasterGetExtension(result->raster);
        if (!ext || ext->format != GX_TF_CMPR) {
            result = NULL;
        }
    }
    if (result) {
        strcpy(result->name, name);
        strcpy(result->mask, maskName);
    }
    return result;
}

void null_func()
{
}

extern "C" {

char* malloc(s32 msize)
{
    extern S32 the_heap;
    void* rt;

    if (msize <= 0) {
        return NULL;
    }
    rt = OSAllocFromHeap(the_heap, msize);
    if (rt == NULL) {
        null_func();
    }
    return (char*)rt;
}

void free(char* p)
{
    extern S32 the_heap;

    if (p != NULL) {
        OSFreeToHeap(the_heap, p);
    }
}

}

s32 iGetMinute()
{
    OSCalendarTime td;

    OSTicksToCalendarTime(OSGetTime(), &td);
    return td.min;
}

s32 iGetHour()
{
    OSCalendarTime td;

    OSTicksToCalendarTime(OSGetTime(), &td);
    return td.hour;
}

s32 iGetDay()
{
    OSCalendarTime td;

    OSTicksToCalendarTime(OSGetTime(), &td);
    return td.mday;
}

s32 iGetMonth()
{
    OSCalendarTime td;

    OSTicksToCalendarTime(OSGetTime(), &td);
    return td.mon + 1;
}

char* months[12] = { "January ", "February ", "March ",     "April ",   "May ",      "June ",
                     "July ",    "August ",   "September ", "October ", "November ", "December " };
char* dotw[7] = { "Sunday ", "Monday ", "Tuesday ", "Wednesday ", "Thursday ", "Friday ", "Saturday " };

u32 iGetCurrFormattedDate(char* p)
{
    OSCalendarTime td;
    char* tp = p;
    OSTicksToCalendarTime(OSGetTime(), &td);
    strcpy(p, dotw[td.wday]);
    strcat(p, months[td.mon]);
    p += strlen(p);
    if (td.mday >= 10) {
        *p++ = td.mday / 10 + '0';
    }
    *p++ = td.mday % 10 + '0';
    *p++ = ',';
    *p++ = ' ';
    *p++ = td.year / 1000 + '0';
    *p++ = td.year / 100 % 10 + '0';
    *p++ = td.year / 10 % 100 + '0';
    *p++ = td.year % 10 + '0';
    *p++ = '\0';
    return p - tp;
}

u32 iGetCurrFormattedTime(char* p)
{
    OSCalendarTime td;
    char* tp = p;
    S32 am = FALSE;

    OSTicksToCalendarTime(OSGetTime(), &td);
    if (td.hour < 12) {
        am = TRUE;
    } else {
        td.hour -= 12;
    }
    if (td.hour == 0) {
        td.hour = 12;
    }
    if (td.hour >= 10) {
        *p++ = td.hour / 10 + '0';
    }
    *p++ = td.hour % 10 + '0';
    *p++ = ':';
    *p++ = td.min / 10 + '0';
    *p++ = td.min % 10 + '0';
    *p++ = ':';
    *p++ = td.sec / 10 + '0';
    *p++ = td.sec % 10 + '0';
    *p++ = ' ';
    if (am) {
        *p++ = 'A';
        *p++ = '.';
        *p++ = 'M';
        *p++ = '.';
    } else {
        *p++ = 'P';
        *p++ = '.';
        *p++ = 'M';
        *p++ = '.';
    }
    *p++ = '\0';
    return p - tp;
}

static AramAllocNode AramMgr[MAX_ARAM_BLOCKS];

void* iSystemARAMAlloc(U32 numbytes_to_use)
{
    U32 uNumBytes = (numbytes_to_use + 31) & ~31;
    for (U32 blockIndex = 0; blockIndex < MAX_ARAM_BLOCKS - 1; blockIndex++) {
        if (!(AramMgr[blockIndex].uFlags & 1)) {
            U32 segIndex = blockIndex + 1;
            while (uNumBytes > AramMgr[blockIndex].uAllocByteCount) {
                if (AramMgr[segIndex].uFlags & 1) {
                    break;
                }
                AramMgr[blockIndex].uAllocByteCount += AramMgr[segIndex].uAllocByteCount;
                AramMgr[segIndex].uAllocByteCount = 0;
                AramMgr[segIndex].pAramAddress =
                    AramMgr[blockIndex].pAramAddress + AramMgr[blockIndex].uAllocByteCount;
                segIndex++;
            }
            if (uNumBytes <= AramMgr[blockIndex].uAllocByteCount) {
                AramMgr[blockIndex].uFlags |= 1;
                AramMgr[blockIndex].uAllocByteCount = uNumBytes;
                if (!(AramMgr[blockIndex + 1].uFlags & 1)) {
                    U32 pOldEndAddress =
                        AramMgr[blockIndex + 1].pAramAddress + AramMgr[blockIndex + 1].uAllocByteCount;
                    AramMgr[blockIndex + 1].pAramAddress = AramMgr[blockIndex].pAramAddress + uNumBytes;
                    AramMgr[blockIndex + 1].uAllocByteCount = pOldEndAddress - AramMgr[blockIndex + 1].pAramAddress;
                }
                return (void*)AramMgr[blockIndex].pAramAddress;
            }
        }
    }
    return NULL;
}

void iSystemARAMFree(void* ptr)
{
    for (U32 blockIndex = 0; blockIndex < MAX_ARAM_BLOCKS - 1; blockIndex++) {
        if ((U32)ptr == AramMgr[blockIndex].pAramAddress) {
            AramMgr[blockIndex].uFlags &= ~1;
            return;
        }
    }
}

static U32 pARAMBaseAddressBink;
static U32 ARAMBytesForBink;
static U32 pARAMBaseAddressFMOD;
static U32 ARAMBytesForFMOD;

void iSystemARAMInit()
{
    ARInit(NULL, 0);
    pARAMBaseAddressFMOD = ARGetBaseAddress();
    pARAMBaseAddressFMOD = (pARAMBaseAddressFMOD + 255) & ~255;
#if IN_JUL19
    ARAMBytesForFMOD = 0xA00000;
#else
    ARAMBytesForFMOD = 0xB00000;
#endif
    pARAMBaseAddressBink = pARAMBaseAddressFMOD + ARAMBytesForFMOD;
    ARAMBytesForBink = 0x1000000 - pARAMBaseAddressBink;
    for (S32 i = 0; i < MAX_ARAM_BLOCKS; i++) {
        U32 blocksize = ARAMBytesForBink / MAX_ARAM_BLOCKS;
        blocksize &= ~0xE0;
        AramMgr[i].pAramAddress = pARAMBaseAddressBink + i * blocksize;
        AramMgr[i].uAllocByteCount = blocksize;
        AramMgr[i].uFlags = 0;
    }
}

U32 iSystemARAMBasePtrForFMOD()
{
    return pARAMBaseAddressFMOD;
}

U32 iSystemARAMSizeForFMOD()
{
    return ARAMBytesForFMOD;
}

// UNUSED: needed to match (speculative code)
static void NewRwDebugHandler(RwDebugType type, const RwChar* string)
{
    if (strstr(string, "bacamera.c")) {
        return;
    }
    if (strstr(string, "babinary.c")) {
        return;
    }
    if (strstr(string, "baresour.c"))
        return;
    oldDebugHandler(type, string);
}

void iSystemInitRWFailSafe()
{
    iRenderWareInit1();
    RwEngineOpenParams openParams;
    u32 videoMode = VIGetTvFormat();
    switch (videoMode) {
    case VI_NTSC:
        renderObject = myGXNtsc480IntDf;
        iSystemGetWidthHeight(FB_XRES, FB_YRES, false);
        break;
    case VI_PAL:
        renderObject = myGXPal528IntDf;
        iSystemGetWidthHeight(FB_XRES, FB_YRES, true);
        break;
    case VI_EURGB60:
        renderObject = myGXPal528IntDf;
        iSystemGetWidthHeight(FB_XRES, FB_YRES, true);
        break;
    case VI_MPAL:
        renderObject = myGXNtsc480IntDf;
        iSystemGetWidthHeight(FB_XRES, FB_YRES, false);
        break;
    default:
        renderObject = myGXNtsc480IntDf;
        iSystemGetWidthHeight(FB_XRES, FB_YRES, false);
        break;
    }
    deviceConfig.renderMode = &renderObject;
    deviceConfig.pixFmt = 1;
    deviceConfig.fifoSize = 0x20000;
    openParams.displayID = &deviceConfig;
    if (!RwEngineOpen(&openParams)) {
        RwEngineTerm();
    }
    RwInt32 idx = RwEngineGetCurrentVideoMode();
    RwEngineGetVideoModeInfo(&sVideoMode, idx);
    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
    }
}

void iSystemAlarmCallBack(OSAlarm* alarm, OSContext*)
{
    GCAlarm* gcAlarm = (GCAlarm*)alarm;
    OSResumeThread(gcAlarm->thread);
}

void iSystemSleep(S32 milliSecondsToSleep, U32 cancelAlarmsTag)
{
    GCAlarm gcAlarm;

    gcAlarm.thread = OSGetCurrentThread();
    OSCreateAlarm(&gcAlarm.alarm);
    OSSetAlarm(&gcAlarm.alarm, OSMillisecondsToTicks(milliSecondsToSleep), iSystemAlarmCallBack);
    OSSetAlarmTag(&gcAlarm.alarm, cancelAlarmsTag);
    OSSuspendThread(OSGetCurrentThread());
}
