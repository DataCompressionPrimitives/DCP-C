/*!
 * @file dcp/loss/hll.h
 * @brief HyperLogLog cardinality sketch.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_HLL_H
#define DCP_LOSS_HLL_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_HyperLogLog DCP_HyperLogLog;

DCP_Status DCP_HyperLogLogCreate(DCP_HyperLogLog **out, dcpSize precision,
                                 const DCP_Allocator *allocator);
void DCP_HyperLogLogDestroy(DCP_HyperLogLog *sketch);
DCP_Status DCP_HyperLogLogAdd(DCP_HyperLogLog *sketch, dcpI64 value);
DCP_Status DCP_HyperLogLogEstimate(const DCP_HyperLogLog *sketch, double *estimate);
DCP_Status DCP_HyperLogLogWrite(const DCP_HyperLogLog *sketch, DCP_BitOutput *output);
DCP_Status DCP_HyperLogLogRead(DCP_HyperLogLog **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator);
DCP_Status DCP_HyperLogLogPrecision(const DCP_HyperLogLog *sketch, dcpSize *precision);
DCP_Status DCP_HyperLogLogRegisters(const DCP_HyperLogLog *sketch, dcpU8 *registers,
                                    dcpSize capacity, dcpSize *registerCount);

DCP_END_EXTERN_C

#endif
