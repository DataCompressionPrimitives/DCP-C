#include "dcp/util/crc.h"

struct DCP_Crc
{
    const DCP_Allocator *allocator;
    dcpU32 width;
    dcpU64 polynomial;
    dcpU64 initialValue;
    dcpBool reflectInput;
    dcpBool reflectOutput;
    dcpU64 xorOut;
    dcpU64 mask;
};

static dcpU64 dcpCrcReverse(dcpU64 value, dcpU32 bits)
{
    dcpU64 result;
    dcpU32 index;

    result = 0;
    for (index = 0; index < bits; index++)
    {
        result = (result << 1) | ((value >> index) & (dcpU64)1);
    }
    return result;
}

DCP_Status DCP_CrcCreate(DCP_Crc **out, dcpU32 width, dcpU64 polynomial, dcpU64 initialValue,
                         dcpBool reflectInput, dcpBool reflectOutput, dcpU64 xorOut,
                         const DCP_Allocator *allocator)
{
    dcpU64 mask;
    dcpU64 implicitTopBit;
    dcpU64 highBits;
    dcpU64 storedPolynomial;
    const DCP_Allocator *selected;
    DCP_Crc *crc;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (width < 1 || width > 32)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    mask = width == 32 ? (dcpU64)0xFFFFFFFFU : ((((dcpU64)1) << width) - (dcpU64)1);
    implicitTopBit = ((dcpU64)1) << width;
    highBits = polynomial & ~mask;
    if (highBits != (dcpU64)0 && highBits != implicitTopBit)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    storedPolynomial = polynomial & mask;
    if (storedPolynomial == (dcpU64)0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((initialValue & ~mask) != (dcpU64)0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((xorOut & ~mask) != (dcpU64)0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    crc = (DCP_Crc *)DCP_AllocatorAllocate(selected, sizeof(DCP_Crc));
    if (crc == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    crc->allocator = selected;
    crc->width = width;
    crc->polynomial = storedPolynomial;
    crc->initialValue = initialValue;
    crc->reflectInput = reflectInput != 0 ? DCP_TRUE : DCP_FALSE;
    crc->reflectOutput = reflectOutput != 0 ? DCP_TRUE : DCP_FALSE;
    crc->xorOut = xorOut;
    crc->mask = mask;
    *out = crc;
    return DCP_OK;
}

DCP_Status DCP_CrcCreateCrc32(DCP_Crc **out, const DCP_Allocator *allocator)
{
    return DCP_CrcCreate(out, 32, (dcpU64)0x04C11DB7U, (dcpU64)0xFFFFFFFFU, DCP_TRUE, DCP_TRUE,
                         (dcpU64)0xFFFFFFFFU, allocator);
}

DCP_Status DCP_CrcCreateFt8(DCP_Crc **out, const DCP_Allocator *allocator)
{
    return DCP_CrcCreate(out, 14, (dcpU64)0x6757U, (dcpU64)0, DCP_FALSE, DCP_FALSE, (dcpU64)0,
                         allocator);
}

void DCP_CrcDestroy(DCP_Crc *crc)
{
    if (crc == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(crc->allocator, crc);
}

dcpU32 DCP_CrcWidth(const DCP_Crc *crc)
{
    return crc == DCP_NULL ? 0 : crc->width;
}

dcpU64 DCP_CrcPolynomial(const DCP_Crc *crc)
{
    return crc == DCP_NULL ? 0 : crc->polynomial;
}

dcpU64 DCP_CrcInitialValue(const DCP_Crc *crc)
{
    return crc == DCP_NULL ? 0 : crc->initialValue;
}

dcpBool DCP_CrcReflectInput(const DCP_Crc *crc)
{
    return crc == DCP_NULL ? DCP_FALSE : crc->reflectInput;
}

dcpBool DCP_CrcReflectOutput(const DCP_Crc *crc)
{
    return crc == DCP_NULL ? DCP_FALSE : crc->reflectOutput;
}

dcpU64 DCP_CrcXorOut(const DCP_Crc *crc)
{
    return crc == DCP_NULL ? 0 : crc->xorOut;
}

DCP_Status DCP_CrcCompute(const DCP_Crc *crc, const dcpU8 *data, dcpSize length, dcpU64 *result)
{
    dcpU64 value;
    dcpU64 current;
    dcpU64 inputBit;
    dcpU64 topBit;
    dcpSize index;
    dcpU32 bit;

    if (crc == DCP_NULL || result == DCP_NULL || (data == DCP_NULL && length != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    value = crc->initialValue;
    for (index = 0; index < length; index++)
    {
        current = (dcpU64)data[index];
        if (crc->reflectInput != 0)
        {
            current = dcpCrcReverse(current, 8);
        }
        for (bit = 8; bit > 0; bit--)
        {
            inputBit = (current >> (bit - 1)) & (dcpU64)1;
            topBit = (value >> (crc->width - 1)) & (dcpU64)1;
            value = (value << 1) & crc->mask;
            if ((topBit ^ inputBit) != 0)
            {
                value ^= crc->polynomial;
            }
        }
    }
    if (crc->reflectOutput != 0)
    {
        value = dcpCrcReverse(value, crc->width);
    }
    *result = (value ^ crc->xorOut) & crc->mask;
    return DCP_OK;
}

DCP_Status DCP_CrcComputeBits(const DCP_Crc *crc, const dcpU8 *data, dcpSize length,
                              dcpU64 bitLength, dcpU64 *result)
{
    dcpU64 value;
    dcpU64 maximumBits;
    dcpU64 inputBit;
    dcpU64 topBit;
    dcpU64 bitIndex;
    dcpSize byteIndex;
    dcpU32 bitInByte;

    if (crc == DCP_NULL || result == DCP_NULL ||
        (data == DCP_NULL && (length != 0 || bitLength != 0)))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length > (dcpSize)(DCP_U64_MAX / 8))
    {
        return DCP_ERROR_OVERFLOW;
    }
    maximumBits = (dcpU64)length * 8;
    if (bitLength > maximumBits)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    value = crc->initialValue;
    for (bitIndex = 0; bitIndex < bitLength; bitIndex++)
    {
        byteIndex = (dcpSize)(bitIndex / 8);
        bitInByte = (dcpU32)(7 - (bitIndex % 8));
        inputBit = ((dcpU64)data[byteIndex] >> bitInByte) & (dcpU64)1;
        topBit = (value >> (crc->width - 1)) & (dcpU64)1;
        value = (value << 1) & crc->mask;
        if ((topBit ^ inputBit) != 0)
        {
            value ^= crc->polynomial;
        }
    }
    *result = (value ^ crc->xorOut) & crc->mask;
    return DCP_OK;
}
