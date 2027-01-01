/*!
 * @file dcp/codes/ppm.h
 * @brief Prediction by Partial Matching codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_PPM_H
#define DCP_CODES_PPM_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_PpmEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_PpmEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator);
DCP_Status DCP_PpmDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
DCP_Status DCP_PpmDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
