#include "dcp/primitives/rice.h"

#include "dcp/primitives/unary_integer.h"
#include "internal/integer_util.h"

DCP_Status DCP_RiceIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value)
{
    dcpU32 quotient;
    dcpU64 remainder;
    DCP_Status status;

    if (value == DCP_NULL || parameter > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_UnaryIntegerRead(input, &quotient);
    if (status != DCP_OK)
    {
        return status;
    }
    if (parameter == 0)
    {
        *value = (dcpU64)quotient;
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, parameter, &remainder);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpCombineShifted((dcpU64)quotient, parameter, remainder, value);
}

DCP_Status DCP_RiceIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value)
{
    dcpU64 quotient;
    DCP_Status status;

    if (parameter > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    quotient = parameter == 0 ? value : (value >> parameter);
    if (quotient > DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_UnaryIntegerWrite(output, (dcpU32)quotient);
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

DCP_Status DCP_RiceIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits)
{
    dcpU64 quotient;
    dcpU64 totalBits;

    if (sizeInBits == DCP_NULL || parameter > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    quotient = parameter == 0 ? value : (value >> parameter);
    totalBits = quotient + 1 + parameter;
    if (totalBits > (dcpU64) ~(dcpU32)0)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *sizeInBits = (dcpU32)totalBits;
    return DCP_OK;
}
