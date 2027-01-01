/*!
 * @file dcp/io/stream.h
 * @brief Callback-based streaming bit input and output adapters.
 * @ingroup dcp_io
 */

#ifndef DCP_IO_STREAM_H
#define DCP_IO_STREAM_H

#include "bitin.h"
#include "bitout.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

DCP_API DCP_Status DCP_CreateCallbackBitInput(DCP_BitInput **out, DCP_ReadBytesFn readFn,
                                              void *userData);
DCP_API DCP_Status DCP_CreateCallbackBitOutput(DCP_BitOutput **out, DCP_WriteBytesFn writeFn,
                                               void *userData, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
