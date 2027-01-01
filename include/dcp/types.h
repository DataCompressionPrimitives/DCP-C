/*!
 * @file dcp/types.h
 * @brief Portable fixed-width integer, boolean, size and C89 compatibility types.
 * @ingroup dcp_core
 */

#ifndef DCP_TYPES_H
#define DCP_TYPES_H

#include <stddef.h>
#include <limits.h>

#if CHAR_BIT != 8
#error "DCP requires 8-bit bytes"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

    typedef unsigned char dcpU8;
    typedef signed char dcpI8;
    typedef unsigned short dcpU16;
    typedef signed short dcpI16;

#if defined(_MSC_VER) && !defined(__clang__)
    typedef unsigned __int32 dcpU32;
    typedef signed __int32 dcpI32;
    typedef unsigned __int64 dcpU64;
    typedef signed __int64 dcpI64;
#elif defined(__GNUC__) || defined(__clang__)
typedef __UINT32_TYPE__ dcpU32;
typedef __INT32_TYPE__ dcpI32;
#ifdef __cplusplus
typedef __UINT64_TYPE__ dcpU64;
typedef __INT64_TYPE__ dcpI64;
#else
__extension__ typedef __UINT64_TYPE__ dcpU64;
__extension__ typedef __INT64_TYPE__ dcpI64;
#endif
#elif defined(__WATCOMC__)
typedef unsigned long dcpU32;
typedef signed long dcpI32;
typedef unsigned long long dcpU64;
typedef signed long long dcpI64;
#elif defined(ULONG_MAX) && (ULONG_MAX >= 4294967295UL)
typedef unsigned long dcpU32;
typedef signed long dcpI32;
#if defined(ULLONG_MAX)
typedef unsigned long long dcpU64;
typedef signed long long dcpI64;
#else
typedef unsigned long dcpU64;
typedef signed long dcpI64;
#endif
#else
typedef unsigned long dcpU32;
typedef signed long dcpI32;
typedef unsigned long dcpU64;
typedef signed long dcpI64;
#endif

    typedef size_t dcpSize;
    typedef unsigned char dcpBool;

#define DCP_TRUE ((dcpBool)1)
#define DCP_FALSE ((dcpBool)0)
#define DCP_NULL 0
#define DCP_U64_MAX ((dcpU64) ~(dcpU64)0)
#define DCP_I64_MAX ((dcpI64)(DCP_U64_MAX >> 1))
#define DCP_I64_MIN (-DCP_I64_MAX - 1)

#if defined(__cplusplus)
#define DCP_INLINE inline
#elif defined(_MSC_VER)
#define DCP_INLINE static __inline
#elif defined(__GNUC__) || defined(__clang__)
#define DCP_INLINE static __inline__
#elif defined(__WATCOMC__)
#define DCP_INLINE static __inline
#else
#define DCP_INLINE static
#endif

#define DCP_RESTRICT
#define DCP_API

#if defined(__CUDACC__) || defined(__HIPCC__)
#define DCP_HOST_DEVICE __host__ __device__
#define DCP_DEVICE __device__
#else
#define DCP_HOST_DEVICE
#define DCP_DEVICE
#endif

#if defined(__cplusplus)
#define DCP_BEGIN_EXTERN_C                                                                         \
    extern "C"                                                                                     \
    {
#define DCP_END_EXTERN_C }
#else
#define DCP_BEGIN_EXTERN_C
#define DCP_END_EXTERN_C
#endif

#define DCP_STATIC_ASSERT(name, expression)                                                        \
    typedef char dcpStaticAssert##name[(expression) ? 1 : -1]

    DCP_STATIC_ASSERT(dcpU8_is_1_byte, sizeof(dcpU8) == 1);
    DCP_STATIC_ASSERT(dcpU16_is_2_bytes, sizeof(dcpU16) == 2);
    DCP_STATIC_ASSERT(dcpU32_is_at_least_4_bytes, sizeof(dcpU32) >= 4);
    DCP_STATIC_ASSERT(dcpU64_is_at_least_8_bytes, sizeof(dcpU64) >= 8);

#ifdef __cplusplus
}
#endif

#endif
