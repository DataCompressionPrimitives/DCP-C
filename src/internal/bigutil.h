#ifndef DCP_INTERNAL_BIG_UTIL_H
#define DCP_INTERNAL_BIG_UTIL_H

#include "dcp/types.h"
#include "dcp/status.h"
#include "dcp/alloc.h"
#include "dcp/io/bitin.h"
#include "dcp/io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef struct dcpBigNat
{
    dcpU32 *limbs;
    dcpSize count;
    dcpSize capacity;
} dcpBigNat;

void dcpBigNatInit(dcpBigNat *value);
void dcpBigNatFree(const DCP_Allocator *allocator, dcpBigNat *value);
DCP_Status dcpBigNatCopy(const DCP_Allocator *allocator, dcpBigNat *destination,
                         const dcpBigNat *source);
DCP_Status dcpBigNatSetU64(const DCP_Allocator *allocator, dcpBigNat *value, dcpU64 input);
DCP_Status dcpBigNatFromDecimal(const DCP_Allocator *allocator, dcpBigNat *value,
                                const char *digits, dcpSize length);
dcpBool dcpBigNatIsZero(const dcpBigNat *value);
int dcpBigNatCompare(const dcpBigNat *left, const dcpBigNat *right);
dcpU32 dcpBigNatBitLength(const dcpBigNat *value);
dcpBool dcpBigNatGetBit(const dcpBigNat *value, dcpU32 bitIndex);
DCP_Status dcpBigNatToU64(const dcpBigNat *value, dcpU64 *out);
DCP_Status dcpBigNatMulAddSmall(const DCP_Allocator *allocator, dcpBigNat *value, dcpU32 multiplier,
                                dcpU32 addend);
dcpU32 dcpBigNatDivSmall(dcpBigNat *value, dcpU32 divisor);
DCP_Status dcpBigNatFormatDecimal(const dcpBigNat *value, const DCP_Allocator *allocator,
                                  char *buffer, dcpSize capacity, dcpSize *length);
DCP_Status dcpBigNatReadBits(DCP_BitInput *input, dcpU32 bitCount, const DCP_Allocator *allocator,
                             dcpBigNat *out);
DCP_Status dcpBigNatWriteBits(DCP_BitOutput *output, const dcpBigNat *value, dcpU32 bitCount);
DCP_Status dcpBigNatReadSignedBits(DCP_BitInput *input, dcpU32 totalBits,
                                   const DCP_Allocator *allocator, dcpBigNat *magnitude,
                                   dcpBool *isNegative);
DCP_Status dcpBigNatWriteSignedBits(DCP_BitOutput *output, const dcpBigNat *magnitude,
                                    dcpBool isNegative, dcpU32 totalBits);

DCP_END_EXTERN_C

#endif
