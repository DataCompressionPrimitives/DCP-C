/*!
 * @file dcp/alloc.h
 * @brief Allocator hook structure and default allocation helpers.
 * @ingroup dcp_core
 */

#ifndef DCP_ALLOCATOR_H
#define DCP_ALLOCATOR_H

#include "types.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Allocation callback function type.
 */
typedef void *(*DCP_AllocateFn)(void *userData, dcpSize size);
/**
 * @brief Deallocation callback function type.
 */
typedef void (*DCP_DeallocateFn)(void *userData, void *memory);

/**
 * @brief Allocator hook table with allocate, deallocate and user data.
 */
typedef struct DCP_Allocator
{
    DCP_AllocateFn allocate;
    DCP_DeallocateFn deallocate;
    void *userData;
} DCP_Allocator;

/**
 * @brief Returns the process-wide default allocator.
 * @return Pointer to the process-wide default allocator.
 */
DCP_API const DCP_Allocator *DCP_DefaultAllocator(void);
/**
 * @brief Allocates memory through the given allocator.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param size Number of bytes to allocate.
 */
DCP_API void *DCP_AllocatorAllocate(const DCP_Allocator *allocator, dcpSize size);
/**
 * @brief Frees memory previously allocated through the allocator.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param memory Memory block to free; NULL is allowed.
 */
DCP_API void DCP_AllocatorDeallocate(const DCP_Allocator *allocator, void *memory);

DCP_END_EXTERN_C

#endif
