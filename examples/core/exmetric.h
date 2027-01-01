#ifndef DCP_EXAMPLES_EXMETRIC_H
#define DCP_EXAMPLES_EXMETRIC_H

#include <dcp/dcp.h>

DCP_BEGIN_EXTERN_C

double EX_Psnr(const dcpI32 *original, const dcpI32 *reconstructed, dcpSize count);
double EX_Snr(const dcpI16 *original, const dcpI16 *reconstructed, dcpSize count);
double EX_RelativeError(const float *expected, const float *actual, dcpSize count);

DCP_END_EXTERN_C

#endif
