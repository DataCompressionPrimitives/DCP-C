/*!
 * @file dcp/codes/bwt.h
 * @brief Burrows-Wheeler transform and inverse.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_BWT_H
#define DCP_CODES_BWT_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input with the Burrows-Wheeler transform.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BurrowsWheelerEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                    dcpSize inputLength);
/**
 * @brief Decodes Burrows-Wheeler transformed input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BurrowsWheelerDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                    dcpSize outputLength);

DCP_END_EXTERN_C

#endif
