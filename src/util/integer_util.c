#include "internal/integer_util.h"

dcpU32 dcpBitLength64(dcpU64 value)
{
    dcpU32 count;

    count = 0;
    while (value != 0)
    {
        count++;
        value >>= 1;
    }
    return count;
}

dcpU32 dcpGolombCeilLog2(dcpU64 divisor)
{
    if (divisor <= 1)
    {
        return 0;
    }
    return dcpBitLength64(divisor - 1);
}

dcpU64 dcpGolombThreshold(dcpU32 bitCount, dcpU64 divisor)
{
    if (bitCount == 0)
    {
        return 0;
    }
    if (bitCount >= 64)
    {
        return (dcpU64)0 - divisor;
    }
    return (((dcpU64)1) << bitCount) - divisor;
}

DCP_Status dcpGolombWriteTruncatedBinary(DCP_BitOutput *output, dcpU64 remainder, dcpU64 divisor)
{
    dcpU32 bitCount;
    dcpU64 threshold;

    bitCount = dcpGolombCeilLog2(divisor);
    if (bitCount == 0)
    {
        return DCP_OK;
    }
    threshold = dcpGolombThreshold(bitCount, divisor);
    if (remainder < threshold)
    {
        return DCP_BitOutputWriteBits64(output, bitCount - 1, remainder);
    }
    return DCP_BitOutputWriteBits64(output, bitCount, remainder + threshold);
}

DCP_Status dcpGolombReadTruncatedBinary(DCP_BitInput *input, dcpU64 divisor, dcpU64 *remainder)
{
    dcpU32 bitCount;
    dcpU64 threshold;
    dcpU64 firstBits;
    dcpU8 extraBit;
    DCP_Status status;

    bitCount = dcpGolombCeilLog2(divisor);
    if (bitCount == 0)
    {
        *remainder = 0;
        return DCP_OK;
    }
    threshold = dcpGolombThreshold(bitCount, divisor);
    if (threshold == 0)
    {
        return DCP_BitInputReadBits64(input, bitCount, remainder);
    }
    status = DCP_BitInputReadBits64(input, bitCount - 1, &firstBits);
    if (status != DCP_OK)
    {
        return status;
    }
    if (firstBits < threshold)
    {
        *remainder = firstBits;
        return DCP_OK;
    }
    status = DCP_BitInputReadBit(input, &extraBit);
    if (status != DCP_OK)
    {
        return status;
    }
    *remainder = ((firstBits << 1) | (dcpU64)extraBit) - threshold;
    return DCP_OK;
}

DCP_Status dcpGolombCombine(dcpU64 quotient, dcpU64 divisor, dcpU64 remainder, dcpU64 *value)
{
    if (divisor == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quotient > (DCP_U64_MAX - remainder) / divisor)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *value = quotient * divisor + remainder;
    return DCP_OK;
}

DCP_Status dcpCombineShifted(dcpU64 quotient, dcpU32 shift, dcpU64 remainder, dcpU64 *value)
{
    if (shift >= 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quotient > (DCP_U64_MAX >> shift))
    {
        return DCP_ERROR_OVERFLOW;
    }
    *value = (quotient << shift) | remainder;
    return DCP_OK;
}

DCP_Status dcpWriteUnsignedBits(DCP_BitOutput *output, dcpU64 value, dcpU32 sizeInBits)
{
    if (sizeInBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sizeInBits < 64 && value > ((((dcpU64)1) << sizeInBits) - 1))
    {
        return DCP_ERROR_OVERFLOW;
    }
    return DCP_BitOutputWriteBits64(output, sizeInBits, value);
}

DCP_Status dcpReadUnsignedBits(DCP_BitInput *input, dcpU32 sizeInBits, dcpU64 *value)
{
    if (sizeInBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_BitInputReadBits64(input, sizeInBits, value);
}
