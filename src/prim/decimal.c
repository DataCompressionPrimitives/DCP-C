#include "dcp/prim/decimal.h"

#include <string.h>

typedef struct dcpDecimalFormatEntry
{
    dcpU32 exponentBits;
    dcpU32 mantissaBits;
} dcpDecimalFormatEntry;

static const dcpDecimalFormatEntry dcpDecimalFormats[6] = {{5U, 10U},  {8U, 7U},    {8U, 23U},
                                                           {11U, 52U}, {15U, 112U}, {19U, 236U}};

static dcpU64 dcpDecimalMaskBits(dcpU32 bitCount)
{
    if (bitCount >= 64U)
    {
        return DCP_U64_MAX;
    }
    return (((dcpU64)1) << bitCount) - (dcpU64)1;
}

DCP_Status DCP_DecimalFormatGetInfo(DCP_DecimalFormat format, DCP_DecimalFormatInfo *info)
{
    dcpU32 index;
    const dcpDecimalFormatEntry *entry;

    if (info == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    index = (dcpU32)format;
    if (index >= 6U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    entry = &dcpDecimalFormats[index];
    info->signBits = 1U;
    info->exponentBits = entry->exponentBits;
    info->mantissaBits = entry->mantissaBits;
    info->exponentBias = (((dcpU64)1) << (entry->exponentBits - 1U)) - (dcpU64)1;
    return DCP_OK;
}

DCP_Status DCP_DecimalIntegralFromBits(DCP_DecimalIntegral *out, DCP_DecimalFormat format,
                                       dcpU64 rawBits)
{
    DCP_DecimalFormatInfo info;
    dcpU32 totalBits;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_DecimalFormatGetInfo(format, &info);
    if (status != DCP_OK)
    {
        return status;
    }
    totalBits = info.signBits + info.exponentBits + info.mantissaBits;
    if (totalBits > 64U)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    out->format = format;
    if (((rawBits >> (info.exponentBits + info.mantissaBits)) & (dcpU64)1) != 0)
    {
        out->isNegative = DCP_TRUE;
    }
    else
    {
        out->isNegative = DCP_FALSE;
    }
    out->exponentValue = (rawBits >> info.mantissaBits) & dcpDecimalMaskBits(info.exponentBits);
    out->mantissaValue = rawBits & dcpDecimalMaskBits(info.mantissaBits);
    return DCP_OK;
}

DCP_Status DCP_DecimalIntegralFromDouble(DCP_DecimalIntegral *out, double value)
{
    dcpU64 rawBits;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sizeof(double) != sizeof(dcpU64))
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    rawBits = 0;
    memcpy(&rawBits, &value, sizeof(double));
    return DCP_DecimalIntegralFromBits(out, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, rawBits);
}

DCP_Status DCP_DecimalIntegralFromFloat(DCP_DecimalIntegral *out, float value)
{
    dcpU32 rawBits;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sizeof(float) != sizeof(dcpU32))
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    rawBits = 0;
    memcpy(&rawBits, &value, sizeof(float));
    return DCP_DecimalIntegralFromBits(out, DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32, (dcpU64)rawBits);
}

dcpBool DCP_DecimalIntegralEquals(const DCP_DecimalIntegral *left, const DCP_DecimalIntegral *right)
{
    if (left == DCP_NULL || right == DCP_NULL)
    {
        return DCP_FALSE;
    }
    if (left->isNegative != right->isNegative)
    {
        return DCP_FALSE;
    }
    if (left->exponentValue != right->exponentValue)
    {
        return DCP_FALSE;
    }
    if (left->mantissaValue != right->mantissaValue)
    {
        return DCP_FALSE;
    }
    if (left->format != right->format)
    {
        return DCP_FALSE;
    }
    return DCP_TRUE;
}

void DCP_DecimalInit(DCP_Decimal *value)
{
    if (value == DCP_NULL)
    {
        return;
    }
    value->integral.isNegative = DCP_FALSE;
    value->integral.exponentValue = 0;
    value->integral.mantissaValue = 0;
    value->integral.format = DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64;
}

