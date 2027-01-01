/*!
 * @file dcp/types.h
 * @brief Portable fixed-width integer, boolean, size and C89 compatibility types.
 * @ingroup dcp_core
 */

#ifndef DCP_TYPES_H
#define DCP_TYPES_H

#include <stddef.h>
#include <limits.h>

#include "device.h"

#if CHAR_BIT != 8
#error "DCP requires 8-bit bytes"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Unsigned 8-bit integer type.
     */
    typedef unsigned char dcpU8;
    /**
     * @brief Signed 8-bit integer type.
     */
    typedef signed char dcpI8;
    /**
     * @brief Unsigned 16-bit integer type.
     */
    typedef unsigned short dcpU16;
    /**
     * @brief Signed 16-bit integer type.
     */
    typedef signed short dcpI16;

#if defined(_MSC_VER) && !defined(__clang__)
    /**
     * @brief Unsigned 32-bit integer type.
     */
    typedef unsigned __int32 dcpU32;
    /**
     * @brief Signed 32-bit integer type.
     */
    typedef signed __int32 dcpI32;
    /**
     * @brief Unsigned 64-bit integer type.
     */
    typedef unsigned __int64 dcpU64;
    /**
     * @brief Signed 64-bit integer type.
     */
    typedef signed __int64 dcpI64;
#elif defined(__GNUC__) || defined(__clang__)
/**
 * @brief Unsigned 32-bit integer type.
 */
typedef __UINT32_TYPE__ dcpU32;
/**
 * @brief Signed 32-bit integer type.
 */
typedef __INT32_TYPE__ dcpI32;
#ifdef __cplusplus
/**
 * @brief Unsigned 64-bit integer type.
 */
typedef __UINT64_TYPE__ dcpU64;
/**
 * @brief Signed 64-bit integer type.
 */
typedef __INT64_TYPE__ dcpI64;
#else
/**
 * @brief Unsigned 64-bit integer type.
 */
__extension__ typedef __UINT64_TYPE__ dcpU64;
/**
 * @brief Signed 64-bit integer type.
 */
__extension__ typedef __INT64_TYPE__ dcpI64;
#endif
#elif defined(__WATCOMC__)
/**
 * @brief Unsigned 32-bit integer type.
 */
typedef unsigned long dcpU32;
/**
 * @brief Signed 32-bit integer type.
 */
typedef signed long dcpI32;
/**
 * @brief Unsigned 64-bit integer type.
 */
typedef unsigned long long dcpU64;
/**
 * @brief Signed 64-bit integer type.
 */
typedef signed long long dcpI64;
#elif defined(ULONG_MAX) && (ULONG_MAX >= 4294967295UL)
/**
 * @brief Unsigned 32-bit integer type.
 */
typedef unsigned long dcpU32;
/**
 * @brief Signed 32-bit integer type.
 */
typedef signed long dcpI32;
#if defined(ULLONG_MAX)
/**
 * @brief Unsigned 64-bit integer type.
 */
typedef unsigned long long dcpU64;
/**
 * @brief Signed 64-bit integer type.
 */
typedef signed long long dcpI64;
#else
/**
 * @brief Unsigned 64-bit integer type.
 */
typedef unsigned long dcpU64;
/**
 * @brief Signed 64-bit integer type.
 */
typedef signed long dcpI64;
#endif
#else
/**
 * @brief Unsigned 32-bit integer type.
 */
typedef unsigned long dcpU32;
/**
 * @brief Signed 32-bit integer type.
 */
typedef signed long dcpI32;
/**
 * @brief Unsigned 64-bit integer type.
 */
typedef unsigned long dcpU64;
/**
 * @brief Signed 64-bit integer type.
 */
typedef signed long dcpI64;
#endif

    /**
     * @brief Size type used for lengths and element counts.
     */
    typedef size_t dcpSize;
    /**
     * @brief Boolean type holding 0 or 1.
     */
    typedef unsigned char dcpBool;

/**
 * @brief Boolean true constant.
 */
#define DCP_TRUE ((dcpBool)1)
/**
 * @brief Boolean false constant.
 */
#define DCP_FALSE ((dcpBool)0)
/**
 * @brief Null pointer constant.
 */
#define DCP_NULL 0
/**
 * @brief Maximum unsigned 64-bit value.
 */
#define DCP_U64_MAX ((dcpU64) ~(dcpU64)0)
/**
 * @brief Maximum signed 64-bit value.
 */
#define DCP_I64_MAX ((dcpI64)(DCP_U64_MAX >> 1))
/**
 * @brief Minimum signed 64-bit value.
 */
#define DCP_I64_MIN (-DCP_I64_MAX - 1)

#if defined(__cplusplus)
/**
 * @brief Portable static inline function qualifier.
 */
#define DCP_INLINE inline
#elif defined(_MSC_VER)
/**
 * @brief Portable static inline function qualifier.
 */
#define DCP_INLINE static __inline
#elif defined(__GNUC__) || defined(__clang__)
/**
 * @brief Portable static inline function qualifier.
 */
#define DCP_INLINE static __inline__
#elif defined(__WATCOMC__)
/**
 * @brief Portable static inline function qualifier.
 */
#define DCP_INLINE static __inline
#else
/**
 * @brief Portable static inline function qualifier.
 */
#define DCP_INLINE static
#endif

/**
 * @brief Portable restrict qualifier placeholder (empty when unsupported).
 */
#define DCP_RESTRICT
/**
 * @brief Public API export qualifier.
 */
#define DCP_API

#if defined(__cplusplus)
/**
 * @brief Opens an extern "C" block in C++ builds.
 */
#define DCP_BEGIN_EXTERN_C                                                                         \
    extern "C"                                                                                     \
    {
/**
 * @brief Closes an extern "C" block in C++ builds.
 */
#define DCP_END_EXTERN_C }
#else
/**
 * @brief Opens an extern "C" block in C++ builds.
 */
#define DCP_BEGIN_EXTERN_C
/**
 * @brief Closes an extern "C" block in C++ builds.
 */
#define DCP_END_EXTERN_C
#endif

/**
 * @brief Compile-time assertion helper for C89 builds.
 */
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
