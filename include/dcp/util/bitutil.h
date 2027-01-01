/*!
 * @file dcp/util/bitutil.h
 * @brief Bit masking, counting, rotation and alignment utilities.
 * @ingroup dcp_util
 */

#ifndef DCP_UTIL_BIT_UTIL_H
#define DCP_UTIL_BIT_UTIL_H

#include "../types.h"

DCP_BEGIN_EXTERN_C

DCP_HOST_DEVICE DCP_INLINE dcpU8 DCP_BitUtilMask(dcpU32 bitCount)
{
    if (bitCount == 0)
    {
        return (dcpU8)0;
    }
    if (bitCount >= 8)
    {
        return (dcpU8)0xFF;
    }
    return (dcpU8)((1U << bitCount) - 1U);
}

DCP_HOST_DEVICE DCP_INLINE dcpU32 DCP_BitUtilReverse8(dcpU8 value)
{
    dcpU32 result;
    dcpU32 index;
    result = 0;
    for (index = 0; index < 8; index++)
    {
        result = (result << 1) | ((dcpU32)value & 1U);
        value = (dcpU8)(value >> 1);
    }
    return result;
}

DCP_END_EXTERN_C

#endif
