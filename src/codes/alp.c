#include "dcp/codes/alp.h"

#include "dcp/util/zigzag.h"

#include <string.h>

#define DCP_ALP_MAX_EXPONENT 18
#define DCP_ALP_MAX_COUNT ((dcpU64)0x7FFFFFFFU)

static const double dcpAlpPowers10[19] = {1.0,
                                          10.0,
                                          100.0,
                                          1000.0,
                                          10000.0,
                                          100000.0,
                                          1000000.0,
                                          10000000.0,
                                          100000000.0,
                                          1000000000.0,
                                          10000000000.0,
                                          100000000000.0,
                                          1000000000000.0,
                                          10000000000000.0,
                                          100000000000000.0,
                                          1000000000000000.0,
                                          10000000000000000.0,
                                          100000000000000000.0,
                                          1000000000000000000.0};

static dcpU64 dcpAlpDoubleBits(double value)
{
    dcpU64 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static double dcpAlpBitsDouble(dcpU64 bits)
{
    double value;

    value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static dcpU32 dcpAlpFloatBits(float value)
{
    dcpU32 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static float dcpAlpBitsFloat(dcpU32 bits)
{
    float value;

    value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static dcpBool dcpAlpDoubleIsFinite(double value)
{
    dcpU64 bits;
    dcpU64 exponent;

    bits = dcpAlpDoubleBits(value);
    exponent = (bits >> 52) & (dcpU64)0x7FF;
    return exponent != (dcpU64)0x7FF ? DCP_TRUE : DCP_FALSE;
}

static dcpBool dcpAlpFloatIsFinite(float value)
{
    dcpU32 bits;
    dcpU32 exponent;

    bits = dcpAlpFloatBits(value);
    exponent = (bits >> 23) & 0xFFU;
    return exponent != 0xFFU ? DCP_TRUE : DCP_FALSE;
}

static dcpI64 dcpAlpRound(double value)
{
    double shifted;
    dcpI64 truncated;
    dcpI64 result;

    shifted = value + 0.5;
    if (!(shifted == shifted))
    {
        return 0;
    }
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
        result = truncated;
    }
    else if ((double)truncated == shifted)
    {
        result = truncated;
    }
    else
    {
        result = truncated - 1;
    }
    return result;
}

static dcpBool dcpAlpFitsDouble(double value, double scale)
{
    double scaled;
    double restored;
    dcpI64 rounded;

    if (!dcpAlpDoubleIsFinite(value))
    {
        return DCP_FALSE;
    }
    scaled = value * scale;
    if (!(scaled > -9.0e18 && scaled < 9.0e18))
    {
        return DCP_FALSE;
    }
    rounded = dcpAlpRound(scaled);
    if (rounded == DCP_I64_MAX || rounded == DCP_I64_MIN)
    {
        return DCP_FALSE;
    }
    restored = (double)rounded / scale;
    return dcpAlpDoubleBits(restored) == dcpAlpDoubleBits(value) ? DCP_TRUE : DCP_FALSE;
}

static dcpBool dcpAlpFitsFloat(float value, double scale)
{
    double scaled;
    double restoredDouble;
    float restored;
    dcpI64 rounded;

    if (!dcpAlpFloatIsFinite(value))
    {
        return DCP_FALSE;
    }
    scaled = (double)value * scale;
    if (!(scaled > -9.0e18 && scaled < 9.0e18))
    {
        return DCP_FALSE;
    }
    rounded = dcpAlpRound(scaled);
    if (rounded == DCP_I64_MAX || rounded == DCP_I64_MIN)
    {
        return DCP_FALSE;
    }
    restoredDouble = (double)rounded / scale;
    restored = (float)restoredDouble;
    return dcpAlpFloatBits(restored) == dcpAlpFloatBits(value) ? DCP_TRUE : DCP_FALSE;
}

static dcpU32 dcpAlpChooseDoubleExponent(const double *values, dcpSize count)
{
    dcpU32 exponent;
    dcpU32 bestExponent;
    dcpSize index;
    dcpSize fits;
    dcpI64 bestFits;
    double scale;

    bestExponent = 0;
    bestFits = -1;
    for (exponent = 0; exponent <= DCP_ALP_MAX_EXPONENT; exponent++)
    {
        scale = dcpAlpPowers10[exponent];
        fits = 0;
        for (index = 0; index < count; index++)
        {
            if (dcpAlpFitsDouble(values[index], scale) != 0)
            {
                fits++;
            }
        }
        if ((dcpI64)fits > bestFits)
        {
            bestFits = (dcpI64)fits;
            bestExponent = exponent;
        }
    }
    return bestExponent;
}

static dcpU32 dcpAlpChooseFloatExponent(const float *values, dcpSize count)
{
    dcpU32 exponent;
    dcpU32 bestExponent;
    dcpSize index;
    dcpSize fits;
    dcpI64 bestFits;
    double scale;

    bestExponent = 0;
    bestFits = -1;
    for (exponent = 0; exponent <= DCP_ALP_MAX_EXPONENT; exponent++)
    {
        scale = dcpAlpPowers10[exponent];
        fits = 0;
        for (index = 0; index < count; index++)
        {
            if (dcpAlpFitsFloat(values[index], scale) != 0)
            {
                fits++;
            }
        }
        if ((dcpI64)fits > bestFits)
        {
            bestFits = (dcpI64)fits;
            bestExponent = exponent;
        }
    }
    return bestExponent;
}

DCP_Status DCP_AlpWriteDoubles(DCP_BitOutput *output, const double *values, dcpSize count)
{
    dcpU32 exponent;
    double scale;
    dcpSize index;
    dcpBool fits;
    dcpI64 rounded;
    dcpU64 rawBits;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)count > DCP_ALP_MAX_COUNT)
    {
        return DCP_ERROR_OVERFLOW;
    }
    exponent = dcpAlpChooseDoubleExponent(values, count);
    scale = dcpAlpPowers10[exponent];
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)count);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)exponent);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        fits = dcpAlpFitsDouble(values[index], scale);
        status = DCP_BitOutputWriteBit(output, fits != 0 ? (dcpU8)1 : (dcpU8)0);
        if (status != DCP_OK)
        {
            return status;
        }
        if (fits != 0)
        {
            rounded = dcpAlpRound(values[index] * scale);
            rawBits = DCP_ZigZagEncode64(rounded);
        }
        else
        {
            rawBits = dcpAlpDoubleBits(values[index]);
        }
        status = DCP_BitOutputWriteBits64(output, 64, rawBits);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_AlpReadDoubles(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count)
{
    dcpU64 rawCount;
    dcpU64 rawExponent;
    dcpU32 exponent;
    double scale;
    dcpSize storedCount;
    dcpSize index;
    dcpU8 fitsBit;
    dcpU64 rawBits;
    dcpI64 scaled;
    DCP_Status status;

    if (input == DCP_NULL || values == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits64(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount > DCP_ALP_MAX_COUNT)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadBits64(input, 8, &rawExponent);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawExponent > DCP_ALP_MAX_EXPONENT)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    storedCount = (dcpSize)rawCount;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    exponent = (dcpU32)rawExponent;
    scale = dcpAlpPowers10[exponent];
    for (index = 0; index < storedCount; index++)
    {
        status = DCP_BitInputReadBit(input, &fitsBit);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadBits64(input, 64, &rawBits);
        if (status != DCP_OK)
        {
            return status;
        }
        if (fitsBit != 0)
        {
            scaled = DCP_ZigZagDecode64(rawBits);
            values[index] = (double)scaled / scale;
        }
        else
        {
            values[index] = dcpAlpBitsDouble(rawBits);
        }
    }
    *count = storedCount;
    return DCP_OK;
}

