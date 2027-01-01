/*!
 * @file dcp/spec/motion.h
 * @brief Motion vector prediction and compensation.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_MOTION_H
#define DCP_SPEC_MOTION_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Searches for the best motion vector within a radius.
 * @param previous Previous reference frame.
 * @param current Current frame.
 * @param width Frame width.
 * @param height Frame height.
 * @param searchRadius Motion search radius in pixels.
 * @param bestDx Receives the best horizontal displacement.
 * @param bestDy Receives the best vertical displacement.
 * @param bestSad Receives the sum of absolute differences for the best vector.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MotionFindBest(const dcpU8 *previous, const dcpU8 *current, dcpI32 width,
                              dcpI32 height, dcpI32 searchRadius, dcpI32 *bestDx, dcpI32 *bestDy,
                              dcpI64 *bestSad);
/**
 * @brief Builds a motion-compensated prediction from a previous frame.
 * @param previous Previous reference frame.
 * @param width Frame width.
 * @param height Frame height.
 * @param dx Horizontal displacement.
 * @param dy Vertical displacement.
 * @param prediction Receives the predicted frame.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MotionPredict(const dcpU8 *previous, dcpI32 width, dcpI32 height, dcpI32 dx,
                             dcpI32 dy, dcpU8 *prediction);
/**
 * @brief Computes the motion-compensated residual between frames.
 * @param previous Previous reference frame.
 * @param current Current frame.
 * @param width Frame width.
 * @param height Frame height.
 * @param dx Horizontal displacement.
 * @param dy Vertical displacement.
 * @param residual Receives the residual frame.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MotionResidual(const dcpU8 *previous, const dcpU8 *current, dcpI32 width,
                              dcpI32 height, dcpI32 dx, dcpI32 dy, dcpU8 *residual);
/**
 * @brief Reconstructs a frame from a previous frame and residual.
 * @param previous Previous reference frame.
 * @param residual Residual frame.
 * @param width Frame width.
 * @param height Frame height.
 * @param dx Horizontal displacement.
 * @param dy Vertical displacement.
 * @param reconstructed Receives the reconstructed frame.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MotionReconstruct(const dcpU8 *previous, const dcpU8 *residual, dcpI32 width,
                                 dcpI32 height, dcpI32 dx, dcpI32 dy, dcpU8 *reconstructed);

DCP_END_EXTERN_C

#endif
