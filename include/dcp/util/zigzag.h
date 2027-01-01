/*!
 * @file dcp/util/zigzag.h
 * @brief ZigZag signed-to-unsigned integer mappings.
 * @ingroup dcp_util
 */

#ifndef DCP_UTIL_ZIGZAG_H
#define DCP_UTIL_ZIGZAG_H

#include "../types.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Maps a signed 32-bit integer to an unsigned ZigZag value.
 * @param value Signed value to encode.
 */
DCP_HOST_DEVICE DCP_INLINE dcpU32 DCP_ZigZagEncode32(dcpI32 value)
{
    dcpU32 bits;
    dcpU32 mask;
    bits = (dcpU32)value;
    mask = value < 0 ? (dcpU32) ~(dcpU32)0 : (dcpU32)0;
    return (bits << 1) ^ mask;
}

/**
 * @brief Maps an unsigned ZigZag value back to a signed 32-bit integer.
 * @param value Unsigned ZigZag value to decode.
 */
DCP_HOST_DEVICE DCP_INLINE dcpI32 DCP_ZigZagDecode32(dcpU32 value)
{
    dcpU32 mask;
    mask = (dcpU32)0 - (value & (dcpU32)1);
    return (dcpI32)((value >> 1) ^ mask);
}

/**
 * @brief Maps a signed 64-bit integer to an unsigned ZigZag value.
 * @param value Signed value to encode.
 */
DCP_HOST_DEVICE DCP_INLINE dcpU64 DCP_ZigZagEncode64(dcpI64 value)
{
    dcpU64 bits;
    dcpU64 mask;
    bits = (dcpU64)value;
    mask = value < 0 ? ~(dcpU64)0 : (dcpU64)0;
    return (bits << 1) ^ mask;
}

/**
 * @brief Maps an unsigned ZigZag value back to a signed 64-bit integer.
 * @param value Unsigned ZigZag value to decode.
 */
DCP_HOST_DEVICE DCP_INLINE dcpI64 DCP_ZigZagDecode64(dcpU64 value)
{
    dcpU64 mask;
    mask = (dcpU64)0 - (value & (dcpU64)1);
    return (dcpI64)((value >> 1) ^ mask);
}

DCP_END_EXTERN_C

#endif
