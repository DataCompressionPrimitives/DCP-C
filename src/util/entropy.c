#include "dcp/util/entropy.h"

DCP_Status DCP_EntropyDigitsToHold(dcpU64 value, dcpU64 base, dcpU32 *digits)
{
    dcpU32 count;
    if (digits == DCP_NULL || base <= 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value == 0)
    {
        *digits = 1;
        return DCP_OK;
    }
    count = 0;
    while (value > 0)
    {
        value /= base;
        count++;
    }
    *digits = count;
    return DCP_OK;
}

DCP_Status DCP_EntropyBitsToHoldU64(dcpU64 value, dcpU32 *bits)
{
    dcpU32 count;
    if (bits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    count = 0;
    while (value != 0)
    {
        value >>= 1;
        count++;
    }
    *bits = count;
    return DCP_OK;
}

DCP_Status DCP_EntropyBitsToHold(dcpI64 value, dcpU32 *bits)
{
    dcpU64 magnitude;
    dcpU32 count;
    dcpBool negative;
    if (bits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    negative = value < 0 ? DCP_TRUE : DCP_FALSE;
    if (value < 0)
    {
        magnitude = (dcpU64)(-(value + 1)) + 1;
    }
    else
    {
        magnitude = (dcpU64)value;
    }
    count = 0;
    while (magnitude != 0)
    {
        magnitude >>= 1;
        count++;
    }
    *bits = count + (negative != DCP_FALSE ? 1U : 0U);
    return DCP_OK;
}

DCP_Status DCP_EntropyMaximumValue(dcpU32 sizeInBits, dcpU64 *value)
{
    if (value == DCP_NULL || sizeInBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sizeInBits == 0)
    {
        *value = 0;
    }
    else if (sizeInBits == 64)
    {
        *value = DCP_U64_MAX;
    }
    else
    {
        *value = (((dcpU64)1) << sizeInBits) - 1;
    }
    return DCP_OK;
}
