#include "rpusrdat.h"
#include "rpdbgerr.h"

typedef struct RpUserDataList RpUserDataList;

struct RpUserDataList
{
    RwInt32 numElements;
    RpUserDataArray* userData;
};

#ifdef RWDEBUG
RwInt32 rpUserDataStackDepth = 0;
#endif

static RwInt32 userDataGeometryOffset = 0;
static RwInt32 userDataGeometryStreamOffset = 0;
static RwInt32 userDataWorldSectorOffset = 0;
static RwInt32 userDataWorldSectorStreamOffset = 0;
static RwInt32 userDataFrameOffset = 0;
static RwInt32 userDataFrameStreamOffset = 0;
static RwInt32 userDataCameraOffset = 0;
static RwInt32 userDataCameraStreamOffset = 0;
static RwInt32 userDataLightOffset = 0;
static RwInt32 userDataLightStreamOffset = 0;
static RwInt32 userDataMaterialOffset = 0;
static RwInt32 userDataMaterialStreamOffset = 0;
static RwInt32 userDataTextureOffset = 0;
static RwInt32 userDataTextureStreamOffset = 0;

RwModuleInfo userDataModule;

static void* UserDataOpen(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("UserDataOpen");
    RWASSERT_L(141, instance);

    userDataModule.numInstances++;

    RWRETURN(instance);
}

static void* UserDataClose(void* instance, RwInt32 offset, RwInt32 size)
{
    RWFUNCTION("UserDataClose");
    RWASSERT_L(153, instance);

    userDataModule.numInstances--;

    RWRETURN(instance);
}

static void UserDataDestruct(RpUserDataArray* userData)
{
    RWFUNCTION("UserDataDestruct");

    if (userData->name)
    {
        RwFree(userData->name);
        userData->name = (RwChar*)NULL;
    }

    if (userData->format == rpSTRINGUSERDATA)
    {
        RwInt32 i;
        RwChar** charData = (RwChar**)userData->data;

        for (i = 0; i < userData->numElements; i++)
        {
            if (charData[i])
            {
                RwFree(charData[i]);
            }
        }
    }

    if (userData->data)
    {
        RwFree(userData->data);
        userData->data = NULL;
    }

    RWRETURNVOID();
}

static void UserDataCopy(RpUserDataArray* dstUserData, RpUserDataArray* srcUserData)
{
    RwInt32 dataSize;

    RWFUNCTION("UserDataCopy");

    dstUserData->format = srcUserData->format;
    dstUserData->numElements = srcUserData->numElements;

    // BUG: without a name or data, dstUserData's pointer stays uninitialized
    if (srcUserData->name)
    {
        rwstrdup_L(dstUserData->name, srcUserData->name, 209);
    }

    if (srcUserData->data)
    {
        dataSize = dstUserData->numElements * RpUserDataGetFormatSize(dstUserData->format);

        dstUserData->data = RwMalloc_L(dataSize, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 219);

        if (dstUserData->format == rpSTRINGUSERDATA)
        {
            RwInt32 i;
            RwChar** srcCharData = (RwChar**)srcUserData->data;
            RwChar** dstCharData = (RwChar**)dstUserData->data;

            for (i = 0; i < dstUserData->numElements; i++)
            {
                if (srcCharData[i] == NULL)
                {
                    dstCharData[i] = (RwChar*)NULL;
                }
                else
                {
                    rwstrdup_L(dstCharData[i], srcCharData[i], 237);
                }
            }
        }
        else
        {
            memcpy(dstUserData->data, srcUserData->data, dataSize);
        }
    }

    RWRETURNVOID();
}

