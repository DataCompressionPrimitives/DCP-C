#include "dcp/prim/leven.h"

#include "internal/intutil.h"

static dcpU32 dcpLevensteinLevels(dcpU64 value, dcpU64 *levels, dcpU32 *widths)
{
    dcpU32 count;
    dcpU64 current;
    dcpU32 width;

    count = 0;
    current = value;
    while (current > 1)
    {
        if (count >= 8)
        {
            break;
        }
        width = dcpBitLength64(current) - 1;
        levels[count] = current;
        widths[count] = width;
        count++;
        current = (dcpU64)width;
    }
    return count;
}

DCP_Status DCP_LevensteinRead(DCP_BitInput *input, dcpU64 *value)
{
    dcpU64 state;
    dcpU64 nextBits;
    dcpU8 bit;
    dcpU32 groupCount;
    dcpU32 groupIter;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    groupCount = 0;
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
        groupCount++;
        if (groupCount > 64)
        {
            return DCP_ERROR_OVERFLOW;
        }
    }
    if (groupCount == 0)
    {
        *value = 0;
        return DCP_OK;
    }
    state = 1;
    for (groupIter = 1; groupIter < groupCount; groupIter++)
    {
        if (state > 63)
        {
            return DCP_ERROR_OVERFLOW;
        }
        status = DCP_BitInputReadBits64(input, (dcpU32)state, &nextBits);
        if (status != DCP_OK)
        {
            return status;
        }
        state = (((dcpU64)1) << state) | nextBits;
    }
    *value = state;
    return DCP_OK;
}

DCP_Status DCP_LevensteinWrite(DCP_BitOutput *output, dcpU64 value)
{
    dcpU64 levels[8];
    dcpU32 widths[8];
    dcpU32 levelCount;
    dcpU32 groupCount;
    dcpU32 index;
    DCP_Status status;

    if (value == 0)
    {
        return DCP_BitOutputWriteBit(output, 0);
    }
    levelCount = dcpLevensteinLevels(value, levels, widths);
    groupCount = levelCount + 1;
    for (index = 0; index < groupCount; index++)
    {
        status = DCP_BitOutputWriteBit(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    status = DCP_BitOutputWriteBit(output, 0);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = levelCount; index > 0; index--)
    {
        status = DCP_BitOutputWriteBits64(output, widths[index - 1], levels[index - 1]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_LevensteinSize(dcpU64 value, dcpU32 *sizeInBits)
{
    dcpU64 levels[8];
    dcpU32 widths[8];
    dcpU32 levelCount;
    dcpU32 index;
    dcpU32 totalBits;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value == 0)
    {
        *sizeInBits = 1;
        return DCP_OK;
    }
    levelCount = dcpLevensteinLevels(value, levels, widths);
    totalBits = levelCount + 2;
    for (index = 0; index < levelCount; index++)
    {
        totalBits += widths[index];
    }
    *sizeInBits = totalBits;
    return DCP_OK;
}
