#ifndef XMEMORY_H
#define XMEMORY_H

#include "types.h"

template <class T>
inline T* xMEMADVANCE(T* base, S32 bytes)
{
    return (T*)((U8*)base + bytes);
}

template <class T>
inline T* xMEMADVANCE(T* base, U32 bytes)
{
    return (T*)((U8*)base + bytes);
}

inline U32 xALIGN(U32 base, U32 align)
{
    return (base + align - 1) & ~(align - 1);
}

template <class T>
inline T* xMEMALIGN(T* base, U32 align)
{
    return (T*)xALIGN((U32)base, align);
}

inline void xMemorySetV32A32(void* memory, U32 value, U32 count)
{
    U32* memoryIterator = (U32*)memory;

    count /= 4;
    while (count--) {
        *memoryIterator++ = value;
    }
}

// GUESSED NAMES: args, locals
inline void xMemorySetV32A128(void* memory, U32 value, U32 count)
{
    U32* memoryIterator = (U32*)memory;

    count /= 4;
    while (count--) {
        *memoryIterator++ = value;
    }
}

inline void xMemoryCopyUpA32(void* dest, const void* source, U32 count)
{
    count /= 4;

    U32* destIterator = (U32*)dest;
    const U32* sourceIterator = (const U32*)source;

    if (count) {
        do {
            *destIterator++ = *sourceIterator++;
        } while (--count);
    }
}

inline void xMemoryCopyUpA128(void* dest, const void* source, U32 count)
{
    count /= sizeof(U32);

    U32* destIterator = (U32*)dest;
    const U32* sourceIterator = (const U32*)source;
    while (count--)
        *destIterator++ = *sourceIterator++;
}

inline void xMemoryCopyDownA128(void* dest, const void* source, U32 count)
{
    count /= sizeof(U32);

    U32* destIterator = (U32*)dest + count - 1;
    const U32* sourceIterator = (const U32*)source + count - 1;
    while (count--)
        *destIterator-- = *sourceIterator--;
}

#endif
