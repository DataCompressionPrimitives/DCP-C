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

DCP_Status DCP_MotionFindBest(const dcpU8 *previous, const dcpU8 *current, dcpI32 width,
                              dcpI32 height, dcpI32 searchRadius, dcpI32 *bestDx, dcpI32 *bestDy,
                              dcpI64 *bestSad);
DCP_Status DCP_MotionPredict(const dcpU8 *previous, dcpI32 width, dcpI32 height, dcpI32 dx,
                             dcpI32 dy, dcpU8 *prediction);
DCP_Status DCP_MotionResidual(const dcpU8 *previous, const dcpU8 *current, dcpI32 width,
                              dcpI32 height, dcpI32 dx, dcpI32 dy, dcpU8 *residual);
DCP_Status DCP_MotionReconstruct(const dcpU8 *previous, const dcpU8 *residual, dcpI32 width,
                                 dcpI32 height, dcpI32 dx, dcpI32 dy, dcpU8 *reconstructed);

DCP_END_EXTERN_C

#endif
