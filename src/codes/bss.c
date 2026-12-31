#include "dcp/codes/bss.h"

static DCP_Status dcpBssWriteCount(DCP_BitOutput *output, dcpSize count)
{
    if (count > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_OVERFLOW;
    }
    return DCP_BitOutputWriteBits64(output, 32, (dcpU64)count);
}

static DCP_Status dcpBssReadCount(DCP_BitInput *input, dcpSize capacity, dcpSize *count)
{
    dcpU64 rawCount;
    DCP_Status status;

    status = DCP_BitInputReadBits64(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount > (dcpU64)0x7FFFFFFF)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if ((dcpSize)rawCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    *count = (dcpSize)rawCount;
    return DCP_OK;
}

DCP_Status DCP_ByteStreamSplitWriteFloats(DCP_BitOutput *output, const dcpU32 *rawBits,
                                          dcpSize count)
{
    dcpSize index;
    dcpU32 lane;
    dcpU8 byte;
    DCP_Status status;

    if (output == DCP_NULL || (rawBits == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBssWriteCount(output, count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (lane = 0; lane < 4; lane++)
    {
        for (index = 0; index < count; index++)
        {
            byte = (dcpU8)((rawBits[index] >> (lane * 8)) & (dcpU32)0xFF);
            status = DCP_BitOutputWriteByte(output, byte);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_ByteStreamSplitReadFloats(DCP_BitInput *input, dcpU32 *rawBits, dcpSize capacity,
                                         dcpSize *count)
{
    dcpSize storedCount;
    dcpSize index;
    dcpU32 lane;
    dcpU8 byte;
    DCP_Status status;

    if (input == DCP_NULL || rawBits == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBssReadCount(input, capacity, &storedCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < storedCount; index++)
    {
        rawBits[index] = 0;
    }
    for (lane = 0; lane < 4; lane++)
    {
        for (index = 0; index < storedCount; index++)
        {
            status = DCP_BitInputReadByte(input, &byte);
            if (status != DCP_OK)
            {
                return status;
            }
            rawBits[index] |= ((dcpU32)byte) << (lane * 8);
        }
    }
    *count = storedCount;
    return DCP_OK;
}

DCP_Status DCP_ByteStreamSplitWriteDoubles(DCP_BitOutput *output, const dcpU64 *rawBits,
                                           dcpSize count)
{
    dcpSize index;
    dcpU32 lane;
    dcpU8 byte;
    DCP_Status status;

    if (output == DCP_NULL || (rawBits == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBssWriteCount(output, count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (lane = 0; lane < 8; lane++)
    {
        for (index = 0; index < count; index++)
        {
            byte = (dcpU8)((rawBits[index] >> (lane * 8)) & (dcpU64)0xFF);
            status = DCP_BitOutputWriteByte(output, byte);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_ByteStreamSplitReadDoubles(DCP_BitInput *input, dcpU64 *rawBits, dcpSize capacity,
                                          dcpSize *count)
{
    dcpSize storedCount;
    dcpSize index;
    dcpU32 lane;
    dcpU8 byte;
    DCP_Status status;

    if (input == DCP_NULL || rawBits == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBssReadCount(input, capacity, &storedCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < storedCount; index++)
    {
        rawBits[index] = 0;
    }
    for (lane = 0; lane < 8; lane++)
    {
        for (index = 0; index < storedCount; index++)
        {
            status = DCP_BitInputReadByte(input, &byte);
            if (status != DCP_OK)
            {
                return status;
            }
            rawBits[index] |= ((dcpU64)byte) << (lane * 8);
        }
    }
    *count = storedCount;
    return DCP_OK;
}
