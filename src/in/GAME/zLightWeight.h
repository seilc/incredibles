#ifndef ZLIGHTWEIGHT_H
#define ZLIGHTWEIGHT_H

#include "types.h"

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
        lightweight_system(lightweight_system** system);

        T* get_index(U32 index)
        {
            return &object[index];
        }
    };

    template <class T, S32 size>
    class lightweight
    {
        bool used;
        U32 id;

    public:
        static lightweight_system<T, size>*& get_system();

        lightweight(bool used) : used(used) {}

        virtual void render() const {}
        virtual void post_render_2d() const {}
        virtual void post_render_3d() const {}
        virtual void update(F32) {}
        virtual void destroy() {}
        virtual void reset() {}

        static U32 add(const T& new_object);
        static T* get(U32 handle);

        static T* get_index(U32 index)
        {
            return get_system()->get_index(index);
        }

        bool is_used() const { return used; }

        void set_used(bool value)
        {
            used = value;
        }
    };
} // namespace z

#endif