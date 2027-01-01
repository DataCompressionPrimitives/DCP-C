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

/**
 * @brief Opaque top-k sparse encoding result.
 */
typedef struct DCP_TopKSparseResult DCP_TopKSparseResult;

/**
 * @brief Encodes a vector keeping only its top-k entries.
 * @param out Receives the sparse result.
 * @param gradient Input dense vector.
 * @param count Number of values.
 * @param topK Number of largest entries to keep.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TopKSparseEncode(DCP_TopKSparseResult **out, const float *gradient, dcpSize count,
                                dcpSize topK, const DCP_Allocator *allocator);
/**
 * @brief Destroys a top-k sparse result.
 * @param result Result to destroy.
 */
void DCP_TopKSparseDestroy(DCP_TopKSparseResult *result);
/**
 * @brief Decodes a dense vector from a top-k sparse result.
 * @param result Sparse result to decode.
 * @param dense Receives the dense vector.
 * @param capacity Capacity of the dense array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TopKSparseDecode(const DCP_TopKSparseResult *result, float *dense, dcpSize capacity);
/**
 * @brief Returns the original vector length.
 * @param result Result to inspect.
 * @param length Receives the original length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TopKSparseLength(const DCP_TopKSparseResult *result, dcpSize *length);
/**
 * @brief Returns the top-k count.
 * @param result Result to inspect.
 * @param topK Receives the top-k count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TopKSparseTopK(const DCP_TopKSparseResult *result, dcpSize *topK);
/**
 * @brief Copies the retained indices.
 * @param result Result to inspect.
 * @param indices Receives retained indices.
 * @param capacity Capacity of the indices array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TopKSparseIndices(const DCP_TopKSparseResult *result, dcpSize *indices,
                                 dcpSize capacity);
/**
 * @brief Copies the retained values.
 * @param result Result to inspect.
 * @param values Receives retained values.
 * @param capacity Capacity of the values array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TopKSparseValues(const DCP_TopKSparseResult *result, float *values,
                                dcpSize capacity);
/**
 * @brief Copies the residual vector.
 * @param result Result to inspect.
 * @param residual Receives the residual values.
 * @param capacity Capacity of the residual array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TopKSparseResidual(const DCP_TopKSparseResult *result, float *residual,
                                  dcpSize capacity);

DCP_END_EXTERN_C

#endif
