/*!
 * @file dcp/iter/zziter.h
 * @brief ZigZag integer sequence iterator.
 * @ingroup dcp_iter
 */

#ifndef DCP_ITER_ZIGZAG_ITERATOR_H
#define DCP_ITER_ZIGZAG_ITERATOR_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_ZigZagIterator DCP_ZigZagIterator;

DCP_API DCP_Status DCP_ZigZagIteratorCreate(DCP_ZigZagIterator **out, dcpI64 limit,
                                            const DCP_Allocator *allocator);
DCP_API DCP_Status DCP_ZigZagIteratorCreateDefault(DCP_ZigZagIterator **out,
                                                   const DCP_Allocator *allocator);
DCP_API void DCP_ZigZagIteratorDestroy(DCP_ZigZagIterator *iterator);
DCP_API DCP_Status DCP_ZigZagIteratorHasNext(const DCP_ZigZagIterator *iterator, dcpBool *hasNext);
DCP_API DCP_Status DCP_ZigZagIteratorNext(DCP_ZigZagIterator *iterator, dcpI64 *value);

DCP_END_EXTERN_C

#endif
