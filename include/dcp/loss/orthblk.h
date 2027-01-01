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

typedef struct DCP_OrthBlockResult DCP_OrthBlockResult;

DCP_Status DCP_OrthBlockCompress(DCP_OrthBlockResult **out, const float *values, dcpSize count,
                                 dcpSize blockSize, double maxAbsoluteError,
                                 const DCP_Allocator *allocator);
void DCP_OrthBlockResultDestroy(DCP_OrthBlockResult *result);
DCP_Status DCP_OrthBlockDecompress(const DCP_OrthBlockResult *result, float *values,
                                   dcpSize capacity);
DCP_Status DCP_OrthBlockValueCount(const DCP_OrthBlockResult *result, dcpSize *valueCount);
DCP_Status DCP_OrthBlockBlockSize(const DCP_OrthBlockResult *result, dcpSize *blockSize);
DCP_Status DCP_OrthBlockMaxAbsoluteError(const DCP_OrthBlockResult *result, double *error);
DCP_Status DCP_OrthBlockStepSize(const DCP_OrthBlockResult *result, double *stepSize);
DCP_Status DCP_OrthBlockBlockCount(const DCP_OrthBlockResult *result, dcpSize *blockCount);
DCP_Status DCP_OrthBlockCoefficients(const DCP_OrthBlockResult *result, dcpI32 *coefficients,
                                     dcpSize capacity);

DCP_END_EXTERN_C

#endif
