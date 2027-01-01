/*!
 * @file dcp/loss/orthblk.h
 * @brief Orthogonal block transform helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_ORTHBLK_H
#define DCP_LOSS_ORTHBLK_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque orthogonal block compression result.
 */
typedef struct DCP_OrthBlockResult DCP_OrthBlockResult;

/**
 * @brief Compresses values with an orthogonal block transform.
 * @param out Receives the compression result.
 * @param values Input float values.
 * @param count Number of values.
 * @param blockSize Block size in elements.
 * @param maxAbsoluteError Maximum allowed absolute error.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockCompress(DCP_OrthBlockResult **out, const float *values, dcpSize count,
                                 dcpSize blockSize, double maxAbsoluteError,
                                 const DCP_Allocator *allocator);
/**
 * @brief Destroys an orthogonal block result.
 * @param result Result to destroy.
 */
void DCP_OrthBlockResultDestroy(DCP_OrthBlockResult *result);
/**
 * @brief Decompresses values from an orthogonal block result.
 * @param result Compression result.
 * @param values Receives decompressed values.
 * @param capacity Capacity of the values array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockDecompress(const DCP_OrthBlockResult *result, float *values,
                                   dcpSize capacity);
/**
 * @brief Returns the number of values in a block result.
 * @param result Result to inspect.
 * @param valueCount Receives the value count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockValueCount(const DCP_OrthBlockResult *result, dcpSize *valueCount);
/**
 * @brief Returns the block size used.
 * @param result Result to inspect.
 * @param blockSize Receives the block size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockBlockSize(const DCP_OrthBlockResult *result, dcpSize *blockSize);
/**
 * @brief Returns the maximum absolute error bound.
 * @param result Result to inspect.
 * @param error Receives the error bound.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockMaxAbsoluteError(const DCP_OrthBlockResult *result, double *error);
/**
 * @brief Returns the quantization step size.
 * @param result Result to inspect.
 * @param stepSize Receives the step size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockStepSize(const DCP_OrthBlockResult *result, double *stepSize);
/**
 * @brief Returns the number of blocks.
 * @param result Result to inspect.
 * @param blockCount Receives the block count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockBlockCount(const DCP_OrthBlockResult *result, dcpSize *blockCount);
/**
 * @brief Copies the quantized block coefficients.
 * @param result Result to inspect.
 * @param coefficients Receives quantized coefficients.
 * @param capacity Capacity of the coefficients array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OrthBlockCoefficients(const DCP_OrthBlockResult *result, dcpI32 *coefficients,
                                     dcpSize capacity);

DCP_END_EXTERN_C

#endif
