/*!
 * @file dcp/codes/huffman.h
 * @brief Static Huffman encoder and decoder.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_HUFFMAN_H
#define DCP_CODES_HUFFMAN_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_HuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_HuffmanEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                  const DCP_Allocator *allocator);
DCP_Status DCP_HuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
