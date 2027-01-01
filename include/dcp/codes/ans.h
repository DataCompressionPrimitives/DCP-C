/*!
 * @file dcp/codes/ans.h
 * @brief Asymmetric Numeral Systems (ANS) order-0 entropy coder.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_ANS_H
#define DCP_CODES_ANS_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_AnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_AnsEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator);
DCP_Status DCP_AnsDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
