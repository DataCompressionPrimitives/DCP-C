/*!
 * @file dcp/codes/dcb.h
 * @brief Shared dictionary block codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_DCB_H
#define DCP_CODES_DCB_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "dict.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input as a shared dictionary block.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint Optional operation hint; NULL selects defaults.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DcbEncode(DCP_BitOutput *output, DCP_BitInput *input,
                         const DCP_SharedDictionaryHint *hint);
/**
 * @brief Decodes a shared dictionary block.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint Optional operation hint; NULL selects defaults.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DcbDecode(DCP_BitInput *input, DCP_BitOutput *output,
                         const DCP_SharedDictionaryHint *hint);

DCP_END_EXTERN_C

#endif
