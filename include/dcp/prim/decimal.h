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

/**
 * @brief IEEE-style decimal or floating-point interchange formats.
 */
typedef enum DCP_DecimalFormat
{
    DCP_DECIMAL_FORMAT_IEEE_754_HALF_16 = 0,
    DCP_DECIMAL_FORMAT_BFLOAT_16 = 1,
    DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32 = 2,
    DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64 = 3,
    DCP_DECIMAL_FORMAT_IEEE_754_QUADRUPLE_128 = 4,
    DCP_DECIMAL_FORMAT_IEEE_754_OCTUPLE_256 = 5
} DCP_DecimalFormat;

/**
 * @brief Bit layout constants for a decimal format.
 */
typedef struct DCP_DecimalFormatInfo
{
    dcpU32 signBits;
    dcpU32 exponentBits;
    dcpU32 mantissaBits;
    dcpU64 exponentBias;
} DCP_DecimalFormatInfo;

/**
 * @brief Decoded sign, exponent, mantissa and format fields.
 */
typedef struct DCP_DecimalIntegral
{
    dcpBool isNegative;
    dcpU64 exponentValue;
    dcpU64 mantissaValue;
    DCP_DecimalFormat format;
} DCP_DecimalIntegral;

/**
 * @brief Decimal value wrapper around its integral fields.
 */
typedef struct DCP_Decimal
{
    DCP_DecimalIntegral integral;
} DCP_Decimal;

/**
 * @brief Returns bit layout information for a decimal format.
 * @param format Decimal format to inspect.
 * @param info Receives the layout information.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalFormatGetInfo(DCP_DecimalFormat format, DCP_DecimalFormatInfo *info);
/**
 * @brief Splits raw bits into decimal sign, exponent and mantissa fields.
 * @param out Receives the decoded fields.
 * @param format Interpretation format.
 * @param rawBits Raw bit pattern.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalIntegralFromBits(DCP_DecimalIntegral *out, DCP_DecimalFormat format,
                                       dcpU64 rawBits);
/**
 * @brief Converts a double into its decimal integral fields.
 * @param out Receives the decoded fields.
 * @param value Double value to split.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalIntegralFromDouble(DCP_DecimalIntegral *out, double value);
/**
 * @brief Converts a float into its decimal integral fields.
 * @param out Receives the decoded fields.
 * @param value Float value to split.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalIntegralFromFloat(DCP_DecimalIntegral *out, float value);
/**
 * @brief Compares two decimal integral values for equality.
 * @param left First value.
 * @param right Second value.
 */
dcpBool DCP_DecimalIntegralEquals(const DCP_DecimalIntegral *left,
                                  const DCP_DecimalIntegral *right);

/**
 * @brief Initializes a decimal to zero.
 * @param value Decimal to initialize.
 */
void DCP_DecimalInit(DCP_Decimal *value);
/**
 * @brief Initializes a decimal from decimal integral fields.
 * @param out Receives the initialized decimal.
 * @param integral Fields to copy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalInitFromIntegral(DCP_Decimal *out, const DCP_DecimalIntegral *integral);
/**
 * @brief Initializes a decimal from a double.
 * @param out Receives the initialized decimal.
 * @param value Double value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalInitFromDouble(DCP_Decimal *out, double value);
/**
 * @brief Initializes a decimal from a float.
 * @param out Receives the initialized decimal.
 * @param value Float value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalInitFromFloat(DCP_Decimal *out, float value);
/**
 * @brief Converts a decimal to a double.
 * @param value Decimal to convert.
 * @param out Receives the double value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalToDouble(const DCP_Decimal *value, double *out);
/**
 * @brief Compares two decimals for equality.
 * @param left First decimal.
 * @param right Second decimal.
 */
dcpBool DCP_DecimalEquals(const DCP_Decimal *left, const DCP_Decimal *right);

/**
 * @brief Reads a decimal of the given format from a bit input.
 * @param input Source bit input.
 * @param format Format of the encoded decimal.
 * @param out Receives the decoded decimal.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalRead(DCP_BitInput *input, DCP_DecimalFormat format, DCP_Decimal *out);
/**
 * @brief Writes a decimal to a bit output.
 * @param output Destination bit output.
 * @param value Decimal to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DecimalWrite(DCP_BitOutput *output, const DCP_Decimal *value);

DCP_END_EXTERN_C

#endif
