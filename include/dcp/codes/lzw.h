/*!
 * @file dcp/codes/lzw.h
 * @brief LZW dictionary codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_LZW_H
#define DCP_CODES_LZW_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_LzwEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_LzwDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
