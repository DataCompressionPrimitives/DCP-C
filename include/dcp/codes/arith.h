/*!
 * @file dcp/codes/arith.h
 * @brief Binary arithmetic coder.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_ARITH_H
#define DCP_CODES_ARITH_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input with the binary arithmetic coder.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Decodes binary arithmetic coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
