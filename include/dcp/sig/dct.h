/*!
 * @file dcp/sig/dct.h
 * @brief Discrete cosine transform and inverse.
 * @ingroup dcp_sig
 */

#ifndef DCP_SIG_DCT_H
#define DCP_SIG_DCT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * Orthonormal DCT-II and inverse DCT-II, one- and two-dimensional.
 * Direct evaluation uses the local double-precision cosine helper.
 * One-dimensional output must not alias input; two-dimensional output
 * may alias input.  size for the 2D forms must be at least 1 and the
 * block holds size * size values in row-major order.
 */
/**
 * @brief Computes the one-dimensional orthonormal DCT-II.
 * @param input Input signal values.
 * @param output Receives transform coefficients.
 * @param length Number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DiscreteCosineTransformForward(const double *input, double *output, dcpSize length);
/**
 * @brief Computes the one-dimensional inverse DCT-II.
 * @param coefficients Input transform coefficients.
 * @param output Receives reconstructed values.
 * @param length Number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DiscreteCosineTransformInverse(const double *coefficients, double *output,
                                              dcpSize length);
/**
 * @brief Computes the two-dimensional orthonormal DCT-II.
 * @param block Input row-major block.
 * @param output Receives transform coefficients.
 * @param size Block side length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DiscreteCosineTransformForward2D(const double *block, double *output, dcpSize size);
/**
 * @brief Computes the two-dimensional inverse DCT-II.
 * @param coefficients Input coefficient block.
 * @param output Receives reconstructed block.
 * @param size Block side length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DiscreteCosineTransformInverse2D(const double *coefficients, double *output,
                                                dcpSize size);

DCP_END_EXTERN_C

#endif