static RwStream* UserDataStreamRead(RpUserDataArray* userData, RwStream* stream)
{
    RwInt32 i, length;
    RwInt32* intData;
    RwReal* realData;
    RwChar** charData;

    RWFUNCTION("UserDataStreamRead");

    if (!RwStreamReadInt32(stream, &length, sizeof(length)))
    {
        RWRETURN(NULL);
    }

    // BUG: with a length of 0, name stays uninitialized
    if (length > 0)
    {
        userData->name = (RwChar*)RwMalloc_L(length, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 268);

        if (!userData->name)
        {
            RWRETURN(NULL);
        }

        if (!RwStreamRead(stream, userData->name, length))
        {
            RWRETURN(NULL);
        }
    }

    if (!RwStreamReadInt32(stream, (RwInt32*)&userData->format, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }

    if (!RwStreamReadInt32(stream, &userData->numElements, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }

    switch (userData->format)
    {
        case rpINTUSERDATA:
            userData->data = RwMalloc_L(sizeof(RwInt32) * userData->numElements, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 299);

            if (!userData->data)
            {
                RWRETURN(NULL);
            }

            intData = (RwInt32*)userData->data;

            if (!RwStreamReadInt32(stream, intData, sizeof(RwInt32) * userData->numElements))
            {
                RWRETURN(NULL);
            }
            break;
        case rpREALUSERDATA:
            userData->data = RwMalloc_L(sizeof(RwReal) * userData->numElements, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 317);

            if (!userData->data)
            {
                RWRETURN(NULL);
            }

            realData = (RwReal*)userData->data;

            if (!RwStreamReadReal(stream, realData, sizeof(RwReal) * userData->numElements))
            {
                RWRETURN(NULL);
            }
            break;
        case rpSTRINGUSERDATA:
            userData->data = RwMalloc_L(sizeof(RwChar*) * userData->numElements, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 335);

            if (!userData->data)
            {
                RWRETURN(NULL);
            }

            charData = (RwChar**)userData->data;

            for (i = 0; i < userData->numElements; i++)
            {
                if (!RwStreamReadInt32(stream, &length, sizeof(length)))
                {
                    RWRETURN(NULL);
                }

                if (length > 0)
                {
                    charData[i] = (RwChar*)RwMalloc_L(length, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 356);

                    if (!charData[i])
                    {
                        RWRETURN(NULL);
                    }

                    if (!RwStreamRead(stream, charData[i], length))
                    {
                        RWRETURN(NULL);
                    }
                }
                else
                {
                    charData[i] = (RwChar*)NULL;
                }
            }
            break;
        default:
            RWRETURN(NULL);
    }

    RWRETURN(stream);
}

static RwStream* UserDataStreamWrite(RpUserDataArray* userData, RwStream* stream)
{
    RwInt32 i, length;
    RwInt32* intData;
    RwReal* realData;
    RwChar** charData;

    RWFUNCTION("UserDataStreamWrite");

    if (userData->name)
    {
        length = rwstrlen(userData->name) + 1;
    }
    else
    {
        length = 0;
    }

    if (!RwStreamWriteInt32(stream, &length, sizeof(length)))
    {
        RWRETURN(NULL);
    }

    if (length > 0)
    {
        if (!RwStreamWrite(stream, userData->name, length))
        {
            RWRETURN(NULL);
        }
    }

    if (!RwStreamWriteInt32(stream, (RwInt32*)&userData->format, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }

    if (!RwStreamWriteInt32(stream, &userData->numElements, sizeof(RwInt32)))
    {
        RWRETURN(NULL);
    }

    switch (userData->format)
    {
        case rpINTUSERDATA:
            intData = (RwInt32*)userData->data;
            if (!RwStreamWriteInt32(stream, intData, sizeof(RwInt32) * userData->numElements))
            {
                RWRETURN(NULL);
            }
            break;
        case rpREALUSERDATA:
            realData = (RwReal*)userData->data;
            if (!RwStreamWriteReal(stream, realData, sizeof(RwReal) * userData->numElements))
            {
                RWRETURN(NULL);
            }
            break;
        case rpSTRINGUSERDATA:
            charData = (RwChar**)userData->data;
            for (i = 0; i < userData->numElements; i++)
            {
                if (charData[i])
                {
                    length = rwstrlen(charData[i]) + 1;
                }
                else
                {
                    length = 0;
                }

                if (!RwStreamWriteInt32(stream, &length, sizeof(length)))
                {
                    RWRETURN(NULL);
                }

                if (length > 0)
                {
                    if (!RwStreamWrite(stream, charData[i], length))
                    {
                        RWRETURN(NULL);
                    }
                }
            }
            break;
        default:
            RWRETURN(NULL);
    }

    RWRETURN(stream);
}

static RwInt32 UserDataGetSize(RpUserDataArray* userData)
{
    RwInt32 i, length;
    RwInt32 size = 0;
    RwChar** charData;

    RWFUNCTION("UserDataGetSize");

    if (userData)
    {
        size += sizeof(RwInt32);

        if (userData->name)
        {
            length = rwstrlen(userData->name) + 1;
            size += length;
        }

        size += sizeof(RwInt32) * 2;

        switch (userData->format)
        {
            case rpINTUSERDATA:
                size += sizeof(RwInt32) * userData->numElements;
                break;
            case rpREALUSERDATA:
                size += sizeof(RwReal) * userData->numElements;
                break;
            case rpSTRINGUSERDATA:
                charData = (RwChar**)userData->data;
                for (i = 0; i < userData->numElements; i++)
                {
                    size += sizeof(RwInt32);

                    if (charData[i])
                    {
                        length = rwstrlen(charData[i]) + 1;

                        size += length;
                    }
                }
                break;
            default:
                break;
        }
    }

    RWRETURN(size);
}

static void UserDataListConstruct(RpUserDataList* userDataList)
{
    RWFUNCTION("UserDataListConstruct");

    userDataList->numElements = 0;
    userDataList->userData = (RpUserDataArray*)NULL;

    RWRETURNVOID();
}

static void UserDataListDestruct(RpUserDataList* userDataList)
{
    RwInt32 i;

    RWFUNCTION("UserDataListDestruct");

    if (userDataList->userData)
    {
        for (i = 0; i < userDataList->numElements; i++)
        {
            UserDataDestruct(&userDataList->userData[i]);
        }

        RwFree(userDataList->userData);
    }

    userDataList->userData = (RpUserDataArray*)NULL;
    userDataList->numElements = 0;

    RWRETURNVOID();
}

static void UserDataListCopy(RpUserDataList* dstList, const RpUserDataList* srcList)
{
    RwInt32 i;

    RWFUNCTION("UserDataListCopy");

    UserDataListDestruct(dstList);

    dstList->numElements = srcList->numElements;

    if (dstList->numElements > 0)
    {
        dstList->userData = (RpUserDataArray*)RwMalloc_L(sizeof(RpUserDataArray) * dstList->numElements, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 585);

        for (i = 0; i < dstList->numElements; i++)
        {
            UserDataCopy(&dstList->userData[i], &srcList->userData[i]);
        }
    }

    RWRETURNVOID();
}

static RwStream* UserDataListStreamRead(RpUserDataList* list, RwStream* stream)
{
    RwInt32 i, numElements;

    RWFUNCTION("UserDataListStreamRead");

    if (list)
    {
        if (!RwStreamReadInt32(stream, &numElements, sizeof(numElements)))
        {
            RWRETURN(NULL);
        }

        list->numElements = numElements;

        list->userData = (RpUserDataArray*)RwMalloc_L(sizeof(RpUserDataArray) * list->numElements, rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 615);

        for (i = 0; i < list->numElements; i++)
        {
            stream = UserDataStreamRead(&list->userData[i], stream);
        }

        RWRETURN(stream);
    }
    RWRETURN(NULL);
}

static RwStream* UserDataListStreamWrite(const RpUserDataList* list, RwStream* stream)
{
    RwInt32 i;

    RWFUNCTION("UserDataListStreamWrite");

    if (list && list->numElements > 0)
    {
        RwUInt32 numElementsToStream = 0;

        for (i = 0; i < list->numElements; i++)
        {
            if (list->userData[i].format != rpNAUSERDATAFORMAT)
            {
                numElementsToStream++;
            }
        }

        if (!RwStreamWriteInt32(stream, (RwInt32*)&numElementsToStream, sizeof(RwInt32)))
        {
            RWRETURN(NULL);
        }

        for (i = 0; i < list->numElements; i++)
        {
            if (list->userData[i].format != rpNAUSERDATAFORMAT)
            {
                stream = UserDataStreamWrite(&list->userData[i], stream);
            }
        }

        RWRETURN(stream);
    }
    RWRETURN(NULL);
}

static RwInt32 UserDataListGetSize(const RpUserDataList* list)
{
    RwInt32 i;
    RwInt32 size = 0;

    RWFUNCTION("UserDataListGetSize");

    if (list && list->numElements > 0)
    {
        size += sizeof(RwInt32);

        for (i = 0; i < list->numElements; i++)
        {
            if (list->userData[i].format != rpNAUSERDATAFORMAT)
            {
                size += UserDataGetSize(&list->userData[i]);
            }
        }
    }

    RWRETURN(size);
}

static RwInt32 UserDataListGetNumElements(const RpUserDataList* list)
{
    RwInt32 numElements = 0;
    RwInt32 i;

    RWFUNCTION("UserDataListGetNumElements");

    RWASSERT_L(703, NULL != list);

    for (i = 0; i < list->numElements; i++)
    {
        if (list->userData[i].data != NULL)
        {
            numElements++;
            RWASSERT_L(710, NULL != list->userData[i].name);
            RWASSERT_L(711, rpNAUSERDATAFORMAT != list->userData[i].format);
            RWASSERT_L(712, 0 != list->userData[i].numElements);
        }
    }

    RWRETURN(numElements);
}

static RwInt32 UserDataListAddElement(RpUserDataList* list, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RpUserDataArray* userData = (RpUserDataArray*)NULL;
    RwInt32 index = -1;
    RwInt32 i;

    RWFUNCTION("UserDataListAddElement");

    RWASSERT_L(729, 0 < numElements);

    for (i = 0; i < list->numElements; i++)
    {
        if (list->userData[i].data == NULL)
        {
            userData = &list->userData[i];
            index = i;
            RWASSERT_L(738, NULL == list->userData[i].name);
            RWASSERT_L(739, rpNAUSERDATAFORMAT == list->userData[i].format);
            RWASSERT_L(740, 0 == list->userData[i].numElements);
        }
    }

    if (index == -1)
    {
        void* newUserData = NULL;
        if (list->userData)
        {
            newUserData = RwMalloc_L(sizeof(RpUserDataArray) * (list->numElements + 1), rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 755);

            if (!newUserData)
            {
                RWRETURN(-1);
            }

            memcpy(newUserData, list->userData, sizeof(RpUserDataArray) * list->numElements);

            RwFree(list->userData);
            list->userData = (RpUserDataArray*)newUserData;
        }
        else
        {
            list->userData = (RpUserDataArray*)RwMalloc_L(sizeof(RpUserDataArray) * (list->numElements + 1), rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 773);

            if (!list->userData)
            {
                RWRETURN(-1);
            }
        }
        index = list->numElements;
        list->numElements++;
    }

    userData = &list->userData[index];

    userData->data = RwMalloc_L(numElements * RpUserDataGetFormatSize(format), rwMEMHINTDUR_EVENT | rwID_USERDATAPLUGIN, 788);

    if (!userData->data)
    {
        RWRETURN(-1);
    }

    memset(userData->data, 0, numElements * RpUserDataGetFormatSize(format));

    rwstrdup_L(userData->name, name, 797);
    userData->format = format;
    userData->numElements = numElements;

    RWRETURN(index);
}

static void UserDataListRemoveElement(RpUserDataList* list, RwInt32 index)
{
    RpUserDataArray* userData;

    RWFUNCTION("UserDataListRemoveElement");

    RWASSERT(NULL != list->userData);
    RWASSERT(index < list->numElements);

    userData = &list->userData[index];

    RWASSERT(NULL != userData->data);

    UserDataDestruct(userData);

    userData->format = rpNAUSERDATAFORMAT;
    userData->numElements = 0;

    index++;

    while (index < list->numElements)
    {
        list->userData[index - 1].format = list->userData[index].format;
        list->userData[index - 1].data = list->userData[index].data;
        list->userData[index - 1].name = list->userData[index].name;
        list->userData[index - 1].numElements = list->userData[index].numElements;
        index++;
    }

    list->userData[list->numElements - 1].format = rpNAUSERDATAFORMAT;
    list->userData[list->numElements - 1].data = NULL;
    list->userData[list->numElements - 1].name = (RwChar*)NULL;
    list->userData[list->numElements - 1].numElements = 0;

    RWRETURNVOID();
}

static void* UserDataObjectConstruct(void* object, RwInt32 offset, RwInt32 size)
{
    RpUserDataList* userDataList;

    RWFUNCTION("UserDataObjectConstruct");
    RWASSERT_L(853, object);

    userDataList = RWPLUGINOFFSET(RpUserDataList, object, offset);

    UserDataListConstruct(userDataList);

    RWRETURN(object);
}

static void* UserDataObjectDestruct(void* object, RwInt32 offset, RwInt32 size)
{
    RpUserDataList* userDataList;

    RWFUNCTION("UserDataObjectDestruct");
    RWASSERT_L(869, object);

    userDataList = RWPLUGINOFFSET(RpUserDataList, object, offset);

    UserDataListDestruct(userDataList);

    RWRETURN(object);
}

static void* UserDataObjectCopy(void* destinationObject, const void* sourceObject, RwInt32 offset, RwInt32 size)
{
    RpUserDataList* dstUserDataList;
    const RpUserDataList* srcUserDataList;

    RWFUNCTION("UserDataObjectCopy");
    RWASSERT_L(887, destinationObject);
    RWASSERT_L(888, sourceObject);

    dstUserDataList = RWPLUGINOFFSET(RpUserDataList, destinationObject, offset);
    srcUserDataList = RWPLUGINOFFSET(const RpUserDataList, sourceObject, offset);

    UserDataListCopy(dstUserDataList, srcUserDataList);

    RWRETURN(destinationObject);
}

static RwStream* UserDataObjectStreamRead(RwStream* stream, RwInt32 length, void* object, RwInt32 offset, RwInt32 size)
{
    RpUserDataList* userDataList;

    RWFUNCTION("UserDataObjectStreamRead");
    RWASSERT_L(907, stream);
    RWASSERT_L(908, object);

    userDataList = RWPLUGINOFFSET(RpUserDataList, object, offset);

    UserDataListStreamRead(userDataList, stream);

    RWRETURN(stream);
}

static RwStream* UserDataObjectStreamWrite(RwStream* stream, RwInt32 length, const void* object, RwInt32 offset, RwInt32 size)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("UserDataObjectStreamWrite");
    RWASSERT_L(927, stream);
    RWASSERT_L(928, object);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, object, offset);

    UserDataListStreamWrite(userDataList, stream);

    RWRETURN(stream);
}

static RwInt32 UserDataObjectGetSize(const void* object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    const RpUserDataList* userDataList;
    RwInt32 size = 0;

    RWFUNCTION("UserDataObjectGetSize");
    RWASSERT_L(946, object);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, object, offsetInObject);

    size += UserDataListGetSize(userDataList);

    RWRETURN(size);
}

