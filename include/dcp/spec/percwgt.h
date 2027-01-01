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

typedef struct DCP_PerceptualWeights DCP_PerceptualWeights;

DCP_API DCP_Status DCP_PerceptualWeightsCreate(DCP_PerceptualWeights **out, const double *weights,
                                               dcpSize count, const DCP_Allocator *allocator);
DCP_API DCP_Status DCP_PerceptualWeightsCreateLinear(DCP_PerceptualWeights **out, dcpSize binCount,
                                                     double lowFrequencyWeight,
                                                     double highFrequencyWeight,
                                                     const DCP_Allocator *allocator);
DCP_API void DCP_PerceptualWeightsDestroy(DCP_PerceptualWeights *weights);
DCP_API DCP_Status DCP_PerceptualWeightsSize(const DCP_PerceptualWeights *weights, dcpSize *size);
DCP_API DCP_Status DCP_PerceptualWeightsWeight(const DCP_PerceptualWeights *weights, dcpSize bin,
                                               double *weight);
DCP_API DCP_Status DCP_PerceptualWeightsMaskingThreshold(const DCP_PerceptualWeights *weights,
                                                         dcpSize bin, double baseThreshold,
                                                         double *threshold);
DCP_API DCP_Status DCP_PerceptualWeightsApply(const DCP_PerceptualWeights *weights,
                                              const double *coefficients, dcpSize count,
                                              double *result);
DCP_API DCP_Status DCP_PerceptualWeightsInverse(const DCP_PerceptualWeights *weights,
                                                const double *coefficients, dcpSize count,
                                                double *result);

DCP_END_EXTERN_C

#endif
