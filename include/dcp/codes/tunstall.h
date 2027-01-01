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

/**
 * @brief Default code width for Tunstall coding.
 */
#define DCP_TUNSTALL_DEFAULT_CODE_BITS 8

/**
 * @brief Encodes input with Tunstall dictionary coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param codeBits Number of bits per Tunstall code.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TunstallEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              dcpU32 codeBits);
/**
 * @brief Encodes input with Tunstall dictionary coding using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param codeBits Number of bits per Tunstall code.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TunstallEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                   dcpU32 codeBits, const DCP_Allocator *allocator);
/**
 * @brief Decodes Tunstall coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TunstallDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
/**
 * @brief Decodes Tunstall coded input using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TunstallDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                                   const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
