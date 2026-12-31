#include "dcp/prim/bigint.h"

#include "internal/bigutil.h"

#include <string.h>

struct DCP_BigInteger
{
    const DCP_Allocator *allocator;
    dcpBigNat magnitude;
    dcpBool isNegative;
    dcpU32 sizeInBits;
};

static const DCP_Allocator *dcpBigIntegerSelectAllocator(const DCP_Allocator *allocator)
{
    if (allocator == DCP_NULL)
    {
        return DCP_DefaultAllocator();
    }
    if (allocator->allocate == DCP_NULL || allocator->deallocate == DCP_NULL)
    {
        return DCP_NULL;
    }
    return allocator;
}

static DCP_Status dcpBigIntegerAllocate(const DCP_Allocator *selected, DCP_BigInteger **out)
{
    DCP_BigInteger *value;

    value = (DCP_BigInteger *)DCP_AllocatorAllocate(selected, sizeof(DCP_BigInteger));
    if (value == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    value->allocator = selected;
    dcpBigNatInit(&value->magnitude);
    value->isNegative = DCP_FALSE;
    value->sizeInBits = 0;
    *out = value;
    return DCP_OK;
}

DCP_Status DCP_BigIntegerCreate(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                dcpU32 sizeInBits)
{
    const DCP_Allocator *selected;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (sizeInBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpBigIntegerSelectAllocator(allocator);
    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigIntegerAllocate(selected, out);
    if (status != DCP_OK)
    {
        return status;
    }
    (*out)->sizeInBits = sizeInBits;
    return DCP_OK;
}

DCP_Status DCP_BigIntegerCreateFromI64(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                       dcpI64 value, dcpU32 sizeInBits)
{
    DCP_BigInteger *result;
    dcpU64 magnitude;
    dcpBool negative;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    negative = value < 0 ? DCP_TRUE : DCP_FALSE;
    if (negative)
    {
        magnitude = (dcpU64)(-(value + 1)) + (dcpU64)1;
    }
    else
    {
        magnitude = (dcpU64)value;
    }
    status = DCP_BigIntegerCreate(&result, allocator, sizeInBits);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBigNatSetU64(result->allocator, &result->magnitude, magnitude);
    if (status != DCP_OK)
    {
        DCP_BigIntegerDestroy(result);
        return status;
    }
    if (dcpBigNatBitLength(&result->magnitude) > sizeInBits - 1)
    {
        DCP_BigIntegerDestroy(result);
        return DCP_ERROR_OVERFLOW;
    }
    if (!dcpBigNatIsZero(&result->magnitude))
    {
        result->isNegative = negative;
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BigIntegerCreateFromString(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                          const char *value, dcpU32 sizeInBits)
{
    DCP_BigInteger *result;
    const char *digits;
    dcpSize length;
    dcpBool negative;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    digits = value;
    negative = DCP_FALSE;
    if (digits[0] == '+')
    {
        digits++;
    }
    else if (digits[0] == '-')
    {
        negative = DCP_TRUE;
        digits++;
    }
    length = (dcpSize)strlen(digits);
    if (length == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BigIntegerCreate(&result, allocator, sizeInBits);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBigNatFromDecimal(result->allocator, &result->magnitude, digits, length);
    if (status != DCP_OK)
    {
        DCP_BigIntegerDestroy(result);
        return status;
    }
    if (dcpBigNatBitLength(&result->magnitude) > sizeInBits - 1)
    {
        DCP_BigIntegerDestroy(result);
        return DCP_ERROR_OVERFLOW;
    }
    if (!dcpBigNatIsZero(&result->magnitude))
    {
        result->isNegative = negative;
    }
    *out = result;
    return DCP_OK;
}

void DCP_BigIntegerDestroy(DCP_BigInteger *value)
{
    const DCP_Allocator *allocator;

    if (value == DCP_NULL)
    {
        return;
    }
    allocator = value->allocator;
    dcpBigNatFree(allocator, &value->magnitude);
    DCP_AllocatorDeallocate(allocator, value);
}

dcpU32 DCP_BigIntegerSizeInBits(const DCP_BigInteger *value)
{
    return value == DCP_NULL ? (dcpU32)0 : value->sizeInBits;
}

dcpU32 DCP_BigIntegerMagnitudeBitLength(const DCP_BigInteger *value)
{
    return value == DCP_NULL ? (dcpU32)0 : dcpBigNatBitLength(&value->magnitude);
}

dcpBool DCP_BigIntegerIsZero(const DCP_BigInteger *value)
{
    return value == DCP_NULL ? DCP_TRUE : dcpBigNatIsZero(&value->magnitude);
}

dcpBool DCP_BigIntegerIsNegative(const DCP_BigInteger *value)
{
    if (value == DCP_NULL || value->isNegative == 0)
    {
        return DCP_FALSE;
    }
    return DCP_TRUE;
}

dcpBool DCP_BigIntegerEquals(const DCP_BigInteger *left, const DCP_BigInteger *right)
{
    if (left == DCP_NULL || right == DCP_NULL)
    {
        return DCP_FALSE;
    }
    if (left->isNegative != right->isNegative)
    {
        return DCP_FALSE;
    }
    if (dcpBigNatCompare(&left->magnitude, &right->magnitude) == 0)
    {
        return DCP_TRUE;
    }
    return DCP_FALSE;
}

DCP_Status DCP_BigIntegerToI64(const DCP_BigInteger *value, dcpI64 *out)
{
    dcpU64 magnitude;
    dcpU64 maximumMagnitude;
    DCP_Status status;

    if (value == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigNatToU64(&value->magnitude, &magnitude);
    if (status != DCP_OK)
    {
        return status;
    }
    if (!value->isNegative)
    {
        if (magnitude > (dcpU64)DCP_I64_MAX)
        {
            return DCP_ERROR_OVERFLOW;
        }
        *out = (dcpI64)magnitude;
        return DCP_OK;
    }
    maximumMagnitude = (dcpU64)DCP_I64_MAX + (dcpU64)1;
    if (magnitude > maximumMagnitude)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (magnitude == maximumMagnitude)
    {
        *out = DCP_I64_MIN;
    }
    else
    {
        *out = -(dcpI64)magnitude;
    }
    return DCP_OK;
}

DCP_Status DCP_BigIntegerToString(const DCP_BigInteger *value, char *buffer, dcpSize capacity,
                                  dcpSize *length)
{
    DCP_Status status;
    dcpSize digitsLength;

    if (value == DCP_NULL || buffer == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigNatFormatDecimal(&value->magnitude, value->allocator, buffer, capacity, length);
    if (!value->isNegative)
    {
        return status;
    }
    if (status == DCP_ERROR_BUFFER_TOO_SMALL)
    {
        *length = *length + 1;
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (status != DCP_OK)
    {
        return status;
    }
    digitsLength = *length;
    if (capacity < digitsLength + 2)
    {
        *length = digitsLength + 1;
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    memmove(buffer + 1, buffer, digitsLength + 1);
    buffer[0] = '-';
    *length = digitsLength + 1;
    return DCP_OK;
}

DCP_Status DCP_BigIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits,
                              const DCP_Allocator *allocator, DCP_BigInteger **out)
{
    const DCP_Allocator *selected;
    DCP_BigInteger *result;
    DCP_Status status;

    if (input == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (sizeInBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpBigIntegerSelectAllocator(allocator);
    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigIntegerAllocate(selected, &result);
    if (status != DCP_OK)
    {
        return status;
    }
    result->sizeInBits = sizeInBits;
    status = dcpBigNatReadSignedBits(input, sizeInBits, selected, &result->magnitude,
                                     &result->isNegative);
    if (status != DCP_OK)
    {
        DCP_BigIntegerDestroy(result);
        return status;
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BigIntegerWrite(DCP_BitOutput *output, const DCP_BigInteger *value)
{
    if (output == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpBigNatWriteSignedBits(output, &value->magnitude, value->isNegative,
                                    value->sizeInBits);
}
