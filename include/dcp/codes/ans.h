/*!
 * @file dcp/codes/ans.h
 * @brief Asymmetric Numeral Systems (ANS) order-0 entropy coder.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_ANS_H
#define DCP_CODES_ANS_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input with order-0 ANS coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Encodes input with order-0 ANS coding using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AnsEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator);
/**
 * @brief Decodes order-0 ANS coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AnsDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
