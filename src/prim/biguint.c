#include "dcp/prim/biguint.h"

#include "internal/bigutil.h"

#include <string.h>

struct DCP_BigUnsignedInteger
{
    const DCP_Allocator *allocator;
    dcpBigNat value;
    dcpU32 sizeInBits;
};

static const DCP_Allocator *dcpBigUnsignedSelectAllocator(const DCP_Allocator *allocator)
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

void dcpBigNatInit(dcpBigNat *value)
{
    value->limbs = DCP_NULL;
    value->count = 0;
    value->capacity = 0;
}

void dcpBigNatFree(const DCP_Allocator *allocator, dcpBigNat *value)
{
    if (value == DCP_NULL)
    {
        return;
    }
    if (value->limbs != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, value->limbs);
    }
    value->limbs = DCP_NULL;
    value->count = 0;
    value->capacity = 0;
}

static void dcpBigNatNormalize(dcpBigNat *value)
{
    while (value->count > 0 && value->limbs[value->count - 1] == 0)
    {
        value->count--;
    }
}

static DCP_Status dcpBigNatReserve(const DCP_Allocator *allocator, dcpBigNat *value,
                                   dcpSize required)
{
    dcpSize newCapacity;
    dcpSize maximumLimbs;
    dcpSize index;
    dcpU32 *next;

    if (required <= value->capacity)
    {
        return DCP_OK;
    }
    maximumLimbs = ((dcpSize)-1) / sizeof(dcpU32);
    if (required > maximumLimbs)
    {
        return DCP_ERROR_OVERFLOW;
    }
    newCapacity = value->capacity == 0 ? (dcpSize)4 : value->capacity;
    while (newCapacity < required)
    {
        if (newCapacity > maximumLimbs / 2)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    next = (dcpU32 *)DCP_AllocatorAllocate(allocator, newCapacity * sizeof(dcpU32));
    if (next == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < value->count; index++)
    {
        next[index] = value->limbs[index];
    }
    if (value->limbs != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, value->limbs);
    }
    value->limbs = next;
    value->capacity = newCapacity;
    return DCP_OK;
}

