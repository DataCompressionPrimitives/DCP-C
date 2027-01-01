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

/**
 * @brief Encodes input with context tree weighting.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param depth Context tree depth.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CtwEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                         dcpU32 depth);
/**
 * @brief Encodes input with context tree weighting using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param depth Context tree depth.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CtwEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              dcpU32 depth, const DCP_Allocator *allocator);
/**
 * @brief Decodes context-tree-weighted input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CtwDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
/**
 * @brief Decodes context-tree-weighted input using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CtwDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
