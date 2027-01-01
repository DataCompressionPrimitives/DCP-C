/*!
 * @file dcp/bit/bitbuf.h
 * @brief Fixed-width bit buffer packing and unpacking helpers.
 * @ingroup dcp_bit
 */

#ifndef DCP_BIT_BITBUF_H
#define DCP_BIT_BITBUF_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "bit.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque fixed-length bit buffer.
 */
typedef struct DCP_BitBuffer DCP_BitBuffer;

/**
 * @brief Creates a zero-initialized bit buffer of the given bit length.
 * @param out Receives the created or decoded object on success.
 * @param sizeInBits Number of bits in the new buffer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitBufferCreate(DCP_BitBuffer **out, dcpSize sizeInBits,
                               const DCP_Allocator *allocator);
/**
 * @brief Creates a bit buffer from a string of '0' and '1' characters.
 * @param out Receives the new bit buffer.
 * @param bits String of '0' and '1' characters.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitBufferCreateFromString(DCP_BitBuffer **out, const char *bits,
                                         const DCP_Allocator *allocator);
/**
 * @brief Destroys a bit buffer and releases its memory.
 * @param buffer Bit buffer to destroy.
 */
void DCP_BitBufferDestroy(DCP_BitBuffer *buffer);
/**
 * @brief Returns the number of bits in a bit buffer.
 * @param buffer Bit buffer to inspect.
 * @return Number of bits in the buffer.
 */
dcpSize DCP_BitBufferSizeInBits(const DCP_BitBuffer *buffer);
/**
 * @brief Reads the bit at an index.
 * @param buffer Caller-provided output buffer.
 * @param index Zero-based bit index.
 * @param out Receives the bit value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitBufferGet(const DCP_BitBuffer *buffer, dcpSize index, DCP_Bit *out);
/**
 * @brief Sets the bit at an index.
 * @param buffer Caller-provided output buffer.
 * @param index Zero-based bit index.
 * @param value Bit value to store.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitBufferSet(DCP_BitBuffer *buffer, dcpSize index, DCP_Bit value);
/**
 * @brief Creates a bit buffer from a half-open index range.
 * @param buffer Caller-provided output buffer.
 * @param startIndex First bit index (inclusive).
 * @param endIndexExclusive End bit index (exclusive).
 * @param out Receives the new sub-buffer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitBufferSubBuffer(const DCP_BitBuffer *buffer, dcpSize startIndex,
                                  dcpSize endIndexExclusive, DCP_BitBuffer **out,
                                  const DCP_Allocator *allocator);
/**
 * @brief Concatenates two bit buffers into a new buffer.
 * @param first First bit buffer.
 * @param second Second bit buffer.
 * @param out Receives the concatenated buffer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitBufferAppend(const DCP_BitBuffer *first, const DCP_BitBuffer *second,
                               DCP_BitBuffer **out, const DCP_Allocator *allocator);
/**
 * @brief Formats a bit buffer as a '0'/'1' string.
 * @param buffer Caller-provided output buffer.
 * @param text Destination text buffer.
 * @param capacity Capacity of the text buffer in bytes.
 * @param length Receives the number of characters written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitBufferToString(const DCP_BitBuffer *buffer, char *text, dcpSize capacity,
                                 dcpSize *length);

DCP_END_EXTERN_C

#endif
