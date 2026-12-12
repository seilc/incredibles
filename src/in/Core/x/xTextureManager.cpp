#include "xCommon.h"
#include "xTextureManager.h"

#include "xstransvc.h"
#include "xbinio.h"
#include "iFile.h"
#include "xFMV.h"
#include "zAssetTypes.h"

#include <string.h>

namespace {

inline U32 DiskSize(U32 fileSize)
{
    U32 sectorSize = iFileGetSectorSize(XFILE_DRIVE_CDVD);
    return sectorSize * ((fileSize + (sectorSize - 1)) / sectorSize);
}

}

void xInternalTextureNode::FreeMemory()
{
    if (Ready()) {
        xTextureManager::Get().freeNode(this);
    } else if (Loading()) {
        S32 zeroIndex = -1;
        for (U32 i = 0; i < XTEXMGR_MAX_CLEAR_IDS; i++) {
            if (xTextureManager::Get().m_clearIDs[i] == 0) {
                zeroIndex = i;
            } else if (xTextureManager::Get().m_clearIDs[i] == info.aid) {
                return;
            }
        }
        xTextureManager::Get().m_clearIDs[zeroIndex] = info.aid;
    }
}

xTextureHandle::xTextureHandle()
{
    m_pNode = NULL;
    m_pPrevNode = NULL;
    m_pTexture = NULL;
    m_pMovie = NULL;
}

void xTextureHandle::StopMovie()
{
    dereference(true);
}

void xTextureHandle::dereference(bool clearPrev)
{
    if (m_pNode) {
        m_pNode->refCount--;
        if (clearPrev) {
            m_pPrevNode = NULL;
        } else {
            m_pPrevNode = m_pNode;
            if (m_pPrevNode) {
                m_pPrevNode->LRU = xTextureManager::Get().GetLRU();
            }
        }
    }

    if (m_pMovie) {
        xTextureManager::Get().freeNode(m_pMovie);
    }

    m_pNode = NULL;
}

void xTextureHandle::Reference(U32 assetID, bool clearPrev)
{
    if (assetID) {
        RwTexture* pTexture = (RwTexture*)xSTFindAsset(assetID);
        if (!pTexture) {
            dereference(clearPrev);

            PKRAssetTOCInfo info;
            S32 found = xSTGetAssetInfo(assetID, &info);
            if (!found) {
                m_pNode = NULL;
                m_pTexture = NULL;
            } else
                xTextureManager::Get().AddTexture(this, &info);
        } else {
            dereference(true);
            m_pTexture = pTexture;
        }
    }
}

bool xTextureHandle::IsMoviePlaying() { return m_pMovie != NULL; }

void xTextureHandle::PlayMovie(U32 assetID, U32 looping, U32 freezeframed, U32 startframe, U32 endframe)
{
    if (assetID) {
        dereference(false);

        PKRAssetTOCInfo info;
        S32 found = xSTGetAssetInfo(assetID, &info);
        if (found) {
            xTextureManager::Get().AddMovie(this, &info);
            if (m_pMovie) {
                m_pMovie->m_looping = looping;
                m_pMovie->m_freezeframed = freezeframed;
                m_pMovie->m_startframe = startframe;
                m_pMovie->m_endframe = endframe;
                m_pMovie->pMovie = iFMVOpen(m_pMovie->info);
            }
        }
    }
}

void xTextureHandle::Reference(RwTexture* pTexture)
{
    dereference(true);
    m_pNode = NULL;
    m_pTexture = pTexture;
}

xTextureHandle::~xTextureHandle()
{
    dereference(true);
}

RwTexture* xTextureHandle::GetTexture()
{
    if (IsReady()) {
        if (m_pMovie) {
            return m_pMovie->pTexture;
        } else if (m_pNode)
            return m_pNode->pTexture;
    }

    if (m_pPrevNode && m_pPrevNode->Ready()) {
        return m_pPrevNode->pTexture;
    }

    return m_pTexture;
}

bool xTextureHandle::IsReady()
{
    if (m_pMovie) {
        m_pMovie->pTexture = xFMVGetTexture(m_pMovie->pMovie, m_pMovie->m_looping, m_pMovie->m_freezeframed,
                                            m_pMovie->m_startframe, m_pMovie->m_endframe, (U32)this);
        return true;
    }

    if (!m_pNode) {
        return true;
    }

    if (m_pNode->Unloaded()) {
        xTextureManager::Get().reload(this);
        return false;
    }

    m_pNode->LRU = xTextureManager::Get().GetLRU();
    return m_pNode->Ready();
}

