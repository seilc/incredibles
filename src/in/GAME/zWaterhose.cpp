#include "xCommon.h"
#include "zWaterhose.h"

#include "xBound.h"
#include "xDebugTweak.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xGlobals.h"
#include "xHud.h"
#include "xMath.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCam.h"
#include "zCombat.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

#define WATERHOSE_MAX_HOSES 10 // GUESSED NAME

struct WaterhoseCollisionInfo
{
    xVec3 hitDir;
    F32 knockBackSpeed;
    xSndGroupHandle soundHit;
};

RwRaster* zWaterhose::textureRaster;
RwTexture* zWaterhose::particleTex;

WaterhoseCollisionInfo waterhoseCollisionInfo = { { 0.0f, 0.0f, 0.0f }, 0.0f, ISND_INVALID_SND_GROUP_HANDLE };

void zWaterhoseWidget::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zWaterhoseWidget&)data).Init((zWaterhoseAsset*)&asset);
}

void zWaterhoseWidget::Init(zWaterhoseAsset* a)
{
    xBaseInit(this, a);

    asset = a;

    waterhoseCollisionInfo.soundHit = xSndMgrGetSoundGroup(asset->soundHit);

    eventFunc = EventCB;
}

void zWaterhoseWidget::EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    zWaterhoseWidget& waterhoseWidget = *(zWaterhoseWidget*)to;

    switch (toEvent) {
    case eEventWaterhoseStart:
        if (!waterhoseWidget.waterhose) {
            waterhoseWidget.waterhose = new zWaterhose(waterhoseWidget.asset->startPos, waterhoseWidget.asset->endPos);

            waterhoseWidget.waterhose->sndGroupHandle = xSndMgrGetSoundGroup(waterhoseWidget.asset->sound);
            xVec3 pos = (waterhoseWidget.asset->endPos - waterhoseWidget.asset->startPos) / 2.0f + waterhoseWidget.asset->startPos;
            waterhoseWidget.waterhose->sndHandle = xSndMgrPlay(waterhoseWidget.waterhose->sndGroupHandle, 0, &pos);
        }
        break;

    case eEventWaterhoseStop:
        if (waterhoseWidget.waterhose) {
            xSndMgrStop(waterhoseWidget.waterhose->sndHandle);
            waterhoseWidget.waterhose->ShutDown();
            waterhoseWidget.waterhose = NULL;
        }
        break;

    case eEventWaterhoseSetLength:
        waterhoseWidget.waterhose->SetSegmentLength(2.0f * toParam[0]);
        break;
    }
}

void* zWaterhose::operator new(size_t size)
{
    zWaterhoseMgr* mgr = zWaterhoseMgr::Get();
    return mgr->GetMem(size);
}

void zWaterhose::operator delete(void* mem)
{
    zWaterhoseMgr* mgr = zWaterhoseMgr::Get();
    mgr->FreeMem((zWaterhose*)mem);
}

void zWaterhose::SetSegmentLength(F32 length)
{
    if (crossCardMesh.segmentLength != length) {
        crossCardMesh.targetSegmentLength = length;
    }
}

zWaterhose::zWaterhose(xVec3& startPos, xVec3& endPos)
{
    xVec3 dir = endPos - startPos;
    xMat3x3LookVec3(emitterMat, dir);

    emitterMat.pos = startPos;
    emitterAngle = xasin(dir.y);

    doMgrUpdate = true;
    doMgrRender = true;

    Init();
}

zWaterhose::zWaterhose(bool _doMgrUpdate, bool _doMgrRender)
{
    doMgrUpdate = _doMgrUpdate;
    doMgrRender = _doMgrRender;

    Init();
}

zWaterhose::~zWaterhose()
{
    RemoveTweaks(count);
}

void zWaterhose::Init()
{
    static U32 counter = 0;

    count = counter;

    nextLayer = 0;

    S32 i;
    for (i = 0; i < WATERHOSE_MAX_LAYERS; i++) {
        layer[i].isActive = false;
    }
    texScroll = 0.0f;

    nextParticle = 0;
    particles = (Particle*)(((U32)particleMem + 15) & ~15);

#if !IN_JUL19
    for (S32 p = 0; p < WATERHOSE_MAX_PARTICLES; p++) {
        particles[p].isActive = false;
    }
#endif

    for (i = 0; i < WATERHOSE_MAX_SEGMENTS; i++) {
        crossCardMesh.segmentAngle[i] = 0.0f;
    }
    crossCardMesh.segmentLength = 0.0f;
    crossCardMesh.segmentLengthDelta = 0.1f;
    crossCardMesh.targetSegmentLength = 2.0f;

    color.r = 0xa0;
    color.g = 0xa0;
    color.b = 0xa0;

    isFirstPass = true;

    friction = 0.0f;
    gravity = 9.8f;

    enabled = TRUE;
    doRender = false;

    AddTweaks(count);

    emitTime = 0.0f;

    isShutDown = false;

    counter++;
}

