/*!
 * @file dcp/spec/keydec.h
 * @brief Keyframe decoding helpers.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_KEYFRAME_DECIMATOR_H
#define DCP_SPEC_KEYFRAME_DECIMATOR_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Selects keyframe sample indices within an error bound.
 * @param times Sample times.
 * @param values Sample values.
 * @param sampleCount Number of samples.
 * @param dimensionCount Number of dimensions per sample.
 * @param maxError Maximum allowed reconstruction error.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param keyframesOut Receives an allocated keyframe index array.
 * @param keyframeCountOut Receives the number of keyframes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_KeyframeDecimatorSelect(const double *times, const double *values,
                                               dcpSize sampleCount, dcpSize dimensionCount,
                                               double maxError, const DCP_Allocator *allocator,
                                               dcpSize **keyframesOut, dcpSize *keyframeCountOut);
/**
 * @brief Reconstructs samples from keyframe indices.
 * @param times Sample times.
 * @param values Sample values.
 * @param sampleCount Number of samples.
 * @param dimensionCount Number of dimensions per sample.
 * @param keyframes Keyframe index array.
 * @param keyframeCount Number of keyframes.
 * @param result Receives reconstructed values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_KeyframeDecimatorReconstruct(const double *times, const double *values,
                                                    dcpSize sampleCount, dcpSize dimensionCount,
                                                    const dcpSize *keyframes, dcpSize keyframeCount,
                                                    double *result);

DCP_END_EXTERN_C

#endif
