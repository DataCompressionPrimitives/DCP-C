/*!
 * @file dcp/codes/bpe.h
 * @brief Byte-pair encoding dictionary codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_BPE_H
#define DCP_CODES_BPE_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_BpeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_BpeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
