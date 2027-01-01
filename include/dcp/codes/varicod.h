/*!
 * @file dcp/codes/varicod.h
 * @brief Prefix-free variable-length byte codec using Elias gamma codes.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_VARICOD_H
#define DCP_CODES_VARICOD_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes bytes as prefix-free Elias gamma varicodes.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VaricodeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Decodes prefix-free varicodes into bytes.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VaricodeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
