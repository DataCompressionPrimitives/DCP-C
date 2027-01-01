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

/**
 * @brief Creates a pull-based bit input driven by a read callback.
 * @param out Receives the new bit input.
 * @param readFn Callback that supplies bytes.
 * @param userData Context passed to readFn.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_CreateCallbackBitInput(DCP_BitInput **out, DCP_ReadBytesFn readFn,
                                              void *userData);
/**
 * @brief Creates a push-based bit output driven by a write callback.
 * @param out Receives the new bit output.
 * @param writeFn Callback that consumes bytes.
 * @param userData Context passed to writeFn.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_CreateCallbackBitOutput(DCP_BitOutput **out, DCP_WriteBytesFn writeFn,
                                               void *userData, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
