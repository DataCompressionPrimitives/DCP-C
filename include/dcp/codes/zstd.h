/*!
 * @file dcp/codes/zstd.h
 * @brief Zstandard-style LZ and entropy coding subset.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_ZSTD_H
#define DCP_CODES_ZSTD_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_ZstdEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_ZstdDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
