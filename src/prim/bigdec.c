#include "dcp/prim/bigdec.h"

#include "internal/bigutil.h"

#include <string.h>

struct DCP_BigDecimal
{
    const DCP_Allocator *allocator;
    dcpBigNat unscaled;
    dcpBool isNegative;
    dcpI32 scale;
    dcpU32 valueBits;
    dcpU32 scaleBits;
};

static const DCP_Allocator *dcpBigDecimalSelectAllocator(const DCP_Allocator *allocator)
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

static dcpU32 dcpBigDecimalScaleMagnitudeBits(dcpI32 scale)
{
    dcpU64 magnitude;
    dcpU32 bits;

    if (scale < 0)
    {
        magnitude = (dcpU64)(-(scale + 1)) + (dcpU64)1;
    }
    else
    {
        magnitude = (dcpU64)scale;
    }
    bits = 0;
    while (magnitude != 0)
    {
        magnitude >>= 1;
        bits++;
    }
    return bits;
}

static DCP_Status dcpBigDecimalValidate(const DCP_BigDecimal *value)
{
    if (value->valueBits < 1 || value->scaleBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dcpBigNatBitLength(&value->unscaled) > value->valueBits - 1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (dcpBigDecimalScaleMagnitudeBits(value->scale) > value->scaleBits - 1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    return DCP_OK;
}

static DCP_Status dcpBigDecimalAllocate(const DCP_Allocator *selected, DCP_BigDecimal **out)
{
    DCP_BigDecimal *value;

    value = (DCP_BigDecimal *)DCP_AllocatorAllocate(selected, sizeof(DCP_BigDecimal));
    if (value == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    value->allocator = selected;
    dcpBigNatInit(&value->unscaled);
    value->isNegative = DCP_FALSE;
    value->scale = 0;
    value->valueBits = 0;
    value->scaleBits = 0;
    *out = value;
    return DCP_OK;
}

DCP_Status DCP_BigDecimalCreate(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                dcpU32 valueBits, dcpU32 scaleBits)
{
    const DCP_Allocator *selected;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (valueBits < 1 || scaleBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpBigDecimalSelectAllocator(allocator);
    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigDecimalAllocate(selected, out);
    if (status != DCP_OK)
    {
        return status;
    }
    (*out)->valueBits = valueBits;
    (*out)->scaleBits = scaleBits;
    return DCP_OK;
}

DCP_Status DCP_BigDecimalCreateFromParts(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                         dcpBool unscaledNegative, const char *unscaledMagnitude,
                                         dcpI32 scale, dcpU32 valueBits, dcpU32 scaleBits)
{
    DCP_BigDecimal *result;
    const char *digits;
    dcpSize length;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (unscaledMagnitude == DCP_NULL || valueBits < 1 || scaleBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    digits = unscaledMagnitude;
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
    status = DCP_BigDecimalCreate(&result, allocator, valueBits, scaleBits);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBigNatFromDecimal(result->allocator, &result->unscaled, digits, length);
    if (status != DCP_OK)
    {
        DCP_BigDecimalDestroy(result);
        return status;
    }
    if (dcpBigNatIsZero(&result->unscaled))
    {
        result->isNegative = DCP_FALSE;
    }
    else
    {
        result->isNegative = unscaledNegative != 0 ? DCP_TRUE : DCP_FALSE;
    }
    result->scale = scale;
    status = dcpBigDecimalValidate(result);
    if (status != DCP_OK)
    {
        DCP_BigDecimalDestroy(result);
        return status;
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BigDecimalCreateFromString(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                          const char *value, dcpU32 valueBits, dcpU32 scaleBits)
{
    DCP_BigDecimal *result;
    const char *cursor;
    dcpBool negative;
    dcpBool seenDigit;
    dcpBool seenDot;
    dcpBool exponentNegative;
    dcpU64 fractionDigits;
    dcpU64 exponentMagnitude;
    dcpU64 scaleMagnitude;
    dcpU64 difference;
    dcpU32 digit;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (value == DCP_NULL || valueBits < 1 || scaleBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BigDecimalCreate(&result, allocator, valueBits, scaleBits);
    if (status != DCP_OK)
    {
        return status;
    }
    cursor = value;
    negative = DCP_FALSE;
    if (*cursor == '+' || *cursor == '-')
    {
        if (*cursor == '-')
        {
            negative = DCP_TRUE;
        }
        cursor++;
    }
    seenDigit = DCP_FALSE;
    seenDot = DCP_FALSE;
    fractionDigits = 0;
    while (*cursor != '\0' && *cursor != 'e' && *cursor != 'E')
    {
        if (*cursor == '.')
        {
            if (seenDot)
            {
                DCP_BigDecimalDestroy(result);
                return DCP_ERROR_INVALID_ARGUMENT;
            }
            seenDot = DCP_TRUE;
            cursor++;
        }
        else if (*cursor < '0' || *cursor > '9')
        {
            DCP_BigDecimalDestroy(result);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        else
        {
            seenDigit = DCP_TRUE;
            if (seenDot)
            {
                fractionDigits++;
            }
            digit = (dcpU32)(*cursor - '0');
            status = dcpBigNatMulAddSmall(result->allocator, &result->unscaled, 10, digit);
            if (status != DCP_OK)
            {
                DCP_BigDecimalDestroy(result);
                return status;
            }
            cursor++;
        }
    }
    if (!seenDigit)
    {
        DCP_BigDecimalDestroy(result);
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    exponentMagnitude = 0;
    exponentNegative = DCP_FALSE;
    if (*cursor == 'e' || *cursor == 'E')
    {
        cursor++;
        if (*cursor == '+' || *cursor == '-')
        {
            if (*cursor == '-')
            {
                exponentNegative = DCP_TRUE;
            }
            cursor++;
        }
        if (*cursor < '0' || *cursor > '9')
        {
            DCP_BigDecimalDestroy(result);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        while (*cursor != '\0')
        {
            if (*cursor < '0' || *cursor > '9')
            {
                DCP_BigDecimalDestroy(result);
                return DCP_ERROR_INVALID_ARGUMENT;
            }
            digit = (dcpU32)(*cursor - '0');
            if (exponentMagnitude > (DCP_U64_MAX - (dcpU64)digit) / (dcpU64)10)
            {
                DCP_BigDecimalDestroy(result);
                return DCP_ERROR_OVERFLOW;
            }
            exponentMagnitude = exponentMagnitude * (dcpU64)10 + (dcpU64)digit;
            cursor++;
        }
    }
    if (*cursor != '\0')
    {
        DCP_BigDecimalDestroy(result);
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    scaleMagnitude = 0;
    if (exponentNegative)
    {
        if (exponentMagnitude > (dcpU64)2147483647UL)
        {
            DCP_BigDecimalDestroy(result);
            return DCP_ERROR_OVERFLOW;
        }
        if (fractionDigits > (dcpU64)2147483647UL - exponentMagnitude)
        {
            DCP_BigDecimalDestroy(result);
            return DCP_ERROR_OVERFLOW;
        }
        scaleMagnitude = fractionDigits + exponentMagnitude;
        result->scale = (dcpI32)scaleMagnitude;
    }
    else
    {
        if (fractionDigits >= exponentMagnitude)
        {
            difference = fractionDigits - exponentMagnitude;
            if (difference > (dcpU64)2147483647UL)
            {
                DCP_BigDecimalDestroy(result);
                return DCP_ERROR_OVERFLOW;
            }
            result->scale = (dcpI32)difference;
        }
        else
        {
            difference = exponentMagnitude - fractionDigits;
            if (difference > (dcpU64)2147483648UL)
            {
                DCP_BigDecimalDestroy(result);
                return DCP_ERROR_OVERFLOW;
            }
            if (difference == (dcpU64)2147483648UL)
            {
                result->scale = (dcpI32)(-2147483647L - 1L);
            }
            else
            {
                result->scale = (dcpI32)(-(dcpI64)difference);
            }
        }
    }
    if (dcpBigNatIsZero(&result->unscaled))
    {
        result->isNegative = DCP_FALSE;
    }
    else
    {
        result->isNegative = negative;
    }
    status = dcpBigDecimalValidate(result);
    if (status != DCP_OK)
    {
        DCP_BigDecimalDestroy(result);
        return status;
    }
    *out = result;
    return DCP_OK;
}

void DCP_BigDecimalDestroy(DCP_BigDecimal *value)
{
    const DCP_Allocator *allocator;

    if (value == DCP_NULL)
    {
        return;
    }
    allocator = value->allocator;
    dcpBigNatFree(allocator, &value->unscaled);
    DCP_AllocatorDeallocate(allocator, value);
}

dcpU32 DCP_BigDecimalValueBits(const DCP_BigDecimal *value)
{
    return value == DCP_NULL ? (dcpU32)0 : value->valueBits;
}

dcpU32 DCP_BigDecimalScaleBits(const DCP_BigDecimal *value)
{
    return value == DCP_NULL ? (dcpU32)0 : value->scaleBits;
}

dcpU64 DCP_BigDecimalSizeInBits(const DCP_BigDecimal *value)
{
    if (value == DCP_NULL)
    {
        return 0;
    }
    return (dcpU64)value->valueBits + (dcpU64)value->scaleBits;
}

dcpI32 DCP_BigDecimalScale(const DCP_BigDecimal *value)
{
    return value == DCP_NULL ? (dcpI32)0 : value->scale;
}

dcpBool DCP_BigDecimalUnscaledIsNegative(const DCP_BigDecimal *value)
{
    if (value == DCP_NULL || value->isNegative == 0)
    {
        return DCP_FALSE;
    }
    return DCP_TRUE;
}

dcpBool DCP_BigDecimalEquals(const DCP_BigDecimal *left, const DCP_BigDecimal *right)
{
    if (left == DCP_NULL || right == DCP_NULL)
    {
        return DCP_FALSE;
    }
    if (left->scale != right->scale)
    {
        return DCP_FALSE;
    }
    if (left->isNegative != right->isNegative)
    {
        return DCP_FALSE;
    }
    if (dcpBigNatCompare(&left->unscaled, &right->unscaled) == 0)
    {
        return DCP_TRUE;
    }
    return DCP_FALSE;
}

DCP_Status DCP_BigDecimalUnscaledToString(const DCP_BigDecimal *value, char *buffer,
                                          dcpSize capacity, dcpSize *length)
{
    DCP_Status status;
    dcpSize digitsLength;

    if (value == DCP_NULL || buffer == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigNatFormatDecimal(&value->unscaled, value->allocator, buffer, capacity, length);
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

DCP_Status DCP_BigDecimalToString(const DCP_BigDecimal *value, char *buffer, dcpSize capacity,
                                  dcpSize *length)
{
    dcpSize digitsLength;
    dcpSize required;
    dcpSize position;
    dcpSize index;
    dcpSize signLength;
    dcpSize integerDigits;
    dcpSize zeroCountSize;
    dcpU64 required64;
    dcpU64 zeroCount;
    dcpU64 scaleU;
    dcpBool zeroValue;
    char *digits;
    DCP_Status status;

    if (value == DCP_NULL || buffer == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *length = 0;
    status = dcpBigNatFormatDecimal(&value->unscaled, value->allocator, DCP_NULL, 0, &digitsLength);
    if (status != DCP_ERROR_BUFFER_TOO_SMALL)
    {
        return status;
    }
    zeroValue = dcpBigNatIsZero(&value->unscaled);
    signLength = (value->isNegative != 0 && !zeroValue) ? (dcpSize)1 : (dcpSize)0;
    if (value->scale == 0 || (value->scale < 0 && zeroValue))
    {
        required64 = (dcpU64)signLength + (dcpU64)digitsLength;
    }
    else if (value->scale > 0)
    {
        scaleU = (dcpU64)value->scale;
        if ((dcpU64)digitsLength > scaleU)
        {
            required64 = (dcpU64)signLength + (dcpU64)digitsLength + (dcpU64)1;
        }
        else
        {
            zeroCount = scaleU - (dcpU64)digitsLength;
            required64 = (dcpU64)signLength + (dcpU64)2 + zeroCount + (dcpU64)digitsLength;
        }
    }
    else
    {
        zeroCount = (dcpU64)(-(value->scale + 1)) + (dcpU64)1;
        required64 = (dcpU64)signLength + (dcpU64)digitsLength + zeroCount;
    }
    if (required64 >= (dcpU64)((dcpSize)-1))
    {
        return DCP_ERROR_OVERFLOW;
    }
    required = (dcpSize)required64;
    *length = required;
    if (capacity < required + 1)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    digits = (char *)DCP_AllocatorAllocate(value->allocator, digitsLength + 1);
    if (digits == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = dcpBigNatFormatDecimal(&value->unscaled, value->allocator, digits, digitsLength + 1,
                                    &digitsLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(value->allocator, digits);
        return status;
    }
    position = 0;
    if (value->isNegative != 0 && !zeroValue)
    {
        buffer[position] = '-';
        position++;
    }
    if (value->scale == 0 || (value->scale < 0 && zeroValue))
    {
        for (index = 0; index < digitsLength; index++)
        {
            buffer[position] = digits[index];
            position++;
        }
    }
    else if (value->scale > 0)
    {
        scaleU = (dcpU64)value->scale;
        if ((dcpU64)digitsLength > scaleU)
        {
            integerDigits = digitsLength - (dcpSize)scaleU;
            for (index = 0; index < integerDigits; index++)
            {
                buffer[position] = digits[index];
                position++;
            }
            buffer[position] = '.';
            position++;
            for (index = integerDigits; index < digitsLength; index++)
            {
                buffer[position] = digits[index];
                position++;
            }
        }
        else
        {
            zeroCountSize = (dcpSize)(scaleU - (dcpU64)digitsLength);
            buffer[position] = '0';
            position++;
            buffer[position] = '.';
            position++;
            for (index = 0; index < zeroCountSize; index++)
            {
                buffer[position] = '0';
                position++;
            }
            for (index = 0; index < digitsLength; index++)
            {
                buffer[position] = digits[index];
                position++;
            }
        }
    }
    else
    {
        zeroCountSize = (dcpSize)((dcpU64)(-(value->scale + 1)) + (dcpU64)1);
        for (index = 0; index < digitsLength; index++)
        {
            buffer[position] = digits[index];
            position++;
        }
        for (index = 0; index < zeroCountSize; index++)
        {
            buffer[position] = '0';
            position++;
        }
    }
    buffer[position] = '\0';
    DCP_AllocatorDeallocate(value->allocator, digits);
    *length = position;
    return DCP_OK;
}

static DCP_Status dcpBigDecimalScaleFromMagnitude(const dcpBigNat *magnitude, dcpBool isNegative,
                                                  dcpI32 *out)
{
    dcpU32 bits;
    dcpU64 value;
    DCP_Status status;

    if (magnitude == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    bits = dcpBigNatBitLength(magnitude);
    if (bits > 32)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = dcpBigNatToU64(magnitude, &value);
    if (status != DCP_OK)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (!isNegative)
    {
        if (value > (dcpU64)2147483647UL)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        *out = (dcpI32)value;
        return DCP_OK;
    }
    if (value > (dcpU64)2147483648UL)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (value == (dcpU64)2147483648UL)
    {
        *out = (dcpI32)(-2147483647L - 1L);
    }
    else
    {
        *out = (dcpI32)(-(dcpI64)value);
    }
    return DCP_OK;
}

DCP_Status DCP_BigDecimalRead(DCP_BitInput *input, dcpU32 valueBits, dcpU32 scaleBits,
                              const DCP_Allocator *allocator, DCP_BigDecimal **out)
{
    const DCP_Allocator *selected;
    DCP_BigDecimal *result;
    dcpBigNat scaleMagnitude;
    dcpBool scaleNegative;
    DCP_Status status;

    if (input == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (valueBits < 1 || scaleBits < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpBigDecimalSelectAllocator(allocator);
    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBigDecimalAllocate(selected, &result);
    if (status != DCP_OK)
    {
        return status;
    }
    result->valueBits = valueBits;
    result->scaleBits = scaleBits;
    dcpBigNatInit(&scaleMagnitude);
    scaleNegative = DCP_FALSE;
    status =
        dcpBigNatReadSignedBits(input, valueBits, selected, &result->unscaled, &result->isNegative);
    if (status == DCP_OK)
    {
        status =
            dcpBigNatReadSignedBits(input, scaleBits, selected, &scaleMagnitude, &scaleNegative);
    }
    if (status == DCP_OK)
    {
        status = dcpBigDecimalScaleFromMagnitude(&scaleMagnitude, scaleNegative, &result->scale);
    }
    dcpBigNatFree(selected, &scaleMagnitude);
    if (status != DCP_OK)
    {
        DCP_BigDecimalDestroy(result);
        return status;
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BigDecimalWrite(DCP_BitOutput *output, const DCP_BigDecimal *value)
{
    dcpBigNat scaleMagnitude;
    dcpBool scaleNegative;
    dcpU64 scaleMagnitudeValue;
    DCP_Status status;

    if (output == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpBigNatInit(&scaleMagnitude);
    scaleNegative = value->scale < 0 ? DCP_TRUE : DCP_FALSE;
    if (value->scale < 0)
    {
        scaleMagnitudeValue = (dcpU64)(-(value->scale + 1)) + (dcpU64)1;
    }
    else
    {
        scaleMagnitudeValue = (dcpU64)value->scale;
    }
    status = dcpBigNatSetU64(value->allocator, &scaleMagnitude, scaleMagnitudeValue);
    if (status == DCP_OK)
    {
        status =
            dcpBigNatWriteSignedBits(output, &value->unscaled, value->isNegative, value->valueBits);
    }
    if (status == DCP_OK)
    {
        status = dcpBigNatWriteSignedBits(output, &scaleMagnitude, scaleNegative, value->scaleBits);
    }
    dcpBigNatFree(value->allocator, &scaleMagnitude);
    return status;
}