xTextureHandle& xTextureHandle::operator=(const xTextureHandle& handle)
{
    m_pNode = handle.m_pNode;
    m_pTexture = handle.m_pTexture;
    if (handle.m_pNode) {
        handle.m_pNode->refCount++;
    }

    return *this;
}

void fileCallback(xFile* file)
{
    xInternalTextureNode* pNode = (xInternalTextureNode*)xFileGetUserData(file);
    xFileSetUserData(file, NULL);
    iFileClose(file);

    for (U32 i = 0; i < XTEXMGR_MAX_CLEAR_IDS; i++) {
        if (pNode->info.aid == xTextureManager::Get().m_clearIDs[i]) {
            xTextureManager::Get().m_clearIDs[i] = 0;
#if IN_JUL19
            xTextureManager::Get().freeNode(pNode);
            xTextureManager::Get();
#else
            RwFree(pNode->pAssetMemory);
            xTextureManager::Get().clearNode(pNode);
#endif
            return;
        }
    }

    U32 size;
#if IN_JUL19
    xTextureManager::Get();
#else
    void* assetMem = pNode->pAssetMemory;
#endif
    pNode->pTexture = (RwTexture*)RWTX_Read(NULL, pNode->info.aid, pNode->pAssetMemory, pNode->info.size, &size);
#if !IN_JUL19
    RwFree(assetMem);
    pNode->state = xInternalTextureNode::LOADED;
#endif
}

xTextureManager& xTextureManager::Get()
{
    static xTextureManager mgr;
    return mgr;
}

xTextureManager::xTextureManager()
{
    m_lru = 0;
    m_currentPoolSize = 0;
#if IN_JUL19
    m_maxPoolSize = 0x80000;
#else
    m_maxPoolSize = 0x60000;
#endif

    for (U32 i = 0; i < XTEXMGR_MAX_FILES; i++) {
        xFileSetUserData(&m_files[i], NULL);
    }
    memset(m_texture_nodes, 0, sizeof(m_texture_nodes));
    memset(m_movie_nodes, 0, sizeof(m_movie_nodes));
}

void xTextureManager::AddTexture(xTextureHandle* handle, PKRAssetTOCInfo* pInfo)
{
    if (!pInfo || !pInfo->aid) {
        return;
    }

    xInternalTextureNode* pNode = NULL;
    for (U32 i = 0; i < maxStreamingTextures; i++) {
        if (m_texture_nodes[i].used && m_texture_nodes[i].info.aid == pInfo->aid) {
            handle->m_pNode = &m_texture_nodes[i];
            m_texture_nodes[i].refCount++;
            return;
        }
    }

    for (U32 i = 0; i < maxStreamingTextures; i++) {
        if (!m_texture_nodes[i].used) {
            pNode = &m_texture_nodes[i];
            memset(pNode, 0, sizeof(xInternalTextureNode));
            pNode->used = true;
            break;
        }
    }
    pNode->refCount = 1;
    memcpy(&pNode->info, pInfo, sizeof(PKRAssetTOCInfo));
    handle->m_pNode = pNode;
}

void xTextureManager::AddMovie(xTextureHandle* handle, PKRAssetTOCInfo* pInfo)
{
    if (!pInfo || !pInfo->aid) {
        return;
    }

    xInternalMovieNode* pNode = NULL;
    for (U32 i = 0; i < maxStreamingMovies; i++) {
        if (m_movie_nodes[i].used && m_movie_nodes[i].info.aid == pInfo->aid) {
            handle->m_pMovie = &m_movie_nodes[i];
            return;
        }
    }

    for (U32 i = 0; i < maxStreamingTextures; i++) {
        if (!m_movie_nodes[i].used) {
            pNode = &m_movie_nodes[i];
            memset(pNode, 0, sizeof(xInternalMovieNode));
            pNode->used = 1;
            break;
        }
    }
    memcpy(&pNode->info, pInfo, sizeof(PKRAssetTOCInfo));
    handle->m_pMovie = pNode;
}

