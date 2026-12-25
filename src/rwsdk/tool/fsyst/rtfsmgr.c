#include <string.h>

#include "rtfsyst.h"
#include "rpdbgerr.h"

// GUESSED NAMES
#define rtFSMAXDEVICENAMELENGTH 100
#define rtFSINFOMESSAGELENGTH 1024
#define rtFSREGISTERMESSAGELENGTH 40

static RtFSManager fsm;
static RtFileSystem* defaultFileSystem;

RwBool RtFSManagerOpen(RwInt32 maxNbFS)
{
    RWFUNCTION("RtFSManagerOpen");
    RWASSERTM((fsm.isOpened == FALSE), ("The file system manager is already opened"));

    fsm.curNbFS = 0;
    fsm.maxNbFS = maxNbFS;
    fsm.CallBacks.errorCallBack = (RtFSManagerCallBack)NULL;
    defaultFileSystem = (RtFileSystem*)NULL;
    rwSingleListInitialize(&fsm.fs);

    RTFS_INITIALIZE_INTERRUPT_HANDLING;

    fsm.isOpened = TRUE;

    RWRETURN(TRUE);
}

static void TkFSManagerDisplayInfo(void)
{
    RwChar buffer[rtFSINFOMESSAGELENGTH];
    RtFileSystem* fs;
    RwInt32 i;
    RwInt32 nbOpened;

    RWFUNCTION("TkFSManagerDisplayInfo");

    fs = (RtFileSystem*)rwSingleListGetFirstSLLink(&fsm.fs);
    while (fs != (RtFileSystem*)rwSingleListGetTerminator(&fsm.fs))
    {
        nbOpened = 0;
        for (i = 0; i < fs->maxNbOpenFiles; i++)
        {
            RtFile* file = fs->fsGetObject(fs, i);
            if (file->status != RTFILE_STATUS_CLOSED)
            {
                nbOpened++;
            }
        }

        rwsprintf(buffer, "Number of opened files on %s (device name: %s): %d", fs->name, fs->deviceName, nbOpened);

        fs = (RtFileSystem*)fs->next;
    }

    RWRETURNVOID();
}

RwUInt32 TkFSManagerGetValue(RtInt64 value)
{
    RWFUNCTION("TkFSManagerGetValue");
    RWRETURN((RwUInt32)value.supportValue);
}

void RtFSManagerClose(void)
{
    RtFileSystem* first = (RtFileSystem*)rwSingleListGetFirstSLLink(&fsm.fs);
    RtFileSystem* fs;
    RtFileSystem* next;

    RWFUNCTION("RtFSManagerClose");

#ifdef RWDEBUG
    TkFSManagerDisplayInfo();
#endif

    fs = first;
    while (fs != (RtFileSystem*)rwSingleListGetTerminator(&fsm.fs))
    {
        next = (RtFileSystem*)fs->next;

        fs->fsClose(fs);
        RwFree(fs->deviceName);
        fs->deviceName = (RwChar*)NULL;
        _rtFileSystemTriggerCallBack(fs, RTFS_CALLBACKCODE_FSUNREGISTER);
        RwFree(fs);

        fs = next;
    }

    RTFS_SHUTDOWN_INTERRUPT_HANDLING;

    fsm.isOpened = FALSE;
    fsm.curNbFS = 0;

    RWRETURNVOID();
}

static RwBool TkFSManagerTriggerErrorCallBack(RtFSManagerError err)
{
    RWFUNCTION("TkFSManagerTriggerErrorCallBack");

    if (fsm.CallBacks.errorCallBack != NULL)
    {
        fsm.CallBacks.errorCallBack(err);
        RWRETURN(TRUE);
    }

    RWRETURN(FALSE);
}

RwBool RtFSManagerSetCallBack(RtFSManagerCallBackCode cbCode, RtFSManagerCallBack CallBack)
{
    RWFUNCTION("RtFSManagerSetCallBack");

    switch (cbCode)
    {
    case RTFSM_CALLBACKCODE_ERROR:
        fsm.CallBacks.errorCallBack = CallBack;
        break;

    default:
        RWASSERT(FALSE);
        RWRETURN(FALSE);
    }

    RWRETURN(TRUE);
}

