/*!
 * @file dcp/codes/shanfan.h
 * @brief Shannon-Fano prefix code codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_SHANFAN_H
#define DCP_CODES_SHANFAN_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_ShannonFanoEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_ShannonFanoEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                      dcpSize inputLength, const DCP_Allocator *allocator);
DCP_Status DCP_ShannonFanoDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
