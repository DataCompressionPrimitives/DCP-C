/*!
 * @file dcp/codes/ppm.h
 * @brief Prediction by Partial Matching codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_PPM_H
#define DCP_CODES_PPM_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input with prediction by partial matching.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PpmEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Encodes input with prediction by partial matching using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PpmEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator);
/**
 * @brief Decodes PPM-coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PpmDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
/**
 * @brief Decodes PPM-coded input using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PpmDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
