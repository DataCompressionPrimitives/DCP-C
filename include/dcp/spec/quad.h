/*!
 * @file dcp/spec/quad.h
 * @brief Quadtree block partitioning.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_QUAD_H
#define DCP_SPEC_QUAD_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Quadtree block position and size.
 */
typedef struct DCP_QuadBlock
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 size;
} DCP_QuadBlock;

/**
 * @brief Callback deciding whether a quadtree block should split.
 */
typedef dcpBool (*DCP_QuadSplitFn)(void *userData, const DCP_QuadBlock *block);

/**
 * @brief Partitions a region into quadtree blocks using a split callback.
 * @param width Region width.
 * @param height Region height.
 * @param minimumBlockSize Minimum block side length.
 * @param maximumBlockSize Maximum block side length.
 * @param splitFn Callback deciding whether to split a block.
 * @param userData Context passed to splitFn.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param blocks Receives an allocated block array.
 * @param blockCount Receives the number of blocks.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_QuadtreePartition(dcpI32 width, dcpI32 height, dcpI32 minimumBlockSize,
                                 dcpI32 maximumBlockSize, DCP_QuadSplitFn splitFn, void *userData,
                                 const DCP_Allocator *allocator, DCP_QuadBlock **blocks,
                                 dcpSize *blockCount);
/**
 * @brief Destroys a quadtree block array.
 * @param blocks Block array to destroy.
 * @param blockCount Number of blocks in the array.
 * @param allocator Allocator to use; NULL selects the default allocator.
 */
void DCP_QuadtreeBlocksDestroy(DCP_QuadBlock *blocks, dcpSize blockCount,
                               const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