RwBool _rtFSManagerIsNewFSRegistrable(void)
{
    RWFUNCTION("_rtFSManagerIsNewFSRegistrable");

    if (fsm.maxNbFS > 0)
    {
        if (fsm.curNbFS + 1 > fsm.maxNbFS)
        {
            TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_NOTREGISTRABLE);
            RWRETURN(FALSE);
        }
    }

    RWRETURN(TRUE);
}

RwBool RtFSManagerRegister(RtFileSystem* fs)
{
#ifdef RWDEBUG
    RwChar message[rtFSREGISTERMESSAGELENGTH];
#endif

    RWFUNCTION("RtFSManagerRegister");
    RWASSERT(fs != NULL);
    RWASSERT(rwstrlen(fs->name) < RTFS_MAX_NAME_LENGTH);

    if (_rtFSManagerIsNewFSRegistrable() == FALSE)
    {
        RWRETURN(FALSE);
    }
    else if (RtFSManagerGetFileSystemFromName(fs->name) == NULL)
    {
        _rtFileSystemTriggerCallBack(fs, RTFS_CALLBACKCODE_FSREGISTER);

        rwSingleListAddSLLink(&fsm.fs, (RwSLLink*)fs);
        fsm.curNbFS++;

#ifdef RWDEBUG
        rwsprintf(message, "FileSystem %s Successfully Registered", fs->name);
#endif

        RWRETURN(TRUE);
    }
    else
    {
#ifdef RWDEBUG
        // BUG: overflows message
        rwsprintf(message, "FileSystem %s Failed to Register (a file system with the same name is already registered)", fs->name);
#endif

        RWRETURN(FALSE);
    }
}

void RtFSManagerUnregister(RtFileSystem* fs)
{
    RtFileSystem* prev = (RtFileSystem*)rwSingleListGetFirstSLLink(&fsm.fs);
    // BUG: prev is NULL if no file system is registered
    RtFileSystem* cur = (RtFileSystem*)prev->next;

    RWFUNCTION("RtFSManagerUnregister");

    if (defaultFileSystem == fs)
    {
        defaultFileSystem = (RtFileSystem*)NULL;
    }

    if (RtFSManagerGetFileSystemFromName(fs->name) != NULL)
    {
        _rtFileSystemTriggerCallBack(fs, RTFS_CALLBACKCODE_FSUNREGISTER);

        if (prev == fs)
        {
            fsm.fs.link.next = prev->next;
            RwFree(fs->deviceName);
            fs->fsClose(fs);
            RwFree(fs);

            fsm.curNbFS--;
        }
        else
        {
            while (cur != (RtFileSystem*)rwSingleListGetTerminator(&fsm.fs))
            {
                if (cur == fs)
                {
                    prev->next = cur->next;
                    RwFree(fs->deviceName);
                    fs->fsClose(fs);
                    RwFree(fs);
                    break;
                }

                cur = (RtFileSystem*)cur->next;
                prev = (RtFileSystem*)prev->next;
            }

            if (prev == fs)
            {
                RwFree(fs->deviceName);
                fs->fsClose(fs);
                RwFree(fs);
            }

            fsm.curNbFS--;
        }
    }

    RWRETURNVOID();
}

RtFileSystem* RtFSManagerGetFileSystemFromName(RwChar* fsName)
{
    RtFileSystem* fs = (RtFileSystem*)rwSingleListGetFirstSLLink(&fsm.fs);

    RWFUNCTION("RtFSManagerGetFileSystemFromName");

    while (fs != (RtFileSystem*)rwSingleListGetTerminator(&fsm.fs))
    {
        if (rwstrcmp(fs->name, fsName) == 0)
        {
            RWRETURN(fs);
        }

        fs = (RtFileSystem*)fs->next;
    }

    TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_NOFS);

    RWRETURN((RtFileSystem*)NULL);
}

RwBool _rtFSManagerIsFSNameInUse(RwChar* fsName)
{
    RtFileSystem* fs;

    RWFUNCTION("_rtFSManagerIsFSNameInUse");

    fs = RtFSManagerGetFileSystemFromName(fsName);
    if (fs != NULL)
    {
        TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_FSNAMEINUSE);
        RWRETURN(TRUE);
    }
    else
    {
        RWRETURN(FALSE);
    }
}