DCP_Status DCP_DecimalInitFromIntegral(DCP_Decimal *out, const DCP_DecimalIntegral *integral)
{
    if (out == DCP_NULL || integral == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    out->integral = *integral;
    return DCP_OK;
}

DCP_Status DCP_DecimalInitFromDouble(DCP_Decimal *out, double value)
{
    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_DecimalIntegralFromDouble(&out->integral, value);
}

DCP_Status DCP_DecimalInitFromFloat(DCP_Decimal *out, float value)
{
    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_DecimalIntegralFromFloat(&out->integral, value);
}

DCP_Status DCP_DecimalToDouble(const DCP_Decimal *value, double *out)
{
    dcpU64 rawDouble;
    dcpU32 rawFloat;
    float floatValue;

    if (value == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value->integral.format == DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64)
    {
        if (sizeof(double) != sizeof(dcpU64))
        {
            return DCP_ERROR_UNSUPPORTED;
        }
        rawDouble = 0;
        if (value->integral.isNegative != 0)
        {
            rawDouble |= ((dcpU64)1) << 63;
        }
        rawDouble |= value->integral.exponentValue << 52;
        rawDouble |= value->integral.mantissaValue;
        memcpy(out, &rawDouble, sizeof(double));
        return DCP_OK;
    }
    if (value->integral.format == DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32)
    {
        if (sizeof(float) != sizeof(dcpU32))
        {
            return DCP_ERROR_UNSUPPORTED;
        }
        rawFloat = 0;
        if (value->integral.isNegative != 0)
        {
            rawFloat |= ((dcpU32)1) << 31;
        }
        rawFloat |= (dcpU32)(value->integral.exponentValue << 23);
        rawFloat |= (dcpU32)value->integral.mantissaValue;
        memcpy(&floatValue, &rawFloat, sizeof(float));
        *out = (double)floatValue;
        return DCP_OK;
    }
    return DCP_ERROR_UNSUPPORTED;
}

dcpBool DCP_DecimalEquals(const DCP_Decimal *left, const DCP_Decimal *right)
{
    if (left == DCP_NULL || right == DCP_NULL)
    {
        return DCP_FALSE;
    }
    return DCP_DecimalIntegralEquals(&left->integral, &right->integral);
}

DCP_Status DCP_DecimalRead(DCP_BitInput *input, DCP_DecimalFormat format, DCP_Decimal *out)
{
    DCP_DecimalFormatInfo info;
    dcpU8 signBit;
    dcpU64 exponentValue;
    dcpU64 mantissaValue;
    DCP_Status status;

    if (input == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_DecimalFormatGetInfo(format, &info);
    if (status != DCP_OK)
    {
        return status;
    }
    if (info.exponentBits > 63U || info.mantissaBits > 63U)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    status = DCP_BitInputReadBit(input, &signBit);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits64(input, info.exponentBits, &exponentValue);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits64(input, info.mantissaBits, &mantissaValue);
    if (status != DCP_OK)
    {
        return status;
    }
    out->integral.isNegative = signBit != 0 ? DCP_TRUE : DCP_FALSE;
    out->integral.exponentValue = exponentValue;
    out->integral.mantissaValue = mantissaValue;
    out->integral.format = format;
    return DCP_OK;
}

DCP_Status DCP_DecimalWrite(DCP_BitOutput *output, const DCP_Decimal *value)
{
    DCP_DecimalFormatInfo info;
    dcpU64 maximumExponent;
    dcpU64 maximumMantissa;
    DCP_Status status;

    if (output == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_DecimalFormatGetInfo(value->integral.format, &info);
    if (status != DCP_OK)
    {
        return status;
    }
    if (info.exponentBits > 63U || info.mantissaBits > 63U)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    maximumExponent = dcpDecimalMaskBits(info.exponentBits);
    if (value->integral.exponentValue > maximumExponent)
    {
        return DCP_ERROR_OVERFLOW;
    }
    maximumMantissa = dcpDecimalMaskBits(info.mantissaBits);
    if (value->integral.mantissaValue > maximumMantissa)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBit(output, value->integral.isNegative != 0 ? (dcpU8)1 : (dcpU8)0);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, info.exponentBits, value->integral.exponentValue);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBits64(output, info.mantissaBits, value->integral.mantissaValue);
}
