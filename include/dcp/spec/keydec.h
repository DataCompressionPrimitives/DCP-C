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

DCP_API DCP_Status DCP_KeyframeDecimatorSelect(const double *times, const double *values,
                                               dcpSize sampleCount, dcpSize dimensionCount,
                                               double maxError, const DCP_Allocator *allocator,
                                               dcpSize **keyframesOut, dcpSize *keyframeCountOut);
DCP_API DCP_Status DCP_KeyframeDecimatorReconstruct(const double *times, const double *values,
                                                    dcpSize sampleCount, dcpSize dimensionCount,
                                                    const dcpSize *keyframes, dcpSize keyframeCount,
                                                    double *result);

DCP_END_EXTERN_C

#endif