RtFile* _rtFSManagerFOpenOnFS(RtFileSystem* fs, const RwChar* fileName, RtFileAccessFlag access, RtFSFileOpCallBack CallBack, void* CallBackData)
{
    RtFile* file = (RtFile*)NULL;
    RwInt32 index = 0;

    RWFUNCTION("_rtFSManagerFOpenOnFS");

    if (fs != NULL)
    {
        RtFile* nextFile;
        RtFileSystemError fsErr;

        RTFS_DISABLE_INTERRUPT;

        for (index = 0; index < fs->maxNbOpenFiles; index++)
        {
            nextFile = fs->fsGetObject(fs, index);

            if (nextFile->status == RTFILE_STATUS_CLOSED)
            {
                nextFile->status = RTFILE_STATUS_OPENING;
                file = nextFile;
                break;
            }
        }

        RTFS_ENABLE_INTERRUPT;

        if (file == NULL)
        {
            LASTERROR = RTFSM_ERROR_TOOMANYOPENFILES;
            TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_TOOMANYOPENFILES);

            RWRETURN((RtFile*)NULL);
        }
        else if ((access & RTFILE_ACCESS_OPEN_ASYNC) || file->isAsync)
        {
            file->outstandingFileOp = RTFS_FILEOP_OPEN;
            file->outstandingCB = CallBack;
            file->outstandingCBData = CallBackData;
        }

        if (fs->defaultToAsync)
        {
            access |= RTFILE_ACCESS_OPEN_ASYNC;
            file->outstandingFileOp = RTFS_FILEOP_OPEN;
            file->outstandingCB = CallBack;
            file->outstandingCBData = CallBackData;
        }

        fsErr = fs->fsFileFunc.open(fs, file, fileName, access);

        if (fsErr != RTFS_ERROR_NOERROR)
        {
            file->status = RTFILE_STATUS_CLOSED;
            file = (RtFile*)NULL;
        }

        if (file != NULL)
        {
            file->priority = RTFS_DEFAULTFILEPRIORITY;
        }

        RWRETURN(file);
    }
    else
    {
        TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_INVALIDFS);

        RWRETURN((RtFile*)NULL);
    }
}

RtFile* RtFSManagerFOpen(const RwChar* filename, RtFileAccessFlag access, RtFSFileOpCallBack CallBack, void* CallBackData)
{
    RtFileSystem* fs;

    RWFUNCTION("RtFSManagerFOpen");

    RWASSERTM_L(652, fsm.isOpened == TRUE, ("The file system manager hasn't been initialised."));
    RWASSERTM_L(653, fsm.curNbFS > 0, ("There are no file system registered."));

    fs = RtFSManagerGetFileSystemFromFileName(filename);

    if (fs != NULL)
    {
        RWRETURN(_rtFSManagerFOpenOnFS(fs, filename, access, CallBack, CallBackData));
    }

    RWRETURN((RtFile*)NULL);
}

RtFSManager* _rtGetFSManager(void)
{
    RWFUNCTION("_rtGetFSManager");
    RWRETURN(&fsm);
}

RtFileSystem* _rtGetFileSystemFromDeviceName(const RwChar* deviceName)
{
    RtFileSystem* fs = (RtFileSystem*)rwSingleListGetFirstSLLink(&fsm.fs);

    RWFUNCTION("_rtGetFileSystemFromDeviceName");

    while (fs != (RtFileSystem*)rwSingleListGetTerminator(&fsm.fs))
    {
        if (rwstricmp(deviceName, fs->deviceName) == 0)
        {
            RWRETURN(fs);
        }

        fs = (RtFileSystem*)fs->next;
    }

    RWRETURN((RtFileSystem*)NULL);
}

RtFileSystem* RtFSManagerGetFileSystemFromFileName(const RwChar* fileName)
{
    RwUInt32 nIndex;
    RwChar deviceName[rtFSMAXDEVICENAMELENGTH];
    RtFileSystem* fs;

    RWFUNCTION("RtFSManagerGetFileSystemFromFileName");

    if (fsm.curNbFS != 0)
    {
        RwUInt32 len = rwstrlen(fileName);

        for (nIndex = 0; nIndex < len; nIndex++)
        {
            if (fileName[nIndex] == ':')
            {
                strncpy(deviceName, fileName, nIndex + 1);
                deviceName[nIndex + 1] = '\0';

                if ((fs = _rtGetFileSystemFromDeviceName(deviceName)) != NULL)
                {
                    RWRETURN(fs);
                }
            }
        }

        if (defaultFileSystem != NULL)
        {
            RWRETURN(defaultFileSystem);
        }
    }

    TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_NOFS);
    RWRETURN((RtFileSystem*)NULL);
}

