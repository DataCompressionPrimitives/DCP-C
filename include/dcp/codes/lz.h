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

DCP_Status DCP_LzEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_LzDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
