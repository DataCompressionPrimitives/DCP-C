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
DCP_Status DCP_DiscreteCosineTransformForward(const double *input, double *output, dcpSize length);
DCP_Status DCP_DiscreteCosineTransformInverse(const double *coefficients, double *output,
                                              dcpSize length);
DCP_Status DCP_DiscreteCosineTransformForward2D(const double *block, double *output, dcpSize size);
DCP_Status DCP_DiscreteCosineTransformInverse2D(const double *coefficients, double *output,
                                                dcpSize size);

DCP_END_EXTERN_C

#endif
