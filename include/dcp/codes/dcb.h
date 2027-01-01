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

DCP_Status DCP_DcbEncode(DCP_BitOutput *output, DCP_BitInput *input,
                         const DCP_SharedDictionaryHint *hint);
DCP_Status DCP_DcbDecode(DCP_BitInput *input, DCP_BitOutput *output,
                         const DCP_SharedDictionaryHint *hint);

DCP_END_EXTERN_C

#endif
