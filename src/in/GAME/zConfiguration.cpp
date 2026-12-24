#include "xCommon.h"
#include "zConfiguration.h"

#include "xRand.h"
#include "xString.h"
#include "xutil.h"

#define COUNT_MAX_SCENES 128

namespace {

const char* player_model_info[PLAYER_COUNT] = {
    "mr_i_young_bind.MINF",
    "mr_i_disguise_bind.MINF",
    "mr_i_fatold_bind.MINF",
    "mr_i_fatnew_bind.MINF",
    "mr_i_super_bind.MINF",
    "elastigirl_young_bind.MINF",
    "elastigirl_super_bind.MINF",
    "dash_norm_bind.MINF",
    "dash_super_bind.MINF",
    "vi_ball_bind.MINF",
    "violet_super_bind.MINF"
};

const char* player_lorez_model[PLAYER_COUNT] = {
    "mr_i_young_lorez_bind",
    "mr_i_disguise_lorez_bind",
    "mr_i_fatold_lorez_bind",
    NULL,
    "mr_i_super_lorez_bind",
    NULL,
    NULL,
    "dash_norm_lorez_bind",
    "dash_super_lorez_bind",
    NULL,
    NULL
};

const U32 player_tag[PLAYER_COUNT] = {
    IDTAG('P','L','Y','0'),
    IDTAG('P','L','Y','1'),
    IDTAG('P','L','Y','2'),
    IDTAG('P','L','Y','3'),
    IDTAG('P','L','Y','4'),
    IDTAG('P','L','Y','5'),
    IDTAG('P','L','Y','6'),
    IDTAG('P','L','Y','7'),
    IDTAG('P','L','Y','8'),
    IDTAG('P','L','Y','9'),
    IDTAG('P','L','Y','B')
};

struct zConfig_ScenePlayer_MapEntry
{
    U32 scene_tag;
    U32 scene_mask;
    PLAYER_ENUM player_enum[4];
    U32 pointerToPlayer[10];
    S32 playerCount;
    S32 pointerCount;
};

zConfig_ScenePlayer_MapEntry scene_player_map[COUNT_MAX_SCENES] = { 0 };
S32 scene_player_map_max;

} // namespace

U32 zConfig_getPlayerEnumIdx(U32 _player_tag)
{
    for (U32 i = 0; i < PLAYER_COUNT; i++) {
        if (_player_tag == player_tag[i])
            return i;
    }

    return 0;
}

void zConfig_setScenePlayer_MapEntry_Fixed(U32 sceneID, U32 _player_tag, U32 idx)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        if (sceneID == scene_player_map[i].scene_tag) {
            scene_player_map[i].player_enum[idx] = (PLAYER_ENUM)zConfig_getPlayerEnumIdx(_player_tag);
            return;
        }
    }
}

void zConfig_setScenePlayer_MapEntry(U32 sceneID, U32 _player_tag)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        if (sceneID == scene_player_map[i].scene_tag) {
            scene_player_map[i].player_enum[scene_player_map[i].playerCount] = (PLAYER_ENUM)zConfig_getPlayerEnumIdx(_player_tag);
            scene_player_map[i].playerCount++;
            return;
        }
    }

    U32 sceneMask = 0xFFFFFFFF;
    for (S32 i = 0; i < 4; i++)
        if (((sceneID >> (i * 8)) & 0xFF) == '?')
            sceneMask &= ~(0xFF << (i * 8));

    scene_player_map[scene_player_map_max].scene_tag = sceneID;
    scene_player_map[scene_player_map_max].scene_mask = sceneMask;
    scene_player_map[scene_player_map_max].player_enum[scene_player_map[scene_player_map_max].playerCount] = (PLAYER_ENUM)zConfig_getPlayerEnumIdx(_player_tag);
    scene_player_map[scene_player_map_max].playerCount++;
    scene_player_map_max++;
}

U32 zConfig_findNextScene(U32 sceneID, U32 numChars, U32& startIdx)
{
    for (U32 i = startIdx; i < scene_player_map_max; i++) {
        const U32& _tag = scene_player_map[i].scene_tag;
        char c0 = (_tag & 0xFF000000) >> 24;
        char c1 = (_tag & 0x00FF0000) >> 16;
        char c2 = (_tag & 0x0000FF00) >> 8;
        char c3 = _tag & 0x000000FF;

        char s0 = (sceneID & 0xFF000000) >> 24;
        char s1 = (sceneID & 0x00FF0000) >> 16;
        char s2 = (sceneID & 0x0000FF00) >> 8;
        char s3 = sceneID & 0x000000FF;

        switch (numChars) {
        case 1:
            if (c0 == s0) {
                startIdx = i;
                return _tag;
            }
            break;
        case 2:
            if (c0 == s0 && c1 == s1) {
                startIdx = i;
                return _tag;
            }
            break;
        case 3:
            if (c0 == s0 && c1 == s1 && c2 == s2) {
                startIdx = i;
                return _tag;
            }
            break;
        case 4:
            if (c0 == s0 && c1 == s1 && c2 == s2 && c3 == s3) {
                startIdx = i;
                return _tag;
            }
            break;
        }
    }
    return 0;
}

U32 zConfig_getPlayerTag(U32 sceneID, S32 playerIdx)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        U32 mask = scene_player_map[i].scene_mask;
        if ((sceneID & mask) == (mask & scene_player_map[i].scene_tag)) {
            // BUG: always false, && instead of ||
            if (playerIdx < 0 && playerIdx >= scene_player_map[i].playerCount)
                break;

            return player_tag[scene_player_map[i].player_enum[playerIdx]];
        }
    }

    return player_tag[MR_INCREDIBLE_OLD_FAT_RED];
}

const char* zConfig_getPlayerModelInfoString(U32 _tag)
{
    for (S32 i = 0; i < PLAYER_COUNT; i++) {
        if (_tag == player_tag[i])
            return player_model_info[i];
    }

    return player_model_info[MR_INCREDIBLE_OLD_FAT_RED];
}

U32 zConfig_getPlayerLorezModelID(U32 _tag)
{
    for (S32 i = 0; i < PLAYER_COUNT; i++) {
        if (_tag == player_tag[i]) {
            if (player_lorez_model[i])
                return xStrHash(player_lorez_model[i]);
            else
                return 0;
        }
    }

    return 0;
}

PLAYER_ENUM zConfig_getPlayerEnum(U32 sceneID, S32 playerIdx)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        if (sceneID == scene_player_map[i].scene_tag) {
            // BUG: always false, && instead of ||
            if (playerIdx < 0 && playerIdx >= scene_player_map[i].playerCount)
                break;

            return scene_player_map[i].player_enum[playerIdx];
        }
    }

    return MR_INCREDIBLE_YOUNG;
}
