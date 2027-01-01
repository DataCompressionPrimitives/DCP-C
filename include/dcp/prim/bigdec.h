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

typedef struct DCP_BigDecimal DCP_BigDecimal;

DCP_Status DCP_BigDecimalCreate(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                dcpU32 valueBits, dcpU32 scaleBits);
DCP_Status DCP_BigDecimalCreateFromString(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                          const char *value, dcpU32 valueBits, dcpU32 scaleBits);
DCP_Status DCP_BigDecimalCreateFromParts(DCP_BigDecimal **out, const DCP_Allocator *allocator,
                                         dcpBool unscaledNegative, const char *unscaledMagnitude,
                                         dcpI32 scale, dcpU32 valueBits, dcpU32 scaleBits);
void DCP_BigDecimalDestroy(DCP_BigDecimal *value);

dcpU32 DCP_BigDecimalValueBits(const DCP_BigDecimal *value);
dcpU32 DCP_BigDecimalScaleBits(const DCP_BigDecimal *value);
dcpU64 DCP_BigDecimalSizeInBits(const DCP_BigDecimal *value);
dcpI32 DCP_BigDecimalScale(const DCP_BigDecimal *value);
dcpBool DCP_BigDecimalUnscaledIsNegative(const DCP_BigDecimal *value);
dcpBool DCP_BigDecimalEquals(const DCP_BigDecimal *left, const DCP_BigDecimal *right);
DCP_Status DCP_BigDecimalUnscaledToString(const DCP_BigDecimal *value, char *buffer,
                                          dcpSize capacity, dcpSize *length);
DCP_Status DCP_BigDecimalToString(const DCP_BigDecimal *value, char *buffer, dcpSize capacity,
                                  dcpSize *length);

DCP_Status DCP_BigDecimalRead(DCP_BitInput *input, dcpU32 valueBits, dcpU32 scaleBits,
                              const DCP_Allocator *allocator, DCP_BigDecimal **out);
DCP_Status DCP_BigDecimalWrite(DCP_BitOutput *output, const DCP_BigDecimal *value);

DCP_END_EXTERN_C

#endif
