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

typedef struct DCP_QuadBlock
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 size;
} DCP_QuadBlock;

typedef dcpBool (*DCP_QuadSplitFn)(void *userData, const DCP_QuadBlock *block);

DCP_Status DCP_QuadtreePartition(dcpI32 width, dcpI32 height, dcpI32 minimumBlockSize,
                                 dcpI32 maximumBlockSize, DCP_QuadSplitFn splitFn, void *userData,
                                 const DCP_Allocator *allocator, DCP_QuadBlock **blocks,
                                 dcpSize *blockCount);
void DCP_QuadtreeBlocksDestroy(DCP_QuadBlock *blocks, dcpSize blockCount,
                               const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
