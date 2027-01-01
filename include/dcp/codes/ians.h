/*!
 * @file dcp/codes/ians.h
 * @brief Interleaved ANS codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_IANS_H
#define DCP_CODES_IANS_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Default number of interleaved ANS lanes.
 */
#define DCP_INTERLEAVED_ANS_DEFAULT_LANES 2U
/**
 * @brief Maximum number of interleaved ANS lanes.
 */
#define DCP_INTERLEAVED_ANS_MAX_LANES 8U

/**
 * @brief Encodes input with interleaved ANS using a lane count.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param lanes Number of interleaved lanes (1 to 8).
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_InterleavedAnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                    dcpU32 lanes);
/**
 * @brief Encodes input with interleaved ANS using a lane count and allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param lanes Number of interleaved lanes (1 to 8).
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_InterleavedAnsEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                         dcpSize inputLength, dcpU32 lanes,
                                         const DCP_Allocator *allocator);
/**
 * @brief Decodes interleaved ANS coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param lanes Number of interleaved lanes (1 to 8).
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_InterleavedAnsDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                    dcpSize outputLength, dcpU32 lanes);

DCP_END_EXTERN_C

#endif