void RtFSManagerSetDefaultFileSystem(RtFileSystem* fs)
{
    RWFUNCTION("RtFSManagerSetDefaultFileSystem");

    defaultFileSystem = fs;

    RWRETURNVOID();
}

RtFileSystem* RtFSManagerGetDefaultFileSystem(void)
{
    RWFUNCTION("RtFSManagerGetDefaultFileSystem");
    RWRETURN(defaultFileSystem);
}

void* RwFopen(const RwChar* name, const RwChar* access)
{
    RtFile* file;
    RtFileAccessFlag flags = (RtFileAccessFlag)0;
    RwBool plus = FALSE;
    RwBool bin = FALSE;

    RWFUNCTION("RwFopen");

    if (strstr(access, "+") != NULL)
    {
        plus = TRUE;
    }

    if (strstr(access, "b") != NULL)
    {
        bin = TRUE;
    }

    if (strstr(access, "r") != NULL)
    {
        flags |= RTFILE_ACCESS_OPEN_READ;

        if (plus)
        {
            flags |= RTFILE_ACCESS_OPEN_WRITE;
            flags |= RTFILE_ACCESS_OPEN_APPEND;
        }
    }

    if (strstr(access, "w") != NULL)
    {
        flags |= RTFILE_ACCESS_OPEN_WRITE;
        flags |= RTFILE_ACCESS_OPEN_CREATE;

        if (plus)
        {
            flags |= RTFILE_ACCESS_OPEN_READ;
        }
    }

    if (strstr(access, "a") != NULL)
    {
        flags |= RTFILE_ACCESS_OPEN_WRITE;
        flags |= RTFILE_ACCESS_OPEN_APPEND;

        if (plus)
        {
            flags |= RTFILE_ACCESS_OPEN_READ;
        }

        if (bin)
        {
            flags |= RTFILE_ACCESS_OPEN_CREATE;
        }
    }

    file = RtFSManagerFOpen(name, flags, NULL, NULL);

    RWRETURN(file);
}

RwInt32 RwFclose(void* fptr)
{
    RtFile* file = (RtFile*)fptr;
    RtFileSystemFileFunctionTable* fileFuncs = &file->fileSystem->fsFileFunc;

    RWFUNCTION("RwFclose");

    RTFS_DISABLE_INTERRUPT;

    file->status = RTFILE_STATUS_CLOSED;
    fileFuncs->close(file);

    RTFS_ENABLE_INTERRUPT;

    RWRETURN(0);
}

size_t RwFread(void* addr, size_t size, size_t count, void* fptr)
{
    RtFile* file = (RtFile*)fptr;
    RtFileSystemFileFunctionTable* fileFuncs = &file->fileSystem->fsFileFunc;
    RwUInt32 bytesRead;

    RWFUNCTION("RwFread");

    if (file->isAsync)
    {
        file->outstandingFileOp = RTFS_FILEOP_READ;
    }

    bytesRead = fileFuncs->read(file, addr, size * count);

    RWRETURN(bytesRead / size);
}

size_t RwFwrite(const void* addr, size_t size, size_t count, void* fptr)
{
    RtFile* file = (RtFile*)fptr;
    RtFileSystemFileFunctionTable* fileFuncs = &file->fileSystem->fsFileFunc;
    RwUInt32 bytesWritten;

    RWFUNCTION("RwFwrite");

    bytesWritten = fileFuncs->write(file, addr, size * count);

    RWRETURN(bytesWritten / size);
}

RwInt32 RwFseek(void* fptr, long offset, RwInt32 origin)
{
    RtFile* file = (RtFile*)fptr;
    RtFileSystemFileFunctionTable* fileFuncs = &file->fileSystem->fsFileFunc;

    RWFUNCTION("RwFseek");

    if (file->isAsync)
    {
        file->outstandingFileOp = RTFS_FILEOP_SEEK;
        file->status = RTFILE_STATUS_BUSY;
    }

    switch (origin)
    {
    case SEEK_CUR:
    {
        fileFuncs->setPosition(file, offset, RTFILE_POS_CURRENT);

        break;
    }
    case SEEK_END:
    {
        fileFuncs->setPosition(file, offset, RTFILE_POS_END);

        break;
    }
    case SEEK_SET:
    {
        fileFuncs->setPosition(file, offset, RTFILE_POS_BEGIN);

        break;
    }
    default:
    {
        RWRETURN(-1);
    }
    }

    RWRETURN(0);
}

