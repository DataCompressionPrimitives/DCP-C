/*!
 * @file dcp/io/bytearr.h
 * @brief Byte-array bit input and output constructors.
 * @ingroup dcp_io
 */

#ifndef DCP_IO_BYTE_ARRAY_H
#define DCP_IO_BYTE_ARRAY_H

#include "bitin.h"
#include "bitout.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

DCP_API DCP_Status DCP_CreateByteArrayBitInput(DCP_BitInput **out, const dcpU8 *data,
                                               dcpSize length);
DCP_API DCP_Status DCP_CreateByteArrayBitOutput(DCP_BitOutput **out,
                                                const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
