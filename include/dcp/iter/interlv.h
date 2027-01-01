/*!
 * @file dcp/iter/interlv.h
 * @brief Interleaved sequence iterator.
 * @ingroup dcp_iter
 */

#ifndef DCP_ITER_INTERLEAVING_ITERATOR_H
#define DCP_ITER_INTERLEAVING_ITERATOR_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_InterleaveSource
{
    const void *items;
    dcpSize count;
} DCP_InterleaveSource;

typedef struct DCP_InterleavingIterator DCP_InterleavingIterator;

DCP_API DCP_Status DCP_InterleavingIteratorCreate(DCP_InterleavingIterator **out, dcpSize chunkSize,
                                                  dcpSize elementSize,
                                                  const DCP_InterleaveSource *sources,
                                                  dcpSize sourceCount,
                                                  const DCP_Allocator *allocator);
DCP_API void DCP_InterleavingIteratorDestroy(DCP_InterleavingIterator *iterator);
DCP_API DCP_Status DCP_InterleavingIteratorHasNext(DCP_InterleavingIterator *iterator,
                                                   dcpBool *hasNext);
DCP_API DCP_Status DCP_InterleavingIteratorNext(DCP_InterleavingIterator *iterator, void *value);

DCP_END_EXTERN_C

#endif
