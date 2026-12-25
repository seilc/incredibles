#ifndef RTFSYST_H
#define RTFSYST_H

#include "rwcore.h"

#include <dolphin.h>
#include <stdio.h>

#define RTFS_MAX_NAME_LENGTH 5
#define RTFS_DEFAULTFILEPRIORITY 2

typedef struct FSManagerCallBacks FSManagerCallBacks;
typedef struct RtFile RtFile;
typedef struct RtFileSystem RtFileSystem;
typedef struct RtFileSystemFileFunctionTable RtFileSystemFileFunctionTable;
typedef struct RtFSManager RtFSManager;
typedef union RtInt64 RtInt64;
typedef struct _rtInt64 _rtInt64;
typedef struct rtFileSystemCallBacks rtFileSystemCallBacks;

enum RtFileAccessFlag
{
    RTFILE_ACCESS_OPEN_READ = 0x1,
    RTFILE_ACCESS_OPEN_WRITE = 0x2,
    RTFILE_ACCESS_OPEN_CREATE = 0x4,
    RTFILE_ACCESS_OPEN_APPEND = 0x8,
    RTFILE_ACCESS_OPEN_ASYNC = 0x10,
    RTFILE_ACCESS_NO_BUFFERING = 0x20,
    RTFILE_ACCESS_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFileAccessFlag RtFileAccessFlag;

enum RtFileSystemStatus
{
    RTFS_STATUS_NOTREADY = 1,
    RTFS_STATUS_READY,
    RTFS_STATUS_DOOROPEN,
    RTFS_STATUS_NOMEDIA,
    RTFS_STATUS_WRONGMEDIA,
    RTFS_STATUS_RETRYING,
    RTFS_STATUS_FATAL,
    RTFS_STATUS_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFileSystemStatus RtFileSystemStatus;

enum RtFileError
{
    RTFILE_ERROR_NOERROR = 1,
    RTFILE_ERROR_FILESYSTEM,
    RTFILE_ERROR_FILE,
    RTFILE_ERROR_DISKFULL,
    RTFILE_ERROR_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFileError RtFileError;

enum RtFileSystemError
{
    RTFS_ERROR_NOERROR = 1,
    RTFS_ERROR_TOOMANYFILESYSTEMS,
    RTFS_ERROR_FILENOTFOUND,
    RTFS_ERROR_WRITEPROTECTED,
    RTFS_ERROR_FILENAMETOOLONG,
    RTFS_ERROR_FILESYSTEMNAMEINUSE,
    RTFS_ERROR_FILESYSTEMDEVICENAMEREGISTERED,
    RTFS_ERROR_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFileSystemError RtFileSystemError;

enum RtFSFileOperation
{
    RTFS_FILEOP_NONE = 1,
    RTFS_FILEOP_OPEN,
    RTFS_FILEOP_CLOSE,
    RTFS_FILEOP_SEEK,
    RTFS_FILEOP_READ,
    RTFS_FILEOP_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFSFileOperation RtFSFileOperation;

enum RtFileSeekMethod
{
    RTFILE_POS_BEGIN = 1,
    RTFILE_POS_CURRENT,
    RTFILE_POS_END,
    RTFILE_POS_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFileSeekMethod RtFileSeekMethod;

enum RtFileStatus
{
    RTFILE_STATUS_CLOSED = 1,
    RTFILE_STATUS_READY,
    RTFILE_STATUS_BUSY,
    RTFILE_STATUS_ERROR,
    RTFILE_STATUS_OPENING,
    RTFILE_STATUS_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFileStatus RtFileStatus;

enum RtFileSystemCallBackCode
{
    RTFS_CALLBACKCODE_FSREGISTER = 1,
    RTFS_CALLBACKCODE_FSUNREGISTER,
    RTFS_CALLBACKCODE_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFileSystemCallBackCode RtFileSystemCallBackCode;

enum RtFSManagerCallBackCode
{
    RTFSM_CALLBACKCODE_ERROR = 1,
    RTFSM_CALLBACKCODE_ERROR_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFSManagerCallBackCode RtFSManagerCallBackCode;

enum RtFSManagerError
{
    RTFSM_ERROR_NOERROR = 1,
    RTFSM_ERROR_INSTALL,
    RTFSM_ERROR_UNINSTALL,
    RTFSM_ERROR_INVALIDFS,
    RTFSM_ERROR_NOTREGISTRABLE,
    RTFSM_ERROR_NOFS,
    RTFSM_ERROR_FSNAMEINUSE,
    RTFSM_ERROR_TOOMANYOPENFILES,
    RTFSM_ERROR_TYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RtFSManagerError RtFSManagerError;

struct _rtInt64
{
    RwInt32 low;
    RwInt32 high;
};

union RtInt64
{
    RwInt64 supportValue;
    _rtInt64 noSupportValue;
};

typedef RtFileSystemError (*RtFileOpenFunc)(RtFileSystem* fs, RtFile* file, const RwChar* filename, RwUInt32 flags);
typedef void (*RtFileCloseFunc)(RtFile* file);
typedef RwUInt32 (*RtFileReadFunc)(RtFile* file, void* pBuffer, RwUInt32 nBytes);
typedef RwUInt32 (*RtFileWriteFunc)(RtFile* file, const void* pBuffer, RwUInt32 nBytes);
typedef RtInt64 (*RtFileSetPositionFunc)(RtFile* file, RwInt32 nOffset, RtFileSeekMethod fPosition);
typedef RtFileStatus (*RtFileSyncFunc)(RtFile* file, RwBool block);
typedef RwBool (*RtFileAbortFunc)(RtFile* file);
typedef RwBool (*RtFileEofFunc)(RtFile* file);
typedef RtFileStatus (*RtFileGetStatusFunc)(RtFile* file);
typedef RwBool (*RtFileExistsFunc)(RtFileSystem* fs, const RwChar* fileName);
typedef RtFile* (*RtFileSystemGetFileFunc)(RtFileSystem* fs, RwUInt32 index);
typedef RwChar* (*RtFileSystemGetDeviceNameFunc)(RtFileSystem* fs);
typedef void (*RtFileSystemCloseFunc)(RtFileSystem* fs);
typedef void (*RtFileSystemCallBack)(RwChar* fsName);
typedef void (*RtFSFileOpCallBack)(void* file, RwUInt32 size, RwUInt32 status, RtFSFileOperation fileOp, void* data);
typedef void (*RtFSManagerCallBack)(RtFSManagerError err);

struct rtFileSystemCallBacks
{
    RtFileSystemCallBack registerCallBack;
    RtFileSystemCallBack unregisterCallBack;
};

struct RtFileSystemFileFunctionTable
{
    RtFileOpenFunc open;
    RtFileCloseFunc close;
    RtFileReadFunc read;
    RtFileWriteFunc write;
    RtFileSetPositionFunc setPosition;
    RtFileSyncFunc sync;
    RtFileAbortFunc abort;
    RtFileEofFunc isEOF;
    RtFileGetStatusFunc getStatus;
    RtFileExistsFunc fExists;
};

struct RtFile
{
    RtInt64 length;
    RtInt64 position;
    RtInt64 initialPos;
    RwBool isAsync;
    RwInt32 priority;
    RtFileStatus status;
    RtFileError error;
    RtFSFileOperation outstandingFileOp;
    RwUInt32 outstandingSize;
    RtFSFileOpCallBack outstandingCB;
    void* outstandingCBData;
    RtFileSystem* fileSystem;
};

struct RtFileSystem
{
    RwSLLink* next;
    RwInt32 maxNbOpenFiles;
    RtFileSystemStatus status;
    RwChar* deviceName;
    RwBool defaultToAsync;
    RtFileSystemGetFileFunc fsGetObject;
    RtFileSystemCloseFunc fsClose;
    RtFileSystemGetDeviceNameFunc fsGetDeviceName;
    rtFileSystemCallBacks CallBacks;
    RtFileSystemFileFunctionTable fsFileFunc;
    RwChar name[RTFS_MAX_NAME_LENGTH];
};

struct FSManagerCallBacks
{
    RtFSManagerCallBack errorCallBack;
};

struct RtFSManager
{
    RwSingleList fs;
    RwInt32 maxNbFS;
    RwInt32 curNbFS;
    RwBool isOpened;
    RtFSManagerError lastError;
    FSManagerCallBacks CallBacks;
};

#define LASTERROR (_rtGetFSManager()->lastError)

#define RTFS_INITIALIZE_INTERRUPT_HANDLING
#define RTFS_DISABLE_INTERRUPT OSDisableInterrupts()
#define RTFS_ENABLE_INTERRUPT OSEnableInterrupts()
#define RTFS_SHUTDOWN_INTERRUPT_HANDLING

#ifdef __cplusplus
extern "C" {
#endif

void RtFSManagerClose(void);
RtFile* RtFSManagerFOpen(const RwChar* filename, RtFileAccessFlag access, RtFSFileOpCallBack CallBack, void* CallBackData);
RtFileSystem* RtFSManagerGetDefaultFileSystem(void);
RtFileSystem* RtFSManagerGetFileSystemFromFileName(const RwChar* fileName);
RtFileSystem* RtFSManagerGetFileSystemFromName(RwChar* fsName);
RwBool RtFSManagerOpen(RwInt32 maxNbFS);
RwBool RtFSManagerRegister(RtFileSystem* fs);
RwBool RtFSManagerSetCallBack(RtFSManagerCallBackCode cbCode, RtFSManagerCallBack CallBack);
void RtFSManagerSetDefaultFileSystem(RtFileSystem* fs);
void RtFSManagerSyncAllFiles(void);
void RtFSManagerSyncAllFilesOnFileSystem(RtFileSystem* fs);
void RtFSManagerUnregister(RtFileSystem* fs);
RwBool RwFAsyncCancel(RtFile* fptr);
RwInt32 RwFclose(void* fptr);
RwInt32 RwFeof(void* fptr);
RwBool RwFexist(const RwChar* name);
RwChar* RwFgets(RwChar* buffer, RwInt32 maxLen, void* fptr);
void* RwFopen(const RwChar* name, const RwChar* access);
RwInt32 RwFputs(const RwChar* buffer, void* fptr);
size_t RwFread(void* addr, size_t size, size_t count, void* fptr);
RwInt32 RwFseek(void* fptr, long offset, RwInt32 origin);
RwInt32 RwFtell(void* fptr);
size_t RwFwrite(const void* addr, size_t size, size_t count, void* fptr);
RwUInt32 TkFSManagerGetValue(RtInt64 value);
void _rtFileSystemTriggerCallBack(RtFileSystem* fs, RtFileSystemCallBackCode cbCode);
RtFile* _rtFSManagerFOpenOnFS(RtFileSystem* fs, const RwChar* name, RtFileAccessFlag access, RtFSFileOpCallBack CallBack, void* CallBackData);
RwBool _rtFSManagerIsFSNameInUse(RwChar* fsName);
RwBool _rtFSManagerIsNewFSRegistrable(void);
RtFileSystem* _rtGetFileSystemFromDeviceName(const RwChar* deviceName);
RtFSManager* _rtGetFSManager(void);

#ifdef __cplusplus
}
#endif

#endif
