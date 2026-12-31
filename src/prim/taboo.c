#include "dcp/prim/taboo.h"

#include "dcp/prim/unary.h"
#include "internal/intutil.h"

static DCP_Status dcpTabooValidate(dcpU32 tabooBits, dcpU64 tabooPattern)
{
    if (tabooBits < 1 || tabooBits > 63)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (tabooPattern >= (((dcpU64)1) << tabooBits))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

static dcpU64 dcpTabooBase(dcpU32 tabooBits)
{
    return (((dcpU64)1) << tabooBits) - 1;
}

static dcpU32 dcpTabooDigitCount(dcpU64 value, dcpU64 base)
{
    dcpU64 baseValue;
    dcpU64 nextPower;
    dcpU32 digits;

    if (value == 0)
    {
        return 0;
    }
    baseValue = 1;
    nextPower = base;
    digits = 1;
    for (;;)
    {
        if (nextPower > DCP_U64_MAX - baseValue || value < baseValue + nextPower)
        {
            break;
        }
        baseValue += nextPower;
        digits++;
        if (nextPower > DCP_U64_MAX / base)
        {
            break;
        }
        nextPower *= base;
    }
    return digits;
}

static dcpU64 dcpTabooBaseValue(dcpU32 digits, dcpU64 base)
{
    dcpU64 baseValue;
    dcpU64 nextPower;
    dcpU32 index;

    if (digits == 0)
    {
        return 0;
    }
    baseValue = 1;
    nextPower = base;
    for (index = 1; index < digits; index++)
    {
        baseValue += nextPower;
        if (index + 1 < digits)
        {
            nextPower *= base;
        }
    }
    return baseValue;
}

DCP_Status DCP_TabooRead(DCP_BitInput *input, dcpU32 tabooBits, dcpU64 tabooPattern, dcpU64 *value)
{
    dcpU64 taboo;
    dcpU64 base;
    dcpU64 chunk;
    dcpU64 result;
    dcpU64 baseValue;
    dcpU64 power;
    dcpU64 digit;
    dcpU8 bit;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpTabooValidate(tabooBits, tabooPattern);
    if (status != DCP_OK)
    {
        return status;
    }
    taboo = tabooPattern;
    if (tabooBits == 1)
    {
        result = 0;
        for (;;)
        {
            status = DCP_BitInputReadBit(input, &bit);
            if (status != DCP_OK)
            {
                return status;
            }
            if ((dcpU64)bit == taboo)
            {
                *value = result;
                return DCP_OK;
            }
            if (result == DCP_U64_MAX)
            {
                return DCP_ERROR_OVERFLOW;
            }
            result++;
        }
    }
    base = dcpTabooBase(tabooBits);
    result = 0;
    baseValue = 0;
    power = 1;
    for (;;)
    {
        status = DCP_BitInputReadBits64(input, tabooBits, &chunk);
        if (status != DCP_OK)
        {
            return status;
        }
        if (chunk == taboo)
        {
            break;
        }
        digit = chunk > taboo ? chunk - 1 : chunk;
        if (result > (DCP_U64_MAX - digit) / base)
        {
            return DCP_ERROR_OVERFLOW;
        }
        result = result * base + digit;
        if (baseValue > DCP_U64_MAX - power)
        {
            return DCP_ERROR_OVERFLOW;
        }
        baseValue += power;
        if (power > DCP_U64_MAX / base)
        {
            power = DCP_U64_MAX;
        }
        else
        {
            power *= base;
        }
    }
    if (result > DCP_U64_MAX - baseValue)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *value = result + baseValue;
    return DCP_OK;
}

DCP_Status DCP_TabooWrite(DCP_BitOutput *output, dcpU32 tabooBits, dcpU64 tabooPattern,
                          dcpU64 value)
{
    dcpU64 taboo;
    dcpU64 base;
    dcpU64 remaining;
    dcpU64 baseValue;
    dcpU64 digits[64];
    dcpU64 code;
    dcpU32 digitCount;
    dcpU32 index;
    DCP_Status status;

    status = dcpTabooValidate(tabooBits, tabooPattern);
    if (status != DCP_OK)
    {
        return status;
    }
    taboo = tabooPattern;
    if (tabooBits == 1)
    {
        if (value > DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE)
        {
            return DCP_ERROR_OVERFLOW;
        }
        for (index = 0; index < (dcpU32)value; index++)
        {
            status = DCP_BitOutputWriteBit(output, taboo == 1 ? (dcpU8)0 : (dcpU8)1);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        return DCP_BitOutputWriteBit(output, taboo == 1 ? (dcpU8)1 : (dcpU8)0);
    }
    if (value == 0)
    {
        return DCP_BitOutputWriteBits64(output, tabooBits, tabooPattern);
    }
    base = dcpTabooBase(tabooBits);
    digitCount = dcpTabooDigitCount(value, base);
    baseValue = dcpTabooBaseValue(digitCount, base);
    remaining = value - baseValue;
    for (index = 0; index < digitCount; index++)
    {
        digits[index] = remaining % base;
        remaining /= base;
    }
    for (index = digitCount; index > 0; index--)
    {
        code = digits[index - 1];
        if (code >= taboo)
        {
            code++;
        }
        status = DCP_BitOutputWriteBits64(output, tabooBits, code);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBits64(output, tabooBits, tabooPattern);
}

DCP_Status DCP_TabooSize(dcpU64 value, dcpU32 tabooBits, dcpU64 tabooPattern, dcpU32 *sizeInBits)
{
    dcpU64 base;
    dcpU64 totalBits;
    dcpU32 digitCount;
    DCP_Status status;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpTabooValidate(tabooBits, tabooPattern);
    if (status != DCP_OK)
    {
        return status;
    }
    if (value == 0)
    {
        *sizeInBits = tabooBits;
        return DCP_OK;
    }
    if (tabooBits == 1)
    {
        totalBits = value + 1;
        if (totalBits > (dcpU64) ~(dcpU32)0)
        {
            return DCP_ERROR_OVERFLOW;
        }
        *sizeInBits = (dcpU32)totalBits;
        return DCP_OK;
    }
    base = dcpTabooBase(tabooBits);
    digitCount = dcpTabooDigitCount(value, base);
    totalBits = ((dcpU64)digitCount + 1) * tabooBits;
    if (totalBits > (dcpU64) ~(dcpU32)0)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *sizeInBits = (dcpU32)totalBits;
    return DCP_OK;
}
