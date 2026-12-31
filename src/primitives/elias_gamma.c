#include "dcp/primitives/elias_gamma.h"

#include "internal/integer_util.h"

DCP_Status DCP_EliasGammaRead(DCP_BitInput *input, dcpU64 *value)
{
    dcpU32 leadingZeroBits;
    dcpU64 remainingBits;
    dcpU8 bit;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    leadingZeroBits = 0;
    for (;;)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        if (bit != 0)
        {
            break;
        }
        leadingZeroBits++;
        if (leadingZeroBits > 64)
        {
            return DCP_ERROR_OVERFLOW;
        }
    }
    if (leadingZeroBits == 64)
    {
        status = DCP_BitInputReadBits64(input, 64, &remainingBits);
        if (status != DCP_OK)
        {
            return status;
        }
        if (remainingBits != 0)
        {
            return DCP_ERROR_OVERFLOW;
        }
        *value = DCP_U64_MAX;
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, leadingZeroBits, &remainingBits);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = ((((dcpU64)1) << leadingZeroBits) | remainingBits) - 1;
    return DCP_OK;
}

DCP_Status DCP_EliasGammaWrite(DCP_BitOutput *output, dcpU64 value)
{
    dcpU64 shiftedValue;
    dcpU32 bitLength;
    dcpU32 leadingZeroBits;
    dcpU32 index;
    DCP_Status status;

    if (value == DCP_U64_MAX)
    {
        for (index = 0; index < 64; index++)
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        status = DCP_BitOutputWriteBit(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_BitOutputWriteBits64(output, 64, 0);
    }
    shiftedValue = value + 1;
    bitLength = dcpBitLength64(shiftedValue);
    leadingZeroBits = bitLength - 1;
    for (index = 0; index < leadingZeroBits; index++)
    {
        status = DCP_BitOutputWriteBit(output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBits64(output, bitLength, shiftedValue);
}

DCP_Status DCP_EliasGammaSize(dcpU64 value, dcpU32 *sizeInBits)
{
    dcpU64 shiftedValue;
    dcpU32 bitLength;
    dcpU32 leadingZeroBits;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value == DCP_U64_MAX)
    {
        *sizeInBits = 129;
        return DCP_OK;
    }
    shiftedValue = value + 1;
    bitLength = dcpBitLength64(shiftedValue);
    leadingZeroBits = bitLength - 1;
    *sizeInBits = leadingZeroBits * 2 + 1;
    return DCP_OK;
}