RwInt32 RpGeometryAddUserDataArray(RpGeometry* geometry, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RwInt32 index;
    RpUserDataList* userDataList;

    RWFUNCTION("RpGeometryAddUserDataArray");
    RWASSERT_L(983, geometry);

    userDataList = RWPLUGINOFFSET(RpUserDataList, geometry, userDataGeometryOffset);

    index = UserDataListAddElement(userDataList, name, format, numElements);

    RWRETURN(index);
}

RpGeometry* RpGeometryRemoveUserDataArray(RpGeometry* geometry, RwInt32 index)
{
    RpUserDataList* userDataList;

    RWFUNCTION("RpGeometryRemoveUserDataArray");
    RWASSERT(geometry);

    userDataList = RWPLUGINOFFSET(RpUserDataList, geometry, userDataGeometryOffset);

    UserDataListRemoveElement(userDataList, index);

    RWRETURN(geometry);
}

RwInt32 RpGeometryGetUserDataArrayCount(const RpGeometry* geometry)
{
    const RpUserDataList* userDataList;
    RwInt32 numElements;

    RWFUNCTION("RpGeometryGetUserDataArrayCount");
    RWASSERT_L(1047, geometry);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, geometry, userDataGeometryOffset);
    numElements = UserDataListGetNumElements(userDataList);

    RWRETURN(numElements);
}

