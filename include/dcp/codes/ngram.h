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

/**
 * @brief Encodes input with an n-gram context model.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param order N-gram model order.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_NgramEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                           dcpU32 order);
/**
 * @brief Encodes input with an n-gram context model using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param order N-gram model order.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_NgramEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                dcpU32 order, const DCP_Allocator *allocator);
/**
 * @brief Decodes n-gram coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_NgramDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
/**
 * @brief Decodes n-gram coded input using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_NgramDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                                const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
