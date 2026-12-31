#include "dcp/primitives/integer.h"

#include "internal/integer_util.h"

DCP_Status DCP_IntegerRead(DCP_BitInput *input, dcpU32 sizeInBits, dcpI64 *value)
{
    dcpU8 signBit;
    dcpU64 magnitude;
    DCP_Status status;

    if (value == DCP_NULL || sizeInBits == 0 || sizeInBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBit(input, &signBit);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpReadUnsignedBits(input, sizeInBits - 1, &magnitude);
    if (status != DCP_OK)
    {
        return status;
    }
    if (signBit != 0 && magnitude != 0)
    {
        *value = -(dcpI64)magnitude;
    }
    else
    {
        *value = (dcpI64)magnitude;
    }
    return DCP_OK;
}

DCP_Status DCP_IntegerWrite(DCP_BitOutput *output, dcpU32 sizeInBits, dcpI64 value)
{
    dcpU64 magnitude;
    dcpU64 maximumMagnitude;
    DCP_Status status;

    if (sizeInBits == 0 || sizeInBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value < 0)
    {
        magnitude = (dcpU64)(-(value + 1)) + 1;
    }
    else
    {
        magnitude = (dcpU64)value;
    }
    maximumMagnitude = (((dcpU64)1) << (sizeInBits - 1)) - 1;
    if (magnitude > maximumMagnitude)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBit(output, value < 0 ? (dcpU8)1 : (dcpU8)0);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpWriteUnsignedBits(output, magnitude, sizeInBits - 1);
}
