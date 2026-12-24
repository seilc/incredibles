#include "xCommon.h"
#include "xLightKit.h"

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
#include "iAsync.h"
#endif
#if PS2
#include "iModel.h"
#endif

#include <string.h>

xLightKit* gLastLightKit = NULL;
#if PS2
xLightKit* gCloneLightKit = NULL;
#endif

xLightKit* xLightKit_Prepare(void* data)
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    iAsyncLockRWSentry rw_sentry;
#endif

    xLightKit* lkit = (xLightKit*)data;
    xLightKitLight* currlight;
    RwUInt32 i, numdir = 0, numamb = 0;
    currlight = lkit->lightList = (xLightKitLight*)(lkit+1);
    for (i = 0; i < lkit->lightCount; i++) {
        if (currlight->platLight) {
            return lkit;
        }

        if (currlight->color.red > 1.0f || currlight->color.green > 1.0f || currlight->color.blue > 1.0f) {
            RwReal s = MAX3(currlight->color.red, currlight->color.green, currlight->color.blue);
            s = MAX(s, EPSILON);
            s = 1.0f / s;
            currlight->color.red *= s;
            currlight->color.green *= s;
            currlight->color.blue *= s;
        }

        switch (currlight->type) {
        case 1:
            currlight->platLight = RpLightCreate(rpLIGHTAMBIENT);
            numamb++;
            break;
        case 2:
            currlight->platLight = RpLightCreate(rpLIGHTDIRECTIONAL);
            numdir++;
            break;
        case 3:
            currlight->platLight = RpLightCreate(rpLIGHTPOINT);
            break;
        case 4:
            currlight->platLight = RpLightCreate(rpLIGHTSPOTSOFT);
            break;
        }

        RpLightSetColor(currlight->platLight, &currlight->color);

        if (currlight->type >= 2) {
            RwFrame* frame = RwFrameCreate();
            RwMatrix tmpmat;
            memset(&tmpmat, 0, sizeof(tmpmat));
            tmpmat.right.x = -currlight->matrix[0];
            tmpmat.right.y = -currlight->matrix[1];
            tmpmat.right.z = -currlight->matrix[2];
            tmpmat.up.x = currlight->matrix[4];
            tmpmat.up.y = currlight->matrix[5];
            tmpmat.up.z = currlight->matrix[6];
            tmpmat.at.x = -currlight->matrix[8];
            tmpmat.at.y = -currlight->matrix[9];
            tmpmat.at.z = -currlight->matrix[10];
            tmpmat.pos.x = currlight->matrix[12];
            tmpmat.pos.y = currlight->matrix[13];
            tmpmat.pos.z = currlight->matrix[14];
            RwV3dNormalize(&tmpmat.right, &tmpmat.right);
            RwV3dNormalize(&tmpmat.up, &tmpmat.up);
            RwV3dNormalize(&tmpmat.at, &tmpmat.at);
            RwFrameTransform(frame, &tmpmat, rwCOMBINEREPLACE);
            RpLightSetFrame(currlight->platLight, frame);
        }

        if (currlight->type >= 3) {
            RpLightSetRadius(currlight->platLight, currlight->radius);
        }

        if (currlight->type >= 4) {
            RpLightSetConeAngle(currlight->platLight, currlight->angle);
        }

        currlight++;
    }

    return lkit;
}

#if PS2
void xLightKit_ClonePS2AllDoApply()
{
    if (gLastLightKit) {
        if (gLastLightKit == gCloneLightKit) {
            _rwSkyLightQWordsWritten = (RwUInt32)-1;
            return;
        }
        gCloneLightKit = gLastLightKit;

        _rwSkyLightQWordsWritten += 4;
        _rwSkyLightFillPos += 16;
        for (RwUInt32 i = 0; i < gLastLightKit->lightCount; i++) {
            RpLight* light = gLastLightKit->lightList[i].platLight;
            RpLightType type = RpLightGetType(light);
            const RwRGBAReal* color = RpLightGetColor(light);

            _rwSkyLightFillPos[0] = color->red;
            _rwSkyLightFillPos[1] = color->green;
            _rwSkyLightFillPos[2] = color->blue;
            *(RwUInt32*)&_rwSkyLightFillPos[3] = type;

            if (type == rpLIGHTDIRECTIONAL) {
                RwFrame* frame = RpLightGetFrame(light);
                _rwSkyLightFillPos[4] = frame->ltm.at.x;
                _rwSkyLightFillPos[5] = frame->ltm.at.y;
                _rwSkyLightFillPos[6] = frame->ltm.at.z;
                _rwSkyLightFillPos += 8;
                _rwSkyLightQWordsWritten += 2;
            } else {
                _rwSkyLightFillPos += 4;
                _rwSkyLightQWordsWritten += 1;
            }
        }
    }
}
#endif

void xLightKit_Enable(xLightKit* lkit, RpWorld* world)
{
    if (lkit != gLastLightKit) {
        RwUInt32 i;

        if (gLastLightKit) {
            for (i = 0; i < gLastLightKit->lightCount; i++) {
                RpWorldRemoveLight(world, gLastLightKit->lightList[i].platLight);
            }
        }

        gLastLightKit = lkit;

        if (lkit) {
            for (i = 0; i < lkit->lightCount; i++) {
                RpWorldAddLight(world, lkit->lightList[i].platLight);
            }
        }

#if PS2
        iModel_SetLightKit(lkit);
        gCloneLightKit = NULL;
#endif
    }
}

xLightKit* xLightKit_GetCurrent(RpWorld*)
{
    return gLastLightKit;
}

void xLightKit_Destroy(xLightKit* lkit)
{
    if (!lkit)
        return;

    RwUInt32 i;
    xLightKitLight* currLight = lkit->lightList;

    for (i = 0; i < lkit->lightCount; i++) {
        if (currLight->platLight) {
            _rwFrameSyncDirty();
            RwFrame* tframe = RpLightGetFrame(currLight->platLight);
            if (tframe) {
                RpLightSetFrame(currLight->platLight, NULL);
                RwFrameDestroy(tframe);
            }
            RpLightDestroy(currLight->platLight);
            currLight->platLight = NULL;
        }
        currLight++;
    }
}
