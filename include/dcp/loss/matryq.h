/*!
 * @file dcp/loss/matryq.h
 * @brief Matryoshka nested quantization.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_MATRYQ_H
#define DCP_LOSS_MATRYQ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

#define DCP_MATRYOSHKA_UNBOUNDED ((dcpI64) - 1)

typedef struct DCP_MatryoshkaHint
{
    dcpI64 logicalUnitCount;
    dcpI64 maxBitsToRead;
    dcpI64 maxQualityLayer;
} DCP_MatryoshkaHint;

typedef struct DCP_MatryoshkaResult DCP_MatryoshkaResult;

DCP_Status DCP_MatryoshkaHintInit(DCP_MatryoshkaHint *hint, dcpI64 logicalUnitCount,
                                  dcpI64 maxBitsToRead, dcpI64 maxQualityLayer);
DCP_Status DCP_MatryoshkaHintAllowsLayer(const DCP_MatryoshkaHint *hint, dcpSize layer,
                                         dcpBool *allowed);
DCP_Status DCP_MatryoshkaQuantize(DCP_MatryoshkaResult **out, const float *vector, dcpSize count,
                                  const dcpSize *prefixDimensions, dcpSize prefixCount,
                                  const DCP_MatryoshkaHint *hint, const DCP_Allocator *allocator);
void DCP_MatryoshkaResultDestroy(DCP_MatryoshkaResult *result);
DCP_Status DCP_MatryoshkaLayerCount(const DCP_MatryoshkaResult *result, dcpSize *layerCount);
DCP_Status DCP_MatryoshkaLayer(const DCP_MatryoshkaResult *result, dcpSize layer,
                               const float **values, dcpSize *count);
DCP_Status DCP_MatryoshkaLayerCopy(const DCP_MatryoshkaResult *result, dcpSize layer, float *values,
                                   dcpSize capacity);

DCP_END_EXTERN_C

#endif
