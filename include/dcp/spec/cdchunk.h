/*!
 * @file dcp/spec/cdchunk.h
 * @brief Content-defined chunking.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_CONTENT_CHUNKER_H
#define DCP_SPEC_CONTENT_CHUNKER_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Offset and length of one content-defined chunk.
 */
typedef struct DCP_ContentChunk
{
    dcpSize offset;
    dcpSize length;
} DCP_ContentChunk;

/**
 * @brief Splits data into content-defined chunks.
 * @param data Input byte data.
 * @param length Number of input bytes.
 * @param minimumChunkSize Minimum chunk length in bytes.
 * @param maximumChunkSize Maximum chunk length in bytes.
 * @param averageChunkSize Target average chunk length in bytes.
 * @param base Rolling hash base.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param chunksOut Receives an allocated chunk array.
 * @param chunkCountOut Receives the number of chunks.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ContentDefinedChunkerChunk(
    const dcpU8 *data, dcpSize length, dcpSize minimumChunkSize, dcpSize maximumChunkSize,
    dcpSize averageChunkSize, dcpI64 base, const DCP_Allocator *allocator,
    DCP_ContentChunk **chunksOut, dcpSize *chunkCountOut);

DCP_END_EXTERN_C

#endif
