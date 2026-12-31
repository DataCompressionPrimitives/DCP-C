#ifndef DCP_IO_BYTE_ARRAY_H
#define DCP_IO_BYTE_ARRAY_H

#include "bit_input.h"
#include "bit_output.h"
#include "../dcp_allocator.h"

DCP_BEGIN_EXTERN_C

DCP_API DCP_Status DCP_CreateByteArrayBitInput(DCP_BitInput **out, const dcpU8 *data,
                                               dcpSize length);
DCP_API DCP_Status DCP_CreateByteArrayBitOutput(DCP_BitOutput **out,
                                                const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
