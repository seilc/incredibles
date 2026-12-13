#ifndef ZPARTICLESYSTEMHELPER_H
#define ZPARTICLESYSTEMHELPER_H

#include "xCam.h"
#include "xGlobals.h"
#include "xMemMgr.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"

#include "decomp.h"

#include <string.h>

template <class P>
class zParticleSystemHelperEmitter
{
public:
    union padded_particle
    {
        P p;
        char padding[(sizeof(P) + 15) & ~15];
    };

    typedef typename P::EmitState EmitState;

    static void Emit(F32& num_particles, typename P::EmitState& emit_state, S32 particle_batch_id)
    {
        while (num_particles >= 1.0f) {
            U8* mem = NULL;
            S32 count = xParticleBatchEmit(particle_batch_id, (S32)num_particles, &mem);

            if (count == 0) {
                break;
            }

            num_particles -= count;

            for (S32 i = 0; i < count; i++) {
                P* particle = &((padded_particle*)mem)[i].p;

                particle->emit(emit_state);
                particle->emit_uv(emit_state);
            }
        }
    }

    static S32 Update(U8* mem, S32 count, ptank_pool& base_pool, F32 dt, void*)
    {
        typename P::pool_type* pool = (typename P::pool_type*)&base_pool;

        if (count < 1) {
            return 0;
        }

        DECOMP_FORCEVREGS(count);

        padded_particle* padded_particles = (padded_particle*)mem;
        S32 source_particle_index = 0;
        padded_particle* cur_padded_particle = padded_particles;

        while (true) {
            P* particle = &cur_padded_particle->p;

            if (particle->update_position(dt) == true) {
                count--;

                P* last_particle = &padded_particles[count].p;

                if (particle == last_particle) {
                    break;
                }

                memcpy(particle, last_particle, sizeof(P));
                continue;
            }

            xIF_SPHERE_VISIBLE(cur_padded_particle->p.position.m_RwV3d, cur_padded_particle->p.radius) {
                pool->next();

                if (!pool->valid()) {
                    count = source_particle_index;
                    break;
                }

                particle->update_render(pool);
                particle->update_uv(dt, pool);
            }

            source_particle_index++;

            if (source_particle_index >= count) {
                break;
            }

            cur_padded_particle++;
        }

        return count;
    }
};

template <class P, class System>
class zParticleSystemHelper : public zParticleSystemHelperEmitter<P>
{
    S32 particle_batch_id;

public:
    zParticleSystemHelper()
    {
        Reset();
    }

    void Reset()
    {
        particle_batch_id = -1;
    }

    void Init(xParticleBatchSystem& params)
    {
#if IN_JUL19
        params.pool_type = P::pool_type::GetType();
#else
        params.pool_type = (ptank_group_type)P::pool_type::GROUP_TYPE;
#endif
        params.stride = sizeof(padded_particle);
        params.update = Update;
        particle_batch_id = xParticleBatchAddSystem(params);
    }

    void Emit(F32& num_particles, typename P::EmitState& emit_state)
    {
        zParticleSystemHelperEmitter<P>::Emit(num_particles, emit_state, particle_batch_id);
    }
};

template <class P, class System>
class RegisterOnFirstEmitSystem : public zParticleSystemHelper<P, System>
{
    bool registered;

public:
#if !IN_JUL19
    static void UnRegister(RegisterOnFirstEmitSystem* system)
    {
        system->SceneInit();
    }
#endif

    void SceneInit()
    {
        registered = false;
        Reset();
    }

    void Emit(F32& num_particles, typename P::EmitState& emit_state)
    {
        if (!registered) {
            Register();
            registered = true;
        }

        zParticleSystemHelper<P, System>::Emit(num_particles, emit_state);
    }

    void Register(U32 src_blend, U32 dst_blend, S32 flags, void* context, RwTexture* texture)
    {
        xParticleBatchSystem particles;
        particles.rs.texture = texture;
        particles.rs.src_blend = src_blend;
        particles.rs.dst_blend = dst_blend;
        particles.rs.flags = flags;
        particles.context = context;
        Init(particles);

#if !IN_JUL19
        xMemAllocFreeable(xMEMALLOC(4 + sizeof(xMemFreeLink), 0), 4, (xMemFreeFunc)UnRegister, this);
#endif
    }

    virtual void Register() = 0;
};

// GUESSED NAME
#define zPARTICLESYSTEM_REGISTER_NAMED(src_blend, dst_blend, flags, context, texture)             \
    RegisterOnFirstEmitSystem::Register((src_blend), (dst_blend), (flags), (context), (texture))

#endif