DCP_Status DCP_AlpWriteFloats(DCP_BitOutput *output, const float *values, dcpSize count)
{
    dcpU32 exponent;
    double scale;
    dcpSize index;
    dcpBool fits;
    dcpI64 rounded;
    dcpU64 rawBits;
    dcpU32 rawFloatBits;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)count > DCP_ALP_MAX_COUNT)
    {
        return DCP_ERROR_OVERFLOW;
    }
    exponent = dcpAlpChooseFloatExponent(values, count);
    scale = dcpAlpPowers10[exponent];
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)count);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)exponent);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        fits = dcpAlpFitsFloat(values[index], scale);
        status = DCP_BitOutputWriteBit(output, fits != 0 ? (dcpU8)1 : (dcpU8)0);
        if (status != DCP_OK)
        {
            return status;
        }
        if (fits != 0)
        {
            rounded = dcpAlpRound((double)values[index] * scale);
            rawBits = DCP_ZigZagEncode64(rounded);
            status = DCP_BitOutputWriteBits64(output, 64, rawBits);
        }
        else
        {
            rawFloatBits = dcpAlpFloatBits(values[index]);
            status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)rawFloatBits);
        }
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_AlpReadFloats(DCP_BitInput *input, float *values, dcpSize capacity, dcpSize *count)
{
    dcpU64 rawCount;
    dcpU64 rawExponent;
    dcpU32 exponent;
    double scale;
    dcpSize storedCount;
    dcpSize index;
    dcpU8 fitsBit;
    dcpU64 rawBits;
    dcpI64 scaled;
    DCP_Status status;

    if (input == DCP_NULL || values == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits64(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount > DCP_ALP_MAX_COUNT)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadBits64(input, 8, &rawExponent);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawExponent > DCP_ALP_MAX_EXPONENT)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    storedCount = (dcpSize)rawCount;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    exponent = (dcpU32)rawExponent;
    scale = dcpAlpPowers10[exponent];
    for (index = 0; index < storedCount; index++)
    {
        status = DCP_BitInputReadBit(input, &fitsBit);
        if (status != DCP_OK)
        {
            return status;
        }
        if (fitsBit != 0)
        {
            status = DCP_BitInputReadBits64(input, 64, &rawBits);
            if (status != DCP_OK)
            {
                return status;
            }
            scaled = DCP_ZigZagDecode64(rawBits);
            values[index] = (float)((double)scaled / scale);
        }
        else
        {
            status = DCP_BitInputReadBits64(input, 32, &rawBits);
            if (status != DCP_OK)
            {
                return status;
            }
            values[index] = dcpAlpBitsFloat((dcpU32)rawBits);
        }
    }
    *count = storedCount;
    return DCP_OK;
}
