/*!
 * @file dcp/codes/dcz.h
 * @brief Shared dictionary compressed stream codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_DCZ_H
#define DCP_CODES_DCZ_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "dict.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input as a shared dictionary compressed stream.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint Optional operation hint; NULL selects defaults.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DczEncode(DCP_BitOutput *output, DCP_BitInput *input,
                         const DCP_SharedDictionaryHint *hint);
/**
 * @brief Decodes a shared dictionary compressed stream.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint Optional operation hint; NULL selects defaults.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DczDecode(DCP_BitInput *input, DCP_BitOutput *output,
                         const DCP_SharedDictionaryHint *hint);

DCP_END_EXTERN_C

#endif
