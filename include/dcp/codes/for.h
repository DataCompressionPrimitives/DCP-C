/*!
 * @file dcp/codes/for.h
 * @brief Frame-of-Reference integer packing.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_FOR_H
#define DCP_CODES_FOR_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_ForWriteInts(DCP_BitOutput *output, const dcpI32 *values, dcpSize count,
                            dcpI32 blockSize);
DCP_Status DCP_ForReadInts(DCP_BitInput *input, dcpI32 *values, dcpSize capacity, dcpSize *count);
DCP_Status DCP_ForWriteLongs(DCP_BitOutput *output, const dcpI64 *values, dcpSize count,
                             dcpI32 blockSize);
DCP_Status DCP_ForReadLongs(DCP_BitInput *input, dcpI64 *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