void zWaterhose::DoMgrUpdate(bool _doMgrUpdate)
{
    doMgrUpdate = _doMgrUpdate;
}

void zWaterhose::DoMgrRender(bool _doMgrRender)
{
    doMgrRender = _doMgrRender;
}

inline bool zWaterhose::IsMgrUpdate()
{
    return doMgrUpdate;
}

inline bool zWaterhose::IsMgrRender()
{
    return doMgrRender;
}

inline bool zWaterhose::IsShutDown()
{
    return isShutDown;
}

void zWaterhose::ShutDown()
{
    crossCardMesh.targetSegmentLength = 0.0f;
}

void zWaterhose::Update(F32 dt, xMat4x3& mat)
{
    emitterAngle = xasin(mat.at.y);

    xMat3x3 matB;
    xMat3x3RotX(&matB, DEG2RAD(-25.0f));
    xMat3x3Mul(&emitterMat, &matB, &mat);
    emitterMat.pos = mat.pos;

    Update(dt);
}

void zWaterhose::Update(F32 dt)
{
    if (enabled) {
        isCulled = Cull();

        pad = globals.pad[globals.currentActivePad];

        FirstPassInit();

        UpdateParticles(dt);
        if (!isCulled) {
            UpdatePTankPool();
        }

        UpdateCrossCards(dt);
        UpdateCollision();

        doRender = true;
    } else {
        doRender = false;
    }
}

xTWEAKABLE F32 WATERHOSE_FADE_DIST = 70.0f;
xTWEAKABLE F32 WATERHOSE_CULL_DIST = 100.0f;

bool zWaterhose::Cull()
{
    xMat4x3 mat = zCamGetMatrix();

    xVec3 pos = emitterMat.pos;
    F32 dist2 = xVec3Dist2(&pos, &mat.pos);

    if (dist2 > xsqr(WATERHOSE_CULL_DIST)) {
        return true;
    }

    if (dist2 > xsqr(WATERHOSE_FADE_DIST)) {
        cullFade = 1.0f - (dist2 - xsqr(WATERHOSE_FADE_DIST)) / (xsqr(WATERHOSE_CULL_DIST) - xsqr(WATERHOSE_FADE_DIST));
    } else {
        cullFade = 1.0f;
    }

    xVec3 start = pos;
    xVec3Normalize(&emitterDir, &emitterDir);
    xVec3 end = pos + emitterDir * 24.0f;
    xVec3 step = (end - pos) / 10.0f;
    S32 i = 11;
    bool doDraw = false;
    while (i != 0) {
        i--;
        xIF_SPHERE_VISIBLE(pos.m_RwV3d, 4.0f) {
            doDraw = true;
            break;
        }
        xVec3 oldPos = pos;
        pos += step;
    }

    pos = start;
    end = pos + emitterDir * 24.0f;
    step = (end - pos) / 10.0f;
    i = 11;
    while (i != 0) {
        i--;
        xVec3 oldPos = pos;
        pos += step;
    }

    return !doDraw;
}

void zWaterhose::Render()
{
    if (!isCulled) {
        if (enabled && doRender) {
            RenderCrossCardSections();
        }
    }
}

U32 tweakWHcardTextureID;
U32 tweakWHParticleTextureID;

void zWaterhose::FirstPassInit()
{
    if (isFirstPass) {
        isFirstPass = false;

        tweakWHParticleTextureID = xStrHash("Splash_Mist_Clumpy");
        particleTex = (RwTexture*)xSTFindAsset(tweakWHParticleTextureID);

        tweakWHcardTextureID = xStrHash("water_tile");
        RwTexture* tex = (RwTexture*)xSTFindAsset(tweakWHcardTextureID);

        textureRaster = RwTextureGetRaster(tex);

        angleLast = emitterAngle;
    }
}

