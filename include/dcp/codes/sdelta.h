/*!
 * @file dcp/codes/sdelta.h
 * @brief Sorted delta transform.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_SDELTA_H
#define DCP_CODES_SDELTA_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_StreamDeltaEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
DCP_Status DCP_StreamDeltaDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);

DCP_END_EXTERN_C

#endif