RpUserDataArray* RpGeometryGetUserDataArray(const RpGeometry* geometry, RwInt32 data)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("RpGeometryGetUserDataArray");
    RWASSERT_L(1075, geometry);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, geometry, userDataGeometryOffset);

    if (data < userDataList->numElements)
    {
        RWRETURN(&userDataList->userData[data]);
    }
    else
    {
        RWRETURN(NULL);
    }
}

RwInt32 RpWorldSectorAddUserDataArray(RpWorldSector* sector, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RwInt32 index;
    RpUserDataList* userDataList;

    RWFUNCTION("RpWorldSectorAddUserDataArray");
    RWASSERT(sector);

    userDataList = RWPLUGINOFFSET(RpUserDataList, sector, userDataWorldSectorOffset);

    index = UserDataListAddElement(userDataList, name, format, numElements);

    RWRETURN(index);
}

RpWorldSector* RpWorldSectorRemoveUserDataArray(RpWorldSector* sector, RwInt32 index)
{
    RpUserDataList* userDataList;

    RWFUNCTION("RpWorldSectorRemoveUserDataArray");
    RWASSERT(sector);

    userDataList = RWPLUGINOFFSET(RpUserDataList, sector, userDataWorldSectorOffset);

    UserDataListRemoveElement(userDataList, index);

    RWRETURN(sector);
}