void TweakChangeWHwaveTextureCB(const tweak_info&)
{
    RwTexture* tex = (RwTexture*)xSTFindAsset(tweakWHcardTextureID);

    zWaterhose::textureRaster = RwTextureGetRaster(tex);
}

void TweakChangeWHparticleTextureCB(const tweak_info&)
{
    zWaterhose::particleTex = (RwTexture*)xSTFindAsset(tweakWHParticleTextureID);
}

void zWaterhose::AddTweaks(U32 number)
{
    char name[64], name1[64];
    sprintf(name1, "Widgets|Waterhose%d|", number);
    char prefix[] = "";

    strcpy(name, name1);
    strcat(name, "Enable");
    xTWEAK(name, &enabled, 0, 1, NULL, NULL, 2);

    strcpy(name, name1);
    strcat(name, "Gravity");
    xTWEAK(name, &gravity, 0.0f, 50.0f, NULL, NULL, 2);

    strcpy(name, name1);
    strcat(name, "Friction");
    xTWEAK(name, &friction, 0.0f, 50.0f, NULL, NULL, 2);

    strcpy(name, name1);
    strcat(name, "Color|R");
    xTWEAK(name, &color.r, 0, 255, NULL, NULL, 2);

    strcpy(name, name1);
    strcat(name, "Color|G");
    xTWEAK(name, &color.g, 0, 255, NULL, NULL, 2);

    strcpy(name, name1);
    strcat(name, "Color|B");
    xTWEAK(name, &color.b, 0, 255, NULL, NULL, 2);

    strcpy(name, name1);
    strcat(name, "Card Texture");
    static tweak_callback cb_change_texture = tweak_callback::create(TweakChangeWHwaveTextureCB);

    strcpy(name, name1);
    strcat(name, "Particle Texture");
    static tweak_callback cb_change_textureB = tweak_callback::create(TweakChangeWHparticleTextureCB);
}

void zWaterhose::RemoveTweaks(U32 number)
{
    char name[64];
    sprintf(name, "Widgets|Waterhose%d", number);
    xTWEAK_REMOVE(name);
}

void zWaterhose::UpdatePTankPool()
{
    ptank_pool__pos_color_size_uv2 pool;
    pool.rs.texture = particleTex;
    pool.rs.src_blend = rwBLENDSRCALPHA;
    pool.rs.dst_blend = rwBLENDINVSRCALPHA;
    pool.rs.flags = 0;
    pool.reset();

    S32 p = 0;
    while (p < WATERHOSE_MAX_PARTICLES) {
        Particle& particle = particles[p];

        if (particle.isActive) {
            xIF_SPHERE_VISIBLE(particle.pos.m_RwV3d, 1.0f) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = particle.pos;
                *pool.color = particle.col;
                pool.size->assign(particle.w, particle.h);
                pool.uv[0].assign(0.0f, 0.0f);
                pool.uv[1].assign(1.0f, 1.0f);
            }
        }
        p++;
    }

    pool.flush();
}

