#include "dcp/primitives/adaptive_rice.h"

#include "dcp/primitives/elias_gamma.h"
#include "internal/integer_util.h"

static dcpU32 dcpAdaptiveRiceNextParameter(dcpU32 parameter, dcpU64 quotient)
{
    if (quotient == 0 && parameter > 0)
    {
        return parameter - 1;
    }
    if (quotient >= 7 && parameter < 60)
    {
        return parameter + 1;
    }
    return parameter;
}

DCP_Status DCP_AdaptiveRiceIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value,
                                       dcpU32 *nextParameter)
{
    dcpU64 quotient;
    dcpU64 remainder;
    dcpU64 decodedValue;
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
        decodedValue = quotient;
    }
    else
    {
        status = DCP_BitInputReadBits64(input, parameter, &remainder);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpCombineShifted(quotient, parameter, remainder, &decodedValue);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    *value = decodedValue;
    if (nextParameter != DCP_NULL)
    {
        *nextParameter = dcpAdaptiveRiceNextParameter(parameter, quotient);
    }
    return DCP_OK;
}

DCP_Status DCP_AdaptiveRiceIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value,
                                        dcpU32 *nextParameter)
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
    if (parameter > 0)
    {
        status = DCP_BitOutputWriteBits64(output, parameter, value);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (nextParameter != DCP_NULL)
    {
        *nextParameter = dcpAdaptiveRiceNextParameter(parameter, quotient);
    }
    return DCP_OK;
}

DCP_Status DCP_AdaptiveRiceIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits)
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
