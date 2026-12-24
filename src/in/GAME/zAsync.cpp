#include "xCommon.h"
#include "zAsync.h"

#include "iAsync.h"
#include "iCamera.h"
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
#include "iTRC.h"
#endif
#include "containers.h"
#include "xFont.h"
#include "zGlobals.h"
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
#include "zUIMgr.h"
#endif

namespace zAsync {

RwCamera* cam;
RpLight* light;
RwFrame* frame;
RpWorld* world;
Screen* screen;

void Init(Screen* scr)
{
    screen = scr;
}

void Allocate()
{
    cam = iCameraCreate(FB_XRES, FB_YRES);
    light = RpLightCreate(rpLIGHTPOINT);
    frame = RwFrameCreate();
    RwBBox tmpbbox = { { 10.0f, 10.0f, 10.0f }, { -10.0f, -10.0f, -10.0f } };
    world = RpWorldCreate(&tmpbbox);

    RwV3d lightpos = { 5.0f, 5.0f, -5.0f };
    RwRGBAReal color = { 1.0f, 0.0f, 0.0f, 1.0f };

    RpLightSetFrame(light, frame);
    RpLightSetColor(light, &color);
    RwFrameTranslate(frame, &lightpos, rwCOMBINEREPLACE);
    RpWorldAddLight(world, light);

    RpWorldAddCamera(world, cam);

    if (screen)
        screen->Init();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zUIMgrEnableHDR(false);
#endif
}

void Free()
{
    if (screen) {
        screen->Exit();
    }

#if !IN_JUL19
    iAsyncEnd();
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    GXDrawDone();
#endif

    RpWorldRemoveLight(world, light);
    RwFrameDestroy(frame);
    RpLightDestroy(light);

    RpWorldRemoveCamera(world, cam);
    RpWorldDestroy(world);

    iCameraDestroy(cam);
    cam = NULL;
    light = NULL;
    frame = NULL;
    world = NULL;
}

#if PS2
void RenderThread(void*)
#else
void* RenderThread(void*)
#endif
{
    static F32 rot = 0.0f;

    iTime lastTime = iTimeGet();

    globals.inLoadingScreen = true;
    for (; !iAsyncIsDone();) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool diskError = false;
#endif
        iAsyncBeginUpdate();

        {
            iTime curTime = iTimeGet();
            F32 dt = iTimeDiffSec(lastTime, curTime);
            if (dt == 0.0f)
                dt = 0.0001f;
            lastTime = curTime;

            RwRGBA bg = { 0, 0, 0, 0 };

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            iAsyncLockRW();
#endif

            RwCamera* currentCamera = RwCameraGetCurrentCamera();

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            diskError = iTRCDisk::CheckDiskErrorInHigherPriorityThread();
#endif

            if (currentCamera || xMemScratchInUse()) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
                iAsyncUnlockRW();
#endif
                iAsyncEndUpdate();

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
                if (diskError) {
                    iAsyncSuspend();
                }
#endif
#if GAMECUBE
                VIWaitForRetrace();
#endif
                continue;
            }

            RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
            RwCameraBeginUpdateWrapper(cam);

            if (screen) {
                screen->Update(dt);
                screen->Render();
            }

            RwCameraEndUpdate(cam);
            RwCameraShowRaster(cam, NULL, 1);

            if (currentCamera) {
                RwCameraBeginUpdateWrapper(currentCamera);
            }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            iAsyncUnlockRW();
#endif
        }

        gFrameCount++;
        iAsyncEndUpdate();
    }

    globals.inLoadingScreen = false;

#if !PS2
    return NULL;
#endif
}

} // namespace zAsync
