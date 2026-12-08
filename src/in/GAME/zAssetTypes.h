#ifndef ZASSETTYPES_H
#define ZASSETTYPES_H

#include "types.h"
#include "zNPCTypes.h"

void zAssetStartup();
void zAssetShutdown();
void* RWTX_Read(void*, U32, void* indata, U32 insize, U32* outsize);
void TextureRW3_Unload(void* userdata, U32);

en_npctyp GetBrainID(U32 brainNameHash, U32 assetid);

#endif