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

/**
 * @brief Opaque ZigZag integer sequence iterator.
 */
typedef struct DCP_ZigZagIterator DCP_ZigZagIterator;

/**
 * @brief Creates a ZigZag sequence iterator bounded by a limit.
 * @param out Receives the new iterator.
 * @param limit Inclusive bound on generated values.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ZigZagIteratorCreate(DCP_ZigZagIterator **out, dcpI64 limit,
                                            const DCP_Allocator *allocator);
/**
 * @brief Creates a ZigZag sequence iterator with the default limit.
 * @param out Receives the new iterator.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ZigZagIteratorCreateDefault(DCP_ZigZagIterator **out,
                                                   const DCP_Allocator *allocator);
/**
 * @brief Destroys a ZigZag iterator.
 * @param iterator Iterator to destroy.
 */
DCP_API void DCP_ZigZagIteratorDestroy(DCP_ZigZagIterator *iterator);
/**
 * @brief Checks whether a ZigZag iterator has another value.
 * @param iterator Iterator to query.
 * @param hasNext Receives DCP_TRUE when another value exists.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ZigZagIteratorHasNext(const DCP_ZigZagIterator *iterator, dcpBool *hasNext);
/**
 * @brief Returns the next ZigZag sequence value.
 * @param iterator Iterator to advance.
 * @param value Receives the next value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ZigZagIteratorNext(DCP_ZigZagIterator *iterator, dcpI64 *value);

DCP_END_EXTERN_C

#endif