DCP_Status dcpBigNatCopy(const DCP_Allocator *allocator, dcpBigNat *destination,
                         const dcpBigNat *source)
{
    dcpSize index;
    DCP_Status status;

    if (allocator == DCP_NULL || destination == DCP_NULL || source == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (destination == source)
    {
        return DCP_OK;
    }
    dcpBigNatFree(allocator, destination);
    dcpBigNatInit(destination);
    if (source->count == 0)
    {
        return DCP_OK;
    }
    status = dcpBigNatReserve(allocator, destination, source->count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < source->count; index++)
    {
        destination->limbs[index] = source->limbs[index];
    }
    destination->count = source->count;
    return DCP_OK;
}

DCP_Status dcpBigNatSetU64(const DCP_Allocator *allocator, dcpBigNat *value, dcpU64 input)
{
    dcpU32 low;
    dcpU32 high;
    DCP_Status status;

    if (allocator == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    value->count = 0;
    if (input == 0)
    {
        return DCP_OK;
    }
    low = (dcpU32)(input & (dcpU64)0xFFFFFFFFUL);
    high = (dcpU32)(input >> 32);
    if (high == 0)
    {
        status = dcpBigNatReserve(allocator, value, 1);
        if (status != DCP_OK)
        {
            return status;
        }
        value->limbs[0] = low;
        value->count = 1;
        return DCP_OK;
    }
    status = dcpBigNatReserve(allocator, value, 2);
    if (status != DCP_OK)
    {
        return status;
    }
    value->limbs[0] = low;
    value->limbs[1] = high;
    value->count = 2;
    return DCP_OK;
}

dcpBool dcpBigNatIsZero(const dcpBigNat *value)
{
    return value->count == 0 ? DCP_TRUE : DCP_FALSE;
}

int dcpBigNatCompare(const dcpBigNat *left, const dcpBigNat *right)
{
    dcpSize index;

    if (left->count != right->count)
    {
        return left->count < right->count ? -1 : 1;
    }
    for (index = left->count; index > 0; index--)
    {
        if (left->limbs[index - 1] != right->limbs[index - 1])
        {
            return left->limbs[index - 1] < right->limbs[index - 1] ? -1 : 1;
        }
    }
    return 0;
}

DCP_Status dcpBigNatMulAddSmall(const DCP_Allocator *allocator, dcpBigNat *value, dcpU32 multiplier,
                                dcpU32 addend)
{
    dcpSize index;
    dcpU64 carry;
    dcpU64 product;
    DCP_Status status;

    if (allocator == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    carry = (dcpU64)addend;
    for (index = 0; index < value->count; index++)
    {
        product = (dcpU64)value->limbs[index] * (dcpU64)multiplier + carry;
        value->limbs[index] = (dcpU32)(product & (dcpU64)0xFFFFFFFFUL);
        carry = product >> 32;
    }
    while (carry != 0)
    {
        status = dcpBigNatReserve(allocator, value, value->count + 1);
        if (status != DCP_OK)
        {
            return status;
        }
        value->limbs[value->count] = (dcpU32)(carry & (dcpU64)0xFFFFFFFFUL);
        value->count++;
        carry >>= 32;
    }
    dcpBigNatNormalize(value);
    return DCP_OK;
}

DCP_Status dcpBigNatFromDecimal(const DCP_Allocator *allocator, dcpBigNat *value,
                                const char *digits, dcpSize length)
{
    dcpSize index;
    DCP_Status status;

    if (allocator == DCP_NULL || value == DCP_NULL || digits == DCP_NULL || length == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < length; index++)
    {
        if (digits[index] < '0' || digits[index] > '9')
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    value->count = 0;
    for (index = 0; index < length; index++)
    {
        status = dcpBigNatMulAddSmall(allocator, value, 10, (dcpU32)(digits[index] - '0'));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

dcpU32 dcpBigNatDivSmall(dcpBigNat *value, dcpU32 divisor)
{
    dcpSize index;
    dcpU64 remainder;
    dcpU64 current;

    if (value == DCP_NULL || divisor == 0)
    {
        return 0;
    }
    remainder = 0;
    for (index = value->count; index > 0; index--)
    {
        current = (remainder << 32) | (dcpU64)value->limbs[index - 1];
        value->limbs[index - 1] = (dcpU32)(current / (dcpU64)divisor);
        remainder = current % (dcpU64)divisor;
    }
    dcpBigNatNormalize(value);
    return (dcpU32)remainder;
}

dcpU32 dcpBigNatBitLength(const dcpBigNat *value)
{
    dcpU32 top;
    dcpU32 topBits;
    dcpU64 total;

    if (value->count == 0)
    {
        return 0;
    }
    top = value->limbs[value->count - 1];
    topBits = 0;
    while (top != 0)
    {
        top >>= 1;
        topBits++;
    }
    total = (dcpU64)(value->count - 1) * (dcpU64)32 + (dcpU64)topBits;
    if (total > (dcpU64)((dcpU32)0xFFFFFFFFUL))
    {
        return 0;
    }
    return (dcpU32)total;
}

dcpBool dcpBigNatGetBit(const dcpBigNat *value, dcpU32 bitIndex)
{
    dcpSize limbIndex;
    dcpU32 bitOffset;

    limbIndex = (dcpSize)(bitIndex >> 5);
    if (limbIndex >= value->count)
    {
        return DCP_FALSE;
    }
    bitOffset = bitIndex & 31U;
    if (((value->limbs[limbIndex] >> bitOffset) & 1U) != 0)
    {
        return DCP_TRUE;
    }
    return DCP_FALSE;
}

DCP_Status dcpBigNatToU64(const dcpBigNat *value, dcpU64 *out)
{
    if (value == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value->count == 0)
    {
        *out = 0;
        return DCP_OK;
    }
    if (value->count == 1)
    {
        *out = (dcpU64)value->limbs[0];
        return DCP_OK;
    }
    if (value->count == 2)
    {
        *out = (dcpU64)value->limbs[0] | ((dcpU64)value->limbs[1] << 32);
        return DCP_OK;
    }
    return DCP_ERROR_OVERFLOW;
}

DCP_Status dcpBigNatFormatDecimal(const dcpBigNat *value, const DCP_Allocator *allocator,
                                  char *buffer, dcpSize capacity, dcpSize *length)
{
    dcpBigNat temp;
    dcpBigNat second;
    dcpSize digits;
    dcpSize index;
    dcpU32 remainder;
    DCP_Status status;

    if (value == DCP_NULL || allocator == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *length = 0;
    dcpBigNatInit(&temp);
    status = dcpBigNatCopy(allocator, &temp, value);
    if (status != DCP_OK)
    {
        return status;
    }
    if (dcpBigNatIsZero(&temp))
    {
        digits = 1;
    }
    else
    {
        digits = 0;
        while (!dcpBigNatIsZero(&temp))
        {
            if (digits == (dcpSize)-1)
            {
                dcpBigNatFree(allocator, &temp);
                return DCP_ERROR_OVERFLOW;
            }
            dcpBigNatDivSmall(&temp, 10);
            digits++;
        }
    }
    *length = digits;
    if (buffer == DCP_NULL || capacity < digits + 1)
    {
        dcpBigNatFree(allocator, &temp);
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    dcpBigNatFree(allocator, &temp);
    dcpBigNatInit(&second);
    status = dcpBigNatCopy(allocator, &second, value);
    if (status != DCP_OK)
    {
        return status;
    }
    if (dcpBigNatIsZero(&second))
    {
        buffer[0] = '0';
    }
    else
    {
        index = digits;
        while (!dcpBigNatIsZero(&second))
        {
            remainder = dcpBigNatDivSmall(&second, 10);
            index--;
            buffer[index] = (char)('0' + (int)remainder);
        }
    }
    buffer[digits] = '\0';
    dcpBigNatFree(allocator, &second);
    return DCP_OK;
}

static DCP_Status dcpBigNatAppendBits(const DCP_Allocator *allocator, dcpBigNat *value,
                                      dcpU32 bitCount, dcpU32 bits)
{
    dcpSize index;
    dcpSize oldCount;
    dcpU32 carry;
    dcpU32 current;
    dcpU32 shifted;
    DCP_Status status;

    if (bitCount == 0)
    {
        return DCP_OK;
    }
    oldCount = value->count;
    status = dcpBigNatReserve(allocator, value, oldCount + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    if (bitCount == 32)
    {
        if (oldCount == 0)
        {
            if (bits != 0)
            {
                value->limbs[0] = bits;
                value->count = 1;
            }
            return DCP_OK;
        }
        for (index = oldCount; index > 0; index--)
        {
            value->limbs[index] = value->limbs[index - 1];
        }
        value->limbs[0] = bits;
        value->count = oldCount + 1;
        return DCP_OK;
    }
    carry = bits;
    for (index = 0; index < oldCount; index++)
    {
        current = value->limbs[index];
        shifted = (dcpU32)(current << bitCount);
        value->limbs[index] = shifted | carry;
        carry = (dcpU32)(current >> (32 - bitCount));
    }
    if (carry != 0)
    {
        value->limbs[oldCount] = carry;
        value->count = oldCount + 1;
    }
    else if (oldCount == 0 && bits != 0)
    {
        value->limbs[0] = bits;
        value->count = 1;
    }
    return DCP_OK;
}

DCP_Status dcpBigNatReadBits(DCP_BitInput *input, dcpU32 bitCount, const DCP_Allocator *allocator,
                             dcpBigNat *out)
{
    dcpU32 remaining;
    dcpU32 chunk;
    dcpU64 bits;
    DCP_Status status;

    if (input == DCP_NULL || allocator == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    out->count = 0;
    remaining = bitCount;
    while (remaining > 0)
    {
        chunk = remaining > 32 ? 32 : remaining;
        status = DCP_BitInputReadBits64(input, chunk, &bits);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpBigNatAppendBits(allocator, out, chunk, (dcpU32)bits);
        if (status != DCP_OK)
        {
            return status;
        }
        remaining -= chunk;
    }
    return DCP_OK;
}

DCP_Status dcpBigNatWriteBits(DCP_BitOutput *output, const dcpBigNat *value, dcpU32 bitCount)
{
    dcpU32 index;
    dcpU8 bit;
    DCP_Status status;

    if (output == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dcpBigNatBitLength(value) > bitCount)
    {
        return DCP_ERROR_OVERFLOW;
    }
    for (index = bitCount; index > 0; index--)
    {
        bit = dcpBigNatGetBit(value, index - 1) ? (dcpU8)1 : (dcpU8)0;
        status = DCP_BitOutputWriteBit(output, bit);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status dcpBigNatReadSignedBits(DCP_BitInput *input, dcpU32 totalBits,
                                   const DCP_Allocator *allocator, dcpBigNat *magnitude,
                                   dcpBool *isNegative)
{
    dcpU8 signBit;
    DCP_Status status;

    if (input == DCP_NULL || allocator == DCP_NULL || magnitude == DCP_NULL ||
        isNegative == DCP_NULL || totalBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBit(input, &signBit);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBigNatReadBits(input, totalBits - 1, allocator, magnitude);
    if (status != DCP_OK)
    {
        return status;
    }
    if (signBit != 0 && !dcpBigNatIsZero(magnitude))
    {
        *isNegative = DCP_TRUE;
    }
    else
    {
        *isNegative = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status dcpBigNatWriteSignedBits(DCP_BitOutput *output, const dcpBigNat *magnitude,
                                    dcpBool isNegative, dcpU32 totalBits)
{
    dcpU8 signBit;
    DCP_Status status;

    if (output == DCP_NULL || magnitude == DCP_NULL || totalBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dcpBigNatBitLength(magnitude) > totalBits - 1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    signBit = (isNegative != 0 && !dcpBigNatIsZero(magnitude)) ? (dcpU8)1 : (dcpU8)0;
    status = DCP_BitOutputWriteBit(output, signBit);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpBigNatWriteBits(output, magnitude, totalBits - 1);
}

static DCP_Status dcpBigUnsignedAllocate(const DCP_Allocator *selected,
                                         DCP_BigUnsignedInteger **out)
{
    DCP_BigUnsignedInteger *value;

    value =
        (DCP_BigUnsignedInteger *)DCP_AllocatorAllocate(selected, sizeof(DCP_BigUnsignedInteger));
    if (value == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    value->allocator = selected;
    dcpBigNatInit(&value->value);
    value->sizeInBits = 0;
    *out = value;
    return DCP_OK;
}

DCP_Status DCP_BigUnsignedIntegerCreate(DCP_BigUnsignedInteger **out,
                                        const DCP_Allocator *allocator, dcpU32 sizeInBits)
{
    const DCP_Allocator *selected;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = dcpBigUnsignedSelectAllocator(allocator);
    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigUnsignedAllocate(selected, out);
    if (status != DCP_OK)
    {
        return status;
    }
    (*out)->sizeInBits = sizeInBits;
    return DCP_OK;
}

DCP_Status DCP_BigUnsignedIntegerCreateFromU64(DCP_BigUnsignedInteger **out,
                                               const DCP_Allocator *allocator, dcpU64 value,
                                               dcpU32 sizeInBits)
{
    DCP_BigUnsignedInteger *result;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_BigUnsignedIntegerCreate(&result, allocator, sizeInBits);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBigNatSetU64(result->allocator, &result->value, value);
    if (status != DCP_OK)
    {
        DCP_BigUnsignedIntegerDestroy(result);
        return status;
    }
    if (dcpBigNatBitLength(&result->value) > sizeInBits)
    {
        DCP_BigUnsignedIntegerDestroy(result);
        return DCP_ERROR_OVERFLOW;
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BigUnsignedIntegerCreateFromString(DCP_BigUnsignedInteger **out,
                                                  const DCP_Allocator *allocator, const char *value,
                                                  dcpU32 sizeInBits)
{
    DCP_BigUnsignedInteger *result;
    const char *digits;
    dcpSize length;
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
    if (digits[0] == '+')
    {
        digits++;
    }
    else if (digits[0] == '-')
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    length = (dcpSize)strlen(digits);
    if (length == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BigUnsignedIntegerCreate(&result, allocator, sizeInBits);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBigNatFromDecimal(result->allocator, &result->value, digits, length);
    if (status != DCP_OK)
    {
        DCP_BigUnsignedIntegerDestroy(result);
        return status;
    }
    if (dcpBigNatBitLength(&result->value) > sizeInBits)
    {
        DCP_BigUnsignedIntegerDestroy(result);
        return DCP_ERROR_OVERFLOW;
    }
    *out = result;
    return DCP_OK;
}

void DCP_BigUnsignedIntegerDestroy(DCP_BigUnsignedInteger *value)
{
    const DCP_Allocator *allocator;

    if (value == DCP_NULL)
    {
        return;
    }
    allocator = value->allocator;
    dcpBigNatFree(allocator, &value->value);
    DCP_AllocatorDeallocate(allocator, value);
}

dcpU32 DCP_BigUnsignedIntegerSizeInBits(const DCP_BigUnsignedInteger *value)
{
    return value == DCP_NULL ? (dcpU32)0 : value->sizeInBits;
}

dcpU32 DCP_BigUnsignedIntegerBitLength(const DCP_BigUnsignedInteger *value)
{
    return value == DCP_NULL ? (dcpU32)0 : dcpBigNatBitLength(&value->value);
}

dcpBool DCP_BigUnsignedIntegerIsZero(const DCP_BigUnsignedInteger *value)
{
    return value == DCP_NULL ? DCP_TRUE : dcpBigNatIsZero(&value->value);
}

dcpBool DCP_BigUnsignedIntegerEquals(const DCP_BigUnsignedInteger *left,
                                     const DCP_BigUnsignedInteger *right)
{
    if (left == DCP_NULL || right == DCP_NULL)
    {
        return DCP_FALSE;
    }
    return dcpBigNatCompare(&left->value, &right->value) == 0 ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_BigUnsignedIntegerToU64(const DCP_BigUnsignedInteger *value, dcpU64 *out)
{
    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpBigNatToU64(&value->value, out);
}

DCP_Status DCP_BigUnsignedIntegerToString(const DCP_BigUnsignedInteger *value, char *buffer,
                                          dcpSize capacity, dcpSize *length)
{
    if (value == DCP_NULL || buffer == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpBigNatFormatDecimal(&value->value, value->allocator, buffer, capacity, length);
}

DCP_Status DCP_BigUnsignedIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits,
                                      const DCP_Allocator *allocator, DCP_BigUnsignedInteger **out)
{
    const DCP_Allocator *selected;
    DCP_BigUnsignedInteger *result;
    DCP_Status status;

    if (input == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = dcpBigUnsignedSelectAllocator(allocator);
    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigUnsignedAllocate(selected, &result);
    if (status != DCP_OK)
    {
        return status;
    }
    result->sizeInBits = sizeInBits;
    status = dcpBigNatReadBits(input, sizeInBits, selected, &result->value);
    if (status != DCP_OK)
    {
        DCP_BigUnsignedIntegerDestroy(result);
        return status;
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BigUnsignedIntegerWrite(DCP_BitOutput *output, const DCP_BigUnsignedInteger *value)
{
    if (output == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpBigNatWriteBits(output, &value->value, value->sizeInBits);
}
