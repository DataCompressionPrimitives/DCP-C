/*!
 * @file dcp/codes/bwt.h
 * @brief Burrows-Wheeler transform and inverse.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_BWT_H
#define DCP_CODES_BWT_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_BurrowsWheelerEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                    dcpSize inputLength);
DCP_Status DCP_BurrowsWheelerDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                    dcpSize outputLength);

DCP_END_EXTERN_C

#endif
