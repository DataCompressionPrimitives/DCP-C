#include "dcp/prim/evenrode.h"

#include "internal/intutil.h"

static dcpU32 dcpEvenRodehBitLength(dcpU64 value)
{
    return dcpBitLength64(value);
}

static dcpU32 dcpEvenRodehChain(dcpU64 value, dcpU64 *chain)
{
    dcpU32 count;
    dcpU64 current;

    count = 0;
    current = value;
    while (current > 3)
    {
        if (count >= 8)
        {
            break;
        }
        chain[count] = current;
        count++;
        current = (dcpU64)dcpEvenRodehBitLength(current);
    }
    return count;
}

DCP_Status DCP_EvenRodehRead(DCP_BitInput *input, dcpU64 *value)
{
    dcpU64 current;
    dcpU64 nextBits;
    dcpU8 bit;
    dcpU32 bitsToRead;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits64(input, 3, &current);
    if (status != DCP_OK)
    {
        return status;
    }
    if (current > 3)
    {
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
            if (current > 64)
            {
                return DCP_ERROR_OVERFLOW;
            }
            bitsToRead = (dcpU32)current - 1;
            status = DCP_BitInputReadBits64(input, bitsToRead, &nextBits);
            if (status != DCP_OK)
            {
                return status;
            }
            current = (((dcpU64)1) << bitsToRead) | nextBits;
        }
    }
    *value = current;
    return DCP_OK;
}

DCP_Status DCP_EvenRodehWrite(DCP_BitOutput *output, dcpU64 value)
{
    dcpU64 chain[8];
    dcpU64 innerValue;
    dcpU32 chainCount;
    dcpU32 index;
    dcpU32 bitsToWrite;
    DCP_Status status;

    if (value <= 3)
    {
        return DCP_BitOutputWriteBits64(output, 3, value);
    }
    chainCount = dcpEvenRodehChain(value, chain);
    if (chainCount == 0)
    {
        return DCP_ERROR_INTERNAL;
    }
    innerValue = chain[chainCount - 1];
    status = DCP_BitOutputWriteBits64(output, 3, innerValue);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = chainCount - 1; index > 0; index--)
    {
        bitsToWrite = dcpEvenRodehBitLength(chain[index - 1]) - 1;
        status = DCP_BitOutputWriteBit(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBits64(output, bitsToWrite, chain[index - 1]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBit(output, 0);
}

DCP_Status DCP_EvenRodehSize(dcpU64 value, dcpU32 *sizeInBits)
{
    dcpU64 chain[8];
    dcpU32 chainCount;
    dcpU32 index;
    dcpU32 totalBits;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value <= 3)
    {
        *sizeInBits = 3;
        return DCP_OK;
    }
    chainCount = dcpEvenRodehChain(value, chain);
    totalBits = 4;
    for (index = 0; index + 1 < chainCount; index++)
    {
        totalBits += dcpEvenRodehBitLength(chain[index]);
    }
    *sizeInBits = totalBits;
    return DCP_OK;
}
