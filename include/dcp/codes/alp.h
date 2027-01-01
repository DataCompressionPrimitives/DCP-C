/*!
 * @file dcp/codes/alp.h
 * @brief Adaptive Lossless floating-Point (ALP) encoder.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_ALP_H
#define DCP_CODES_ALP_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_AlpWriteDoubles(DCP_BitOutput *output, const double *values, dcpSize count);
DCP_Status DCP_AlpReadDoubles(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);
DCP_Status DCP_AlpWriteFloats(DCP_BitOutput *output, const float *values, dcpSize count);
DCP_Status DCP_AlpReadFloats(DCP_BitInput *input, float *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
