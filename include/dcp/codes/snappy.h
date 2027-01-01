/*!
 * @file dcp/codes/snappy.h
 * @brief Snappy-compatible LZ codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_SNAPPY_H
#define DCP_CODES_SNAPPY_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_SnappyEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_SnappyDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
