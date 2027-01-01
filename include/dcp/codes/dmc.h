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

/**
 * @brief Encodes input with dynamic Markov coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DmcEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Encodes input with dynamic Markov coding using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DmcEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator);
/**
 * @brief Decodes dynamic Markov coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DmcDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
/**
 * @brief Decodes dynamic Markov coded input using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DmcDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
