#include "lossutil.h"

#include "dcp/prim/integer.h"
#include "dcp/prim/unsigned.h"

#include "../internal/dcpmath.h"

#include <string.h>

DCP_Status dcpLossWriteInt32(DCP_BitOutput *output, dcpI32 value)
{
    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_IntegerWrite(output, 32U, (dcpI64)value);
}

DCP_Status dcpLossReadInt32(DCP_BitInput *input, dcpI32 *value)
{
    dcpI64 decoded;
    DCP_Status status;

    if (input == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_IntegerRead(input, 32U, &decoded);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = (dcpI32)decoded;
    return DCP_OK;
}

DCP_Status dcpLossWriteUnsigned(DCP_BitOutput *output, dcpU32 bitCount, dcpU64 value)
{
    if (output == DCP_NULL || bitCount > 64U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_UnsignedIntegerWrite(output, bitCount, value);
}

DCP_Status dcpLossReadUnsigned(DCP_BitInput *input, dcpU32 bitCount, dcpU64 *value)
{
    if (input == DCP_NULL || value == DCP_NULL || bitCount > 64U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_UnsignedIntegerRead(input, bitCount, value);
}

DCP_Status dcpLossWriteDouble(DCP_BitOutput *output, double value)
{
    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_BitOutputWriteBits64(output, 64U, dcpLossDoubleBits(value));
}

DCP_Status dcpLossReadDouble(DCP_BitInput *input, double *value)
{
    dcpU64 bits;
    DCP_Status status;

    if (input == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits64(input, 64U, &bits);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = dcpLossBitsDouble(bits);
    return DCP_OK;
}

DCP_Status dcpLossWriteDoubles(DCP_BitOutput *output, const double *values, dcpSize count)
{
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        status = dcpLossWriteDouble(output, values[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status dcpLossReadDoubles(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count)
{
    dcpI32 rawCount;
    dcpSize storedCount;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || count == DCP_NULL || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    storedCount = (dcpSize)rawCount;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < storedCount; index++)
    {
        status = dcpLossReadDouble(input, &values[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    *count = storedCount;
    return DCP_OK;
}

DCP_Status dcpLossReadDoublesFixed(DCP_BitInput *input, double *values, dcpSize expected)
{
    dcpI32 rawCount;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || (values == DCP_NULL && expected != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0 || (dcpSize)rawCount != expected)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (index = 0; index < expected; index++)
    {
        status = dcpLossReadDouble(input, &values[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

dcpBool dcpLossSizeMul(dcpSize first, dcpSize second, dcpSize *result)
{
    if (result == DCP_NULL)
    {
        return DCP_FALSE;
    }
    if (first != 0 && second > ((dcpSize)-1) / first)
    {
        return DCP_FALSE;
    }
    *result = first * second;
    return DCP_TRUE;
}

dcpU64 dcpLossDoubleBits(double value)
{
    dcpU64 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

double dcpLossBitsDouble(dcpU64 bits)
{
    double value;

    value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

dcpU32 dcpLossFloatBits(float value)
{
    dcpU32 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

float dcpLossBitsFloat(dcpU32 bits)
{
    float value;

    value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

dcpBool dcpLossDoubleIsFinite(double value)
{
    dcpU64 bits;
    dcpU64 exponent;

    bits = dcpLossDoubleBits(value);
    exponent = (bits >> 52) & (dcpU64)0x7FFU;
    return exponent != (dcpU64)0x7FFU ? DCP_TRUE : DCP_FALSE;
}

dcpBool dcpLossFloatIsFinite(float value)
{
    dcpU32 bits;
    dcpU32 exponent;

    bits = dcpLossFloatBits(value);
    exponent = (bits >> 23) & 0xFFU;
    return exponent != 0xFFU ? DCP_TRUE : DCP_FALSE;
}

double dcpLossAbsDouble(double value)
{
    return value < 0.0 ? -value : value;
}

float dcpLossAbsFloat(float value)
{
    return value < 0.0f ? -value : value;
}

dcpI64 dcpLossRoundI64(double value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

dcpI64 dcpLossRoundFloatI64(float value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = (double)value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

dcpU32 dcpLossBitWidth(dcpU64 value)
{
    dcpU32 bits;

    bits = 0;
    while (value != (dcpU64)0)
    {
        bits++;
        value >>= 1;
    }
    return bits;
}

double dcpLossSqrt(double value)
{
    return dcpMathSqrt(value);
}

double dcpLossLog(double value)
{
    dcpU64 bits;
    int exponent;
    double mantissa;
    double t;
    double t2;
    double term;
    double sum;
    dcpU32 exponentField;
    dcpU32 index;

    if (!(value > 0.0))
    {
        return 0.0;
    }
    if (value == 1.0)
    {
        return 0.0;
    }
    if (value < 2.2250738585072014e-308)
    {
        value *= 18014398509481984.0;
        exponent = -1074;
    }
    else
    {
        exponent = 0;
    }
    bits = dcpLossDoubleBits(value);
    exponentField = (dcpU32)((bits >> 52) & (dcpU64)0x7FFU);
    exponent += (int)exponentField - 1023;
    bits = (bits & ((((dcpU64)0x000FFFFFU) << 32) | (dcpU64)0xFFFFFFFFU)) | (((dcpU64)1023U) << 52);
    mantissa = dcpLossBitsDouble(bits);
    if (mantissa > 1.4142135623730951)
    {
        mantissa *= 0.5;
        exponent += 1;
    }
    t = (mantissa - 1.0) / (mantissa + 1.0);
    t2 = t * t;
    term = t;
    sum = t;
    for (index = 3; index <= 31; index += 2)
    {
        term *= t2;
        sum += term / (double)index;
    }
    return 2.0 * sum + (double)exponent * 0.693147180559945309417232121458176568;
}

double dcpLossExp(double value)
{
    int n;
    double r;
    double term;
    double sum;
    double scale;
    dcpU32 k;

    if (value > 709.782712893384)
    {
        return dcpLossBitsDouble(((dcpU64)0x7FF00000U << 32));
    }
    if (value < -745.1332191019411)
    {
        return 0.0;
    }
    n = (int)dcpLossRoundI64(value / 0.693147180559945309417232121458176568);
    r = value - (double)n * 0.693147180369123816490 - (double)n * 1.90821492927058770002e-10;
    term = 1.0;
    sum = 1.0;
    for (k = 1; k <= 20; k++)
    {
        term *= r / (double)k;
        sum += term;
    }
    scale = 1.0;
    if (n > 0)
    {
        for (k = 0; k < (dcpU32)n; k++)
        {
            scale *= 2.0;
        }
    }
    else if (n < 0)
    {
        for (k = 0; k < (dcpU32)(-n); k++)
        {
            scale *= 0.5;
        }
    }
    return sum * scale;
}

dcpU64 dcpLossMix64(dcpU64 value)
{
    value += (((dcpU64)0x9E3779B9U) << 32) | (dcpU64)0x7F4A7C15U;
    value = (value ^ (value >> 30)) * ((((dcpU64)0xBF58476DU) << 32) | (dcpU64)0x1CE4E5B9U);
    value = (value ^ (value >> 27)) * ((((dcpU64)0x94D049BBU) << 32) | (dcpU64)0x133111EBU);
    return value ^ (value >> 31);
}

const DCP_Allocator *dcpLossAllocator(const DCP_Allocator *allocator)
{
    if (allocator == DCP_NULL)
    {
        return DCP_DefaultAllocator();
    }
    return allocator;
}
