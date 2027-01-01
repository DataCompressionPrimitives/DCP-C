/*!
 * @file dcp/gfx/psd.h
 * @brief Point splat data helpers.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_PSD_H
#define DCP_GFX_PSD_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * Pose-space deformation matrix blending and point transformation helpers.
 * Matrices are 4x4 row-major arrays of 16 floats.  BlendMatrices requires a
 * non-empty set of matrices/weights of equal count, finite non-negative
 * weights with a positive sum, and finite matrix entries; normalization is
 * by the weight sum in single precision, matching the Java reference.
 * TransformPoint performs the perspective divide and rejects w == 0.
 */
DCP_Status DCP_PoseSpaceDeformationBlendMatrices(const float *const *matrices, const float *weights,
                                                 dcpSize count, float blended[16]);
DCP_Status DCP_PoseSpaceDeformationTransformPoint(const float matrix[16], float x, float y, float z,
                                                  float transformed[3]);
DCP_Status DCP_PoseSpaceDeformationIdentity(float identity[16]);

DCP_END_EXTERN_C

#endif