RwInt32 RpWorldSectorGetUserDataArrayCount(const RpWorldSector* sector)
{
    const RpUserDataList* userDataList;
    RwInt32 numElements;

    RWFUNCTION("RpWorldSectorGetUserDataArrayCount");
    RWASSERT(sector);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, sector, userDataWorldSectorOffset);
    numElements = UserDataListGetNumElements(userDataList);

    RWRETURN(numElements);
}

RpUserDataArray* RpWorldSectorGetUserDataArray(const RpWorldSector* sector, RwInt32 data)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("RpWorldSectorGetUserDataArray");
    RWASSERT(sector);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, sector, userDataWorldSectorOffset);

    if (data < userDataList->numElements)
    {
        RWRETURN(&userDataList->userData[data]);
    }
    else
    {
        RWRETURN(NULL);
    }
}

RwInt32 RwFrameAddUserDataArray(RwFrame* frame, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RwInt32 index;
    RpUserDataList* userDataList;

    RWFUNCTION("RwFrameAddUserDataArray");
    RWASSERT(frame);

    userDataList = RWPLUGINOFFSET(RpUserDataList, frame, userDataFrameOffset);

    index = UserDataListAddElement(userDataList, name, format, numElements);

    RWRETURN(index);
}

RwFrame* RwFrameRemoveUserDataArray(RwFrame* frame, RwInt32 index)
{
    RpUserDataList* userDataList;

    RWFUNCTION("RwFrameRemoveUserDataArray");
    RWASSERT(frame);

    userDataList = RWPLUGINOFFSET(RpUserDataList, frame, userDataFrameOffset);

    UserDataListRemoveElement(userDataList, index);

    RWRETURN(frame);
}

RwInt32 RwFrameGetUserDataArrayCount(const RwFrame* frame)
{
    const RpUserDataList* userDataList;
    RwInt32 numElements;

    RWFUNCTION("RwFrameGetUserDataArrayCount");
    RWASSERT(frame);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, frame, userDataFrameOffset);
    numElements = UserDataListGetNumElements(userDataList);

    RWRETURN(numElements);
}

RpUserDataArray* RwFrameGetUserDataArray(const RwFrame* frame, RwInt32 data)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("RwFrameGetUserDataArray");
    RWASSERT(frame);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, frame, userDataFrameOffset);

    if (data < userDataList->numElements)
    {
        RWRETURN(&userDataList->userData[data]);
    }
    else
    {
        RWRETURN(NULL);
    }
}

