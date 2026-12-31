#include "dcp/prim/comma.h"

#include "dcp/prim/unary.h"
#include "internal/intutil.h"

static dcpU64 dcpCommaValue(dcpU32 chunkSizeInBits)
{
    return (((dcpU64)1) << chunkSizeInBits) - 1;
}

DCP_Status DCP_CommaRead(DCP_BitInput *input, dcpU32 chunkSizeInBits, dcpU64 *value)
{
    dcpU64 comma;
    dcpU64 base;
    dcpU64 chunk;
    dcpU64 result;
    dcpU64 count;
    dcpU8 bit;
    DCP_Status status;

    if (value == DCP_NULL || chunkSizeInBits < 1 || chunkSizeInBits > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (chunkSizeInBits == 1)
    {
        count = 0;
        for (;;)
        {
            status = DCP_BitInputReadBit(input, &bit);
            if (status != DCP_OK)
            {
                return status;
            }
            if (bit != 0)
            {
                *value = count;
                return DCP_OK;
            }
            if (count >= DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE)
            {
                return DCP_ERROR_OVERFLOW;
            }
            count++;
        }
    }
    comma = dcpCommaValue(chunkSizeInBits);
    base = comma;
    result = 0;
    for (;;)
    {
        status = DCP_BitInputReadBits64(input, chunkSizeInBits, &chunk);
        if (status != DCP_OK)
        {
            return status;
        }
        if (chunk == comma)
        {
            *value = result;
            return DCP_OK;
        }
        if (result > (DCP_U64_MAX - chunk) / base)
        {
            return DCP_ERROR_OVERFLOW;
        }
        result = result * base + chunk;
    }
}

DCP_Status DCP_CommaWrite(DCP_BitOutput *output, dcpU32 chunkSizeInBits, dcpU64 value)
{
    dcpU64 comma;
    dcpU64 base;
    dcpU64 remaining;
    dcpU64 digits[64];
    dcpU32 digitCount;
    dcpU32 index;
    DCP_Status status;

    if (chunkSizeInBits < 1 || chunkSizeInBits > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (chunkSizeInBits == 1)
    {
        if (value > DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE)
        {
            return DCP_ERROR_OVERFLOW;
        }
        for (index = 0; index < (dcpU32)value; index++)
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        return DCP_BitOutputWriteBit(output, 1);
    }
    comma = dcpCommaValue(chunkSizeInBits);
    base = comma;
    if (value == 0)
    {
        return DCP_BitOutputWriteBits64(output, chunkSizeInBits, comma);
    }
    remaining = value;
    digitCount = 0;
    while (remaining > 0)
    {
        digits[digitCount] = remaining % base;
        remaining /= base;
        digitCount++;
    }
    for (index = digitCount; index > 0; index--)
    {
        status = DCP_BitOutputWriteBits64(output, chunkSizeInBits, digits[index - 1]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBits64(output, chunkSizeInBits, comma);
}

DCP_Status DCP_CommaSize(dcpU64 value, dcpU32 chunkSizeInBits, dcpU32 *sizeInBits)
{
    dcpU64 comma;
    dcpU64 remaining;
    dcpU64 digits;
    dcpU64 totalBits;

    if (sizeInBits == DCP_NULL || chunkSizeInBits < 1 || chunkSizeInBits > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (chunkSizeInBits == 1)
    {
        totalBits = value + 1;
        if (totalBits > (dcpU64) ~(dcpU32)0)
        {
            return DCP_ERROR_OVERFLOW;
        }
        *sizeInBits = (dcpU32)totalBits;
        return DCP_OK;
    }
    comma = dcpCommaValue(chunkSizeInBits);
    remaining = value;
    digits = 0;
    while (remaining > 0)
    {
        remaining /= comma;
        digits++;
    }
    totalBits = (digits + 1) * chunkSizeInBits;
    if (totalBits > (dcpU64) ~(dcpU32)0)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *sizeInBits = (dcpU32)totalBits;
    return DCP_OK;
}
