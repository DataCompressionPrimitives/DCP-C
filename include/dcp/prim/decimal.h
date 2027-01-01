/*!
 * @file dcp/prim/decimal.h
 * @brief IEEE-style decimal format conversion and bit coding.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_DECIMAL_H
#define DCP_PRIM_DECIMAL_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef enum DCP_DecimalFormat
{
    DCP_DECIMAL_FORMAT_IEEE_754_HALF_16 = 0,
    DCP_DECIMAL_FORMAT_BFLOAT_16 = 1,
    DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32 = 2,
    DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64 = 3,
    DCP_DECIMAL_FORMAT_IEEE_754_QUADRUPLE_128 = 4,
    DCP_DECIMAL_FORMAT_IEEE_754_OCTUPLE_256 = 5
} DCP_DecimalFormat;

typedef struct DCP_DecimalFormatInfo
{
    dcpU32 signBits;
    dcpU32 exponentBits;
    dcpU32 mantissaBits;
    dcpU64 exponentBias;
} DCP_DecimalFormatInfo;

typedef struct DCP_DecimalIntegral
{
    dcpBool isNegative;
    dcpU64 exponentValue;
    dcpU64 mantissaValue;
    DCP_DecimalFormat format;
} DCP_DecimalIntegral;

typedef struct DCP_Decimal
{
    DCP_DecimalIntegral integral;
} DCP_Decimal;

DCP_Status DCP_DecimalFormatGetInfo(DCP_DecimalFormat format, DCP_DecimalFormatInfo *info);
DCP_Status DCP_DecimalIntegralFromBits(DCP_DecimalIntegral *out, DCP_DecimalFormat format,
                                       dcpU64 rawBits);
DCP_Status DCP_DecimalIntegralFromDouble(DCP_DecimalIntegral *out, double value);
DCP_Status DCP_DecimalIntegralFromFloat(DCP_DecimalIntegral *out, float value);
dcpBool DCP_DecimalIntegralEquals(const DCP_DecimalIntegral *left,
                                  const DCP_DecimalIntegral *right);

void DCP_DecimalInit(DCP_Decimal *value);
DCP_Status DCP_DecimalInitFromIntegral(DCP_Decimal *out, const DCP_DecimalIntegral *integral);
DCP_Status DCP_DecimalInitFromDouble(DCP_Decimal *out, double value);
DCP_Status DCP_DecimalInitFromFloat(DCP_Decimal *out, float value);
DCP_Status DCP_DecimalToDouble(const DCP_Decimal *value, double *out);
dcpBool DCP_DecimalEquals(const DCP_Decimal *left, const DCP_Decimal *right);

DCP_Status DCP_DecimalRead(DCP_BitInput *input, DCP_DecimalFormat format, DCP_Decimal *out);
DCP_Status DCP_DecimalWrite(DCP_BitOutput *output, const DCP_Decimal *value);

DCP_END_EXTERN_C

#endif
