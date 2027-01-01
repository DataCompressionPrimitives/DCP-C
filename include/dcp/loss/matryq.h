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

/**
 * @brief Sentinel value meaning no Matryoshka bound.
 */
#define DCP_MATRYOSHKA_UNBOUNDED ((dcpI64) - 1)

/**
 * @brief Limits for Matryoshka nested quantization.
 */
typedef struct DCP_MatryoshkaHint
{
    dcpI64 logicalUnitCount;
    dcpI64 maxBitsToRead;
    dcpI64 maxQualityLayer;
} DCP_MatryoshkaHint;

/**
 * @brief Opaque Matryoshka quantization result.
 */
typedef struct DCP_MatryoshkaResult DCP_MatryoshkaResult;

/**
 * @brief Initializes a Matryoshka quantization hint.
 * @param hint Hint to initialize.
 * @param logicalUnitCount Number of logical units.
 * @param maxBitsToRead Maximum bits to read, or DCP_MATRYOSHKA_UNBOUNDED.
 * @param maxQualityLayer Maximum quality layer, or DCP_MATRYOSHKA_UNBOUNDED.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MatryoshkaHintInit(DCP_MatryoshkaHint *hint, dcpI64 logicalUnitCount,
                                  dcpI64 maxBitsToRead, dcpI64 maxQualityLayer);
/**
 * @brief Checks whether a quality layer is allowed by a hint.
 * @param hint Hint to test.
 * @param layer Quality layer index.
 * @param allowed Receives DCP_TRUE when allowed.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MatryoshkaHintAllowsLayer(const DCP_MatryoshkaHint *hint, dcpSize layer,
                                         dcpBool *allowed);
/**
 * @brief Quantizes a vector into nested prefix layers.
 * @param out Receives the quantization result.
 * @param vector Input float vector.
 * @param count Number of values.
 * @param prefixDimensions Prefix sizes for each layer.
 * @param prefixCount Number of prefixes.
 * @param hint Quantization hint.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MatryoshkaQuantize(DCP_MatryoshkaResult **out, const float *vector, dcpSize count,
                                  const dcpSize *prefixDimensions, dcpSize prefixCount,
                                  const DCP_MatryoshkaHint *hint, const DCP_Allocator *allocator);
/**
 * @brief Destroys a Matryoshka result.
 * @param result Result to destroy.
 */
void DCP_MatryoshkaResultDestroy(DCP_MatryoshkaResult *result);
/**
 * @brief Returns the number of layers in a result.
 * @param result Result to inspect.
 * @param layerCount Receives the layer count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MatryoshkaLayerCount(const DCP_MatryoshkaResult *result, dcpSize *layerCount);
/**
 * @brief Returns a borrowed pointer to a layer's values.
 * @param result Result to inspect.
 * @param layer Layer index.
 * @param values Receives a borrowed pointer to layer values.
 * @param count Receives the number of values in the layer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MatryoshkaLayer(const DCP_MatryoshkaResult *result, dcpSize layer,
                               const float **values, dcpSize *count);
/**
 * @brief Copies the values of a layer into a caller buffer.
 * @param result Result to inspect.
 * @param layer Layer index.
 * @param values Receives copied layer values.
 * @param capacity Capacity of the values array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MatryoshkaLayerCopy(const DCP_MatryoshkaResult *result, dcpSize layer, float *values,
                                   dcpSize capacity);

DCP_END_EXTERN_C

#endif