RwInt32 RwCameraAddUserDataArray(RwCamera* camera, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RwInt32 index;
    RpUserDataList* userDataList;

    RWFUNCTION("RwCameraAddUserDataArray");
    RWASSERT(camera);

    userDataList = RWPLUGINOFFSET(RpUserDataList, camera, userDataCameraOffset);

    index = UserDataListAddElement(userDataList, name, format, numElements);

    RWRETURN(index);
}

RwCamera* RwCameraRemoveUserDataArray(RwCamera* camera, RwInt32 index)
{
    RpUserDataList* userDataList;

    RWFUNCTION("RwCameraRemoveUserDataArray");
    RWASSERT(camera);

    userDataList = RWPLUGINOFFSET(RpUserDataList, camera, userDataCameraOffset);

    UserDataListRemoveElement(userDataList, index);

    RWRETURN(camera);
}

RwInt32 RwCameraGetUserDataArrayCount(const RwCamera* camera)
{
    const RpUserDataList* userDataList;
    RwInt32 numElements;

    RWFUNCTION("RwCameraGetUserDataArrayCount");
    RWASSERT(camera);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, camera, userDataCameraOffset);
    numElements = UserDataListGetNumElements(userDataList);

    RWRETURN(numElements);
}

RpUserDataArray* RwCameraGetUserDataArray(const RwCamera* camera, RwInt32 data)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("RwCameraGetUserDataArray");
    RWASSERT(camera);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, camera, userDataCameraOffset);

    if (data < userDataList->numElements)
    {
        RWRETURN(&userDataList->userData[data]);
    }
    else
    {
        RWRETURN(NULL);
    }
}

RwInt32 RpLightAddUserDataArray(RpLight* light, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RwInt32 index;
    RpUserDataList* userDataList;

    RWFUNCTION("RpLightAddUserDataArray");
    RWASSERT(light);

    userDataList = RWPLUGINOFFSET(RpUserDataList, light, userDataLightOffset);

    index = UserDataListAddElement(userDataList, name, format, numElements);

    RWRETURN(index);
}

RpLight* RpLightRemoveUserDataArray(RpLight* light, RwInt32 index)
{
    RpUserDataList* userDataList;

    RWFUNCTION("RpLightRemoveUserDataArray");
    RWASSERT(light);

    userDataList = RWPLUGINOFFSET(RpUserDataList, light, userDataLightOffset);

    UserDataListRemoveElement(userDataList, index);

    RWRETURN(light);
}

RwInt32 RpLightGetUserDataArrayCount(const RpLight* light)
{
    const RpUserDataList* userDataList;
    RwInt32 numElements;

    RWFUNCTION("RpLightGetUserDataArrayCount");
    RWASSERT(light);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, light, userDataLightOffset);
    numElements = UserDataListGetNumElements(userDataList);

    RWRETURN(numElements);
}

RpUserDataArray* RpLightGetUserDataArray(const RpLight* light, RwInt32 data)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("RpLightGetUserDataArray");
    RWASSERT(light);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, light, userDataLightOffset);

    if (data < userDataList->numElements)
    {
        RWRETURN(&userDataList->userData[data]);
    }
    else
    {
        RWRETURN(NULL);
    }
}

RwInt32 RpMaterialAddUserDataArray(RpMaterial* material, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RwInt32 index;
    RpUserDataList* userDataList;

    RWFUNCTION("RpMaterialAddUserDataArray");
    RWASSERT(material);

    userDataList = RWPLUGINOFFSET(RpUserDataList, material, userDataMaterialOffset);

    index = UserDataListAddElement(userDataList, name, format, numElements);

    RWRETURN(index);
}

RpMaterial* RpMaterialRemoveUserDataArray(RpMaterial* material, RwInt32 index)
{
    RpUserDataList* userDataList;

    RWFUNCTION("RpMaterialRemoveUserDataArray");
    RWASSERT(material);

    userDataList = RWPLUGINOFFSET(RpUserDataList, material, userDataMaterialOffset);

    UserDataListRemoveElement(userDataList, index);

    RWRETURN(material);
}

RwInt32 RpMaterialGetUserDataArrayCount(const RpMaterial* material)
{
    const RpUserDataList* userDataList;
    RwInt32 numElements;

    RWFUNCTION("RpMaterialGetUserDataArrayCount");
    RWASSERT(material);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, material, userDataMaterialOffset);
    numElements = UserDataListGetNumElements(userDataList);

    RWRETURN(numElements);
}

RpUserDataArray* RpMaterialGetUserDataArray(const RpMaterial* material, RwInt32 data)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("RpMaterialGetUserDataArray");
    RWASSERT(material);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, material, userDataMaterialOffset);

    if (data < userDataList->numElements)
    {
        RWRETURN(&userDataList->userData[data]);
    }
    else
    {
        RWRETURN(NULL);
    }
}

