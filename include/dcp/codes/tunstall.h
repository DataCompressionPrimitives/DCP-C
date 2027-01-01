/*!
 * @file dcp/codes/tunstall.h
 * @brief Tunstall dictionary codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_TUNSTALL_H
#define DCP_CODES_TUNSTALL_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

#define DCP_TUNSTALL_DEFAULT_CODE_BITS 8

DCP_Status DCP_TunstallEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              dcpU32 codeBits);
DCP_Status DCP_TunstallEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                   dcpU32 codeBits, const DCP_Allocator *allocator);
DCP_Status DCP_TunstallDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
DCP_Status DCP_TunstallDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                                   const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