void zWaterhose::UpdateParticles(F32 dt)
{
    static F32 speed = 20.0f;
    static F32 start = 0.1f;
    static F32 yOffset = 0.0f;
    static F32 spread;
    static F32 life;
    S32 numSteps;
    F32 angle;
    xMat3x3 matEmitter;
    F32 emitterLen;
    xVec3 emitterUp, emitterRight;

    if (emitterDir.x > emitterDir.y && emitterDir.x > emitterDir.z) {
        emitterUp.y = emitterDir.z;
        emitterUp.z = -emitterDir.y;
        emitterUp.x = 0.0f;
    }
    else if (emitterDir.y > emitterDir.z) {
        emitterUp.z = emitterDir.x;
        emitterUp.x = -emitterDir.z;
        emitterUp.y = 0.0f;
    } else {
        emitterUp.x = emitterDir.y;
        emitterUp.y = -emitterDir.x;
        emitterUp.z = 0.0f;
    }

    emitterRight.cross(emitterDir, emitterUp);

    emitterLen = xVec3Normalize(&emitterDir, &emitterDir);

    xVec3Normalize(&emitterUp, &emitterUp);
    xVec3Normalize(&emitterRight, &emitterRight);
    xMat3x3Init(&matEmitter, &emitterRight, &emitterUp, &emitterDir);

    for (S32 p = 0; p < WATERHOSE_MAX_PARTICLES; p++) {
        Particle& particle = particles[p];

        if (particle.isActive) {
            if ((U8)xrand_RandomInt32() < 8) {
                particle.vel.x *= 0.5f;
                particle.vel.y = 10.0f * -xurand();
                particle.vel.z *= 0.5f;
            }

            particle.pos += particle.vel * dt;
            particle.vel.y -= gravity * dt;
            particle.vel -= particle.vel * friction * dt * crossCardMesh.segmentLength / speed;

            F32 time = 1.0f - particle.life / particle.lifeAtStart;
            F32 size;
            U8 alpha;
            if (particle.gen == 0) {
                if (time < 0.65f) {
                    size = 2.5f * (0.2f + (0.98f - 0.2f) * (time / 0.65f));
                }
                else if (time < 0.8f) {
                    size = 2.5f * (0.98f + (1.0f - 0.98f) * ((time - 0.65f) / (0.8f - 0.65f)));
                } else {
                    size = 2.5f * (1.0f + (0.0f - 1.0f) * ((time - 0.8f) / (1.0f - 0.8f)));
                }

                if (time < 0.75f) {
                    alpha = 255.0f * cullFade;
                } else {
                    alpha = cullFade * (255.0f * (1.0f + (time - 0.75f) / (0.75f - 1.0f)));
                }
            } else {
                if (time < 0.4f) {
                    size = 5.0f * (0.4f + (1.0f - 0.4f) * (time / 0.4f));
                }
                else if (time < 0.6f) {
                    size = 5.0f;
                } else {
                    size = 5.0f * (1.0f + (0.0f - 1.0f) * ((time - 0.6f) / (1.0f - 0.6f)));
                }

                if (time < 0.5f) {
                    alpha = 255.0f * cullFade;
                } else {
                    alpha = cullFade * (255.0f * (1.0f + (time - 0.5f) / (0.5f - 1.0f)));
                }
            }

            if (particle.life <= 0.0f) {
                particle.isActive = false;
            } else {
                particle.life -= dt;
            }

            particle.w = particle.h = size;
            particle.col.a = alpha;
        }
    }

    emitTime += dt;
    numSteps = 0;
    while (emitTime > 0.0f) {
        emitTime -= 1.0f / 180.0f;
        numSteps++;
    }

    for (S32 gen = 0; gen < 2; gen++) {
        xMat4x3& mat = emitterMat;

        mat.pos.y += yOffset;
        if (gen == 0) {
            speed = 50.0f * crossCardMesh.segmentLength / 2.0f;
            spread = 2.0f;
            life = 0.35f;
        } else {
            speed = 25.0f * crossCardMesh.segmentLength / 2.0f;
            spread = 8.0f;
            life = 0.8f;
        }

        for (S32 j = 0; j < numSteps; j++) {
            Particle& particle = particles[nextParticle];

            if (!particle.isActive) {
                angle = 2.0f * M_PI * xurand();
                particle.vel.x = isin(angle);
                particle.vel.y = icos(angle);
                particle.vel.z = 1.0f / itan(DEG2RAD(spread * xurand()));
                xVec3Normalize(&particle.vel, &particle.vel);

                if (gen == 1) {
                    particle.pos = emitterPos;

                    xMat3x3RMulVec(&particle.vel, &matEmitter, &particle.vel);
                    particle.vel *= speed * (1.0f + xurand() / 5.0f);
                } else {
                    particle.pos = particle.vel * start;

                    particle.vel *= speed * (1.0f + xurand() / 5.0f);

                    xMat4x3Toworld(&particle.pos, &mat, &particle.pos);
                    xMat3x3RMulVec(&particle.vel, &mat, &particle.vel);
                }

                particle.pos += particle.vel * dt * xurand() * 1.5f;

                particle.col = color;

                particle.life = life;
                particle.lifeAtStart = life;
                particle.gen = gen;
                particle.isActive = true;
            }

            nextParticle++;
            if (nextParticle == WATERHOSE_MAX_PARTICLES) {
                nextParticle = 0;
            }
        }
    }
}

