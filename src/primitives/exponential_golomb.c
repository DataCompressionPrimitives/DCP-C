#include "dcp/primitives/exponential_golomb.h"

#include "dcp/primitives/elias_gamma.h"
#include "internal/integer_util.h"

DCP_Status DCP_ExponentialGolombIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value)
{
    dcpU64 quotient;
    dcpU64 remainder;
    DCP_Status status;

    if (value == DCP_NULL || parameter > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_EliasGammaRead(input, &quotient);
    if (status != DCP_OK)
    {
        return status;
    }
    if (parameter == 0)
    {
        *value = quotient;
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, parameter, &remainder);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpCombineShifted(quotient, parameter, remainder, value);
}

DCP_Status DCP_ExponentialGolombIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value)
{
    dcpU64 quotient;
    DCP_Status status;

    if (parameter > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    quotient = parameter == 0 ? value : (value >> parameter);
    status = DCP_EliasGammaWrite(output, quotient);
    if (status != DCP_OK)
    {
        return status;
    }
    if (parameter == 0)
    {
        return DCP_OK;
    }
    return DCP_BitOutputWriteBits64(output, parameter, value);
}

DCP_Status DCP_ExponentialGolombIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits)
{
    dcpU64 quotient;
    dcpU32 gammaSize;
    DCP_Status status;

    if (sizeInBits == DCP_NULL || parameter > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    quotient = parameter == 0 ? value : (value >> parameter);
    status = DCP_EliasGammaSize(quotient, &gammaSize);
    if (status != DCP_OK)
    {
        return status;
    }
    *sizeInBits = gammaSize + parameter;
    return DCP_OK;
}
