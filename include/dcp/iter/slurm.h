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

typedef struct DCP_SlurmIterator DCP_SlurmIterator;

DCP_API DCP_Status DCP_SlurmIteratorCreate(DCP_SlurmIterator **out, dcpI32 size,
                                           const DCP_Allocator *allocator);
DCP_API DCP_Status DCP_SlurmIteratorCreateWithStride(DCP_SlurmIterator **out, dcpI32 size,
                                                     dcpI32 stride, const DCP_Allocator *allocator);
DCP_API void DCP_SlurmIteratorDestroy(DCP_SlurmIterator *iterator);
DCP_API DCP_Status DCP_SlurmIteratorHasNext(const DCP_SlurmIterator *iterator, dcpBool *hasNext);
DCP_API DCP_Status DCP_SlurmIteratorNext(DCP_SlurmIterator *iterator, dcpI32 *value);

DCP_END_EXTERN_C

#endif
