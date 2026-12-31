#include "dcp/prim/boldi.h"

#include "dcp/prim/elias/gamma.h"
#include "internal/intutil.h"

static DCP_Status dcpBoldiReadBits(DCP_BitInput *input, dcpU32 count, dcpU64 *value)
{
    dcpU64 highBits;
    dcpU64 lowBits;
    DCP_Status status;

    if (count <= 64)
    {
        return DCP_BitInputReadBits64(input, count, value);
    }
    status = DCP_BitInputReadBits64(input, count - 64, &highBits);
    if (status != DCP_OK)
    {
        return status;
    }
    if (highBits != 0)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitInputReadBits64(input, 64, &lowBits);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = lowBits;
    return DCP_OK;
}

static DCP_Status dcpBoldiWriteBits(DCP_BitOutput *output, dcpU32 count, dcpU64 value)
{
    dcpU32 index;
    DCP_Status status;

    if (count <= 64)
    {
        return DCP_BitOutputWriteBits64(output, count, value);
    }
    for (index = count - 64; index > 0; index--)
    {
        status = DCP_BitOutputWriteBit(output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBits64(output, 64, value);
}

DCP_Status DCP_BoldiVignaRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value)
{
    dcpU64 threshold;
    dcpU64 firstBits;
    dcpU64 remainder;
    dcpU64 extraBit;
    dcpU64 doubled;
    dcpU32 h;
    dcpU32 hk;
    dcpU32 bitCount;
    dcpU8 bit;
    DCP_Status status;

    if (value == DCP_NULL || parameter < 1 || parameter > 15)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (parameter == 1)
    {
        return DCP_EliasGammaRead(input, value);
    }
    h = 0;
    for (;;)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        if (bit != 0)
        {
            break;
        }
        h++;
        if (h > 64)
        {
            return DCP_ERROR_OVERFLOW;
        }
    }
    hk = h * parameter;
    if (hk > 63)
    {
        return DCP_ERROR_OVERFLOW;
    }
    threshold = ((dcpU64)1) << hk;
    bitCount = hk + parameter;
    status = dcpBoldiReadBits(input, bitCount - 1, &firstBits);
    if (status != DCP_OK)
    {
        return status;
    }
    if (firstBits < threshold)
    {
        remainder = firstBits;
    }
    else
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        extraBit = (dcpU64)bit;
        if (firstBits > (DCP_U64_MAX - extraBit) / 2)
        {
            return DCP_ERROR_OVERFLOW;
        }
        doubled = (firstBits << 1) | extraBit;
        if (doubled < threshold)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        remainder = doubled - threshold;
    }
    if (threshold > DCP_U64_MAX - remainder)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *value = threshold + remainder - 1;
    return DCP_OK;
}

DCP_Status DCP_BoldiVignaWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value)
{
    dcpU64 shiftedValue;
    dcpU64 threshold;
    dcpU64 remainder;
    dcpU32 floorLog2;
    dcpU32 h;
    dcpU32 hk;
    dcpU32 bitCount;
    dcpU32 prefixIndex;
    DCP_Status status;

    if (parameter < 1 || parameter > 15)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (parameter == 1)
    {
        return DCP_EliasGammaWrite(output, value);
    }
    if (value == DCP_U64_MAX)
    {
        return DCP_ERROR_OVERFLOW;
    }
    shiftedValue = value + 1;
    floorLog2 = dcpBitLength64(shiftedValue) - 1;
    h = floorLog2 / parameter;
    hk = h * parameter;
    bitCount = hk + parameter;
    threshold = ((dcpU64)1) << hk;
    remainder = shiftedValue - threshold;
    for (prefixIndex = 0; prefixIndex < h; prefixIndex++)
    {
        status = DCP_BitOutputWriteBit(output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    status = DCP_BitOutputWriteBit(output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    if (remainder < threshold)
    {
        return dcpBoldiWriteBits(output, bitCount - 1, remainder);
    }
    return dcpBoldiWriteBits(output, bitCount, remainder + threshold);
}

DCP_Status DCP_BoldiVignaSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits)
{
    dcpU64 shiftedValue;
    dcpU64 threshold;
    dcpU64 remainder;
    dcpU32 floorLog2;
    dcpU32 h;
    dcpU32 hk;
    dcpU32 bitCount;

    if (sizeInBits == DCP_NULL || parameter < 1 || parameter > 15)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (parameter == 1)
    {
        return DCP_EliasGammaSize(value, sizeInBits);
    }
    if (value == DCP_U64_MAX)
    {
        return DCP_ERROR_OVERFLOW;
    }
    shiftedValue = value + 1;
    floorLog2 = dcpBitLength64(shiftedValue) - 1;
    h = floorLog2 / parameter;
    hk = h * parameter;
    bitCount = hk + parameter;
    threshold = ((dcpU64)1) << hk;
    remainder = shiftedValue - threshold;
    if (remainder < threshold)
    {
        *sizeInBits = h + 1 + bitCount - 1;
    }
    else
    {
        *sizeInBits = h + 1 + bitCount;
    }
    return DCP_OK;
}
