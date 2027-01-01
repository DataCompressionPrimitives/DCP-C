/*!
 * @file dcp/codes/bss.h
 * @brief Byte Stream Split floating-point transform.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_BSS_H
#define DCP_CODES_BSS_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_ByteStreamSplitWriteFloats(DCP_BitOutput *output, const dcpU32 *rawBits,
                                          dcpSize count);
DCP_Status DCP_ByteStreamSplitReadFloats(DCP_BitInput *input, dcpU32 *rawBits, dcpSize capacity,
                                         dcpSize *count);
DCP_Status DCP_ByteStreamSplitWriteDoubles(DCP_BitOutput *output, const dcpU64 *rawBits,
                                           dcpSize count);
DCP_Status DCP_ByteStreamSplitReadDoubles(DCP_BitInput *input, dcpU64 *rawBits, dcpSize capacity,
                                          dcpSize *count);

DCP_END_EXTERN_C

#endif
