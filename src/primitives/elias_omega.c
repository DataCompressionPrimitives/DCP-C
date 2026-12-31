#include "dcp/primitives/elias_omega.h"

#include "internal/integer_util.h"

typedef struct DcpOmegaGroup
{
    dcpU64 value;
    dcpU32 bitLength;
} DcpOmegaGroup;

static DCP_Status dcpEliasOmegaBuildGroups(dcpU64 value, DcpOmegaGroup *groups, dcpU32 *groupCount)
{
    dcpU64 currentValue;
    dcpU32 currentBitLength;
    dcpU32 count;

    if (value == DCP_U64_MAX)
    {
        return DCP_ERROR_OVERFLOW;
    }
    currentValue = value + 1;
    currentBitLength = dcpBitLength64(currentValue);
    count = 0;
    while (currentValue != 1)
    {
        if (count >= 8)
        {
            return DCP_ERROR_OVERFLOW;
        }
        groups[count].value = currentValue;
        groups[count].bitLength = currentBitLength;
        count++;
        currentValue = (dcpU64)(currentBitLength - 1);
        currentBitLength = dcpBitLength64(currentValue);
    }
    *groupCount = count;
    return DCP_OK;
}

DCP_Status DCP_EliasOmegaRead(DCP_BitInput *input, dcpU64 *value)
{
    dcpU64 state;
    dcpU64 nextBits;
    dcpU8 bit;
    dcpU32 bitsToRead;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    state = 1;
    for (;;)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        if (bit == 0)
        {
            break;
        }
        if (state > 63)
        {
            return DCP_ERROR_OVERFLOW;
        }
        bitsToRead = (dcpU32)state;
        status = DCP_BitInputReadBits64(input, bitsToRead, &nextBits);
        if (status != DCP_OK)
        {
            return status;
        }
        state = (((dcpU64)1) << bitsToRead) | nextBits;
    }
    *value = state - 1;
    return DCP_OK;
}

DCP_Status DCP_EliasOmegaWrite(DCP_BitOutput *output, dcpU64 value)
{
    DcpOmegaGroup groups[8];
    dcpU32 groupCount;
    dcpU32 index;
    DCP_Status status;

    if (value == 0)
    {
        return DCP_BitOutputWriteBit(output, 0);
    }
    status = dcpEliasOmegaBuildGroups(value, groups, &groupCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = groupCount; index > 0; index--)
    {
        status =
            DCP_BitOutputWriteBits64(output, groups[index - 1].bitLength, groups[index - 1].value);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBit(output, 0);
}

DCP_Status DCP_EliasOmegaSize(dcpU64 value, dcpU32 *sizeInBits)
{
    DcpOmegaGroup groups[8];
    dcpU32 groupCount;
    dcpU32 totalBits;
    dcpU32 index;
    DCP_Status status;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value == 0)
    {
        *sizeInBits = 1;
        return DCP_OK;
    }
    status = dcpEliasOmegaBuildGroups(value, groups, &groupCount);
    if (status != DCP_OK)
    {
        return status;
    }
    totalBits = 1;
    for (index = 0; index < groupCount; index++)
    {
        totalBits += groups[index].bitLength;
    }
    *sizeInBits = totalBits;
    return DCP_OK;
}
