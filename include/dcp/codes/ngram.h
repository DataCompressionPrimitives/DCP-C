/*!
 * @file dcp/codes/ngram.h
 * @brief N-gram context model codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_NGRAM_H
#define DCP_CODES_NGRAM_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_NgramEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                           dcpU32 order);
DCP_Status DCP_NgramEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                dcpU32 order, const DCP_Allocator *allocator);
DCP_Status DCP_NgramDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
DCP_Status DCP_NgramDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                                const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
