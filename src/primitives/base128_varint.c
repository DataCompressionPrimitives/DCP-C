#include "dcp/primitives/base128_varint.h"

#include "dcp/util/zigzag.h"

DCP_Status DCP_Base128VarintWriteUnsigned(DCP_BitOutput *output, dcpU64 value)
{
    dcpU64 remaining;
    dcpU8 current;
    DCP_Status status;

    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    remaining = value;
    while ((remaining & ~(dcpU64)0x7F) != 0)
    {
        current = (dcpU8)((remaining & (dcpU64)0x7F) | (dcpU64)0x80);
        status = DCP_BitOutputWriteByte(output, current);
        if (status != DCP_OK)
        {
            return status;
        }
        remaining >>= 7;
    }
    return DCP_BitOutputWriteByte(output, (dcpU8)remaining);
}

DCP_Status DCP_Base128VarintReadUnsigned(DCP_BitInput *input, dcpU64 *value)
{
    dcpU64 result;
    dcpU8 current;
    dcpU32 shift;
    DCP_Status status;

    if (input == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    result = 0;
    shift = 0;
    while (shift <= 63)
    {
        status = DCP_BitInputReadByte(input, &current);
        if (status != DCP_OK)
        {
            return status;
        }
        if (shift == 63)
        {
            if ((current & (dcpU8)0x7E) != 0)
            {
                return DCP_ERROR_OVERFLOW;
            }
            result |= ((dcpU64)(current & (dcpU8)1)) << 63;
        }
        else
        {
            result |= ((dcpU64)(current & (dcpU8)0x7F)) << shift;
        }
        if ((current & (dcpU8)0x80) == 0)
        {
            *value = result;
            return DCP_OK;
        }
        shift += 7;
    }
    return DCP_ERROR_OVERFLOW;
}

DCP_Status DCP_Base128VarintWriteSigned(DCP_BitOutput *output, dcpI64 value)
{
    return DCP_Base128VarintWriteUnsigned(output, DCP_ZigZagEncode64(value));
}

DCP_Status DCP_Base128VarintReadSigned(DCP_BitInput *input, dcpI64 *value)
{
    dcpU64 encoded;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_Base128VarintReadUnsigned(input, &encoded);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = DCP_ZigZagDecode64(encoded);
    return DCP_OK;
}
