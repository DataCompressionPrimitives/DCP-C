/*!
 * @file dcp/codes/cabac.h
 * @brief Context-adaptive binary arithmetic coding primitives.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_CABAC_H
#define DCP_CODES_CABAC_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_CabacEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_CabacDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
