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
/**
 * @brief Blends 4x4 pose-space deformation matrices by weight.
 * @param matrices Array of 4x4 matrix pointers.
 * @param weights Array of blend weights.
 * @param count Number of matrices.
 * @param blended Receives the blended matrix.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PoseSpaceDeformationBlendMatrices(const float *const *matrices, const float *weights,
                                                 dcpSize count, float blended[16]);
/**
 * @brief Transforms a point by a 4x4 matrix with perspective divide.
 * @param matrix 4x4 row-major matrix.
 * @param x Point x coordinate.
 * @param y Point y coordinate.
 * @param z Point z coordinate.
 * @param transformed Receives the transformed point.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PoseSpaceDeformationTransformPoint(const float matrix[16], float x, float y, float z,
                                                  float transformed[3]);
/**
 * @brief Fills a 4x4 identity matrix.
 * @param identity Receives the identity matrix.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PoseSpaceDeformationIdentity(float identity[16]);

DCP_END_EXTERN_C

#endif
