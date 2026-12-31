#include "dcp/primitives/unary_integer.h"

DCP_Status DCP_UnaryIntegerRead(DCP_BitInput *input, dcpU32 *value)
{
    dcpU32 count;
    dcpU8 bit;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    count = 0;
    for (;;)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        if (bit == 0)
        {
            *value = count;
            return DCP_OK;
        }
        if (count >= DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE)
        {
            return DCP_ERROR_OVERFLOW;
        }
        count++;
    }
}

DCP_Status DCP_UnaryIntegerWrite(DCP_BitOutput *output, dcpU32 value)
{
    dcpU32 index;
    DCP_Status status;

    if (value > DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE)
    {
        return DCP_ERROR_OVERFLOW;
    }
    for (index = 0; index < value; index++)
    {
        status = DCP_BitOutputWriteBit(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBit(output, 0);
}

DCP_Status DCP_UnaryIntegerSize(dcpU32 value, dcpU32 *sizeInBits)
{
    if (sizeInBits == DCP_NULL || value > DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE)
    {
        return value > DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE ? DCP_ERROR_OVERFLOW
                                                                  : DCP_ERROR_INVALID_ARGUMENT;
    }
    *sizeInBits = value + 1;
    return DCP_OK;
}
