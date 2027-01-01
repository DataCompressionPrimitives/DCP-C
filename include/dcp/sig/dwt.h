/*!
 * @file dcp/sig/dwt.h
 * @brief Discrete wavelet transform and inverse.
 * @ingroup dcp_sig
 */

#ifndef DCP_SIG_DWT_H
#define DCP_SIG_DWT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * One-level lifting wavelet transforms for even-length signals.
 * Forward output is packed as approximation (even) coefficients followed
 * by detail (odd) coefficients; inverse accepts that packed layout.
 * Haar, LeGall 5/3 and CDF 9/7 match the Java reference constants and
 * lifting order.  The integer forms use floor arithmetic shifts and are
 * exactly reversible.  Double-precision forms use the local math helpers
 * (no libm dependency); CDF 9/7 round trips are within about 1e-12.
 */
DCP_Status DCP_DiscreteWaveletTransformHaarForward(const double *input, double *output,
                                                   dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformHaarInverse(const double *input, double *output,
                                                   dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformLift53Forward(const double *input, double *output,
                                                     dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformLift53Inverse(const double *input, double *output,
                                                     dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformLift97Forward(const double *input, double *output,
                                                     dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformLift97Inverse(const double *input, double *output,
                                                     dcpSize length);

DCP_Status DCP_DiscreteWaveletTransformHaarForwardInt(const dcpI32 *input, dcpI32 *output,
                                                      dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformHaarInverseInt(const dcpI32 *input, dcpI32 *output,
                                                      dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformLift53ForwardInt(const dcpI32 *input, dcpI32 *output,
                                                        dcpSize length);
DCP_Status DCP_DiscreteWaveletTransformLift53InverseInt(const dcpI32 *input, dcpI32 *output,
                                                        dcpSize length);

DCP_END_EXTERN_C

#endif
