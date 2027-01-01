/*!
 * @file dcp/loss/topkdel.h
 * @brief Top-k deletion sketch helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_TOPKDEL_H
#define DCP_LOSS_TOPKDEL_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_TopKSparseResult DCP_TopKSparseResult;

DCP_Status DCP_TopKSparseEncode(DCP_TopKSparseResult **out, const float *gradient, dcpSize count,
                                dcpSize topK, const DCP_Allocator *allocator);
void DCP_TopKSparseDestroy(DCP_TopKSparseResult *result);
DCP_Status DCP_TopKSparseDecode(const DCP_TopKSparseResult *result, float *dense, dcpSize capacity);
DCP_Status DCP_TopKSparseLength(const DCP_TopKSparseResult *result, dcpSize *length);
DCP_Status DCP_TopKSparseTopK(const DCP_TopKSparseResult *result, dcpSize *topK);
DCP_Status DCP_TopKSparseIndices(const DCP_TopKSparseResult *result, dcpSize *indices,
                                 dcpSize capacity);
DCP_Status DCP_TopKSparseValues(const DCP_TopKSparseResult *result, float *values,
                                dcpSize capacity);
DCP_Status DCP_TopKSparseResidual(const DCP_TopKSparseResult *result, float *residual,
                                  dcpSize capacity);

DCP_END_EXTERN_C

#endif