RwInt32 RwTextureAddUserDataArray(RwTexture* texture, RwChar* name, RpUserDataFormat format, RwInt32 numElements)
{
    RwInt32 index;
    RpUserDataList* userDataList;

    RWFUNCTION("RwTextureAddUserDataArray");
    RWASSERT(texture);

    userDataList = RWPLUGINOFFSET(RpUserDataList, texture, userDataTextureOffset);

    index = UserDataListAddElement(userDataList, name, format, numElements);

    RWRETURN(index);
}

RwTexture* RwTextureRemoveUserDataArray(RwTexture* texture, RwInt32 index)
{
    RpUserDataList* userDataList;

    RWFUNCTION("RwTextureRemoveUserDataArray");
    RWASSERT(texture);

    userDataList = RWPLUGINOFFSET(RpUserDataList, texture, userDataTextureOffset);

    UserDataListRemoveElement(userDataList, index);

    RWRETURN(texture);
}

RwInt32 RwTextureGetUserDataArrayCount(const RwTexture* texture)
{
    const RpUserDataList* userDataList;
    RwInt32 numElements;

    RWFUNCTION("RwTextureGetUserDataArrayCount");
    RWASSERT(texture);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, texture, userDataTextureOffset);
    numElements = UserDataListGetNumElements(userDataList);

    RWRETURN(numElements);
}

RpUserDataArray* RwTextureGetUserDataArray(const RwTexture* texture, RwInt32 data)
{
    const RpUserDataList* userDataList;

    RWFUNCTION("RwTextureGetUserDataArray");
    RWASSERT(texture);

    userDataList = RWPLUGINOFFSET(const RpUserDataList, texture, userDataTextureOffset);

    if (data < userDataList->numElements)
    {
        RWRETURN(&userDataList->userData[data]);
    }
    else
    {
        RWRETURN(NULL);
    }
}

RwChar* RpUserDataArrayGetName(RpUserDataArray* userData)
{
    RWFUNCTION("RpUserDataArrayGetName");
    RWASSERT(userData);

    RWRETURN(userData->name);
}

RpUserDataFormat RpUserDataArrayGetFormat(RpUserDataArray* userData)
{
    RWFUNCTION("RpUserDataArrayGetFormat");
    RWASSERT(userData);

    RWRETURN(userData->format);
}

RwInt32 RpUserDataArrayGetNumElements(RpUserDataArray* userData)
{
    RWFUNCTION("RpUserDataArrayGetNumElements");
    RWASSERT(userData);

    RWRETURN(userData->numElements);
}

RwInt32 RpUserDataArrayGetInt(RpUserDataArray* userData, RwInt32 index)
{
    RWFUNCTION("RpUserDataArrayGetInt");
    RWASSERT(userData);
    RWASSERT(index < userData->numElements);
    RWASSERT(userData->format == rpINTUSERDATA);

    RWRETURN(((RwInt32*)userData->data)[index]);
}

RwReal RpUserDataArrayGetReal(RpUserDataArray* userData, RwInt32 index)
{
    RWFUNCTION("RpUserDataArrayGetReal");
    RWASSERT(userData);
    RWASSERT(index < userData->numElements);
    RWASSERT(userData->format == rpREALUSERDATA);

    RWRETURN(((RwReal*)userData->data)[index]);
}

RwChar* RpUserDataArrayGetString(RpUserDataArray* userData, RwInt32 index)
{
    RWFUNCTION("RpUserDataArrayGetString");
    RWASSERT(userData);
    RWASSERT(index < userData->numElements);
    RWASSERT(userData->format == rpSTRINGUSERDATA);

    RWRETURN(((RwChar**)userData->data)[index]);
}

void RpUserDataArraySetInt(RpUserDataArray* userData, RwInt32 index, RwInt32 value)
{
    RWFUNCTION("RpUserDataArraySetInt");
    RWASSERT(userData);
    RWASSERT(index < userData->numElements);
    RWASSERT(userData->format == rpINTUSERDATA);

    ((RwInt32*)userData->data)[index] = value;

    RWRETURNVOID();
}

void RpUserDataArraySetReal(RpUserDataArray* userData, RwInt32 index, RwReal value)
{
    RWFUNCTION("RpUserDataArraySetReal");
    RWASSERT(userData);
    RWASSERT(index < userData->numElements);
    RWASSERT(userData->format == rpREALUSERDATA);

    ((RwReal*)userData->data)[index] = value;

    RWRETURNVOID();
}

void RpUserDataArraySetString(RpUserDataArray* userData, RwInt32 index, RwChar* value)
{
    RWFUNCTION("RpUserDataArraySetString");
    RWASSERT(userData);
    RWASSERT(index < userData->numElements);
    RWASSERT(userData->format == rpSTRINGUSERDATA);

    if (((RwChar**)userData->data)[index])
    {
        RwFree(((RwChar**)userData->data)[index]);
    }

    if (value == (RwChar*)NULL)
    {
        ((RwChar**)userData->data)[index] = (RwChar*)NULL;
    }
    else
    {
        rwstrdup(((RwChar**)userData->data)[index], value);
    }

    RWRETURNVOID();
}

