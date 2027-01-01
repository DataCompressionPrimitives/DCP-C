/*!
 * @file dcp/codes/shanfan.h
 * @brief Shannon-Fano prefix code codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_SHANFAN_H
#define DCP_CODES_SHANFAN_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input with Shannon-Fano prefix coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ShannonFanoEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Encodes input with Shannon-Fano prefix coding using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ShannonFanoEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                      dcpSize inputLength, const DCP_Allocator *allocator);
/**
 * @brief Decodes Shannon-Fano coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ShannonFanoDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
