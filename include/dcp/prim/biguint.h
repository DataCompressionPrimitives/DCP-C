/*!
 * @file dcp/prim/biguint.h
 * @brief Arbitrary-precision unsigned integer operations.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_BIGUINT_H
#define DCP_PRIM_BIGUINT_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque arbitrary-precision unsigned integer.
 */
typedef struct DCP_BigUnsignedInteger DCP_BigUnsignedInteger;

/**
 * @brief Creates a zero unsigned big integer with the given bit width.
 * @param out Receives the new unsigned big integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param sizeInBits Bit width of the integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigUnsignedIntegerCreate(DCP_BigUnsignedInteger **out,
                                        const DCP_Allocator *allocator, dcpU32 sizeInBits);
/**
 * @brief Creates an unsigned big integer from a 64-bit value.
 * @param out Receives the new unsigned big integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param value Initial unsigned value.
 * @param sizeInBits Bit width of the integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigUnsignedIntegerCreateFromU64(DCP_BigUnsignedInteger **out,
                                               const DCP_Allocator *allocator, dcpU64 value,
                                               dcpU32 sizeInBits);
/**
 * @brief Creates an unsigned big integer from a decimal string.
 * @param out Receives the new unsigned big integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param value Decimal string to parse.
 * @param sizeInBits Bit width of the integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigUnsignedIntegerCreateFromString(DCP_BigUnsignedInteger **out,
                                                  const DCP_Allocator *allocator, const char *value,
                                                  dcpU32 sizeInBits);
/**
 * @brief Destroys an unsigned big integer.
 * @param value Unsigned big integer to destroy.
 */
void DCP_BigUnsignedIntegerDestroy(DCP_BigUnsignedInteger *value);

/**
 * @brief Returns the configured bit width of an unsigned big integer.
 * @param value Unsigned big integer to inspect.
 */
dcpU32 DCP_BigUnsignedIntegerSizeInBits(const DCP_BigUnsignedInteger *value);
/**
 * @brief Returns the significant bit length of an unsigned big integer.
 * @param value Unsigned big integer to inspect.
 */
dcpU32 DCP_BigUnsignedIntegerBitLength(const DCP_BigUnsignedInteger *value);
/**
 * @brief Returns whether an unsigned big integer is zero.
 * @param value Unsigned big integer to inspect.
 */
dcpBool DCP_BigUnsignedIntegerIsZero(const DCP_BigUnsignedInteger *value);
/**
 * @brief Compares two unsigned big integers for equality.
 * @param left First unsigned big integer.
 * @param right Second unsigned big integer.
 */
dcpBool DCP_BigUnsignedIntegerEquals(const DCP_BigUnsignedInteger *left,
                                     const DCP_BigUnsignedInteger *right);
/**
 * @brief Converts an unsigned big integer to a 64-bit value when it fits.
 * @param value Unsigned big integer to convert.
 * @param out Receives the converted value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigUnsignedIntegerToU64(const DCP_BigUnsignedInteger *value, dcpU64 *out);
/**
 * @brief Formats an unsigned big integer as a decimal string.
 * @param value Unsigned big integer to format.
 * @param buffer Destination text buffer.
 * @param capacity Capacity of the text buffer in bytes.
 * @param length Receives the number of characters written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigUnsignedIntegerToString(const DCP_BigUnsignedInteger *value, char *buffer,
                                          dcpSize capacity, dcpSize *length);

/**
 * @brief Reads an unsigned big integer from a bit input.
 * @param input Source bit input.
 * @param sizeInBits Bit width of the integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new unsigned big integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigUnsignedIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits,
                                      const DCP_Allocator *allocator, DCP_BigUnsignedInteger **out);
/**
 * @brief Writes an unsigned big integer to a bit output.
 * @param output Destination bit output.
 * @param value Unsigned big integer to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigUnsignedIntegerWrite(DCP_BitOutput *output, const DCP_BigUnsignedInteger *value);

DCP_END_EXTERN_C

#endif
