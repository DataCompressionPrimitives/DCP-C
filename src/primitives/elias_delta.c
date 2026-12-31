#include "dcp/primitives/elias_delta.h"

#include "dcp/primitives/elias_gamma.h"
#include "internal/integer_util.h"

DCP_Status DCP_EliasDeltaRead(DCP_BitInput *input, dcpU64 *value)
{
    dcpU64 leadingZeroBits;
    dcpU64 remainingBits;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_EliasGammaRead(input, &leadingZeroBits);
    if (status != DCP_OK)
    {
        return status;
    }
    if (leadingZeroBits > 64)
    {
        return DCP_ERROR_OVERFLOW;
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
    status = DCP_BitInputReadBits64(input, (dcpU32)leadingZeroBits, &remainingBits);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = ((((dcpU64)1) << leadingZeroBits) | remainingBits) - 1;
    return DCP_OK;
}

DCP_Status DCP_EliasDeltaWrite(DCP_BitOutput *output, dcpU64 value)
{
    dcpU64 shiftedValue;
    dcpU32 bitLength;
    dcpU32 leadingZeroBits;
    DCP_Status status;

    if (value == DCP_U64_MAX)
    {
        status = DCP_EliasGammaWrite(output, 64);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_BitOutputWriteBits64(output, 64, 0);
    }
    shiftedValue = value + 1;
    bitLength = dcpBitLength64(shiftedValue);
    leadingZeroBits = bitLength - 1;
    status = DCP_EliasGammaWrite(output, (dcpU64)leadingZeroBits);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBits64(output, leadingZeroBits, shiftedValue);
}

DCP_Status DCP_EliasDeltaSize(dcpU64 value, dcpU32 *sizeInBits)
{
    dcpU64 shiftedValue;
    dcpU32 bitLength;
    dcpU32 leadingZeroBits;
    dcpU32 gammaSize;
    DCP_Status status;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value == DCP_U64_MAX)
    {
        *sizeInBits = 77;
        return DCP_OK;
    }
    shiftedValue = value + 1;
    bitLength = dcpBitLength64(shiftedValue);
    leadingZeroBits = bitLength - 1;
    status = DCP_EliasGammaSize((dcpU64)leadingZeroBits, &gammaSize);
    if (status != DCP_OK)
    {
        return status;
    }
    *sizeInBits = gammaSize + leadingZeroBits;
    return DCP_OK;
}
