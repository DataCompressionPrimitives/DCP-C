#include "dcp/codes/varicod.h"

#include "dcp/prim/elias/gamma.h"

DCP_Status DCP_VaricodeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    dcpSize index;
    dcpU8 value;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_EliasGammaWrite(output, (dcpU64)value);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_VaricodeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpSize index;
    dcpU64 value;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < outputLength; index++)
    {
        status = DCP_EliasGammaRead(input, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        if (value > 255u)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)value);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
