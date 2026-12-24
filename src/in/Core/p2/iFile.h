#ifndef IFILE_H
#define IFILE_H

#include "types.h"

#define IFILE_NAMELEN_MAX 128

// iFile::flags
#define IFILE_OPENED 1
#define IFILE_READ (1<<0) // GUESSED NAME
#define IFILE_WRITE (1<<1)
#define IFILE_FULLPATH (1<<2) // GUESSED NAME

// GUESSED NAMES
typedef struct tag_xFile xFile;
typedef void (*iFileReadAsyncCallback)(xFile*);

enum xFileDriveType
{
    XFILE_DRIVE_CDVD,
    XFILE_DRIVE_CONSOLE_HD
};

enum IFILE_READSECTOR_STATUS
{
    IFILE_RDSTAT_NOOP,
    IFILE_RDSTAT_INPROG,
    IFILE_RDSTAT_DONE,
    IFILE_RDSTAT_FAIL,
    IFILE_RDSTAT_QUEUED,
    IFILE_RDSTAT_EXPIRED
};

typedef struct tag_iFile
{
    U32 flags;
    char path[IFILE_NAMELEN_MAX];
    S32 fd;
    S32 offset;
    S32 length;
} iFile;

void iFileInit();
U32* iFileLoad(const char* name, U32* buffer, U32* size);
U32 iFileOpen(const char* name, S32 flags, xFile* file);
S32 iFileSeek(xFile* file, S32 offset, S32 whence);
U32 iFileRead(xFile* file, void* buf, U32 size);
U32 iFileClose(xFile* file);
U32 iFileGetSize(xFile* file);
bool iFileExists(const char* name, S32);
void iFileFullPath(const char* relname, char* fullname);
void iFileSetPath(const char* path);
S32 iFileReadAsync(xFile* file, void* buf, U32 aSize, iFileReadAsyncCallback callback, S32 priority = 0);
void iFileReadStop();
IFILE_READSECTOR_STATUS iFileReadAsyncStatus(S32 key, S32* amtToFar);
void iFileAsyncService();
U32 iFileGetSectorSize(xFileDriveType drive);

#endif
