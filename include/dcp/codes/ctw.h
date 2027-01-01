/*!
 * @file dcp/codes/ctw.h
 * @brief Context Tree Weighting codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_CTW_H
#define DCP_CODES_CTW_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_CtwEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                         dcpU32 depth);
DCP_Status DCP_CtwEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              dcpU32 depth, const DCP_Allocator *allocator);
DCP_Status DCP_CtwDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
DCP_Status DCP_CtwDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
