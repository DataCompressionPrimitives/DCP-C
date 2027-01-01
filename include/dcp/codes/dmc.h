/*!
 * @file dcp/codes/dmc.h
 * @brief Dynamic Markov coding engine.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_DMC_H
#define DCP_CODES_DMC_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_DmcEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_DmcEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator);
DCP_Status DCP_DmcDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
DCP_Status DCP_DmcDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
