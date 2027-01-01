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

/**
 * @brief Creates a bit input over a caller-owned byte array.
 * @param out Receives the created or decoded object on success.
 * @param data Caller-owned byte array to read from.
 * @param length Length of the byte array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_CreateByteArrayBitInput(DCP_BitInput **out, const dcpU8 *data,
                                               dcpSize length);
/**
 * @brief Creates a growable byte-array bit output.
 * @param out Receives the new bit output.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_CreateByteArrayBitOutput(DCP_BitOutput **out,
                                                const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
