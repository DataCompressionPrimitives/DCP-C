/*!
 * @file dcp/codes/lz.h
 * @brief LZ77/LZSS-style dictionary codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_LZ_H
#define DCP_CODES_LZ_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input with LZ77/LZSS-style dictionary coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LzEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Decodes LZ77/LZSS-style coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LzDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
