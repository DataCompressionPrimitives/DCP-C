/*!
 * @file dcp/codes/brotli.h
 * @brief Brotli-style LZ77 and context modelling subset.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_BROTLI_H
#define DCP_CODES_BROTLI_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_BrotliEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_BrotliDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