void zWaterhose::UpdateCrossCards(F32 dt)
{
    if (isFirstPass) {
        isFirstPass = false;

        RwTexture* tex = (RwTexture*)xSTFindAsset(xStrHash("water_tile"));

        textureRaster = RwTextureGetRaster(tex);

        angleLast = emitterAngle;
    }

    texScroll += 3.0f * dt;
    if (texScroll >= 1.0f) {
        texScroll -= 1.0f;
    }

    F32 angle = emitterAngle;
    F32 angleDiff = angleLast - angle;
    angleLast = angle;
    if (angleDiff > M_PI) {
        angleDiff -= 2.0f * M_PI;
    }
    else if (angleDiff < -M_PI) {
        angleDiff += 2.0f * M_PI;
    }

    if (crossCardMesh.segmentLength != crossCardMesh.targetSegmentLength) {
        if (crossCardMesh.segmentLength < crossCardMesh.targetSegmentLength) {
            crossCardMesh.segmentLength += crossCardMesh.segmentLengthDelta;
            if (crossCardMesh.segmentLength >= crossCardMesh.targetSegmentLength) {
                crossCardMesh.segmentLength = crossCardMesh.targetSegmentLength;
            }
        } else {
            crossCardMesh.segmentLength -= crossCardMesh.segmentLengthDelta;
            if (crossCardMesh.segmentLength <= crossCardMesh.targetSegmentLength) {
                crossCardMesh.segmentLength = crossCardMesh.targetSegmentLength;
            }
        }
    }

    if (crossCardMesh.segmentLength == 0.0f) {
        isShutDown = true;
    }

    if (crossCardMesh.segmentLengthDelta >= 0.0f) {
        if (crossCardMesh.segmentLength < crossCardMesh.targetSegmentLength) {
            crossCardMesh.segmentLength += crossCardMesh.segmentLengthDelta;
        }
    } else {
        if (crossCardMesh.segmentLength > crossCardMesh.targetSegmentLength) {
            crossCardMesh.segmentLength += crossCardMesh.segmentLengthDelta;
        } else {
            if (crossCardMesh.segmentLength == 0.0f) {
                isShutDown = true;
            }
        }
    }

    crossCardMesh.segmentAngle[0] = 6.0f * (0.8f * angleDiff);
    crossCardMesh.segmentAngle[1] = 6.0f * (0.7f * angleDiff);
    crossCardMesh.segmentAngle[2] = 6.0f * (0.6f * angleDiff);
    crossCardMesh.segmentAngle[3] = 6.0f * (0.5f * angleDiff);
    crossCardMesh.segmentAngle[4] = 6.0f * (0.4f * angleDiff);

    CreateCardEdge(0, 0.0f, 0.0f);

    CreateCardEdge(1, 0.0f, 1.0f);
    CreateCardEdge(2, 0.0f, -1.0f);

    CreateCardEdge(3, 0.7071f, 0.7071f);
    CreateCardEdge(4, -0.7071f, -0.7071f);

    CreateCardEdge(5, 0.7071f, -0.7071f);
    CreateCardEdge(6, -0.7071f, 0.7071f);

    GetSecondEmitterPoint();
}

void zWaterhose::CreateCardEdge(S32 l, F32 dirX, F32 dirY)
{
    static F32 start = 0.1f;
    static F32 yOffset = 0.0f;
    static F32 spread = 5.0f;
    static F32 speed = 20.0f;
    xVec3 dir;
    xMat3x3 matC;
    xVec3* pos = crossCardMesh.line[l];
    xMat4x3& mat = emitterMat;

    mat.pos.y += yOffset;

    if (dirX == 0.0f && dirY == 0.0f) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
    } else {
        dir.x = dirX;
        dir.y = dirY;
        dir.z = 1.0f / itan(DEG2RAD(spread));
        xVec3Normalize(&dir, &dir);
    }

    pos[0] = dir * start;

    dir *= speed;

    xMat4x3Toworld(pos, &mat, pos);
    xMat3x3RMulVec(&dir, &mat, &dir);

    for (S32 i = 1; i < 8; i++) {
        xVec3 move;
        xVec3 acc = { 0.0f, -9.8f, 0.0f };
        acc.y = -gravity;
        move = dir * crossCardMesh.segmentLength / speed;
        dir += acc * crossCardMesh.segmentLength / speed;
        dir -= dir * friction * crossCardMesh.segmentLength / speed;
        pos[i] = pos[i - 1] + move;

        xVec3 dirB = dir;
        xMat3x3RotY(&matC, crossCardMesh.segmentAngle[i - 1]);
        xMat3x3RMulVec(&dir, &matC, &dir);
    }
}

