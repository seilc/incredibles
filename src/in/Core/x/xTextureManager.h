#ifndef XTEXTUREMANAGER_H
#define XTEXTUREMANAGER_H

#include "xpkrsvc.h"
#include "xFile.h"

#include <rwcore.h>

struct MOVIE;

#if IN_JUL19
const U32 maxStreamingTextures = 64;
#else
const U32 maxStreamingTextures = 192;
#endif
const U32 maxStreamingMovies = 4;

#if IN_JUL19
// GUESSED NAMES
#define XTEXMGR_MAX_FILES 8
#define XTEXMGR_MAX_CLEAR_IDS 8
#else
// GUESSED NAMES
#define XTEXMGR_MAX_FILES 4
#define XTEXMGR_MAX_CLEAR_IDS 4
#endif

struct xInternalTextureNode
{
    enum
    {
        // GUESSED NAMES, except LOADED
        UNLOADED,
        LOADED,
        LOADING
    };

    PKRAssetTOCInfo info;
#if IN_JUL19
    void* pAssetMemory;
    RwTexture* pTexture;
#else
    union
    {
        void* pAssetMemory;
        RwTexture* pTexture;
    };
#endif
    U16 LRU;
    U8 refCount;
#if IN_JUL19
    S8 used;
#else
    S8 state;
    bool used;
#endif

#if IN_JUL19
    bool Ready() { return pTexture != NULL; }
    bool Loading() { return pTexture == NULL && pAssetMemory != NULL; }
    bool Unloaded() { return pTexture == NULL && pAssetMemory == NULL; }
#else
    bool Ready() { return state == LOADED; }
    bool Loading() { return state == LOADING; }
    bool Unloaded() { return state == UNLOADED; }
#endif
    void FreeMemory();
};

struct xInternalMovieNode
{
    U32 hash_id;
    PKRAssetTOCInfo info;
    MOVIE* pMovie;
    RwTexture* pTexture;
    U8 used;
    U8 m_looping;
    U16 m_freezeframed;
    U32 m_startframe;
    U32 m_endframe;
};

class xTextureHandle
{
    RwTexture* m_pTexture;
    xInternalMovieNode* m_pMovie;
    xInternalTextureNode* m_pNode;
    xInternalTextureNode* m_pPrevNode;

    friend class xTextureManager;

public:
    xTextureHandle();
    ~xTextureHandle();
    xTextureHandle& operator=(const xTextureHandle& handle);

    void Reference(U32 assetID, bool clearPrev);
    void Reference(RwTexture* pTexture);
    void dereference(bool clearPrev);
    RwTexture* GetTexture();
    bool IsReady();

    void PlayMovie(U32 assetID, U32 looping, U32 freezeframed, U32 startframe, U32 endframe);
    void StopMovie();
    bool IsMoviePlaying();
};

class xTextureManager
{
    U32 m_maxPoolSize;
    U32 m_currentPoolSize;
    S32 m_lru;
    xInternalTextureNode m_texture_nodes[maxStreamingTextures];
    xInternalMovieNode m_movie_nodes[maxStreamingMovies];
    xFile m_files[XTEXMGR_MAX_FILES];
    U32 m_clearIDs[XTEXMGR_MAX_CLEAR_IDS];

    friend struct xInternalTextureNode;
    friend void fileCallback(xFile* file);

public:
    static xTextureManager& Get();

    xTextureManager();
    void AddTexture(xTextureHandle* handle, PKRAssetTOCInfo* pInfo);
    void AddMovie(xTextureHandle* handle, PKRAssetTOCInfo* pInfo);
    void reload(xTextureHandle* pHandle);
    void freeNode(xInternalTextureNode* pNode);
#if !IN_JUL19
    void clearNode(xInternalTextureNode* pNode);
#endif
    void freeNode(xInternalMovieNode*& pNode);
    bool freeElement(xInternalTextureNode* pPrevNode);
    void FreeMemory();

    S32 GetLRU() { return ++m_lru; }
};

#endif
