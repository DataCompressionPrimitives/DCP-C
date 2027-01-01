/*!
 * @file dcp/sig/fft.h
 * @brief Radix-2 Cooley-Tukey FFT and inverse.
 * @ingroup dcp_sig
 */

#ifndef DCP_SIG_FFT_H
#define DCP_SIG_FFT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * In-place radix-2 Cooley-Tukey FFT for power-of-two lengths.
 * Forward uses the negative exponent, inverse uses the positive exponent
 * and normalizes by length.  Twiddles are precomputed with the local
 * double-precision sin/cos helpers (no libm dependency); because each
 * twiddle is evaluated directly rather than accumulated repeatedly,
 * round trips stay well within 1e-9 for transform lengths up to 2048.
 * A length of zero succeeds without touching the arrays.
 */
/**
 * @brief Computes an in-place forward radix-2 FFT.
 * @param real Real parts, transformed in place.
 * @param imaginary Imaginary parts, transformed in place.
 * @param length Number of complex samples (power of two).
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FastFourierTransformForward(double *real, double *imaginary, dcpSize length);
/**
 * @brief Computes an in-place inverse radix-2 FFT.
 * @param real Real parts, transformed in place.
 * @param imaginary Imaginary parts, transformed in place.
 * @param length Number of complex samples (power of two).
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FastFourierTransformInverse(double *real, double *imaginary, dcpSize length);

DCP_END_EXTERN_C

#endif
