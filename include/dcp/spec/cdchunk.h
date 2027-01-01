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

typedef struct DCP_ContentChunk
{
    dcpSize offset;
    dcpSize length;
} DCP_ContentChunk;

DCP_API DCP_Status DCP_ContentDefinedChunkerChunk(
    const dcpU8 *data, dcpSize length, dcpSize minimumChunkSize, dcpSize maximumChunkSize,
    dcpSize averageChunkSize, dcpI64 base, const DCP_Allocator *allocator,
    DCP_ContentChunk **chunksOut, dcpSize *chunkCountOut);

DCP_END_EXTERN_C

#endif