void zWaterhose::GetSecondEmitterPoint()
{
    static F32 start = 0.1f;
    static F32 yOffset = 0.0f;
    static F32 spread = 5.0f;
    static F32 speed = 20.0f;
    xVec3 dir;
    xMat4x3 matC;
    xVec3 pos;
    xMat4x3& mat = emitterMat;

    mat.pos.y += yOffset;

    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 1.0f / itan(DEG2RAD(spread));
    xVec3Normalize(&dir, &dir);

    pos = dir * start;
    dir *= speed;

    xMat4x3Toworld(&pos, &mat, &pos);
    xMat3x3RMulVec(&dir, &mat, &dir);

    for (S32 i = 0; i < 3; i++) {
        xVec3 move;
        xVec3 acc = { 0.0f, -9.8f, 0.0f };
        acc.y = -gravity;
        move = dir * crossCardMesh.segmentLength / speed;
        dir += acc * crossCardMesh.segmentLength / speed;
        pos += move;

        xMat4x3RotY(&matC, crossCardMesh.segmentAngle[i]);
        xVec3Copy(&matC.pos, &move);
        xMat3x3RMulVec(&dir, &matC, &dir);
    }

    emitterDir = dir;
    emitterPos = pos;
}

void zWaterhose::RenderCrossCardSections()
{
    BeginRender();

    for (S32 i = 0; i < 6; i++) {
        RenderCrossCardSection(i);
    }

    EndRender();
}

void zWaterhose::RenderCrossCardSection(S32 i)
{
    RwIm3DVertex vert[14];
    F32 s, t;

    if (textureRaster) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)textureRaster);
    }

    t = 5.0f;

    for (S32 p = 0; p < 7; p++) {
        s = 0.0f;
        color.a = 0;
        SetVert(vert[p * 2], crossCardMesh.line[i + 1][p], s, t + texScroll, color);

        s = 1.0f;
        if (p < 2) {
            color.a = 255;
        } else {
            color.a = 255.0f * (1.0f - (p - 2) / 4.0f);
        }

        SetVert(vert[p * 2 + 1], crossCardMesh.line[0][p], s, t + texScroll, color);

        t -= 0.5f;
    }

    RwIm3DTransform(vert, 14, NULL, rwIM3D_VERTEXRGBA | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXUV);
    RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
    RwIm3DEnd();
}

DECOMP_FORCEACTIVE("bad_guy")

inline void zWaterhose::SetVert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, xColor color)
{
    RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
    RwIm3DVertexSetU(&vert, u);
    RwIm3DVertexSetV(&vert, v);
    RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
}

void zWaterhose::UpdateCollision()
{
    xBound bound;
    xMat4x3 mat;

    bound.type = k_XBOUNDTYPE_OBB;

    for (S32 i = 0; i < 7; i++) {
        waterhoseCollisionInfo.hitDir = crossCardMesh.line[0][i + 1] - crossCardMesh.line[0][i];
        xMat3x3LookVec3(mat, waterhoseCollisionInfo.hitDir);
        bound.mat = &mat;
        bound.mat->pos = crossCardMesh.line[0][i];

        F32 width = (crossCardMesh.line[2][i] - crossCardMesh.line[1][i]).length() / 2.0f;

        bound.box.box.upper.x = width;
        bound.box.box.upper.y = width;
        bound.box.box.lower.x = -width;
        bound.box.box.lower.y = -width - 0.5f;
        bound.box.box.lower.z = 0.0f;
        bound.box.box.upper.z = waterhoseCollisionInfo.hitDir.length();

        Collide(bound);
    }
}

void zWaterhose::Collide(const xBound& bound)
{
    if (xSphereHitsBound(ZPLAYER->bound.sph, bound)) {
        CollisionCB(*ZPLAYER);
    }
}

bool zWaterhose::CollisionCB(xEnt& ent)
{
    xVec3 dir = waterhoseCollisionInfo.hitDir;
    if (dir.x != 0.0f || dir.z != 0.0f) {
        dir.y = 0.0f;
        dir.normalize();
        dir *= 10.0f;
        zCombatDamage(&ent, zCombatDamageInfo(NULL, 0, zHS_MELEE_MID, zHT_GENERAL, dir, xVec3::m_Null, xVec3::m_Null));

        xSndMgrPlay(waterhoseCollisionInfo.soundHit, 0, NULL);
    }

    return true;
}

struct
{
    RwRaster* raster;
    RwBool zwriteenable;
    RwBool ztestenable;
    RwBool fogenable;
    RwBool vertexalphaenable;
    RwShadeMode shademode;
    RwCullMode cullmode;
    RwBlendFunction srcblend;
    RwBlendFunction destblend;
    RwTextureAddressMode textureaddress;
} old_rs;

