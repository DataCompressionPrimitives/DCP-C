#include "dcp/primitives/gamma_golomb.h"

#include "dcp/primitives/elias_gamma.h"
#include "internal/integer_util.h"

DCP_Status DCP_GammaGolombIntegerRead(DCP_BitInput *input, dcpU64 parameter, dcpU64 *value)
{
    dcpU64 quotient;
    dcpU64 remainder;
    DCP_Status status;

    if (value == DCP_NULL || parameter == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_EliasGammaRead(input, &quotient);
    if (status != DCP_OK)
    {
        return status;
    }
    if (parameter == 1)
    {
        *value = quotient;
        return DCP_OK;
    }
    status = dcpGolombReadTruncatedBinary(input, parameter, &remainder);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpGolombCombine(quotient, parameter, remainder, value);
}

DCP_Status DCP_GammaGolombIntegerWrite(DCP_BitOutput *output, dcpU64 parameter, dcpU64 value)
{
    dcpU64 quotient;
    dcpU64 remainder;
    DCP_Status status;

    if (parameter == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    quotient = value / parameter;
    status = DCP_EliasGammaWrite(output, quotient);
    if (status != DCP_OK)
    {
        return status;
    }
    if (parameter == 1)
    {
        return DCP_OK;
    }
    remainder = value % parameter;
    return dcpGolombWriteTruncatedBinary(output, remainder, parameter);
}

DCP_Status DCP_GammaGolombIntegerSize(dcpU64 value, dcpU64 parameter, dcpU32 *sizeInBits)
{
    dcpU64 quotient;
    dcpU64 remainder;
    dcpU32 bitCount;
    dcpU64 threshold;
    dcpU32 gammaSize;
    dcpU64 totalBits;
    DCP_Status status;

    if (sizeInBits == DCP_NULL || parameter == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    quotient = value / parameter;
    status = DCP_EliasGammaSize(quotient, &gammaSize);
    if (status != DCP_OK)
    {
        return status;
    }
    totalBits = gammaSize;
    if (parameter > 1)
    {
        remainder = value % parameter;
        bitCount = dcpGolombCeilLog2(parameter);
        threshold = dcpGolombThreshold(bitCount, parameter);
        totalBits += remainder < threshold ? bitCount - 1 : bitCount;
    }
    if (totalBits > (dcpU64) ~(dcpU32)0)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *sizeInBits = (dcpU32)totalBits;
    return DCP_OK;
}