RwChar* RwFgets(RwChar* buffer, RwInt32 maxLen, void* fptr)
{
    RwInt32 i;
    RwInt32 bytesRead;

    RWFUNCTION("RwFgets");
    RWASSERT(buffer);
    RWASSERT(fptr);

    i = 0;
    bytesRead = RwFread(buffer, sizeof(RwChar), maxLen - 1, fptr);
    if (bytesRead == 0)
    {
        RWRETURN((RwChar*)NULL);
    }

    while (i < bytesRead)
    {
        if (buffer[i] == '\n')
        {
            i++;
            buffer[i] = '\0';
            RwFseek(fptr, i - bytesRead, SEEK_CUR);
            RWRETURN(buffer);
        }

        if (buffer[i] == '\r')
        {
            if (i < bytesRead - 1)
            {
                if (buffer[i + 1] == '\n')
                {
                    // BUG: memcpy on overlapping memory
                    memcpy(&buffer[i], &buffer[i + 1], (bytesRead - 1) - i);
                    bytesRead--;
                }
                else
                {
                    i++;
                }
            }
            else
            {
                i++;
            }
        }
        else
        {
            i++;
        }
    }

    buffer[bytesRead] = '\0';

    RWRETURN(buffer);
}

RwInt32 RwFputs(const RwChar* buffer, void* fptr)
{
    RwInt32 i = 0;
    const RwChar* s = buffer;

    RWFUNCTION("RwFputs");

    for (; *s != '\0'; s++, i++)
    {
    }

    if (i == 0)
    {
        RWRETURN(0);
    }

    RWRETURN(RwFwrite(buffer, sizeof(RwChar), i, fptr));
}

RwInt32 RwFeof(void* fptr)
{
    RtFile* file = (RtFile*)fptr;

    RWFUNCTION("RwFeof");

    RWRETURN(file->fileSystem->fsFileFunc.isEOF(file));
}

RwBool RwFexist(const RwChar* name)
{
    RtFileSystem* fs;

    RWFUNCTION("RwFexist");

    RWASSERTM_L(1191, fsm.isOpened == TRUE, ("The file system manager hasn't been initialised."));
    RWASSERTM_L(1192, fsm.curNbFS > 0, ("There are no file system registered."));

    fs = RtFSManagerGetFileSystemFromFileName(name);

    if (fs == NULL)
    {
        RWRETURN(FALSE);
    }
    RWRETURN(fs->fsFileFunc.fExists(fs, name));
}

RwInt32 RwFtell(void* fptr)
{
    RtFile* file = (RtFile*)fptr;
    RwInt32 pos;

    RWFUNCTION("RwFtell");

    pos = (RwInt32)file->position.supportValue;

    RWRETURN(pos);
}

RwBool RwFAsyncCancel(RtFile* fptr)
{
    RWFUNCTION("RwFAsyncCancel");
    RWASSERT(fptr);

    RWRETURN(fptr->fileSystem->fsFileFunc.abort(fptr));
}

void RtFSManagerSyncAllFilesOnFileSystem(RtFileSystem* fs)
{
    RwInt32 i;

    RWFUNCTION("RtFSManagerSyncAllFilesOnFileSystem");

    for (i = 0; i < fs->maxNbOpenFiles; i++)
    {
        RtFile* file = fs->fsGetObject(fs, i);

        if ((file != NULL) && (file->status != RTFILE_STATUS_CLOSED))
        {
            file->fileSystem->fsFileFunc.sync(file, FALSE);
        }
    }

    RWRETURNVOID();
}

void RtFSManagerSyncAllFiles(void)
{
    RtFileSystem* fs = (RtFileSystem*)rwSingleListGetFirstSLLink(&fsm.fs);

    RWFUNCTION("RtFSManagerSyncAllFiles");

    while (fs != (RtFileSystem*)rwSingleListGetTerminator(&fsm.fs))
    {
        RtFSManagerSyncAllFilesOnFileSystem(fs);

        fs = (RtFileSystem*)fs->next;
    }

    RWRETURNVOID();
}
