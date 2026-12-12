#ifndef XIM3DHELPER_H
#define XIM3DHELPER_H

#include "xIM.h"
#include "xFXHighDynamicRange.h"
#include "xMemMgr.h"
#include "xstransvc.h"
#include "xString.h"

#include <string.h>

inline void xIm3DHelperSetVertex(RwIm3DVertex& vert, const xVec3& pos, F32 u, F32 v, xColor color)
{
    RwIm3DVertexSetPos(&vert, pos.x, pos.y, pos.z);
    RwIm3DVertexSetU(&vert, u);
    RwIm3DVertexSetV(&vert, v);
    RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
}

inline void xIm3DHelperSetVertex(xIMLockContext& context, S32 index, const xVec3& pos, F32 u, F32 v,
                                 xColor color)
{
    xVec3Copy(&context.pos[index], &pos);
    context.color[index] = color;
    context.uv[index].assign(u, v);
}

inline void xIm3DHelperMakeQuadList(RwIm3DVertex* verts, const xVec3& center, const xVec3& right, const xVec3& up,
                                    xColor color)
{
    xIm3DHelperSetVertex(verts[0], center + (-right - up), 0.0f, 0.0f, color);
    xIm3DHelperSetVertex(verts[1], center + (right - up), 1.0f, 0.0f, color);
    xIm3DHelperSetVertex(verts[2], center + (-right + up), 0.0f, 1.0f, color);
    xIm3DHelperSetVertex(verts[3], center + (right - up), 1.0f, 0.0f, color);
    xIm3DHelperSetVertex(verts[4], center + (right + up), 1.0f, 1.0f, color);
    xIm3DHelperSetVertex(verts[5], center + (-right + up), 0.0f, 1.0f, color);
}

inline void xIm3DHelperMakeQuadStrip(RwIm3DVertex* verts, const xVec3& center, const xVec3& right, const xVec3& up,
                                     xColor color)
{
    xIm3DHelperSetVertex(verts[0], center + (-right - up), 0.0f, 0.0f, color);
    xIm3DHelperSetVertex(verts[1], center + (right - up), 1.0f, 0.0f, color);
    xIm3DHelperSetVertex(verts[2], center + (-right + up), 0.0f, 1.0f, color);
    xIm3DHelperSetVertex(verts[3], center + (right + up), 1.0f, 1.0f, color);
}

inline U32 xIm3DHelperSetRenderState(RwRenderState state, U32 value)
{
    U32 old_value;
    RwRenderStateGet(state, &old_value);
    if (value != old_value) {
        RwRenderStateSet(state, (void*)value);
    }
    return old_value;
}

inline void xIm3DHelperRestoreRenderState(U32 old_value, RwRenderState state, U32 value)
{
    if (old_value != value) {
        RwRenderStateSet(state, (void*)old_value);
    }
}

class xIm3DHelperQuadBuffer
{
public:
    U8 max;
    U8 count;
    bool brighten;
    RwIm3DVertex* buffer;
    RwRaster* raster;

    void create(U8 max, const char* texture_name, bool brighten)
    {
        this->brighten = brighten;
        this->max = max;
        count = 0;
        raster = NULL;

        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash(texture_name));
        if (texture) {
            raster = texture->raster;
        }

        buffer = (RwIm3DVertex*)xMEMALLOC(this->max * 6 * sizeof(RwIm3DVertex), 0);
    }

    bool created()
    {
        return buffer != NULL;
    }

    void add(const xVec3& center, const xVec3& right, const xVec3& up, xColor color)
    {
        if (count < max) {
            xIm3DHelperMakeQuadList(buffer + count * 6, center, right, up, color);
            count++;
        }
    }

    void render()
    {
        if (count) {
            bool old_bright = xFXHighDynamicRangeIsBright();
            xFXHighDynamicRangeBrighten(brighten);

            U32 old_cull = xIm3DHelperSetRenderState(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
            U32 old_src = xIm3DHelperSetRenderState(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
            U32 old_dst = xIm3DHelperSetRenderState(rwRENDERSTATEDESTBLEND, rwBLENDONE);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);

#if IN_JUL19
            RwIm3DTransform(buffer, count * 6, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
            RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
            RwIm3DEnd();
#else
            xIMRenderLegacy(buffer, count * 6, NULL, rwPRIMTYPETRILIST);
#endif

            xIm3DHelperRestoreRenderState(old_cull, rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
            xIm3DHelperRestoreRenderState(old_src, rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
            xIm3DHelperRestoreRenderState(old_dst, rwRENDERSTATEDESTBLEND, rwBLENDONE);

            count = 0;
            xFXHighDynamicRangeBrighten(old_bright);
        }
    }

    void destroy()
    {
        memset(this, 0, sizeof(*this));
    }
};

#endif
