/*!
 * @file dcp/codes/mtf.h
 * @brief Move-to-front transform.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_MTF_H
#define DCP_CODES_MTF_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_MoveToFrontEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_MoveToFrontDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
