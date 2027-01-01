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

/**
 * @brief Pointer and element count of one interleaving source.
 */
typedef struct DCP_InterleaveSource
{
    const void *items;
    dcpSize count;
} DCP_InterleaveSource;

/**
 * @brief Opaque iterator over interleaved sources.
 */
typedef struct DCP_InterleavingIterator DCP_InterleavingIterator;

/**
 * @brief Creates an iterator over interleaved sources.
 * @param out Receives the new iterator.
 * @param chunkSize Number of elements taken from each source per turn.
 * @param elementSize Size of one element in bytes.
 * @param sources Array of interleave sources.
 * @param sourceCount Number of sources.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_InterleavingIteratorCreate(DCP_InterleavingIterator **out, dcpSize chunkSize,
                                                  dcpSize elementSize,
                                                  const DCP_InterleaveSource *sources,
                                                  dcpSize sourceCount,
                                                  const DCP_Allocator *allocator);
/**
 * @brief Destroys an interleaving iterator.
 * @param iterator Iterator to destroy.
 */
DCP_API void DCP_InterleavingIteratorDestroy(DCP_InterleavingIterator *iterator);
/**
 * @brief Checks whether an interleaving iterator has another element.
 * @param iterator Iterator to query.
 * @param hasNext Receives DCP_TRUE when another element exists.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_InterleavingIteratorHasNext(DCP_InterleavingIterator *iterator,
                                                   dcpBool *hasNext);
/**
 * @brief Copies the next interleaved element.
 * @param iterator Iterator to advance.
 * @param value Receives the next element.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_InterleavingIteratorNext(DCP_InterleavingIterator *iterator, void *value);

DCP_END_EXTERN_C

#endif
