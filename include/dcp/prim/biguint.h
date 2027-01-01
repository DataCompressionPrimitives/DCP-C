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

typedef struct DCP_BigUnsignedInteger DCP_BigUnsignedInteger;

DCP_Status DCP_BigUnsignedIntegerCreate(DCP_BigUnsignedInteger **out,
                                        const DCP_Allocator *allocator, dcpU32 sizeInBits);
DCP_Status DCP_BigUnsignedIntegerCreateFromU64(DCP_BigUnsignedInteger **out,
                                               const DCP_Allocator *allocator, dcpU64 value,
                                               dcpU32 sizeInBits);
DCP_Status DCP_BigUnsignedIntegerCreateFromString(DCP_BigUnsignedInteger **out,
                                                  const DCP_Allocator *allocator, const char *value,
                                                  dcpU32 sizeInBits);
void DCP_BigUnsignedIntegerDestroy(DCP_BigUnsignedInteger *value);

dcpU32 DCP_BigUnsignedIntegerSizeInBits(const DCP_BigUnsignedInteger *value);
dcpU32 DCP_BigUnsignedIntegerBitLength(const DCP_BigUnsignedInteger *value);
dcpBool DCP_BigUnsignedIntegerIsZero(const DCP_BigUnsignedInteger *value);
dcpBool DCP_BigUnsignedIntegerEquals(const DCP_BigUnsignedInteger *left,
                                     const DCP_BigUnsignedInteger *right);
DCP_Status DCP_BigUnsignedIntegerToU64(const DCP_BigUnsignedInteger *value, dcpU64 *out);
DCP_Status DCP_BigUnsignedIntegerToString(const DCP_BigUnsignedInteger *value, char *buffer,
                                          dcpSize capacity, dcpSize *length);

DCP_Status DCP_BigUnsignedIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits,
                                      const DCP_Allocator *allocator, DCP_BigUnsignedInteger **out);
DCP_Status DCP_BigUnsignedIntegerWrite(DCP_BitOutput *output, const DCP_BigUnsignedInteger *value);

DCP_END_EXTERN_C

#endif
