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

#define DCP_FACTORIZED_RVQ_SKIP (-1)

typedef struct DCP_FactorizedRvqCodebook
{
    const float *values;
    dcpSize entryCount;
    dcpSize dimension;
} DCP_FactorizedRvqCodebook;

DCP_Status DCP_FactorizedRvqNormalize(const float *vector, dcpSize dimension, float *normalized);
DCP_Status DCP_FactorizedRvqQuantize(const float *vector, dcpSize dimension,
                                     const DCP_FactorizedRvqCodebook *codebooks, dcpSize stageCount,
                                     dcpI32 *indices, float *reconstruction,
                                     const DCP_Allocator *allocator);
DCP_Status DCP_FactorizedRvqReconstruct(const dcpI32 *indices, dcpSize indexCount,
                                        const DCP_FactorizedRvqCodebook *codebooks,
                                        dcpSize stageCount, float *reconstruction,
                                        dcpSize reconstructionCapacity);

DCP_END_EXTERN_C

#endif
