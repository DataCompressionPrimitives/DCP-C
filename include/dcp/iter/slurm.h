/*!
 * @file dcp/iter/slurm.h
 * @brief Slurm sequence iterator.
 * @ingroup dcp_iter
 */

#ifndef DCP_ITER_SLURM_ITERATOR_H
#define DCP_ITER_SLURM_ITERATOR_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque Slurm sequence iterator.
 */
typedef struct DCP_SlurmIterator DCP_SlurmIterator;

/**
 * @brief Creates a Slurm sequence iterator with default stride.
 * @param out Receives the new iterator.
 * @param size Sequence size.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SlurmIteratorCreate(DCP_SlurmIterator **out, dcpI32 size,
                                           const DCP_Allocator *allocator);
/**
 * @brief Creates a Slurm sequence iterator with an explicit stride.
 * @param out Receives the new iterator.
 * @param size Sequence size.
 * @param stride Iteration stride.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SlurmIteratorCreateWithStride(DCP_SlurmIterator **out, dcpI32 size,
                                                     dcpI32 stride, const DCP_Allocator *allocator);
/**
 * @brief Destroys a Slurm iterator.
 * @param iterator Iterator to destroy.
 */
DCP_API void DCP_SlurmIteratorDestroy(DCP_SlurmIterator *iterator);
/**
 * @brief Checks whether a Slurm iterator has another value.
 * @param iterator Iterator to query.
 * @param hasNext Receives DCP_TRUE when another value exists.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SlurmIteratorHasNext(const DCP_SlurmIterator *iterator, dcpBool *hasNext);
/**
 * @brief Returns the next Slurm sequence value.
 * @param iterator Iterator to advance.
 * @param value Receives the next value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SlurmIteratorNext(DCP_SlurmIterator *iterator, dcpI32 *value);

DCP_END_EXTERN_C

#endif
