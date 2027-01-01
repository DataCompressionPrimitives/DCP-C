/*!
 * @file dcp/prim/bigdec.h
 * @brief Arbitrary-precision signed decimal operations.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_BIGDEC_H
#define DCP_PRIM_BIGDEC_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque arbitrary-precision signed decimal.
 */
typedef struct DCP_BigDecimal DCP_BigDecimal;

/**
 * @brief Creates a zero big decimal with the given bit widths.
 * @param out Receives the new big decimal.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param valueBits Bit width of the unscaled value.
 * @param scaleBits Bit width of the scale.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigDecimalCreate(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                dcpU32 valueBits, dcpU32 scaleBits);
/**
 * @brief Creates a big decimal from its decimal string.
 * @param out Receives the new big decimal.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param value Decimal string to parse.
 * @param valueBits Bit width of the unscaled value.
 * @param scaleBits Bit width of the scale.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigDecimalCreateFromString(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                          const char *value, dcpU32 valueBits, dcpU32 scaleBits);
/**
 * @brief Creates a big decimal from sign, magnitude and scale parts.
 * @param out Receives the new big decimal.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param unscaledNegative Non-zero for a negative value.
 * @param unscaledMagnitude Decimal magnitude string.
 * @param scale Decimal scale exponent.
 * @param valueBits Bit width of the unscaled value.
 * @param scaleBits Bit width of the scale.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigDecimalCreateFromParts(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                         dcpBool unscaledNegative, const char *unscaledMagnitude,
                                         dcpI32 scale, dcpU32 valueBits, dcpU32 scaleBits);
/**
 * @brief Destroys a big decimal.
 * @param value Big decimal to destroy.
 */
void DCP_BigDecimalDestroy(DCP_BigDecimal *value);

/**
 * @brief Returns the value bit width of a big decimal.
 * @param value Big decimal to inspect.
 */
dcpU32 DCP_BigDecimalValueBits(const DCP_BigDecimal *value);
/**
 * @brief Returns the scale bit width of a big decimal.
 * @param value Big decimal to inspect.
 */
dcpU32 DCP_BigDecimalScaleBits(const DCP_BigDecimal *value);
/**
 * @brief Returns the serialized size of a big decimal in bits.
 * @param value Big decimal to inspect.
 */
dcpU64 DCP_BigDecimalSizeInBits(const DCP_BigDecimal *value);
/**
 * @brief Returns the decimal scale exponent.
 * @param value Big decimal to inspect.
 */
dcpI32 DCP_BigDecimalScale(const DCP_BigDecimal *value);
/**
 * @brief Returns whether the unscaled value is negative.
 * @param value Big decimal to inspect.
 */
dcpBool DCP_BigDecimalUnscaledIsNegative(const DCP_BigDecimal *value);
/**
 * @brief Compares two big decimals for equality.
 * @param left First big decimal.
 * @param right Second big decimal.
 */
dcpBool DCP_BigDecimalEquals(const DCP_BigDecimal *left, const DCP_BigDecimal *right);
/**
 * @brief Formats the unscaled big decimal value as text.
 * @param value Big decimal to format.
 * @param buffer Destination text buffer.
 * @param capacity Capacity of the text buffer in bytes.
 * @param length Receives the number of characters written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigDecimalUnscaledToString(const DCP_BigDecimal *value, char *buffer,
                                          dcpSize capacity, dcpSize *length);
/**
 * @brief Formats the big decimal value as text.
 * @param value Big decimal to format.
 * @param buffer Destination text buffer.
 * @param capacity Capacity of the text buffer in bytes.
 * @param length Receives the number of characters written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigDecimalToString(const DCP_BigDecimal *value, char *buffer, dcpSize capacity,
                                  dcpSize *length);

/**
 * @brief Reads a big decimal from a bit input.
 * @param input Source bit input.
 * @param valueBits Bit width of the value.
 * @param scaleBits Bit width of the scale.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new big decimal.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigDecimalRead(DCP_BitInput *input, dcpU32 valueBits, dcpU32 scaleBits,
                              const DCP_Allocator *allocator, DCP_BigDecimal **out);
/**
 * @brief Writes a big decimal to a bit output.
 * @param output Destination bit output.
 * @param value Big decimal to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigDecimalWrite(DCP_BitOutput *output, const DCP_BigDecimal *value);

DCP_END_EXTERN_C

#endif
