/*!
 * @file dcp/prim/bigint.h
 * @brief Arbitrary-precision signed integer operations.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_BIGINT_H
#define DCP_PRIM_BIGINT_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque arbitrary-precision signed integer.
 */
typedef struct DCP_BigInteger DCP_BigInteger;

/**
 * @brief Creates a zero signed big integer with the given bit width.
 * @param out Receives the new big integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param sizeInBits Bit width of the integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigIntegerCreate(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                dcpU32 sizeInBits);
/**
 * @brief Creates a signed big integer from a 64-bit value.
 * @param out Receives the new big integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param value Initial signed value.
 * @param sizeInBits Bit width of the integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigIntegerCreateFromI64(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                       dcpI64 value, dcpU32 sizeInBits);
/**
 * @brief Creates a signed big integer from a decimal string.
 * @param out Receives the new big integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param value Decimal string to parse.
 * @param sizeInBits Bit width of the integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigIntegerCreateFromString(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                          const char *value, dcpU32 sizeInBits);
/**
 * @brief Destroys a signed big integer.
 * @param value Big integer to destroy.
 */
void DCP_BigIntegerDestroy(DCP_BigInteger *value);

/**
 * @brief Returns the configured bit width of a big integer.
 * @param value Big integer to inspect.
 */
dcpU32 DCP_BigIntegerSizeInBits(const DCP_BigInteger *value);
/**
 * @brief Returns the bit length of the absolute value.
 * @param value Big integer to inspect.
 */
dcpU32 DCP_BigIntegerMagnitudeBitLength(const DCP_BigInteger *value);
/**
 * @brief Returns whether a big integer is zero.
 * @param value Big integer to inspect.
 */
dcpBool DCP_BigIntegerIsZero(const DCP_BigInteger *value);
/**
 * @brief Returns whether a big integer is negative.
 * @param value Big integer to inspect.
 */
dcpBool DCP_BigIntegerIsNegative(const DCP_BigInteger *value);
/**
 * @brief Compares two big integers for equality.
 * @param left First big integer.
 * @param right Second big integer.
 */
dcpBool DCP_BigIntegerEquals(const DCP_BigInteger *left, const DCP_BigInteger *right);
/**
 * @brief Converts a big integer to a 64-bit signed value when it fits.
 * @param value Big integer to convert.
 * @param out Receives the converted value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigIntegerToI64(const DCP_BigInteger *value, dcpI64 *out);
/**
 * @brief Formats a big integer as a decimal string.
 * @param value Big integer to format.
 * @param buffer Destination text buffer.
 * @param capacity Capacity of the text buffer in bytes.
 * @param length Receives the number of characters written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigIntegerToString(const DCP_BigInteger *value, char *buffer, dcpSize capacity,
                                  dcpSize *length);

/**
 * @brief Reads a signed big integer from a bit input.
 * @param input Source bit input.
 * @param sizeInBits Bit width of the integer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new big integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits,
                              const DCP_Allocator *allocator, DCP_BigInteger **out);
/**
 * @brief Writes a signed big integer to a bit output.
 * @param output Destination bit output.
 * @param value Big integer to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BigIntegerWrite(DCP_BitOutput *output, const DCP_BigInteger *value);

DCP_END_EXTERN_C

#endif
