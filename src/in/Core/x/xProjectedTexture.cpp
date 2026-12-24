#include "xCommon.h"
#include "xProjectedTexture.h"

#include "xModel.h"

#if PS2
#include "iCamera.h"

#include <rppds.h>

namespace
{
    RxPipeline* normal_pipeline;
    RxPipeline* skin_pipeline;
    RwCamera* projection_cam;
    RxPipeline* old_atomic_pipe;
    RxPipeline* old_group_pipe;
    RxPipeline* defpipe;
    RxPipeline* oldpipes[8];
} // namespace

void xProjectedTextureStartup()
{
    rwPDS_VCL_Prj_MatPipeRegister();
    rwPDS_VCL_SkinPrj_MatPipeRegister();
    normal_pipeline = RpPDSGetPipe(rwPDS_VCL_Prj_MatPipeID);
    skin_pipeline = RpPDSGetPipe(rwPDS_VCL_SkinPrj_MatPipeID);

    RwV2d view_window;
    view_window.x = view_window.y = 0.5f;
    projection_cam = RwCameraCreateWrapper();
    RwCameraSetFrame(projection_cam, RwFrameCreate());
    RwCameraSetViewWindow(projection_cam, &view_window);
}

void xProjectedTextureShutdown()
{
    RwFrame* frame = RwCameraGetFrame(projection_cam);
    if (frame != NULL) {
        RwCameraSetFrame(projection_cam, NULL);
        RwFrameDestroy(frame);
    }
    RwCameraDestroy(projection_cam);
}
#else
void xProjectedTextureStartup()
{
    return;
}

void xProjectedTextureShutdown()
{
    return;
}
#endif
