/*!
 * @file dcp/sig/mdct.h
 * @brief Modified discrete cosine transform.
 * @ingroup dcp_sig
 */

#ifndef DCP_SIG_MDCT_H
#define DCP_SIG_MDCT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * Modified Discrete Cosine Transform for lapped audio frames.
 * A frame has frameLength (2N) samples and produces N coefficients;
 * the inverse maps N coefficients back to 2N samples.  The direct forms
 * evaluate the cosine sum; the fast forms use the radix-2 FFT when the
 * coefficient count is a power of two and fall back to the direct form
 * otherwise, matching the Java reference.  sineWindow fills frameLength
 * values with sin(pi * (i + 0.5) / frameLength).  Round trips rely on a
 * TDAC window and overlap-add; direct and fast forms agree within 1e-8.
 */
DCP_Status DCP_ModifiedDiscreteCosineTransformForward(const double *frame, dcpSize frameLength,
                                                      double *spectrum);
DCP_Status DCP_ModifiedDiscreteCosineTransformInverse(const double *spectrum,
                                                      dcpSize spectrumLength, double *frame);
DCP_Status DCP_ModifiedDiscreteCosineTransformForwardFast(const double *frame, dcpSize frameLength,
                                                          double *spectrum);
DCP_Status DCP_ModifiedDiscreteCosineTransformInverseFast(const double *spectrum,
                                                          dcpSize spectrumLength, double *frame);
DCP_Status DCP_ModifiedDiscreteCosineTransformSineWindow(double *window, dcpSize frameLength);

DCP_END_EXTERN_C

#endif
