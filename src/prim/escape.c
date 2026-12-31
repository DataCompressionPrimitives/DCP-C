#include "dcp/prim/escape.h"

#include "internal/intutil.h"

static DCP_Status dcpEscapeValidate(const dcpU32 *blockBits, dcpU32 blockCount)
{
    dcpU32 index;

    if (blockBits == DCP_NULL || blockCount == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < blockCount; index++)
    {
        if (blockBits[index] < 1 || blockBits[index] > 63)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_EscapeRead(DCP_BitInput *input, const dcpU32 *blockBits, dcpU32 blockCount,
                          dcpU64 *value)
{
    dcpU64 minimumValue;
    dcpU64 chunk;
    dcpU64 maxValue;
    dcpU32 index;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpEscapeValidate(blockBits, blockCount);
    if (status != DCP_OK)
    {
        return status;
    }
    minimumValue = 0;
    for (index = 0; index < blockCount; index++)
    {
        maxValue = (((dcpU64)1) << blockBits[index]) - 1;
        status = DCP_BitInputReadBits64(input, blockBits[index], &chunk);
        if (status != DCP_OK)
        {
            return status;
        }
        if (index + 1 < blockCount && chunk == maxValue)
        {
            if (minimumValue > DCP_U64_MAX - maxValue)
            {
                return DCP_ERROR_OVERFLOW;
            }
            minimumValue += maxValue;
            continue;
        }
        if (minimumValue > DCP_U64_MAX - chunk)
        {
            return DCP_ERROR_OVERFLOW;
        }
        *value = minimumValue + chunk;
        return DCP_OK;
    }
    return DCP_ERROR_MALFORMED_INPUT;
}

DCP_Status DCP_EscapeWrite(DCP_BitOutput *output, const dcpU32 *blockBits, dcpU32 blockCount,
                           dcpU64 value)
{
    dcpU64 remaining;
    dcpU64 maxValue;
    dcpU64 maxData;
    dcpU32 index;
    DCP_Status status;

    status = dcpEscapeValidate(blockBits, blockCount);
    if (status != DCP_OK)
    {
        return status;
    }
    remaining = value;
    for (index = 0; index < blockCount; index++)
    {
        maxValue = (((dcpU64)1) << blockBits[index]) - 1;
        maxData = (index + 1 < blockCount) ? maxValue - 1 : maxValue;
        if (remaining <= maxData)
        {
            return DCP_BitOutputWriteBits64(output, blockBits[index], remaining);
        }
        if (index + 1 >= blockCount)
        {
            return DCP_ERROR_OVERFLOW;
        }
        status = DCP_BitOutputWriteBits64(output, blockBits[index], maxValue);
        if (status != DCP_OK)
        {
            return status;
        }
        remaining -= maxValue;
    }
    return DCP_ERROR_OVERFLOW;
}

DCP_Status DCP_EscapeSize(dcpU64 value, const dcpU32 *blockBits, dcpU32 blockCount,
                          dcpU32 *sizeInBits)
{
    dcpU64 remaining;
    dcpU64 maxValue;
    dcpU64 maxData;
    dcpU64 totalBits;
    dcpU32 index;
    DCP_Status status;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpEscapeValidate(blockBits, blockCount);
    if (status != DCP_OK)
    {
        return status;
    }
    remaining = value;
    totalBits = 0;
    for (index = 0; index < blockCount; index++)
    {
        maxValue = (((dcpU64)1) << blockBits[index]) - 1;
        maxData = (index + 1 < blockCount) ? maxValue - 1 : maxValue;
        totalBits += blockBits[index];
        if (remaining <= maxData)
        {
            *sizeInBits = (dcpU32)totalBits;
            return DCP_OK;
        }
        if (index + 1 >= blockCount)
        {
            return DCP_ERROR_OVERFLOW;
        }
        remaining -= maxValue;
    }
    return DCP_ERROR_OVERFLOW;
}
