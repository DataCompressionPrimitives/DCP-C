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

typedef struct DCP_BigInteger DCP_BigInteger;

DCP_Status DCP_BigIntegerCreate(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                dcpU32 sizeInBits);
DCP_Status DCP_BigIntegerCreateFromI64(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                       dcpI64 value, dcpU32 sizeInBits);
DCP_Status DCP_BigIntegerCreateFromString(DCP_BigInteger **out, const DCP_Allocator *allocator,
                                          const char *value, dcpU32 sizeInBits);
void DCP_BigIntegerDestroy(DCP_BigInteger *value);

dcpU32 DCP_BigIntegerSizeInBits(const DCP_BigInteger *value);
dcpU32 DCP_BigIntegerMagnitudeBitLength(const DCP_BigInteger *value);
dcpBool DCP_BigIntegerIsZero(const DCP_BigInteger *value);
dcpBool DCP_BigIntegerIsNegative(const DCP_BigInteger *value);
dcpBool DCP_BigIntegerEquals(const DCP_BigInteger *left, const DCP_BigInteger *right);
DCP_Status DCP_BigIntegerToI64(const DCP_BigInteger *value, dcpI64 *out);
DCP_Status DCP_BigIntegerToString(const DCP_BigInteger *value, char *buffer, dcpSize capacity,
                                  dcpSize *length);

DCP_Status DCP_BigIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits,
                              const DCP_Allocator *allocator, DCP_BigInteger **out);
DCP_Status DCP_BigIntegerWrite(DCP_BitOutput *output, const DCP_BigInteger *value);

DCP_END_EXTERN_C

#endif
