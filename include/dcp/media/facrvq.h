/*!
 * @file dcp/media/facrvq.h
 * @brief Factorized residual vector quantization.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_FACRVQ_H
#define DCP_MEDIA_FACRVQ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

/*!
 * Quantization accumulates distances in double and stores residual and
 * reconstruction values as float, matching the Java reference arithmetic.
 * Normalization uses a local sqrt; vector comparisons in tests use 1e-6
 * tolerance for unit-codebook reconstructions.
 */

DCP_BEGIN_EXTERN_C

/**
 * @brief Stage index indicating a skipped RVQ stage.
 */
#define DCP_FACTORIZED_RVQ_SKIP (-1)

/**
 * @brief Codebook values for one factorized RVQ stage.
 */
typedef struct DCP_FactorizedRvqCodebook
{
    const float *values;
    dcpSize entryCount;
    dcpSize dimension;
} DCP_FactorizedRvqCodebook;

/**
 * @brief Normalizes a vector for factorized residual quantization.
 * @param vector Input vector.
 * @param dimension Vector dimension.
 * @param normalized Receives the normalized vector.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FactorizedRvqNormalize(const float *vector, dcpSize dimension, float *normalized);
/**
 * @brief Quantizes a vector with factorized residual vector quantization.
 * @param vector Input vector.
 * @param dimension Vector dimension.
 * @param codebooks Array of stage codebooks.
 * @param stageCount Number of stages.
 * @param indices Receives the selected index per stage.
 * @param reconstruction Receives the reconstructed vector.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FactorizedRvqQuantize(const float *vector, dcpSize dimension,
                                     const DCP_FactorizedRvqCodebook *codebooks, dcpSize stageCount,
                                     dcpI32 *indices, float *reconstruction,
                                     const DCP_Allocator *allocator);
/**
 * @brief Reconstructs a vector from factorized RVQ stage indices.
 * @param indices Stage index array.
 * @param indexCount Number of stage indices.
 * @param codebooks Array of stage codebooks.
 * @param stageCount Number of stages.
 * @param reconstruction Receives the reconstructed vector.
 * @param reconstructionCapacity Capacity of the reconstruction array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FactorizedRvqReconstruct(const dcpI32 *indices, dcpSize indexCount,
                                        const DCP_FactorizedRvqCodebook *codebooks,
                                        dcpSize stageCount, float *reconstruction,
                                        dcpSize reconstructionCapacity);

DCP_END_EXTERN_C

#endif
