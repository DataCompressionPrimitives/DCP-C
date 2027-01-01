/*!
 * @file dcp/gfx/qspline.h
 * @brief Quadratic spline helpers.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_QSPLINE_H
#define DCP_GFX_QSPLINE_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * Unit-quaternion spherical linear interpolation in component order
 * (x, y, z, w).  t must be in [0, 1].  Quaternions are normalized and
 * negated into the same hemisphere before interpolation.  The local
 * math helpers use no libm; results agree with the Java double path
 * within about 1e-12 before the final single-precision rounding.
 */
/**
 * @brief Interpolates two unit quaternions with slerp.
 * @param start Start quaternion in x, y, z, w order.
 * @param end End quaternion in x, y, z, w order.
 * @param t Interpolation factor in [0, 1].
 * @param result Receives the interpolated quaternion.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_QuaternionSplineSlerp(const float start[4], const float end[4], double t,
                                     float result[4]);

DCP_END_EXTERN_C

#endif
