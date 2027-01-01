/*!
 * @file dcp/spec/percwgt.h
 * @brief Perceptual weighting.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_PERCEPTUAL_WEIGHTS_H
#define DCP_SPEC_PERCEPTUAL_WEIGHTS_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque perceptual frequency weight table.
 */
typedef struct DCP_PerceptualWeights DCP_PerceptualWeights;

/**
 * @brief Creates perceptual weights from an explicit array.
 * @param out Receives the new weight table.
 * @param weights Array of weight values.
 * @param count Number of weights.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PerceptualWeightsCreate(DCP_PerceptualWeights **out, const double *weights,
                                               dcpSize count, const DCP_Allocator *allocator);
/**
 * @brief Creates linearly spaced perceptual weights.
 * @param out Receives the new weight table.
 * @param binCount Number of frequency bins.
 * @param lowFrequencyWeight Weight at bin zero.
 * @param highFrequencyWeight Weight at the highest bin.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PerceptualWeightsCreateLinear(DCP_PerceptualWeights **out, dcpSize binCount,
                                                     double lowFrequencyWeight,
                                                     double highFrequencyWeight,
                                                     const DCP_Allocator *allocator);
/**
 * @brief Destroys a perceptual weight table.
 * @param weights Weight table to destroy.
 */
DCP_API void DCP_PerceptualWeightsDestroy(DCP_PerceptualWeights *weights);
/**
 * @brief Returns the number of bins in a weight table.
 * @param weights Weight table to inspect.
 * @param size Receives the bin count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PerceptualWeightsSize(const DCP_PerceptualWeights *weights, dcpSize *size);
/**
 * @brief Returns the weight for a frequency bin.
 * @param weights Weight table to query.
 * @param bin Frequency bin index.
 * @param weight Receives the bin weight.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PerceptualWeightsWeight(const DCP_PerceptualWeights *weights, dcpSize bin,
                                               double *weight);
/**
 * @brief Computes the masking threshold for a frequency bin.
 * @param weights Weight table to use.
 * @param bin Frequency bin index.
 * @param baseThreshold Base masking threshold.
 * @param threshold Receives the computed threshold.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PerceptualWeightsMaskingThreshold(const DCP_PerceptualWeights *weights,
                                                         dcpSize bin, double baseThreshold,
                                                         double *threshold);
/**
 * @brief Applies perceptual weights to coefficients.
 * @param weights Pointer to the weight array.
 * @param coefficients Input coefficients.
 * @param count Number of coefficients.
 * @param result Receives weighted coefficients.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PerceptualWeightsApply(const DCP_PerceptualWeights *weights,
                                              const double *coefficients, dcpSize count,
                                              double *result);
/**
 * @brief Removes perceptual weights from coefficients.
 * @param weights Pointer to the weight array.
 * @param coefficients Input weighted coefficients.
 * @param count Number of coefficients.
 * @param result Receives unweighted coefficients.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PerceptualWeightsInverse(const DCP_PerceptualWeights *weights,
                                                const double *coefficients, dcpSize count,
                                                double *result);

DCP_END_EXTERN_C

#endif