RwInt32 RpUserDataGetFormatSize(RpUserDataFormat format)
{
    RWFUNCTION("RpUserDataGetFormatSize");

    switch (format)
    {
        case rpINTUSERDATA:
            RWRETURN(sizeof(RwInt32));

        case rpREALUSERDATA:
            RWRETURN(sizeof(RwReal));

        case rpSTRINGUSERDATA:
            RWRETURN(sizeof(RwChar*));

        default:
            RWRETURN(0);
    }
}

RwBool RpUserDataPluginAttach(void)
{
    RwInt32 offset;

    RWFUNCTION("RpUserDataPluginAttach");

    offset = RwEngineRegisterPlugin(0, rwID_USERDATAPLUGIN, UserDataOpen, UserDataClose);

    if (offset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataGeometryOffset = RpGeometryRegisterPlugin(sizeof(RpUserDataList), rwID_USERDATAPLUGIN, UserDataObjectConstruct,
                                                      UserDataObjectDestruct, UserDataObjectCopy);

    if (userDataGeometryOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataGeometryStreamOffset = RpGeometryRegisterPluginStream(rwID_USERDATAPLUGIN, UserDataObjectStreamRead, UserDataObjectStreamWrite,
                                                                  UserDataObjectGetSize);

    if (userDataGeometryStreamOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataWorldSectorOffset = RpWorldSectorRegisterPlugin(sizeof(RpUserDataList), rwID_USERDATAPLUGIN, UserDataObjectConstruct,
                                                            UserDataObjectDestruct, UserDataObjectCopy);

    // BUG: tests the geometry's offset
    if (userDataGeometryOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataWorldSectorStreamOffset = RpWorldSectorRegisterPluginStream(rwID_USERDATAPLUGIN, UserDataObjectStreamRead, UserDataObjectStreamWrite,
                                                                        UserDataObjectGetSize);

    // BUG: tests the geometry's stream offset
    if (userDataGeometryStreamOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataFrameOffset = RwFrameRegisterPlugin(sizeof(RpUserDataList), rwID_USERDATAPLUGIN, UserDataObjectConstruct,
                                                UserDataObjectDestruct, UserDataObjectCopy);

    if (userDataFrameOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataFrameStreamOffset = RwFrameRegisterPluginStream(rwID_USERDATAPLUGIN, UserDataObjectStreamRead, UserDataObjectStreamWrite,
                                                            UserDataObjectGetSize);

    if (userDataFrameStreamOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataCameraOffset = RwCameraRegisterPlugin(sizeof(RpUserDataList), rwID_USERDATAPLUGIN, UserDataObjectConstruct,
                                                  UserDataObjectDestruct, UserDataObjectCopy);

    if (userDataCameraOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataCameraStreamOffset = RwCameraRegisterPluginStream(rwID_USERDATAPLUGIN, UserDataObjectStreamRead, UserDataObjectStreamWrite,
                                                              UserDataObjectGetSize);

    if (userDataCameraStreamOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataLightOffset = RpLightRegisterPlugin(sizeof(RpUserDataList), rwID_USERDATAPLUGIN, UserDataObjectConstruct,
                                                UserDataObjectDestruct, UserDataObjectCopy);

    if (userDataLightOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataLightStreamOffset = RpLightRegisterPluginStream(rwID_USERDATAPLUGIN, UserDataObjectStreamRead, UserDataObjectStreamWrite,
                                                            UserDataObjectGetSize);

    if (userDataLightStreamOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataMaterialOffset = RpMaterialRegisterPlugin(sizeof(RpUserDataList), rwID_USERDATAPLUGIN, UserDataObjectConstruct,
                                                      UserDataObjectDestruct, UserDataObjectCopy);

    if (userDataMaterialOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataMaterialStreamOffset = RpMaterialRegisterPluginStream(rwID_USERDATAPLUGIN, UserDataObjectStreamRead, UserDataObjectStreamWrite,
                                                                  UserDataObjectGetSize);

    if (userDataMaterialStreamOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataTextureOffset = RwTextureRegisterPlugin(sizeof(RpUserDataList), rwID_USERDATAPLUGIN, UserDataObjectConstruct,
                                                    UserDataObjectDestruct, UserDataObjectCopy);

    if (userDataTextureOffset < 0)
    {
        RWRETURN(FALSE);
    }

    userDataTextureStreamOffset = RwTextureRegisterPluginStream(rwID_USERDATAPLUGIN, UserDataObjectStreamRead, UserDataObjectStreamWrite,
                                                                UserDataObjectGetSize);

    if (userDataTextureStreamOffset < 0)
    {
        RWRETURN(FALSE);
    }

    RWRETURN(TRUE);
}
