#ifndef ZLIGHTWEIGHT_H
#define ZLIGHTWEIGHT_H

#include "xMemMgr.h"

namespace z
{
    class lightweight_system_base
    {
    public:
        virtual void scene_setup() = 0;
        virtual void reset() = 0;
        virtual void update(F32 dt) = 0;
        virtual void render() const = 0;
        virtual void post_render_2d() const = 0;
        virtual void post_render_3d() const = 0;
        virtual void exit() = 0;
    };

    namespace lightweight_manager
    {
        extern S32 system_count;
        extern lightweight_system_base* system[10];

        void setup();
        void exit();
        void reset();
        void update(F32 dt);
        void render();
        void post_render_2d();
        void post_render_3d();
        void scene_setup();
        void register_lightweight(lightweight_system_base* new_system);
    } // namespace lightweight_manager

    template <class T, S32 size>
    class lightweight_system : public lightweight_system_base
    {
        T object[size];
        lightweight_system** system;
        U32 current_id;

    public:
        lightweight_system(lightweight_system** system) : system(system)
        {
            current_id = size;
            lightweight_manager::register_lightweight(this);
            T::setup();
        }

        void exit()
        {
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].reset();
                }
                object[i].destroy();
                object[i].set_used(false);
            }
            T::exit();
            *system = NULL;
        }

        void reset()
        {
            for (S32 i = 0; i < size; i++) {
                object[i].reset();
                object[i].set_used(false);
            }
        }

        U32 add(const T& new_object)
        {
            for (S32 i = 0; i < size; i++) {
                if (!object[i].is_used()) {
                    object[i] = new_object;

                    U32 id = current_id + i;
                    object[i].lightweight<T, size>::id = id;

                    U32 old_id = current_id;
                    current_id += size;
                    if (current_id < old_id) {
                        current_id = size;
                    }
                    return id;
                }
            }
            return 0;
        }

        T* get(U32 handle)
        {
            U32 i = handle % size;
            if (object[i].is_handle(handle)) {
                return &object[i];
            }
            return NULL;
        }

        T* get_index(U32 index)
        {
            return &object[index];
        }

        void update(F32 dt)
        {
            T::static_update(dt);
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].update(dt);
                }
            }
        }

        void render() const
        {
            T::render_start();
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].render();
                }
            }
            T::render_end();
        }

        void post_render_2d() const
        {
            T::post_render_start();
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].post_render_2d();
                }
            }
            T::post_render_end();
        }

        void post_render_3d() const
        {
            T::post_render_start();
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].post_render_3d();
                }
            }
            T::post_render_end();
        }

        void scene_setup()
        {
            T::scene_setup();
        }
    };

    template <class T, S32 size>
    class lightweight
    {
        friend class lightweight_system<T, size>;

        bool used;
        U32 id;

    public:
        static lightweight_system<T, size>*& get_system()
        {
            static lightweight_system<T, size>* system = NULL;
            if (system == NULL) {
                system = new (eMemStaticType_0, 0) lightweight_system<T, size>(&system);
            }
            return system;
        }

        lightweight(bool used) : used(used) {}

        virtual void render() const {}
        virtual void post_render_2d() const {}
        virtual void post_render_3d() const {}
        virtual void update(F32) {}
        virtual void destroy() {}
        virtual void reset() {}

        static void static_update(F32) {}
        static void render_start() {}
        static void render_end() {}
        static void post_render_start() {}
        static void post_render_end() {}
        static void scene_setup() {}
        static void exit() { get_system() = NULL; }

        static U32 add(const T& new_object)
        {
            return get_system()->add(new_object);
        }

        static T* get(U32 handle)
        {
            return get_system()->get(handle);
        }

        static T* get_index(U32 index)
        {
            return get_system()->get_index(index);
        }

        bool is_used() const { return used; }

        bool is_handle(U32 handle) const
        {
            return used && handle == id;
        }

        void set_used(bool value)
        {
            used = value;
        }
    };
} // namespace z

#endif