void xTextureManager::reload(xTextureHandle* pHandle)
{
#if !IN_JUL19
    xFile* pFile = NULL;
    for (U32 i = 0; i < XTEXMGR_MAX_FILES; i++) {
        if (!xFileGetUserData(&m_files[i])) {
            pFile = &m_files[i];
            break;
        }
    }
    if (!pFile) {
        return;
    }
#endif

    xInternalTextureNode* pNode = pHandle->m_pNode;
    U32 size = DiskSize(pNode->info.size);
#if IN_JUL19
    while (size + m_currentPoolSize > m_maxPoolSize) {
#else
    U32 doubleSize = size * 2;
    while (doubleSize + m_currentPoolSize > m_maxPoolSize) {
#endif
        if (!freeElement(pHandle->m_pPrevNode)) {
            return;
        }
    }

#if !IN_JUL19
    pNode->state = xInternalTextureNode::LOADING;
#endif
    pNode->pAssetMemory = RwMalloc(size, rwMEMHINTDUR_NADURATION);

    m_currentPoolSize += size;
    pNode->LRU = GetLRU();
#if IN_JUL19
    U32 i;
    for (i = 0; i < XTEXMGR_MAX_FILES; i++) {
        if (!xFileGetUserData(&m_files[i])) {
            xFileSetUserData(&m_files[i], pNode);
            const char* pHipFilename = xST_xAssetID_HIPFullPath(pNode->info.aid);
            iFileOpen(pHipFilename, IFILE_READ | 0x40, &m_files[i]);
            break;
        }
    }

    iFileSeek(&m_files[i], pNode->info.sector * iFileGetSectorSize(XFILE_DRIVE_CDVD), 0);
    iFileReadAsync(&m_files[i], pNode->pAssetMemory, size, fileCallback);
#else
    xFileSetUserData(pFile, pNode);

    const char* pHipFilename = xST_xAssetID_HIPFullPath(pNode->info.aid);
    iFileOpen(pHipFilename, IFILE_READ | 0x40, pFile);
    iFileSeek(pFile, pNode->info.sector * iFileGetSectorSize(XFILE_DRIVE_CDVD), 0);

    S32 result = iFileReadAsync(pFile, pNode->pAssetMemory, size, fileCallback);
    if (result == -1) {
        pNode->state = xInternalTextureNode::UNLOADED;
        RwFree(pNode->pAssetMemory);
        m_currentPoolSize -= size;
    }
#endif
}

void xTextureManager::freeNode(xInternalTextureNode* pNode)
{
    TextureRW3_Unload(pNode->pTexture, pNode->info.aid);
#if IN_JUL19
    RwFree(pNode->pAssetMemory);
    m_currentPoolSize -= DiskSize(pNode->info.size);
    pNode->pTexture = NULL;
    pNode->pAssetMemory = NULL;
#else
    clearNode(pNode);
#endif
}

#if !IN_JUL19
void xTextureManager::clearNode(xInternalTextureNode* pNode)
{
    m_currentPoolSize -= DiskSize(pNode->info.size);
    pNode->pAssetMemory = NULL;
    pNode->state = xInternalTextureNode::UNLOADED;
}
#endif

void xTextureManager::freeNode(xInternalMovieNode*& pNode)
{
    if (pNode->pMovie) {
        iFMVClose(pNode->pMovie);
    }

    pNode->used = 0;
    pNode = NULL;
}

bool xTextureManager::freeElement(xInternalTextureNode* pPrevNode)
{
    for (U32 i = 0; i < maxStreamingTextures; i++) {
        if (&m_texture_nodes[i] == pPrevNode) {
            continue;
        }

        if (!m_texture_nodes[i].refCount && m_texture_nodes[i].Ready()) {
            freeNode(&m_texture_nodes[i]);
            return true;
        }
    }

    S32 index = -1;
    S32 lru = m_lru + 1;
    for (U32 i = 0; i < maxStreamingTextures; i++) {
        if (&m_texture_nodes[i] == pPrevNode) {
            continue;
        }
        if (m_texture_nodes[i].LRU < lru && m_texture_nodes[i].Ready()) {
            lru = m_texture_nodes[i].LRU;
            index = i;
        }
    }

    if (index == -1) {
        if (pPrevNode->Ready()) {
            freeNode(pPrevNode);
            return true;
        }

        return false;
    }

    freeNode(&m_texture_nodes[index]);
    return true;
}

void xTextureManager::FreeMemory()
{
    for (U32 i = 0; i < maxStreamingTextures; i++) {
        m_texture_nodes[i].FreeMemory();
    }

    for (U32 i = 0; i < maxStreamingMovies; i++) {
        xInternalMovieNode* pNode = &m_movie_nodes[i];
        if (pNode->used)
            freeNode(pNode);
    }
}
