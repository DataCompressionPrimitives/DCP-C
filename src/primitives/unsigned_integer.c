#include "dcp/primitives/unsigned_integer.h"

#include "internal/integer_util.h"

DCP_Status DCP_UnsignedIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits, dcpU64 *value)
{
    if (value == DCP_NULL || sizeInBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpReadUnsignedBits(input, sizeInBits, value);
}

DCP_Status DCP_UnsignedIntegerWrite(DCP_BitOutput *output, dcpU32 sizeInBits, dcpU64 value)
{
    if (sizeInBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpWriteUnsignedBits(output, value, sizeInBits);
}