void zWaterhose::BeginRender()
{
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &old_rs.zwriteenable);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &old_rs.ztestenable);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &old_rs.fogenable);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &old_rs.vertexalphaenable);
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &old_rs.shademode);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &old_rs.cullmode);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &old_rs.srcblend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &old_rs.destblend);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &old_rs.textureaddress);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);
}

void zWaterhose::EndRender()
{
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)old_rs.zwriteenable);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)old_rs.ztestenable);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)old_rs.fogenable);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)old_rs.vertexalphaenable);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)old_rs.shademode);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)old_rs.cullmode);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)old_rs.srcblend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)old_rs.destblend);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)old_rs.textureaddress);
}

zWaterhoseMgr* zWaterhoseMgr::waterhoseMgr;

inline zWaterhoseMgr* zWaterhoseMgr::Get()
{
    if (!waterhoseMgr) {
        waterhoseMgr = new zWaterhoseMgr;
    }
    return waterhoseMgr;
}

void zWaterhoseMgr::Remove()
{
    if (waterhoseMgr) {
        delete waterhoseMgr;
    }
}

void zWaterhoseMgr::Reset()
{
    if (waterhoseMgr) {
        while (waterhoseMgr->usedList) {
            waterhoseMgr->FreeMem(waterhoseMgr->usedList);
        }
    }
}

void* zWaterhoseMgr::operator new(size_t size)
{
    return xMEMALLOC(size, 0);
}

void zWaterhoseMgr::operator delete(void*)
{
}

zWaterhoseMgr::zWaterhoseMgr()
{
    isFirstGet = true;
}

zWaterhoseMgr::~zWaterhoseMgr()
{
    waterhoseMgr = NULL;
}

zWaterhose* zWaterhoseMgr::GetMem(size_t size)
{
    if (isFirstGet) {
        zWaterhose* mem = (zWaterhose*)xMEMALLOC(size * WATERHOSE_MAX_HOSES, 0);
        if (mem == NULL) {
            return NULL;
        }

        isFirstGet = false;

        freeList = mem;
        usedList = NULL;

        zWaterhose* prev = NULL;
        for (U32 i = 0; i < WATERHOSE_MAX_HOSES - 1; i++) {
            mem->prev = prev;
            prev = mem;
            prev->next = ++mem;
        }
        mem->prev = prev;
        mem->next = NULL;
    }

#if !IN_JUL19
    if (!freeList) {
        freeList = (zWaterhose*)xMEMALLOC(size, 0);
        freeList->prev = NULL;
        freeList->next = NULL;
    }
#endif

    zWaterhose* mem = freeList;
    if (freeList->next) {
        freeList->next->prev = NULL;
    }
    freeList = freeList->next;

    if (usedList) {
        usedList->prev = mem;
    }
    mem->prev = NULL;
    mem->next = usedList;
    usedList = mem;

    return mem;
}

void zWaterhoseMgr::FreeMem(zWaterhose* mem)
{
    if (mem->next) {
        mem->next->prev = mem->prev;
    }

    if (mem->prev) {
        mem->prev->next = mem->next;
    } else {
        usedList = mem->next;
    }

    if (freeList) {
        freeList->prev = mem;
    }

    mem->prev = NULL;
    mem->next = freeList;
    freeList = mem;
}

void zWaterhoseMgr::Update(F32 dt)
{
    if (waterhoseMgr) {
        waterhoseMgr->_Update(dt);
    }
}

void zWaterhoseMgr::_Update(F32 dt)
{
    zWaterhose* waterhose = usedList;

    while (waterhose) {
        if (waterhose->IsMgrUpdate()) {
            waterhose->Update(dt);

            zWaterhose* mem = waterhose;
            waterhose = waterhose->next;
            if (mem->IsShutDown()) {
                delete mem;
            }
        } else {
            waterhose = waterhose->next;
        }
    }
}

void zWaterhoseMgr::Render()
{
    if (waterhoseMgr) {
        waterhoseMgr->_Render();
    }
}

void zWaterhoseMgr::_Render()
{
    zWaterhose* waterhose = usedList;

    while (waterhose) {
        if (waterhose->IsMgrRender()) {
            waterhose->Render();
        }
        waterhose = waterhose->next;
    }
}
