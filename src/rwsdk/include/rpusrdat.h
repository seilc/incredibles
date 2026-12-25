#ifndef RPUSRDAT_H
#define RPUSRDAT_H

#include "rwcore.h"
#include "rpworld.h"

typedef struct RpUserDataArray RpUserDataArray;

enum RpUserDataFormat
{
    rpNAUSERDATAFORMAT,
    rpINTUSERDATA,
    rpREALUSERDATA,
    rpSTRINGUSERDATA,
    rpUSERDATAFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RpUserDataFormat RpUserDataFormat;

struct RpUserDataArray
{
    RwChar* name;
    RpUserDataFormat format;
    RwInt32 numElements;
    void* data;
};

#ifdef __cplusplus
extern "C" {
#endif

RwInt32 RpGeometryAddUserDataArray(RpGeometry* geometry, RwChar* name, RpUserDataFormat format, RwInt32 numElements);
RpUserDataArray* RpGeometryGetUserDataArray(const RpGeometry* geometry, RwInt32 data);
RwInt32 RpGeometryGetUserDataArrayCount(const RpGeometry* geometry);
RpGeometry* RpGeometryRemoveUserDataArray(RpGeometry* geometry, RwInt32 index);
RwInt32 RpLightAddUserDataArray(RpLight* light, RwChar* name, RpUserDataFormat format, RwInt32 numElements);
RpUserDataArray* RpLightGetUserDataArray(const RpLight* light, RwInt32 data);
RwInt32 RpLightGetUserDataArrayCount(const RpLight* light);
RpLight* RpLightRemoveUserDataArray(RpLight* light, RwInt32 index);
RwInt32 RpMaterialAddUserDataArray(RpMaterial* material, RwChar* name, RpUserDataFormat format, RwInt32 numElements);
RpUserDataArray* RpMaterialGetUserDataArray(const RpMaterial* material, RwInt32 data);
RwInt32 RpMaterialGetUserDataArrayCount(const RpMaterial* material);
RpMaterial* RpMaterialRemoveUserDataArray(RpMaterial* material, RwInt32 index);
RpUserDataFormat RpUserDataArrayGetFormat(RpUserDataArray* userData);
RwInt32 RpUserDataArrayGetInt(RpUserDataArray* userData, RwInt32 index);
RwChar* RpUserDataArrayGetName(RpUserDataArray* userData);
RwInt32 RpUserDataArrayGetNumElements(RpUserDataArray* userData);
RwReal RpUserDataArrayGetReal(RpUserDataArray* userData, RwInt32 index);
RwChar* RpUserDataArrayGetString(RpUserDataArray* userData, RwInt32 index);
void RpUserDataArraySetInt(RpUserDataArray* userData, RwInt32 index, RwInt32 value);
void RpUserDataArraySetReal(RpUserDataArray* userData, RwInt32 index, RwReal value);
void RpUserDataArraySetString(RpUserDataArray* userData, RwInt32 index, RwChar* value);
RwInt32 RpUserDataGetFormatSize(RpUserDataFormat format);
RwBool RpUserDataPluginAttach(void);
RwInt32 RpWorldSectorAddUserDataArray(RpWorldSector* sector, RwChar* name, RpUserDataFormat format, RwInt32 numElements);
RpUserDataArray* RpWorldSectorGetUserDataArray(const RpWorldSector* sector, RwInt32 data);
RwInt32 RpWorldSectorGetUserDataArrayCount(const RpWorldSector* sector);
RpWorldSector* RpWorldSectorRemoveUserDataArray(RpWorldSector* sector, RwInt32 index);
RwInt32 RwCameraAddUserDataArray(RwCamera* camera, RwChar* name, RpUserDataFormat format, RwInt32 numElements);
RpUserDataArray* RwCameraGetUserDataArray(const RwCamera* camera, RwInt32 data);
RwInt32 RwCameraGetUserDataArrayCount(const RwCamera* camera);
RwCamera* RwCameraRemoveUserDataArray(RwCamera* camera, RwInt32 index);
RwInt32 RwFrameAddUserDataArray(RwFrame* frame, RwChar* name, RpUserDataFormat format, RwInt32 numElements);
RpUserDataArray* RwFrameGetUserDataArray(const RwFrame* frame, RwInt32 data);
RwInt32 RwFrameGetUserDataArrayCount(const RwFrame* frame);
RwFrame* RwFrameRemoveUserDataArray(RwFrame* frame, RwInt32 index);
RwInt32 RwTextureAddUserDataArray(RwTexture* texture, RwChar* name, RpUserDataFormat format, RwInt32 numElements);
RpUserDataArray* RwTextureGetUserDataArray(const RwTexture* texture, RwInt32 data);
RwInt32 RwTextureGetUserDataArrayCount(const RwTexture* texture);
RwTexture* RwTextureRemoveUserDataArray(RwTexture* texture, RwInt32 index);

#ifdef __cplusplus
}
#endif

#endif
