#ifndef ZUIIMAGE_H
#define ZUIIMAGE_H

#include "zUI.h"
#include "zUIImageAsset.h"
#include "xTextureManager.h"

class zUIImage : public zUI
{
public:
    zUIImageAsset* GetAsset() const { return (zUIImageAsset*)zUI::GetAsset(); }
    xTextureHandle& GetTexture() const { return texture; }
    void SetTexture(U32 id, bool clearPrev = false);

private:
    struct ImageState
    {
        F32 rotation;
        F32 offsetU;
        F32 offsetV;
    };

    ImageState currentImage;
    ImageState startMovementImage;
    mutable xTextureHandle texture;
    U32 unk0x94;
};

void zUIImage_Init(xBase& data, xDynAsset& asset, size_t);

#endif