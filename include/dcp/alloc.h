/*!
 * @file dcp/alloc.h
 * @brief Allocator hook structure and default allocation helpers.
 * @ingroup dcp_core
 */

#ifndef DCP_ALLOCATOR_H
#define DCP_ALLOCATOR_H

#include "types.h"

DCP_BEGIN_EXTERN_C

typedef void *(*DCP_AllocateFn)(void *userData, dcpSize size);
typedef void (*DCP_DeallocateFn)(void *userData, void *memory);

typedef struct DCP_Allocator
{
    DCP_AllocateFn allocate;
    DCP_DeallocateFn deallocate;
    void *userData;
} DCP_Allocator;

DCP_API const DCP_Allocator *DCP_DefaultAllocator(void);
DCP_API void *DCP_AllocatorAllocate(const DCP_Allocator *allocator, dcpSize size);
DCP_API void DCP_AllocatorDeallocate(const DCP_Allocator *allocator, void *memory);

DCP_END_EXTERN_C

#endif
