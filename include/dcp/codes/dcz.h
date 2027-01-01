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

DCP_Status DCP_DczEncode(DCP_BitOutput *output, DCP_BitInput *input,
                         const DCP_SharedDictionaryHint *hint);
DCP_Status DCP_DczDecode(DCP_BitInput *input, DCP_BitOutput *output,
                         const DCP_SharedDictionaryHint *hint);

DCP_END_EXTERN_C

#endif
