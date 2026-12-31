#include "dcp/primitives/boolean.h"

DCP_Status DCP_BooleanRead(DCP_BitInput *input, dcpBool *value)
{
    dcpU8 bit;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBit(input, &bit);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = bit != 0 ? DCP_TRUE : DCP_FALSE;
    return DCP_OK;
}

DCP_Status DCP_BooleanWrite(DCP_BitOutput *output, dcpBool value)
{
    return DCP_BitOutputWriteBit(output, value != 0 ? (dcpU8)1 : (dcpU8)0);
}
